/* NativeActivity callbacks. All of this runs on the main thread. */
#include <stdlib.h>

#include "android_internal.h"

static struct vkui_android *lock(ANativeActivity *activity)
{
        struct vkui_android *a = activity->instance;

        pthread_mutex_lock(&a->lock);
        return a;
}

/* wakes the render thread up to see what changed */
static void unlock(struct vkui_android *a)
{
        ALooper_wake(a->looper);
        pthread_mutex_unlock(&a->lock);
}

/* Android destroys the window and the queue when the callback returns, so these
 * wait until the render thread lets go of them. */

static void set_window(ANativeActivity *activity, ANativeWindow *window)
{
        struct vkui_android *a = lock(activity);

        a->wanted_window = window;
        ALooper_wake(a->looper);
        while (a->window != window)
                pthread_cond_wait(&a->changed, &a->lock);
        pthread_mutex_unlock(&a->lock);
}

static void set_queue(ANativeActivity *activity, AInputQueue *queue)
{
        struct vkui_android *a = lock(activity);

        a->wanted_queue = queue;
        ALooper_wake(a->looper);
        while (a->queue != queue)
                pthread_cond_wait(&a->changed, &a->lock);
        pthread_mutex_unlock(&a->lock);
}

static void on_window_created(ANativeActivity *activity, ANativeWindow *window)
{
        set_window(activity, window);
}

static void on_window_destroyed(ANativeActivity *activity,
                                ANativeWindow *window)
{
        (void)window;
        set_window(activity, NULL);
}

static void on_window_resized(ANativeActivity *activity, ANativeWindow *window)
{
        struct vkui_android *a = lock(activity);

        (void)window;
        a->resized = true;
        unlock(a);
}

static void on_redraw_needed(ANativeActivity *activity, ANativeWindow *window)
{
        (void)window;
        unlock(lock(activity));
}

static void on_queue_created(ANativeActivity *activity, AInputQueue *queue)
{
        set_queue(activity, queue);
}

static void on_queue_destroyed(ANativeActivity *activity, AInputQueue *queue)
{
        (void)queue;
        set_queue(activity, NULL);
}

static void on_content_rect_changed(ANativeActivity *activity,
                                    const ARect *rect)
{
        struct vkui_android *a = lock(activity);

        a->content_rect = *rect;
        unlock(a);
}

static void on_configuration_changed(ANativeActivity *activity)
{
        struct vkui_android *a = lock(activity);

        a->config_changed = true;
        unlock(a);
}

static void on_start(ANativeActivity *activity)
{
        struct vkui_android *a = lock(activity);

        a->stopped = false;
        unlock(a);
}

static void on_stop(ANativeActivity *activity)
{
        struct vkui_android *a = lock(activity);

        a->stopped = true;
        unlock(a);
}

static void on_destroy(ANativeActivity *activity)
{
        struct vkui_android *a = lock(activity);

        a->quit = true;
        unlock(a);
        pthread_join(a->thread, NULL);
        pthread_cond_destroy(&a->changed);
        pthread_mutex_destroy(&a->lock);
        free(a);
        activity->instance = NULL;
}

void vkui_android_run(ANativeActivity *activity,
                      const struct vkui_android_app *app)
{
        struct vkui_android *a = calloc(1, sizeof *a);

        if (!a)
                abort();
        a->app = app;
        a->activity = activity;
        pthread_mutex_init(&a->lock, NULL);
        pthread_cond_init(&a->changed, NULL);

        activity->instance = a;
        activity->callbacks->onNativeWindowCreated = on_window_created;
        activity->callbacks->onNativeWindowDestroyed = on_window_destroyed;
        activity->callbacks->onNativeWindowResized = on_window_resized;
        activity->callbacks->onNativeWindowRedrawNeeded = on_redraw_needed;
        activity->callbacks->onInputQueueCreated = on_queue_created;
        activity->callbacks->onInputQueueDestroyed = on_queue_destroyed;
        activity->callbacks->onContentRectChanged = on_content_rect_changed;
        activity->callbacks->onConfigurationChanged = on_configuration_changed;
        activity->callbacks->onStart = on_start;
        activity->callbacks->onStop = on_stop;
        activity->callbacks->onDestroy = on_destroy;

        if (pthread_create(&a->thread, NULL, vkui_android_thread, a) != 0)
                abort();
        pthread_mutex_lock(&a->lock);
        while (!a->looper)
                pthread_cond_wait(&a->changed, &a->lock);
        pthread_mutex_unlock(&a->lock);
}

ANativeActivity *vkui_android_activity(const struct vkui_android *a)
{
        return a->activity;
}

void vkui_android_wake(struct vkui_android *a)
{
        ALooper_wake(a->looper);
}
