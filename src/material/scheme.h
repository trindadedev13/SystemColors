/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SCHEME_H
#define SCHEME_H

#include <stdbool.h>
#include <stdint.h>

#include "palette/palette.h"

/* The ways to make a palette from one color. Themes store the names from
 * style_key(), so the order here can change. */
enum palette_style {
        STYLE_CLASSIC, /* palette_generate(): the first one this app had */
        /* the rest are from Material You */
        STYLE_NEUTRAL,
        STYLE_MONOCHROME,
        STYLE_TONAL_SPOT,
        STYLE_VIBRANT,
        STYLE_RAINBOW,
        STYLE_EXPRESSIVE,
        STYLE_FIDELITY,
        STYLE_CONTENT,
        STYLE_FRUIT_SALAD,
        STYLE_CMF, /* only exists in the 2026 version */
        STYLE_COUNT
};

/* Versions of Google's color rules. 2025 changed Neutral, Tonal Spot, Vibrant
 * and Expressive; 2026 added CMF. */
enum color_spec { SPEC_2021, SPEC_2025, SPEC_2026, SPEC_COUNT };

struct recipe {
        uint32_t seed; /* 0xRRGGBB */
        enum palette_style style;
        enum color_spec spec;
        bool dark; /* since 2025 a few styles are softer in the dark theme */
};

/* base: the device's palette, only used by STYLE_CLASSIC */
void scheme_generate(const struct recipe *, const int32_t base[PALETTE_SIZE],
                     int32_t out[PALETTE_SIZE]);

bool style_exists_in(enum palette_style, enum color_spec);

/* what Android calls the style, e.g. "TONAL_SPOT" */
const char *style_key(enum palette_style);
enum palette_style style_from_key(const char *); /* unknown: STYLE_CLASSIC */

/* First Android version (API level) that makes this style by itself, without
 * root; 0 if none does. */
int style_android_sdk(enum palette_style);

int spec_year(enum color_spec);
enum color_spec spec_from_year(int); /* unknown: SPEC_2021 */

#endif
