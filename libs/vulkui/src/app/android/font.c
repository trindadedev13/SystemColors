/* SPDX-License-Identifier: GPL-3.0-only */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "android.h"

#define FONT_DIR "/system/fonts"

static void *read_ttf(const char *name, size_t *size)
{
        char path[320];
        void *data = NULL;
        long n = 0;
        FILE *f;

        snprintf(path, sizeof path, FONT_DIR "/%s", name);
        f = fopen(path, "rb");
        if (!f)
                return NULL;
        if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 1024 &&
            fseek(f, 0, SEEK_SET) == 0 && (data = malloc((size_t)n)) != NULL) {
                /* plain TrueType only: starts with 00 01 00 00 */
                if (fread(data, 1, (size_t)n, f) != (size_t)n ||
                    memcmp(data, "\0\1\0\0", 4) != 0) {
                        free(data);
                        data = NULL;
                }
        }
        fclose(f);
        *size = data ? (size_t)n : 0;
        return data;
}

void *vulkui_os_font(size_t *size)
{
        static const char *const names[] = { "Roboto-Regular.ttf",
                                             "RobotoStatic-Regular.ttf",
                                             "DroidSans.ttf" };
        struct dirent *e;
        void *data = NULL;
        size_t i;
        DIR *dir;

        for (i = 0; i < sizeof names / sizeof *names && !data; ++i)
                data = read_ttf(names[i], size);
        if (data || !(dir = opendir(FONT_DIR)))
                return data;
        while (!data && (e = readdir(dir)) != NULL)
                if (strstr(e->d_name, "-Regular.ttf"))
                        data = read_ttf(e->d_name, size);
        closedir(dir);
        return data;
}
