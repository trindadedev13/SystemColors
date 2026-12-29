/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef THEME_H
#define THEME_H

#include <stdbool.h>
#include <stdint.h>

#include "material/scheme.h"

#define THEME_NAME_SIZE 48 /* bytes, UTF-8, with the final zero */

struct theme {
        int id; /* 0 = never saved */
        char name[THEME_NAME_SIZE];
        uint32_t seed; /* 0xRRGGBB the palette was generated from */
        enum palette_style style;
        enum color_spec spec;
        int32_t colors[PALETTE_SIZE];
        bool edited[PALETTE_SIZE]; /* colors chosen one by one */
};

/* One text file per theme. Writing is atomic. The id is not part of the file. */
bool theme_read(const char *path, struct theme *);
bool theme_write(const char *path, const struct theme *);

#endif
