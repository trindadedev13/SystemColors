/* Entry point: connects the interface to VkUi and to the task thread. */
#include "android/app.h"

#include <stdio.h>

#include "root/material.h"
#include "root/task.h"
#include "settings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/ui.h"
#include "vkui/android.h"

static char draft[512]; /* path of the palette being edited */

static void wake(void *android)
{
        vkui_android_wake(android);
}

static void start(struct vkui_android *android, void *user)
{
        /* The activity may be created again in the same process (to switch
         * between light and dark, for example). The editor is still there. */
        static bool started;
        ANativeActivity *activity = vkui_android_activity(android);
        struct task_status status;

        (void)user;
        resources_load_strings(activity);
        if (!started) {
                const char *dir = activity->internalDataPath;

                snprintf(draft, sizeof draft, "%s/draft.theme", dir);
                theme_store_open(dir);
                editor_load_draft(draft);
                material_set_dir(dir);
                settings_open(dir);
                shizuku_init(activity);
                started = true;
        }
        task_set_listener(wake, android);
        task_get_status(&status);
        if (!status.ready)
                task_start(TASK_CHECK, NULL);
}

static void frame(struct vkui *ui, void *user)
{
        struct task_status status;

        (void)user;
        task_get_status(&status);
        ui_frame(ui, &status);
}

static bool back(void *user)
{
        (void)user;
        return ui_back();
}

static void config_changed(struct vkui_android *android, void *user)
{
        (void)user;
        resources_load_strings(vkui_android_activity(android));
}

static void stop(void *user)
{
        (void)user;
        editor_save_draft(draft);
}

static void destroy(void *user)
{
        (void)user;
        task_set_listener(NULL, NULL);
}

static const struct vkui_android_app app = { .log_tag = "oneui-colors",
                                             .start = start,
                                             .frame = frame,
                                             .back = back,
                                             .config_changed = config_changed,
                                             .stop = stop,
                                             .destroy = destroy };

__attribute__((visibility("default"))) void
ANativeActivity_onCreate(ANativeActivity *activity, void *saved, size_t size)
{
        (void)saved;
        (void)size;
        vkui_android_run(activity, &app);
}
