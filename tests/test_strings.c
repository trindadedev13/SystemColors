/* SPDX-License-Identifier: GPL-3.0-only */
#include "test_strings.h"

#include <stdio.h>
#include <string.h>

#include "strings.h"

/* \' is how an apostrophe is written in strings.xml */
static void unescape(char *s)
{
        char *out = s;

        for (; *s; ++s)
                if (*s != '\\')
                        *out++ = *s;
        *out = '\0';
}

int test_strings_load(const char *path)
{
        FILE *f = fopen(path, "r");
        char line[512];
        int i, found = 0;

        if (!f)
                return 0;
        while (fgets(line, sizeof line, f)) {
                char *name = strstr(line, "name=\""), *text, *end;

                if (!name || !(text = strchr(name, '>')) ||
                    !(end = strstr(text, "</string>")))
                        continue;
                name += 6;
                *strchr(name, '"') = '\0';
                *end = '\0';
                for (i = 0; i < R_string_count; ++i)
                        if (strcmp(R_string_names[i], name) == 0) {
                                unescape(text + 1);
                                strings_set(i, text + 1);
                                ++found;
                        }
        }
        fclose(f);
        return found;
}
