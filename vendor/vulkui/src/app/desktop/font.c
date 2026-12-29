/* SPDX-License-Identifier: GPL-3.0-only */
/* Finds a font of the system. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../app_internal.h"

static const char *const paths[] = {
#if defined _WIN32
        "C:\\Windows\\Fonts\\segoeui.ttf", "C:\\Windows\\Fonts\\arial.ttf"
#elif defined __APPLE__
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf"
#else
        /* each distribution has its own place */
        "/usr/share/fonts/truetype/roboto/unhinted/RobotoTTF/Roboto-Regular.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/google-noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf"
#endif
};

static void *read_file(FILE *f, size_t *size)
{
        void *data = NULL;
        long n;

        if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) <= 0 ||
            fseek(f, 0, SEEK_SET) != 0)
                return NULL;
        *size = (size_t)n;
        data = malloc(*size);
        if (data && fread(data, 1, *size, f) != *size) {
                free(data);
                data = NULL;
        }
        return data;
}

static void *open_font(const char *path, size_t *size)
{
        FILE *f = fopen(path, "rb");
        void *data = f ? read_file(f, size) : NULL;

        if (f)
                fclose(f);
        return data;
}

#if !defined _WIN32 && !defined __APPLE__
/* none of the known places: asks fontconfig, which almost every one has */
static void *ask_fontconfig(size_t *size)
{
        FILE *p = popen("fc-match -f '%{file}' 'sans:fontformat=TrueType' "
                        "2>/dev/null",
                        "r");
        char path[1024] = "";

        if (!p)
                return NULL;
        if (!fgets(path, sizeof path, p))
                path[0] = '\0';
        pclose(p);
        return path[0] ? open_font(path, size) : NULL;
}
#endif

void *vulkui_os_font(size_t *size)
{
        void *data = NULL;
        size_t i;

        for (i = 0; i < sizeof paths / sizeof *paths && !data; ++i)
                data = open_font(paths[i], size);
#if !defined _WIN32 && !defined __APPLE__
        if (!data)
                data = ask_fontconfig(size);
#endif
        return data;
}
