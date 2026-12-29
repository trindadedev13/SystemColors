#ifndef APP_H
#define APP_H

#include <android/input.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#include "ui/ui.h"

/* Android calls main.c on the main thread. It only records what was asked, with
 * the lock held; the render thread (app.c) does the work. */
struct app {
        ANativeActivity *activity;
        pthread_t thread;
        pthread_mutex_t lock;
        pthread_cond_t changed;
        ALooper *looper;

        /* protected by the lock: wanted_* is the request, the other is in use */
        ANativeWindow *wanted_window, *window;
        AInputQueue *wanted_queue, *queue;
        ARect content_rect; /* the part of the window without system bars */
        bool quit, config_changed, resized, stopped;

        /* render thread only */
        uint8_t *font;
        struct screen screen;
        bool rendering; /* the renderer is up */
        bool dirty; /* a new frame is needed */
        int failures;
};

/* app.c */
void *app_thread(void *app);
void app_handle_touch(struct app *, const struct touch_event *);

/* events.c */
void events_read(struct app *);

/* resources.c: render thread, attached to the JVM */
void resources_load_strings(ANativeActivity *);
float resources_read_config(ANativeActivity *,
                            bool *dark); /* returns density */

/* shizuku.c: render thread, once is enough */
void shizuku_init(ANativeActivity *);

/* system_font.c: contents of a TrueType font, to be freed, or NULL */
uint8_t *system_font_load(void);

#endif
