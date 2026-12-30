/* SPDX-License-Identifier: GPL-3.0-only */
/* The program: connects the interface to VulkUI and to the task thread. */
#include "android/app.h"

#include <stdio.h>
#include <sys/system_properties.h>

#include <vulkui/app.h>

#include "root/material.h"
#include "root/task.h"
#include "settings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/ui.h"

static char draft[512]; /* path of the palette being edited */

static void wake(void *app)
{
        vulkui_wake(app);
}

/* Only Samsung sets it. Any app can read it, without root nor Shizuku. */
static bool is_one_ui(void)
{
        char version[PROP_VALUE_MAX] = "";

        return __system_property_get("ro.build.version.oneui", version) > 0;
}

static void load(ANativeActivity *activity)
{
        const char *dir = activity->internalDataPath;

        snprintf(draft, sizeof draft, "%s/draft.theme", dir);
        theme_store_open(dir);
        editor_load_draft(draft);
        material_set_dir(dir);
        settings_open(dir);
        task_set_one_ui(is_one_ui());
        shizuku_init(activity);
}

int vulkui_main(VulkUIApp *app)
{
        /* The activity may be created again in the same process (to switch
         * between light and dark, for example). The editor is still there. */
        static bool loaded;
        ANativeActivity *activity = vulkui_native_handle(app);
        VulkUI *ui =
                vulkui_open(app, &(VulkUIAppConfig){ .title = "SystemColors" });
        struct task_status status;

        if (!ui)
                return 1;
        resources_load_strings(activity);
        if (!loaded)
                load(activity);
        loaded = true;

        task_set_listener(wake, app);
        task_get_status(&status);
        if (!status.ready)
                task_start(TASK_CHECK, NULL);

        while (vulkui_next_frame(app)) {
                if (vulkui_settings_changed(app))
                        resources_load_strings(activity);
                task_get_status(&status);
                ui_frame(ui, &status);
                if (vulkui_is_leaving(app))
                        editor_save_draft(draft);
        }
        task_set_listener(NULL, NULL);
        return 0;
}
