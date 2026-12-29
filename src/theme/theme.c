/* SPDX-License-Identifier: GPL-3.0-only */
#include "theme/theme.h"

#include <stdio.h>
#include <string.h>

/* Format:
 *   name=My theme
 *   seed=FF4081
 *   style=TONAL_SPOT   these two are missing in themes from version 2.0
 *   spec=2025
 *   FFFFFF 0        65 lines: color, and 1 if it was edited by hand */

bool theme_read(const char *path, struct theme *t)
{
        FILE *f = fopen(path, "r");
        char line[128];
        unsigned rgb, edited;
        int i = 0, year;

        if (!f)
                return false;
        memset(t, 0, sizeof *t);
        while (i < PALETTE_SIZE && fgets(line, sizeof line, f)) {
                line[strcspn(line, "\r\n")] = '\0';
                if (strncmp(line, "name=", 5) == 0) {
                        snprintf(t->name, sizeof t->name, "%.*s",
                                 (int)sizeof t->name - 1, line + 5);
                } else if (sscanf(line, "seed=%6x", &rgb) == 1) {
                        t->seed = rgb;
                } else if (strncmp(line, "style=", 6) == 0) {
                        t->style = style_from_key(line + 6);
                } else if (sscanf(line, "spec=%d", &year) == 1) {
                        t->spec = spec_from_year(year);
                } else if (sscanf(line, "%6x %u", &rgb, &edited) == 2) {
                        t->colors[i] = (int32_t)(rgb | 0xff000000u);
                        t->edited[i++] = edited != 0;
                }
        }
        fclose(f);
        return i == PALETTE_SIZE;
}

bool theme_write(const char *path, const struct theme *t)
{
        char tmp[512];
        FILE *f;
        bool ok;
        int i;

        snprintf(tmp, sizeof tmp, "%s.tmp", path);
        f = fopen(tmp, "w");
        if (!f)
                return false;
        fprintf(f, "name=%s\nseed=%06X\nstyle=%s\nspec=%d\n", t->name,
                (unsigned)t->seed, style_key(t->style), spec_year(t->spec));
        for (i = 0; i < PALETTE_SIZE; ++i)
                fprintf(f, "%06X %d\n", (unsigned)t->colors[i] & 0xffffff,
                        t->edited[i]);
        ok = !ferror(f);
        ok = fclose(f) == 0 && ok;
        if (!ok || rename(tmp, path) != 0) {
                remove(tmp);
                return false;
        }
        return true;
}
