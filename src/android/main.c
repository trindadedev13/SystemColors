/* NativeActivity entry point and callbacks. All of this runs on the main
 * thread; see app.h. */
#include <stdlib.h>

#include "android/app.h"

static struct app *app_of(ANativeActivity *activity)
{
        return activity->instance;
}

static struct app *lock(ANativeActivity *activity)
{
        struct app *app = app_of(activity);

        pthread_mutex_lock(&app->lock);
        return app;
}

/* wakes the render thread up to see what changed */
static void unlock(struct app *app)
{
        ALooper_wake(app->looper);
        pthread_mutex_unlock(&app->lock);
}

/* Android destroys the window and the queue when the callback returns, so these
 * wait until the render thread lets go of them. */

static void set_window(ANativeActivity *activity, ANativeWindow *window)
{
        struct app *app = lock(activity);

        app->wanted_window = window;
        ALooper_wake(app->looper);
        while (app->window != window)
                pthread_cond_wait(&app->changed, &app->lock);
        pthread_mutex_unlock(&app->lock);
}

static void set_queue(ANativeActivity *activity, AInputQueue *queue)
{
        struct app *app = lock(activity);

        app->wanted_queue = queue;
        ALooper_wake(app->looper);
        while (app->queue != queue)
                pthread_cond_wait(&app->changed, &app->lock);
        pthread_mutex_unlock(&app->lock);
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
        struct app *app = lock(activity);

        (void)window;
        app->resized = true;
        unlock(app);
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
        struct app *app = lock(activity);

        app->content_rect = *rect;
        unlock(app);
}

static void on_configuration_changed(ANativeActivity *activity)
{
        struct app *app = lock(activity);

        app->config_changed = true;
        unlock(app);
}

static void on_start(ANativeActivity *activity)
{
        struct app *app = lock(activity);

        app->stopped = false;
        unlock(app);
}

static void on_stop(ANativeActivity *activity)
{
        struct app *app = lock(activity);

        app->stopped = true;
        unlock(app);
}

static void on_destroy(ANativeActivity *activity)
{
        struct app *app = lock(activity);

        app->quit = true;
        unlock(app);
        pthread_join(app->thread, NULL);
        pthread_cond_destroy(&app->changed);
        pthread_mutex_destroy(&app->lock);
        free(app);
        activity->instance = NULL;
}

__attribute__((visibility("default"))) void
ANativeActivity_onCreate(ANativeActivity *activity, void *saved, size_t size)
{
        struct app *app = calloc(1, sizeof *app);

        (void)saved;
        (void)size;
        if (!app)
                abort();
        app->activity = activity;
        pthread_mutex_init(&app->lock, NULL);
        pthread_cond_init(&app->changed, NULL);

        activity->instance = app;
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

        if (pthread_create(&app->thread, NULL, app_thread, app) != 0)
                abort();
        pthread_mutex_lock(&app->lock);
        while (!app->looper)
                pthread_cond_wait(&app->changed, &app->lock);
        pthread_mutex_unlock(&app->lock);
}
