/* SPDX-License-Identifier: GPL-3.0-only */
/* Names and availability of the styles and versions. */
#include <string.h>

#include "material/scheme.h"

/* API levels */
#define ANDROID_12 31
#define ANDROID_13 33
#define ANDROID_14 34

static const struct {
        const char *key;
        int sdk;
} styles[STYLE_COUNT] = {
        [STYLE_CLASSIC] = { "CLASSIC", 0 },
        [STYLE_NEUTRAL] = { "SPRITZ", ANDROID_13 },
        [STYLE_MONOCHROME] = { "MONOCHROMATIC", ANDROID_14 },
        [STYLE_TONAL_SPOT] = { "TONAL_SPOT", ANDROID_12 },
        [STYLE_VIBRANT] = { "VIBRANT", ANDROID_13 },
        [STYLE_RAINBOW] = { "RAINBOW", ANDROID_13 },
        [STYLE_EXPRESSIVE] = { "EXPRESSIVE", ANDROID_13 },
        [STYLE_FIDELITY] = { "FIDELITY", 0 },
        [STYLE_CONTENT] = { "CONTENT", 0 },
        [STYLE_FRUIT_SALAD] = { "FRUIT_SALAD", ANDROID_13 },
        [STYLE_CMF] = { "CMF", 0 },
};

static const int years[SPEC_COUNT] = { 2021, 2025, 2026 };

bool style_exists_in(enum palette_style style, enum color_spec spec)
{
        return style != STYLE_CMF || spec == SPEC_2026;
}

const char *style_key(enum palette_style style)
{
        return styles[style].key;
}

enum palette_style style_from_key(const char *key)
{
        int i;

        for (i = 0; i < STYLE_COUNT; ++i)
                if (strcmp(styles[i].key, key) == 0)
                        return (enum palette_style)i;
        return STYLE_CLASSIC;
}

int style_android_sdk(enum palette_style style)
{
        return styles[style].sdk;
}

int spec_year(enum color_spec spec)
{
        return years[spec];
}

enum color_spec spec_from_year(int year)
{
        int i;

        for (i = 0; i < SPEC_COUNT; ++i)
                if (years[i] == year)
                        return (enum color_spec)i;
        return SPEC_2021;
}
