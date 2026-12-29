/* SPDX-License-Identifier: GPL-3.0-only */
#include "settings.h"

#include <stdio.h>
#include <string.h>

#include "root/task.h"

static const char *const mode_names[] = { [ACCESS_MODE_AUTO] = "auto",
                                          [ACCESS_MODE_ROOT] = "root",
                                          [ACCESS_MODE_SHIZUKU] = "shizuku" };

static char path[512];
static enum access_mode access_mode;

void settings_open(const char *dir)
{
        char line[64];
        FILE *f;
        int i;

        access_mode = ACCESS_MODE_AUTO;
        snprintf(path, sizeof path, "%s/settings.txt", dir);
        f = fopen(path, "r");
        if (f) {
                while (fgets(line, sizeof line, f)) {
                        line[strcspn(line, "\r\n")] = '\0';
                        if (strncmp(line, "access=", 7) != 0)
                                continue;
                        for (i = 0; i <= ACCESS_MODE_SHIZUKU; ++i)
                                if (strcmp(line + 7, mode_names[i]) == 0)
                                        access_mode = (enum access_mode)i;
                }
                fclose(f);
        }
        task_set_access_mode(access_mode);
}

static void save(void)
{
        FILE *f = fopen(path, "w");

        if (!f)
                return;
        fprintf(f, "access=%s\n", mode_names[access_mode]);
        fclose(f);
}

enum access_mode settings_access_mode(void)
{
        return access_mode;
}

void settings_choose_access(enum access_mode mode)
{
        access_mode = mode;
        save();
        task_set_access_mode(mode);
        task_start(TASK_CHECK, NULL);
}
