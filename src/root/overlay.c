/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/overlay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "R.h"
#include "root/shell.h"

#ifndef LAST_PALETTE_PATH
#define LAST_PALETTE_PATH "/data/overlays/wallpapertheme/last_palette.txt"
#endif
/* the same file as oneui_colors.sh: a backup made by one works in the other */
#ifndef BACKUP_PATH
#define BACKUP_PATH "/data/adb/oneui_paleta_original.txt"
#endif

/* transaction codes of the "overlay" service */
#define CALL_APPLY 25
#define CALL_APPLY_WITH_STYLE 26
#define CALL_READ_PALETTE 28

static char output[16384];

static int run(int timeout_s, const char *cmd)
{
        return shell_run(timeout_s, output, sizeof output, cmd);
}

static bool file_exists(const char *path)
{
        char cmd[256];

        snprintf(cmd, sizeof cmd, "[ -s '%s' ]", path);
        return run(10, cmd) == 0;
}

static bool read_palette(const char *path, struct palette_file *p)
{
        char cmd[256];

        snprintf(cmd, sizeof cmd, "cat '%s'", path);
        return run(10, cmd) == 0 && palette_parse(p, output);
}

bool overlay_is_one_ui(void)
{
        return run(10, "[ -n \"$(getprop ro.build.version.oneui)\" ] || "
                       "[ -s '" LAST_PALETTE_PATH "' ]") == 0;
}

bool overlay_check(struct message *m)
{
        struct palette_file current;
        char cmd[64];

        if (!file_exists(LAST_PALETTE_PATH))
                return message_fail(m, R_string_error_no_palette,
                                    LAST_PALETTE_PATH);
        if (!read_palette(LAST_PALETTE_PATH, &current))
                return message_fail(m, R_string_error_bad_palette,
                                    LAST_PALETTE_PATH);

        /* the service only accepts calls from the system user */
        if (run(15, "su 1000 -c 'id -u' 2>/dev/null") != 0 ||
            atoi(output) != 1000)
                return message_fail(m, R_string_error_no_system_uid, NULL);

        /* harmless read: transaction codes change between One UI versions */
        snprintf(cmd, sizeof cmd, "su 1000 -c 'service call overlay %d'",
                 CALL_READ_PALETTE);
        run(15, cmd);
        if (!strstr(output, "00000000 00000041 00000001"))
                return message_fail(m, R_string_error_unknown_version, output);
        return true;
}

/* Parcel list: length, then (type 1 = Integer, value) for each color */
static size_t append_list(char *cmd, size_t cap, const int32_t *colors)
{
        size_t n = (size_t)snprintf(cmd, cap, " i32 %d", PALETTE_SIZE);
        int i;

        for (i = 0; i < PALETTE_SIZE; ++i)
                n += (size_t)snprintf(cmd + n, cap - n, " i32 1 i32 %d",
                                      colors[i]);
        return n;
}

static bool send_palette(const int32_t *samsung, const int32_t *google,
                         const char *gray, const char *style, struct message *m)
{
        static char cmd[8192];
        const size_t cap = sizeof cmd;
        struct palette_file now;
        size_t n;
        int i;

        n = (size_t)snprintf(cmd, cap, "su 1000 -c 'service call overlay %d",
                             style[0] ? CALL_APPLY_WITH_STYLE : CALL_APPLY);
        n += append_list(cmd + n, cap - n, samsung);
        n += append_list(cmd + n, cap - n, google);
        n += (size_t)snprintf(cmd + n, cap - n, " i32 %s", gray);
        if (style[0])
                n += (size_t)snprintf(cmd + n, cap - n, " s16 %s", style);
        snprintf(cmd + n, cap - n, "'");

        if (run(30, cmd) == -1)
                return message_fail(m, R_string_error_su_died, NULL);

        /* One UI rewrites the file when it is done */
        for (i = 0; i < 15; ++i) {
                if (read_palette(LAST_PALETTE_PATH, &now) &&
                    memcmp(now.samsung, samsung, sizeof now.samsung) == 0)
                        return true;
                sleep(1);
        }
        return message_fail(m, R_string_error_not_changed, NULL);
}

static bool make_backup(void)
{
        /* through a temporary file: half a backup never counts */
        return run(15,
                   "cp '" LAST_PALETTE_PATH "' '" BACKUP_PATH ".tmp' && "
                   "cmp -s '" LAST_PALETTE_PATH "' '" BACKUP_PATH ".tmp' && "
                   "mv '" BACKUP_PATH ".tmp' '" BACKUP_PATH "'") == 0;
}

bool overlay_apply(const int32_t colors[PALETTE_SIZE], bool gray,
                   progress_fn progress, struct message *m)
{
        struct palette_file backup;

        progress(R_string_status_checking);
        if (!overlay_check(m))
                return false;
        if (!overlay_has_backup()) {
                progress(R_string_status_backup);
                if (!make_backup())
                        return message_fail(m, R_string_error_backup_failed,
                                            NULL);
        }
        if (!read_palette(BACKUP_PATH, &backup))
                return message_fail(m, R_string_error_backup_invalid,
                                    BACKUP_PATH);

        progress(R_string_status_applying);
        return send_palette(colors, colors, gray ? "1" : "0", "", m);
}

bool overlay_restore(progress_fn progress, struct message *m)
{
        struct palette_file backup;

        progress(R_string_status_checking);
        if (!overlay_check(m))
                return false;
        if (!read_palette(BACKUP_PATH, &backup))
                return message_fail(m, R_string_error_no_backup, BACKUP_PATH);
        if (!backup.style_ok)
                return message_fail(m, R_string_error_bad_style, NULL);

        progress(R_string_status_restoring);
        if (!send_palette(backup.samsung, backup.google, backup.gray,
                          backup.style, m))
                return false;
        if (run(10, "rm '" BACKUP_PATH "'") != 0)
                return message_fail(m, R_string_error_backup_kept, BACKUP_PATH);
        return true;
}

bool overlay_has_backup(void)
{
        return file_exists(BACKUP_PATH);
}

bool overlay_read_original(int32_t colors[PALETTE_SIZE])
{
        struct palette_file p;

        if (!read_palette(BACKUP_PATH, &p) &&
            !read_palette(LAST_PALETTE_PATH, &p))
                return false;
        memcpy(colors, p.samsung, sizeof p.samsung);
        return true;
}
