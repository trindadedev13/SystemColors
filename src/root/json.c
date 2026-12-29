/* SPDX-License-Identifier: GPL-3.0-only */
#include "root/json.h"

#include <stdio.h>
#include <string.h>

static const char *skip_spaces(const char *s)
{
        return s + strspn(s, " \t\r\n");
}

/* s is at the opening quote; returns what comes after the closing one */
static const char *skip_string(const char *s)
{
        for (++s; *s && *s != '"'; ++s)
                if (*s == '\\' && s[1])
                        ++s;
        return *s ? s + 1 : s;
}

/* returns the comma or the bracket that ends the value */
static const char *skip_value(const char *s)
{
        int depth = 0;

        while (*s) {
                if (*s == '"') {
                        s = skip_string(s);
                        continue;
                }
                if (depth == 0 && (*s == ',' || *s == '}'))
                        break;
                if (*s == '{' || *s == '[')
                        ++depth;
                else if (*s == '}' || *s == ']')
                        --depth;
                ++s;
        }
        return s;
}

bool json_set(char *out, size_t cap, const char *object, const char *key,
              const char *raw_value)
{
        size_t n = 0, key_len = strlen(key);
        const char *s = skip_spaces(object);

        if (cap < 2)
                return false;
        out[n++] = '{';
        s = *s == '{' ? skip_spaces(s + 1) : "";
        while (*s == '"') {
                const char *name = s + 1, *end = skip_value(s);
                size_t len = (size_t)(end - s);

                if (strncmp(name, key, key_len) != 0 || name[key_len] != '"') {
                        if (n + len + 2 > cap)
                                return false;
                        memcpy(out + n, s, len);
                        n += len;
                        out[n++] = ',';
                }
                s = *end == ',' ? skip_spaces(end + 1) : "";
        }
        return (size_t)snprintf(out + n, cap - n, "\"%s\":%s}", key,
                                raw_value) < cap - n;
}
