/* The UI thread: draws, reads the input and calls the program. */
#include <android/configuration.h>
#include <android/log.h>
#include <stdlib.h>
#include <time.h>

#include "android_internal.h"
#include "vkui/vulkan.h"

#include <vulkan/vulkan_android.h>

#define MAX_FAILURES 3

static void log_error(const struct vkui_android *a, const char *text)
{
        __android_log_write(ANDROID_LOG_ERROR,
                            a->app->log_tag ? a->app->log_tag : "vkui", text);
}

/* ---- Vulkan ---- */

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

static float read_config(struct vkui_android *a)
{
        AConfiguration *config = AConfiguration_new();
        int32_t dpi;

        AConfiguration_fromAssetManager(config, a->activity->assetManager);
        dpi = AConfiguration_getDensity(config);
        a->dark = AConfiguration_getUiModeNight(config) ==
                  ACONFIGURATION_UI_MODE_NIGHT_YES;
        AConfiguration_delete(config);
        if (dpi <= 0 || dpi >= ACONFIGURATION_DENSITY_ANY)
                dpi = 420;
        return (float)dpi / 160;
}

static bool create_ui(struct vkui_android *a, float density)
{
        struct vkui_config config = { .density = density };
        void *font;

        if (a->ui)
                return vkui_set_density(a->ui, density);
        font = vkui_android_font(&config.font_size);
        config.font = font;
        a->ui = font ? vkui_create(&config) : NULL;
        free(font);
        return a->ui != NULL;
}

/* gives up after a few tries, by closing the activity */
static void start_drawing(struct vkui_android *a)
{
        struct vkui_surface surface = {
                .extension = VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
                .create = create_surface,
                .arg = a->window
        };

        if (!create_ui(a, read_config(a))) {
                log_error(a, "no usable font in /system/fonts");
                ANativeActivity_finish(a->activity);
                return;
        }
        while (a->failures < MAX_FAILURES && !vkui_attach(a->ui, &surface)) {
                log_error(a, vkui_error(a->ui));
                ++a->failures;
        }
        if (!vkui_is_attached(a->ui))
                ANativeActivity_finish(a->activity);
        a->dirty = true;
}

static void stop_drawing(struct vkui_android *a)
{
        if (a->ui)
                vkui_detach(a->ui);
}

static bool is_drawing(const struct vkui_android *a)
{
        return a->ui && vkui_is_attached(a->ui);
}

/* ---- frames ---- */

static double now(void)
{
        struct timespec t;

        clock_gettime(CLOCK_MONOTONIC, &t);
        return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static void build_frame(struct vkui_android *a, const struct vkui_touch *touch)
{
        struct vkui_frame frame = { .dark = a->dark,
                                    .time = now(),
                                    .touch = touch };
        uint32_t width, height;
        ARect r;

        vkui_surface_size(a->ui, &width, &height);
        pthread_mutex_lock(&a->lock);
        r = a->content_rect;
        pthread_mutex_unlock(&a->lock);

        frame.width = (float)width;
        frame.height = (float)height;
        frame.inset_top = (float)r.top;
        /* a much smaller rect is not a navigation bar */
        if (r.bottom > (int32_t)height * 3 / 4 && r.bottom < (int32_t)height)
                frame.inset_bottom = (float)((int32_t)height - r.bottom);

        vkui_begin(a->ui, &frame);
        a->app->frame(a->ui, a->app->user);
        vkui_end(a->ui);
}

void vkui_android_touch(struct vkui_android *a, const struct vkui_touch *t)
{
        a->dirty = true;
        if (!is_drawing(a))
                return;
        build_frame(a, t);
        /* what the tap changed must be there for the next one */
        if (t->released)
                build_frame(a, NULL);
}

static void draw(struct vkui_android *a)
{
        build_frame(a, NULL);
        switch (vkui_present(a->ui)) {
        case VKUI_OK:
                a->dirty = vkui_is_animating(a->ui);
                a->failures = 0;
                break;
        case VKUI_RETRY:
                a->dirty = true;
                break;
        case VKUI_FAILED: /* the GPU may be lost: start again */
                log_error(a, vkui_error(a->ui));
                ++a->failures;
                stop_drawing(a);
                start_drawing(a);
                break;
        }
}

/* ---- main thread requests ---- */

static void sync_queue(struct vkui_android *a)
{
        pthread_mutex_lock(&a->lock);
        if (a->wanted_queue != a->queue) {
                if (a->queue)
                        AInputQueue_detachLooper(a->queue);
                a->queue = a->wanted_queue;
                if (a->queue)
                        AInputQueue_attachLooper(a->queue, a->looper, 1, NULL,
                                                 NULL);
                pthread_cond_broadcast(&a->changed);
        }
        pthread_mutex_unlock(&a->lock);
}

static void sync_window(struct vkui_android *a)
{
        ANativeWindow *window;
        bool config_changed, resized;

        pthread_mutex_lock(&a->lock);
        window = a->wanted_window;
        config_changed = a->config_changed;
        resized = a->resized;
        a->config_changed = a->resized = false;
        pthread_mutex_unlock(&a->lock);

        if (config_changed && a->app->config_changed)
                a->app->config_changed(a, a->app->user);

        if (window != a->window || (config_changed && is_drawing(a))) {
                stop_drawing(a);
                pthread_mutex_lock(&a->lock);
                a->window = window;
                pthread_cond_broadcast(&a->changed);
                pthread_mutex_unlock(&a->lock);
                if (window) {
                        a->failures = 0;
                        start_drawing(a);
                }
        } else if (resized && is_drawing(a)) {
                vkui_surface_changed(a->ui);
                a->dirty = true;
        }
}

/* ---- thread ---- */

static void loop(struct vkui_android *a)
{
        bool told_stop = false;

        for (;;) {
                bool quit, stopped, draw_now;

                sync_queue(a);
                sync_window(a);
                vkui_android_read_events(a);

                pthread_mutex_lock(&a->lock);
                quit = a->quit;
                stopped = a->stopped;
                pthread_mutex_unlock(&a->lock);

                if ((stopped || quit) && !told_stop && a->app->stop)
                        a->app->stop(a->app->user);
                told_stop = stopped;
                if (quit)
                        return;

                draw_now = is_drawing(a) && a->dirty && !stopped;
                if (draw_now)
                        draw(a);
                /* woken by a touch, the main thread or the program: in any case
                 * the screen may have changed */
                if (ALooper_pollOnce(draw_now && a->dirty ? 0 : -1, NULL, NULL,
                                     NULL) != ALOOPER_POLL_TIMEOUT)
                        a->dirty = true;
        }
}

void *vkui_android_thread(void *arg)
{
        struct vkui_android *a = arg;
        JavaVM *vm = a->activity->vm;
        JNIEnv *env;

        a->finger = -1;
        (*vm)->AttachCurrentThread(vm, &env, NULL);
        pthread_mutex_lock(&a->lock);
        a->looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
        pthread_cond_broadcast(&a->changed);
        pthread_mutex_unlock(&a->lock);

        if (a->app->start)
                a->app->start(a, a->app->user);
        loop(a);
        if (a->app->destroy)
                a->app->destroy(a->app->user);
        vkui_destroy(a->ui);
        (*vm)->DetachCurrentThread(vm);
        return NULL;
}
