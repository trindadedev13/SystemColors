/* The render thread: draws, reads the input and owns the UI state. */
#include "android/app.h"

#include <android/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "root/material.h"
#include "root/task.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "vk/renderer.h"

#include <vulkan/vulkan_android.h>

#define LOGE(...) \
        __android_log_print(ANDROID_LOG_ERROR, "oneui-colors", __VA_ARGS__)

#define MAX_FAILURES 3

/* ---- renderer ---- */

static VkResult create_surface(VkInstance instance,
                               PFN_vkGetInstanceProcAddr get_proc, void *window,
                               VkSurfaceKHR *surface)
{
        VkAndroidSurfaceCreateInfoKHR info = {
                .sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR,
                .window = window
        };
        PFN_vkCreateAndroidSurfaceKHR create =
                (PFN_vkCreateAndroidSurfaceKHR)get_proc(
                        instance, "vkCreateAndroidSurfaceKHR");

        return create ? create(instance, &info, NULL, surface) :
                        VK_ERROR_EXTENSION_NOT_PRESENT;
}

/* gives up after a few tries, by closing the app */
static void start_rendering(struct app *app)
{
        struct atlas atlas;
        struct renderer_platform platform = {
                .extension = VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
                .create_surface = create_surface,
                .arg = app->window
        };
        float density = resources_read_config(app->activity, &app->screen.dark);

        if (!app->font || !ui_init(app->font, density, &atlas)) {
                LOGE("no usable font in /system/fonts");
                ANativeActivity_finish(app->activity);
                return;
        }
        while (!app->rendering && app->failures < MAX_FAILURES) {
                app->rendering = renderer_init(&platform, &atlas);
                if (!app->rendering) {
                        LOGE("Vulkan: %s", renderer_error());
                        ++app->failures;
                }
        }
        if (!app->rendering)
                ANativeActivity_finish(app->activity);
        app->dirty = true;
}

static void stop_rendering(struct app *app)
{
        if (app->rendering)
                renderer_shutdown();
        app->rendering = false;
}

/* ---- frames ---- */

static double now(void)
{
        struct timespec t;

        clock_gettime(CLOCK_MONOTONIC, &t);
        return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static void update_screen(struct app *app)
{
        uint32_t width, height;
        ARect r;

        renderer_size(&width, &height);
        pthread_mutex_lock(&app->lock);
        r = app->content_rect;
        pthread_mutex_unlock(&app->lock);

        app->screen.width = (float)width;
        app->screen.height = (float)height;
        app->screen.top = (float)r.top;
        app->screen.bottom = 0;
        /* a much smaller rect is not a navigation bar */
        if (r.bottom > (int32_t)height * 3 / 4 && r.bottom < (int32_t)height)
                app->screen.bottom = (float)((int32_t)height - r.bottom);
        app->screen.time = now();
}

static struct ui_output build_frame(struct app *app,
                                    const struct touch_event *e)
{
        struct task_status status;

        task_get_status(&status);
        update_screen(app);
        return ui_frame(&app->screen, e, &status);
}

void app_handle_touch(struct app *app, const struct touch_event *e)
{
        if (app->rendering)
                build_frame(app, e);
        app->dirty = true;
}

static void draw(struct app *app)
{
        struct ui_output out = build_frame(app, NULL);

        switch (renderer_draw(out.vertices, out.count, out.background)) {
        case RENDER_OK:
                app->dirty = out.animating;
                app->failures = 0;
                break;
        case RENDER_RETRY:
                app->dirty = true;
                break;
        case RENDER_FAILED: /* the GPU may be lost: start again */
                LOGE("Vulkan: %s", renderer_error());
                ++app->failures;
                stop_rendering(app);
                start_rendering(app);
                break;
        }
}

/* ---- main thread requests ---- */

static void sync_queue(struct app *app)
{
        pthread_mutex_lock(&app->lock);
        if (app->wanted_queue != app->queue) {
                if (app->queue)
                        AInputQueue_detachLooper(app->queue);
                app->queue = app->wanted_queue;
                if (app->queue)
                        AInputQueue_attachLooper(app->queue, app->looper, 1,
                                                 NULL, NULL);
                pthread_cond_broadcast(&app->changed);
        }
        pthread_mutex_unlock(&app->lock);
}

static void sync_window(struct app *app)
{
        ANativeWindow *window;
        bool config_changed, resized;

        pthread_mutex_lock(&app->lock);
        window = app->wanted_window;
        config_changed = app->config_changed;
        resized = app->resized;
        app->config_changed = app->resized = false;
        pthread_mutex_unlock(&app->lock);

        if (config_changed)
                resources_load_strings(app->activity);

        if (window != app->window || (config_changed && app->rendering)) {
                stop_rendering(app);
                pthread_mutex_lock(&app->lock);
                app->window = window;
                pthread_cond_broadcast(&app->changed);
                pthread_mutex_unlock(&app->lock);
                if (window) {
                        app->failures = 0;
                        start_rendering(app);
                }
        } else if (resized && app->rendering) {
                renderer_request_resize();
                app->dirty = true;
        }
}

/* ---- thread ---- */

static void wake(void *looper)
{
        ALooper_wake(looper);
}

static void draft_path(struct app *app, char *buf, size_t cap)
{
        snprintf(buf, cap, "%s/draft.theme", app->activity->internalDataPath);
}

static void start(struct app *app)
{
        /* The activity may be created again in the same process (to switch
         * between light and dark, for example). The editor is still there. */
        static bool started;
        struct task_status status;
        char draft[512];

        resources_load_strings(app->activity);
        app->font = system_font_load();
        if (!started) {
                theme_store_open(app->activity->internalDataPath);
                draft_path(app, draft, sizeof draft);
                editor_load_draft(draft);
                material_set_dir(app->activity->internalDataPath);
                shizuku_init(app->activity);
                started = true;
        }
        task_set_listener(wake, app->looper);
        task_get_status(&status);
        if (!status.ready)
                task_start(TASK_CHECK, NULL);
}

static void loop(struct app *app)
{
        bool saved = false;

        for (;;) {
                bool quit, stopped, draw_now;

                sync_queue(app);
                sync_window(app);
                events_read(app);

                pthread_mutex_lock(&app->lock);
                quit = app->quit;
                stopped = app->stopped;
                pthread_mutex_unlock(&app->lock);

                /* a stopped app may be killed without notice: save now */
                if ((stopped || quit) && !saved) {
                        char draft[512];

                        draft_path(app, draft, sizeof draft);
                        editor_save_draft(draft);
                }
                saved = stopped;
                if (quit)
                        return;

                draw_now = app->rendering && app->dirty && !stopped;
                if (draw_now)
                        draw(app);
                /* woken by a touch, the main thread or the root task: in any
                 * case the screen may have changed */
                if (ALooper_pollOnce(draw_now && app->dirty ? 0 : -1, NULL,
                                     NULL, NULL) != ALOOPER_POLL_TIMEOUT)
                        app->dirty = true;
        }
}

void *app_thread(void *arg)
{
        struct app *app = arg;
        JavaVM *vm = app->activity->vm;
        JNIEnv *env;

        (*vm)->AttachCurrentThread(vm, &env, NULL);
        pthread_mutex_lock(&app->lock);
        app->looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
        pthread_cond_broadcast(&app->changed);
        pthread_mutex_unlock(&app->lock);

        start(app);
        loop(app);

        task_set_listener(NULL, NULL);
        stop_rendering(app);
        free(app->font);
        (*vm)->DetachCurrentThread(vm);
        return NULL;
}
