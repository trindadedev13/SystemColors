/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/material.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "R.h"
#include "root/json.h"
#include "root/shell.h"

#define SETTING "secure theme_customization_overlay_packages"
#define THEME "android.theme.customization."
/* One UI's palette for Google apps. It only follows the setting after being
 * turned off and on. Found out by the ColorBlendr project. */
#define SAMSUNG_OVERLAY "android:SemWT_G_MonetPalette"

#define VALUE_SIZE 8192
#define ANDROID_12L 32

/* how the device was before the first change */
struct backup {
        char overlay; /* SAMSUNG_OVERLAY: '1' on, '0' off, '-' not present */
        char setting[VALUE_SIZE]; /* "null" if it was not set */
};

static char dir[400];
static char output[VALUE_SIZE];

void material_set_dir(const char *data_dir)
{
        snprintf(dir, sizeof dir, "%s", data_dir);
}

static int run(const char *cmd)
{
        return shell_run(15, output, sizeof output, cmd);
}

int material_android_sdk(void)
{
        return run("getprop ro.build.version.sdk") == 0 ? atoi(output) : 0;
}

/* ---- the setting ---- */

static bool read_setting(char *value)
{
        if (run("settings get " SETTING) != 0)
                return false;
        output[strcspn(output, "\r\n")] = '\0';
        memcpy(value, output, VALUE_SIZE);
        return true;
}

static bool write_setting(const char *value)
{
        static char cmd[2 * VALUE_SIZE];
        size_t n;

        if (strcmp(value, "null") == 0)
                return run("settings delete " SETTING) == 0;
        n = (size_t)snprintf(cmd, sizeof cmd, "settings put " SETTING " '");
        for (; *value && n + 8 < sizeof cmd; ++value) {
                if (*value == '\'')
                        n += (size_t)snprintf(cmd + n, sizeof cmd - n, "'\\''");
                else
                        cmd[n++] = *value;
        }
        if (*value)
                return false;
        strcpy(cmd + n, "'");
        return run(cmd) == 0;
}

static bool build_setting(char *value, uint32_t seed, const char *style,
                          int sdk)
{
        static char other[VALUE_SIZE];
        char color[16], quoted_style[32], now[32];

        snprintf(color, sizeof color, "\"%06X\"", (unsigned)seed & 0xffffff);
        snprintf(quoted_style, sizeof quoted_style, "\"%s\"", style);
        snprintf(now, sizeof now, "%lld", (long long)time(NULL) * 1000);
        if (!json_set(other, VALUE_SIZE, value, THEME "color_source",
                      "\"preset\"") ||
            !json_set(value, VALUE_SIZE, other, THEME "theme_style",
                      quoted_style) ||
            !json_set(other, VALUE_SIZE, value, THEME "system_palette", color))
                return false;
        if (sdk <= ANDROID_12L) {
                if (!json_set(value, VALUE_SIZE, other, THEME "accent_color",
                              color))
                        return false;
                memcpy(other, value, VALUE_SIZE);
        }
        return json_set(value, VALUE_SIZE, other, "_applied_timestamp", now);
}

/* ---- One UI's palette for Google apps ---- */

static char overlay_state(void)
{
        run("cmd overlay list | grep -F '" SAMSUNG_OVERLAY "'");
        if (!strstr(output, SAMSUNG_OVERLAY))
                return '-';
        return strstr(output, "[x]") ? '1' : '0';
}

static void overlay_switch(const char *action)
{
        char cmd[128];

        snprintf(cmd, sizeof cmd, "cmd overlay %s '" SAMSUNG_OVERLAY "'",
                 action);
        run(cmd);
}

/* Turning the overlay off makes One UI erase the setting about a second later:
 * in that case it is written again. */
static bool write_and_keep(const char *value, bool samsung)
{
        static char now[VALUE_SIZE];
        int i;

        if (!write_setting(value))
                return false;
        for (i = 0; samsung && i < 12; ++i) {
                usleep(250000);
                if (!read_setting(now))
                        return false;
                if (strcmp(now, value) != 0) {
                        if (!write_setting(value))
                                return false;
                        break;
                }
        }
        return read_setting(now) && strcmp(now, value) == 0;
}

/* ---- backup: two lines, the overlay state and the setting ---- */

static void backup_path(char *buf, size_t cap)
{
        snprintf(buf, cap, "%s/material_backup.txt", dir);
}

static bool read_backup(struct backup *b)
{
        char path[512], state[8];
        FILE *f;
        bool ok;

        backup_path(path, sizeof path);
        f = fopen(path, "r");
        if (!f)
                return false;
        ok = fgets(state, sizeof state, f) && strchr("01-", state[0]) &&
             fgets(b->setting, sizeof b->setting, f) &&
             strchr(b->setting, '\n');
        fclose(f);
        if (!ok)
                return false;
        b->overlay = state[0];
        b->setting[strcspn(b->setting, "\n")] = '\0';
        return true;
}

static bool write_backup(char overlay, const char *setting)
{
        char path[512], tmp[520];
        FILE *f;
        bool ok;

        backup_path(path, sizeof path);
        snprintf(tmp, sizeof tmp, "%s.tmp", path);
        f = fopen(tmp, "w");
        if (!f)
                return false;
        ok = fprintf(f, "%c\n%s\n", overlay, setting) > 0;
        ok = fclose(f) == 0 && ok;
        return ok && rename(tmp, path) == 0;
}

bool material_has_backup(void)
{
        static struct backup b;

        return read_backup(&b);
}

/* ---- */

bool material_apply(uint32_t seed, enum palette_style style,
                    progress_fn progress, struct message *m)
{
        static char value[VALUE_SIZE];
        int sdk = material_android_sdk();
        char overlay;

        if (style_android_sdk(style) == 0 || style_android_sdk(style) > sdk)
                return message_fail(m, R_string_error_style_needs_root, NULL);
        if (!read_setting(value))
                return message_fail(m, R_string_error_setting, output);

        overlay = overlay_state();
        if (!material_has_backup()) {
                progress(R_string_status_backup);
                if (!write_backup(overlay, value))
                        return message_fail(m, R_string_error_backup_failed,
                                            NULL);
        }

        progress(R_string_status_applying);
        if (!build_setting(value, seed, style_key(style), sdk))
                return message_fail(m, R_string_error_setting, NULL);
        if (overlay == '1')
                overlay_switch("disable");
        if (overlay != '-')
                overlay_switch("enable");
        if (!write_and_keep(value, overlay != '-'))
                return message_fail(m, R_string_error_setting, output);
        return true;
}

bool material_restore(progress_fn progress, struct message *m)
{
        static struct backup b;
        char path[512];

        backup_path(path, sizeof path);
        if (!read_backup(&b))
                return message_fail(m, R_string_error_no_backup, path);

        progress(R_string_status_restoring);
        if (b.overlay != '-') {
                /* ends in the original state */
                overlay_switch(b.overlay == '1' ? "disable" : "enable");
                overlay_switch(b.overlay == '1' ? "enable" : "disable");
        }
        if (!write_and_keep(b.setting, b.overlay != '-'))
                return message_fail(m, R_string_error_setting, output);
        if (remove(path) != 0)
                return message_fail(m, R_string_error_backup_kept, path);
        return true;
}
