#ifndef VKUI_ANDROID_INTERNAL_H
#define VKUI_ANDROID_INTERNAL_H

#include <android/input.h>
#include <android/looper.h>
#include <android/native_window.h>
#include <pthread.h>

#include "vkui/android.h"

/* Android calls activity.c on the main thread. It only records what was asked,
 * with the lock held; the UI thread (loop.c) does the work. */
struct vkui_android {
        const struct vkui_android_app *app;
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

        /* UI thread only */
        struct vkui *ui;
        bool dark;
        bool dirty; /* a new frame is needed */
        int failures;
        int32_t finger; /* the one that counts */
        bool back_used; /* the release goes where the press went */
};

/* loop.c */
void *vkui_android_thread(void *);
void vkui_android_touch(struct vkui_android *, const struct vkui_touch *);

/* events.c */
void vkui_android_read_events(struct vkui_android *);

/* font.c: a TrueType font of the system, to be freed, or NULL */
void *vkui_android_font(size_t *size);

#endif
