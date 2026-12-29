/* SPDX-License-Identifier: GPL-3.0-only */
#include "strings.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *texts[R_string_count];

const char *strings_get(int id)
{
        if (id < 0 || id >= R_string_count)
                return "";
        return texts[id] ? texts[id] : R_string_names[id];
}

const char *strings_format(char *buf, size_t cap, int id, ...)
{
        va_list ap;

        va_start(ap, id);
        vsnprintf(buf, cap, strings_get(id), ap);
        va_end(ap);
        return buf;
}

void strings_set(int id, const char *text)
{
        char *copy = strdup(text);

        if (!copy)
                return;
        free(texts[id]);
        texts[id] = copy;
}
