#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "android/app.h"

#define FONT_DIR "/system/fonts"

static uint8_t *read_ttf(const char *name)
{
        char path[320];
        uint8_t *data = NULL;
        long n;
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
        return data;
}

uint8_t *system_font_load(void)
{
        static const char *const names[] = { "Roboto-Regular.ttf",
                                             "RobotoStatic-Regular.ttf",
                                             "DroidSans.ttf" };
        struct dirent *e;
        uint8_t *data = NULL;
        size_t i;
        DIR *dir;

        for (i = 0; i < sizeof names / sizeof *names && !data; ++i)
                data = read_ttf(names[i]);
        if (data || !(dir = opendir(FONT_DIR)))
                return data;
        while (!data && (e = readdir(dir)) != NULL)
                if (strstr(e->d_name, "-Regular.ttf"))
                        data = read_ttf(e->d_name);
        closedir(dir);
        return data;
}
