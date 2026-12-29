/* SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0 */
/* Port of Google's material-color-utilities (Copyright 2021-2025 Google LLC) to
 * C. Licensed under the Apache License, Version 2.0; see
 * third_party/material-color-utilities/LICENSE. */
#include "material/scheme.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "material/hct.h"
#include "material/temperature.h"

/* one row of the palette: the same hue and chroma in every tone */
struct row {
        double hue, chroma;
};

enum { ACCENT_1, ACCENT_2, ACCENT_3, NEUTRAL_1, NEUTRAL_2 };

/* rotates a hue by an amount that depends on it: from[i] <= hue < from[i + 1] */
struct rotation {
        double from[10], by[9];
};

static double rotate(double hue, const struct rotation *r)
{
        int i;

        for (i = 0; r->from[i + 1] > 0; ++i)
                if (hue >= r->from[i] && hue < r->from[i + 1])
                        return degrees_wrap(hue + r->by[i]);
        return hue;
}

static void set(struct row *row, double hue, double chroma)
{
        row->hue = degrees_wrap(hue);
        row->chroma = chroma;
}

static void set_hct(struct row *row, struct hct c)
{
        /* Dark greenish yellows look bad: Google makes them lighter */
        if (floor(c.hue + 0.5) >= 90 && floor(c.hue + 0.5) <= 111 &&
            floor(c.chroma + 0.5) > 16 && floor(c.tone + 0.5) < 65)
                c = hct_from_rgb(hct_to_rgb(c.hue, c.chroma, 70));
        set(row, c.hue, c.chroma);
}

/* ---- 2021 ---- */

static void expressive_2021(double hue, struct row *rows)
{
        static const struct rotation second = {
                { 0, 21, 51, 121, 151, 191, 271, 321, 360 },
                { 45, 95, 45, 20, 45, 90, 45, 45 }
        };
        static const struct rotation third = {
                { 0, 21, 51, 121, 151, 191, 271, 321, 360 },
                { 120, 120, 20, 45, 20, 15, 20, 120 }
        };

        set(&rows[ACCENT_1], hue + 240, 40);
        set(&rows[ACCENT_2], rotate(hue, &second), 24);
        set(&rows[ACCENT_3], rotate(hue, &third), 32);
        set(&rows[NEUTRAL_1], hue + 15, 8);
        set(&rows[NEUTRAL_2], hue + 15, 12);
}

static void vibrant_2021(double hue, struct row *rows)
{
        static const struct rotation second = {
                { 0, 41, 61, 101, 131, 181, 251, 301, 360 },
                { 18, 15, 10, 12, 15, 18, 15, 12 }
        };
        static const struct rotation third = {
                { 0, 41, 61, 101, 131, 181, 251, 301, 360 },
                { 35, 30, 20, 25, 30, 35, 30, 25 }
        };

        set(&rows[ACCENT_1], hue, 200);
        set(&rows[ACCENT_2], rotate(hue, &second), 24);
        set(&rows[ACCENT_3], rotate(hue, &third), 32);
        set(&rows[NEUTRAL_1], hue, 10);
        set(&rows[NEUTRAL_2], hue, 12);
}

/* Fidelity and Content keep the chroma of the seed color */
static void faithful(struct hct c, struct hct third, struct row *rows)
{
        set(&rows[ACCENT_1], c.hue, c.chroma);
        set(&rows[ACCENT_2], c.hue, fmax(c.chroma - 32, c.chroma * 0.5));
        set_hct(&rows[ACCENT_3], third);
        set(&rows[NEUTRAL_1], c.hue, c.chroma / 8);
        set(&rows[NEUTRAL_2], c.hue, c.chroma / 8 + 4);
}

/* styles with a fixed chroma for each row */
static void simple(const struct row *hue_shift_and_chroma, double hue,
                   struct row *rows)
{
        int i;

        for (i = 0; i < PALETTE_ROWS; ++i)
                set(&rows[i], hue + hue_shift_and_chroma[i].hue,
                    hue_shift_and_chroma[i].chroma);
}

static void rows_2021(enum palette_style style, uint32_t seed, struct row *rows)
{
        static const struct row neutral[] = {
                { 0, 12 }, { 0, 8 }, { 0, 16 }, { 0, 2 }, { 0, 2 }
        };
        static const struct row monochrome[PALETTE_ROWS];
        static const struct row tonal_spot[] = {
                { 0, 36 }, { 0, 16 }, { 60, 24 }, { 0, 6 }, { 0, 8 }
        };
        static const struct row rainbow[] = {
                { 0, 48 }, { 0, 16 }, { 60, 24 }, { 0, 0 }, { 0, 0 }
        };
        static const struct row fruit_salad[] = {
                { -50, 48 }, { -50, 36 }, { 0, 36 }, { 0, 10 }, { 0, 16 }
        };
        struct hct c = hct_from_rgb(seed);

        switch (style) {
        case STYLE_NEUTRAL:
                simple(neutral, c.hue, rows);
                break;
        case STYLE_MONOCHROME:
                simple(monochrome, c.hue, rows);
                break;
        case STYLE_VIBRANT:
                vibrant_2021(c.hue, rows);
                break;
        case STYLE_RAINBOW:
                simple(rainbow, c.hue, rows);
                break;
        case STYLE_EXPRESSIVE:
                expressive_2021(c.hue, rows);
                break;
        case STYLE_FIDELITY:
                faithful(c, temperature_complement(seed), rows);
                break;
        case STYLE_CONTENT:
                faithful(c, temperature_analogous(seed), rows);
                break;
        case STYLE_FRUIT_SALAD:
                simple(fruit_salad, c.hue, rows);
                break;
        default:
                simple(tonal_spot, c.hue, rows);
                break;
        }
}

/* ---- 2025 ---- */

static void neutral_2025(double hue, struct row *rows)
{
        static const struct rotation third = {
                { 0, 38, 105, 161, 204, 278, 333, 360 },
                { -32, 26, 10, -39, 24, -15, -32 }
        };
        bool blue = hue >= 250 && hue < 270;

        set(&rows[ACCENT_1], hue, blue ? 12 : 8);
        set(&rows[ACCENT_2], hue, blue ? 6 : 4);
        set(&rows[ACCENT_3], rotate(hue, &third), 20);
        set(&rows[NEUTRAL_1], hue, 1.4);
        set(&rows[NEUTRAL_2], hue, 1.4 * 2.2);
}

static void tonal_spot_2025(double hue, bool dark, struct row *rows)
{
        static const struct rotation third = { { 0, 20, 71, 161, 333, 360 },
                                               { -40, 48, -32, 40, -32 } };

        set(&rows[ACCENT_1], hue, dark ? 26 : 32);
        set(&rows[ACCENT_2], hue, 16);
        set(&rows[ACCENT_3], rotate(hue, &third), 28);
        set(&rows[NEUTRAL_1], hue, 5);
        set(&rows[NEUTRAL_2], hue, 5 * 1.7);
}

static void vibrant_2025(double hue, struct row *rows)
{
        static const struct rotation second = { { 0, 38, 105, 140, 333, 360 },
                                                { -14, 10, -14, 10, -14 } };
        static const struct rotation third = {
                { 0, 38, 71, 105, 140, 161, 253, 333, 360 },
                { -72, 35, 24, -24, 62, 50, 62, -72 }
        };
        double neutral = rotate(hue, &second);

        set(&rows[ACCENT_1], hue, 74);
        set(&rows[ACCENT_2], neutral, 56);
        set(&rows[ACCENT_3], rotate(hue, &third), 56);
        set(&rows[NEUTRAL_1], neutral, 28);
        set(&rows[NEUTRAL_2], neutral, 28 * 1.29);
}

static void expressive_2025(double hue, bool dark, struct row *rows)
{
        static const struct rotation second = {
                { 0, 105, 140, 204, 253, 278, 300, 333, 360 },
                { -160, 155, -100, 96, -96, -156, -165, -160 }
        };
        static const struct rotation third = {
                { 0, 105, 140, 204, 253, 278, 300, 333, 360 },
                { -165, 160, -105, 101, -101, -160, -170, -165 }
        };
        static const struct rotation neutral_hue = {
                { 0, 71, 124, 253, 278, 300, 360 }, { 10, 0, 10, 0, 10, 0 }
        };
        double neutral = rotate(hue, &neutral_hue);
        bool yellow = neutral >= 105 && neutral < 125;
        double chroma = !dark ? 18 : yellow ? 6 : 14;

        set(&rows[ACCENT_1], hue, dark ? 36 : 48);
        set(&rows[ACCENT_2], rotate(hue, &second), dark ? 16 : 24);
        set(&rows[ACCENT_3], rotate(hue, &third), 48);
        set(&rows[NEUTRAL_1], neutral, chroma);
        set(&rows[NEUTRAL_2], neutral, chroma * (yellow ? 1.6 : 2.3));
}

static void rows_2025(const struct recipe *r, struct row *rows)
{
        double hue = hct_from_rgb(r->seed).hue;

        switch (r->style) {
        case STYLE_NEUTRAL:
                neutral_2025(hue, rows);
                break;
        case STYLE_TONAL_SPOT:
                tonal_spot_2025(hue, r->dark, rows);
                break;
        case STYLE_VIBRANT:
                vibrant_2025(hue, rows);
                break;
        case STYLE_EXPRESSIVE:
                expressive_2025(hue, r->dark, rows);
                break;
        default:
                rows_2021(r->style, r->seed, rows);
                break;
        }
}

/* ---- 2026 ---- */

/* CMF can mix two colors; with a single one these are the proportions */
static void cmf_2026(uint32_t seed, struct row *rows)
{
        struct hct c = hct_from_rgb(seed);

        set(&rows[ACCENT_1], c.hue, c.chroma);
        set(&rows[ACCENT_2], c.hue, c.chroma * 0.5);
        set(&rows[ACCENT_3], c.hue, c.chroma * 0.75);
        set(&rows[NEUTRAL_1], c.hue, c.chroma * 0.2);
        set(&rows[NEUTRAL_2], c.hue, c.chroma * 0.2);
}

/* ---- tones ---- */

static uint32_t tone_color(const struct row *row, int tone)
{
        /* 99 looks wrong in yellows: Google uses the middle of 98 and 100 */
        if (tone == 99 && row->hue >= 105 && row->hue < 125) {
                uint32_t a = hct_to_rgb(row->hue, row->chroma, 98);
                uint32_t out = 0;
                int i;

                for (i = 0; i < 24; i += 8)
                        out |= ((a >> i & 255) + 255 + 1) / 2 << i;
                return out;
        }
        return hct_to_rgb(row->hue, row->chroma, tone);
}

void scheme_generate(const struct recipe *r, const int32_t base[PALETTE_SIZE],
                     int32_t out[PALETTE_SIZE])
{
        static const int tones[PALETTE_TONES] = { 100, 99, 95, 90, 80, 70, 60,
                                                  50,  40, 30, 20, 10, 0 };
        struct row rows[PALETTE_ROWS];
        int i;

        if (r->style == STYLE_CLASSIC) {
                palette_generate(base, r->seed, out);
                return;
        }
        if (r->style == STYLE_CMF)
                cmf_2026(r->seed, rows);
        else if (r->spec == SPEC_2021)
                rows_2021(r->style, r->seed, rows);
        else
                rows_2025(r, rows);

        for (i = 0; i < PALETTE_SIZE; ++i)
                out[i] = (int32_t)(0xff000000u |
                                   tone_color(&rows[i / PALETTE_TONES],
                                              tones[i % PALETTE_TONES]));
}
