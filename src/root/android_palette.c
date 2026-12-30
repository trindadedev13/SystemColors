/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/android_palette.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "R.h"
#include "root/material.h"
#include "root/shell.h"

#define PACKAGE "dev.trindade.syscolors"
/* root may use the name of any package; Shizuku's shell is this one */
#define OWNER "com.android.shell"
#define NAME "SystemColors"
#define OVERLAY OWNER ":" NAME

/* Android forgets the overlay when it restarts. Magisk, KernelSU and APatch run
 * what is in this folder. */
#ifndef BOOT_DIR
#define BOOT_DIR "/data/adb/service.d"
#endif
#define BOOT_SCRIPT BOOT_DIR "/system_colors.sh"

#define FIND_APK                              \
        "export CLASSPATH=$(pm path " PACKAGE \
        " | sed -n 's/^package://p' | head -n 1)\n"
#define TIMEOUT 30 /* seconds; only slow devices need them */

#define READ_TIME                                                    \
        "$(settings get secure theme_customization_overlay_packages" \
        " | grep -o '\"_applied_timestamp\":[0-9]*')"

enum { ACCENT_1, ACCENT_2, ACCENT_3, NEUTRAL_1, NEUTRAL_2 };

static const char *const rows[PALETTE_ROWS] = {
        "accent1", "accent2", "accent3", "neutral1", "neutral2",
};

/* the number in the name of each color, and its lightness */
static const struct {
        int name, tone;
} tones[PALETTE_TONES] = {
        { 0, 100 },  { 10, 99 },  { 50, 95 },  { 100, 90 }, { 200, 80 },
        { 300, 70 }, { 400, 60 }, { 500, 50 }, { 600, 40 }, { 700, 30 },
        { 800, 20 }, { 900, 10 }, { 1000, 0 },
};

/* Android 14 has colors for each use, and apps prefer them. These are the rules
 * of Material 3. dark: -1 if the color is the same in both themes. */
static const struct {
        const char *name;
        int row, light, dark;
} roles[] = {
        { "primary", ACCENT_1, 40, 80 },
        { "on_primary", ACCENT_1, 100, 20 },
        { "primary_container", ACCENT_1, 90, 30 },
        { "on_primary_container", ACCENT_1, 10, 90 },
        { "primary_fixed", ACCENT_1, 90, -1 },
        { "primary_fixed_dim", ACCENT_1, 80, -1 },
        { "on_primary_fixed", ACCENT_1, 10, -1 },
        { "on_primary_fixed_variant", ACCENT_1, 30, -1 },
        { "secondary", ACCENT_2, 40, 80 },
        { "on_secondary", ACCENT_2, 100, 20 },
        { "secondary_container", ACCENT_2, 90, 30 },
        { "on_secondary_container", ACCENT_2, 10, 90 },
        { "secondary_fixed", ACCENT_2, 90, -1 },
        { "secondary_fixed_dim", ACCENT_2, 80, -1 },
        { "on_secondary_fixed", ACCENT_2, 10, -1 },
        { "on_secondary_fixed_variant", ACCENT_2, 30, -1 },
        { "tertiary", ACCENT_3, 40, 80 },
        { "on_tertiary", ACCENT_3, 100, 20 },
        { "tertiary_container", ACCENT_3, 90, 30 },
        { "on_tertiary_container", ACCENT_3, 10, 90 },
        { "tertiary_fixed", ACCENT_3, 90, -1 },
        { "tertiary_fixed_dim", ACCENT_3, 80, -1 },
        { "on_tertiary_fixed", ACCENT_3, 10, -1 },
        { "on_tertiary_fixed_variant", ACCENT_3, 30, -1 },
        { "background", NEUTRAL_1, 98, 6 },
        { "on_background", NEUTRAL_1, 10, 90 },
        { "surface", NEUTRAL_1, 98, 6 },
        { "on_surface", NEUTRAL_1, 10, 90 },
        { "surface_dim", NEUTRAL_1, 87, 6 },
        { "surface_bright", NEUTRAL_1, 98, 24 },
        { "surface_container_lowest", NEUTRAL_1, 100, 4 },
        { "surface_container_low", NEUTRAL_1, 96, 10 },
        { "surface_container", NEUTRAL_1, 94, 12 },
        { "surface_container_high", NEUTRAL_1, 92, 17 },
        { "surface_container_highest", NEUTRAL_1, 90, 22 },
        { "surface_variant", NEUTRAL_2, 90, 30 },
        { "on_surface_variant", NEUTRAL_2, 30, 80 },
        { "outline", NEUTRAL_2, 50, 60 },
        { "outline_variant", NEUTRAL_2, 80, 30 },
};

static char output[4096];

static int run(int timeout_s, const char *cmd)
{
        return shell_run(timeout_s, output, sizeof output, cmd);
}

/* a tone that is not in the palette is between its neighbors */
static uint32_t color_at(const int32_t *row, int tone)
{
        uint32_t a, b, color = 0xff;
        int i = 1, shift, span, part;

        while (i < PALETTE_TONES - 1 && tones[i].tone > tone)
                ++i;
        a = (uint32_t)row[i - 1];
        b = (uint32_t)row[i];
        span = tones[i - 1].tone - tones[i].tone;
        part = tones[i - 1].tone - tone;
        for (shift = 16; shift >= 0; shift -= 8) {
                int from = a >> shift & 0xff, to = b >> shift & 0xff;

                color = color << 8 | (uint32_t)((from * (span - part) +
                                                 to * part + span / 2) /
                                                span);
        }
        return color;
}

static char command[12288]; /* needs CLASSPATH */

static void make_command(const int32_t *colors)
{
        char *const cmd = command;
        const size_t cap = sizeof command;
        size_t i, n;

        n = (size_t)snprintf(cmd, cap,
                             "app_process /system/bin " PACKAGE
                             ".ColorOverlay " OWNER " " NAME);
        for (i = 0; i < PALETTE_SIZE; ++i)
                n += (size_t)snprintf(cmd + n, cap - n, " system_%s_%d=%08x",
                                      rows[i / PALETTE_TONES],
                                      tones[i % PALETTE_TONES].name,
                                      (unsigned)colors[i]);
        for (i = 0; i < sizeof roles / sizeof *roles; ++i) {
                const int32_t *row = colors + roles[i].row * PALETTE_TONES;
                bool fixed = roles[i].dark < 0;

                n += (size_t)snprintf(cmd + n, cap - n, " system_%s%s=%08x",
                                      roles[i].name, fixed ? "" : "_light",
                                      (unsigned)color_at(row, roles[i].light));
                if (!fixed)
                        n += (size_t)snprintf(
                                cmd + n, cap - n, " system_%s_dark=%08x",
                                roles[i].name,
                                (unsigned)color_at(row, roles[i].dark));
        }
}

static bool send_overlay(void)
{
        static char cmd[sizeof command + 256];

        snprintf(cmd, sizeof cmd, FIND_APK "%s", command);
        return run(2 * TIMEOUT, cmd) == 0;
}

/* Only for the setting that is there now: if something else changes the colors,
 * the script does nothing, and it deletes itself if the app is gone. Without a
 * root manager there is nobody to run it, and it is not made. */
static void write_boot_script(void)
{
        static char cmd[sizeof command + 1536];

        snprintf(cmd, sizeof cmd,
                 "mkdir " BOOT_DIR " 2>/dev/null\n"
                 "{\n"
                 "echo '#!/system/bin/sh'\n"
                 "echo '# From the SystemColors app: colors for this start.'\n"
                 "echo \"time='" READ_TIME "'\"\n"
                 "cat <<'END_OF_SCRIPT'\n"
                 /* SELinux does not let the commands use just any file */
                 "exec < /dev/null > /dev/null 2>&1\n"
                 /* right after the start, any of these may still fail */
                 "tries=0\n"
                 "until [ \"$(getprop sys.boot_completed)\" = 1 ] &&\n"
                 "      [ -n \"$(pm path android)\" ] &&\n"
                 "      [ \"" READ_TIME "\" = \"$time\" ]; do\n"
                 "        [ $((tries += 1)) -gt 90 ] && exit\n"
                 "        sleep 2\n"
                 "done\n" FIND_APK
                 "[ -z \"$CLASSPATH\" ] && [ -n \"$(pm path android)\" ] &&\n"
                 "        rm -f " BOOT_SCRIPT " && exit\n"
                 "for i in 1 2 3 4 5; do\n"
                 "        %s && break\n"
                 "        sleep 5\n"
                 "done\n"
                 "# above the ones Android makes by itself\n"
                 "for i in 1 2 3; do\n"
                 "        cmd overlay set-priority " OVERLAY " highest\n"
                 "        sleep 3\n"
                 "done\n"
                 "END_OF_SCRIPT\n"
                 "} > " BOOT_SCRIPT ".tmp && chmod 755 " BOOT_SCRIPT
                 ".tmp && mv " BOOT_SCRIPT ".tmp " BOOT_SCRIPT,
                 command);
        run(TIMEOUT, cmd);
}

/* Android answers the setting with overlays of its own, a moment later. Ours has
 * to stay above them. */
static bool wait_colors(const int32_t *colors)
{
        const uint32_t want = (uint32_t)colors[7] & 0xffffff;
        int i, good = 0;

        for (i = 0; i < 12 && good < 3; ++i) {
                const char *value;

                if (good == 0)
                        run(TIMEOUT,
                            "cmd overlay set-priority " OVERLAY " highest");
                usleep(500000);
                run(TIMEOUT, "cmd overlay lookup android "
                             "android:color/system_accent1_500");
                value = strrchr(output, '#');
                if (value && (strtoul(value + 1, NULL, 16) & 0xffffff) == want)
                        ++good;
                else
                        good = 0;
        }
        return good == 3;
}

bool android_palette_apply(const int32_t colors[PALETTE_SIZE], uint32_t seed,
                           enum palette_style style, progress_fn progress,
                           struct message *m)
{
        int sdk = style_android_sdk(style);

        /* the setting only has to be close: the overlay has the real colors */
        if (sdk == 0 || sdk > material_android_sdk())
                style = STYLE_TONAL_SPOT;
        if (!material_apply(seed, style, progress, m))
                return false;
        make_command(colors);
        if (!send_overlay())
                return message_fail(m, R_string_error_overlay, output);
        write_boot_script();
        if (!wait_colors(colors))
                return message_fail(m, R_string_error_overlay, output);
        return true;
}

void android_palette_hide(void)
{
        /* an error if there is none, which is fine */
        run(TIMEOUT, "cmd overlay disable " OVERLAY);
}

bool android_palette_restore(progress_fn progress, struct message *m)
{
        if (!material_restore(progress, m))
                return false;
        android_palette_hide();
        run(TIMEOUT, "rm -f " BOOT_SCRIPT);
        return true;
}
