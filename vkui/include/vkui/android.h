/* Runs a program made with VkUi in a NativeActivity: window, Vulkan, touch, back
 * button, density, light and dark, system font and a thread for all of it.
 *
 *      static const struct vkui_android_app app = { .frame = my_frame };
 *
 *      __attribute__((visibility("default"))) void
 *      ANativeActivity_onCreate(ANativeActivity *activity, void *saved, size_t n)
 *      {
 *              vkui_android_run(activity, &app);
 *      }
 */
#ifndef VKUI_ANDROID_H
#define VKUI_ANDROID_H

#include <android/native_activity.h>

#include "vkui/vkui.h"

#ifdef __cplusplus
extern "C" {
#endif

struct vkui_android;

/* All are called on the UI thread, which is not the main one and is attached to
 * the JVM. Only frame is required. */
struct vkui_android_app {
        const char *log_tag; /* NULL: "vkui" */
        void *user;

        /* Before the first frame. Android may create the activity again in the
         * same process, for example to switch between light and dark. */
        void (*start)(struct vkui_android *, void *user);
        /* the interface: called between vkui_begin() and vkui_end() */
        void (*frame)(struct vkui *, void *user);
        /* false closes the activity */
        bool (*back)(void *user);
        /* language, font size...: the texts may have to be loaded again */
        void (*config_changed)(struct vkui_android *, void *user);
        /* Not visible anymore, and may be killed without notice: save now. */
        void (*stop)(void *user);
        void (*destroy)(void *user);
};

/* Call from ANativeActivity_onCreate(). app has to stay valid. */
void vkui_android_run(ANativeActivity *, const struct vkui_android_app *app);

ANativeActivity *vkui_android_activity(const struct vkui_android *);

/* Asks for a new frame. The only function for any thread; valid from start to
 * destroy. */
void vkui_android_wake(struct vkui_android *);

#ifdef __cplusplus
}
#endif

#endif
