/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef COLOR_H
#define COLOR_H

#include <stdint.h>

/* All colors are 0xRRGGBB. */

struct lab {
        double l, a, b;
};

struct lab rgb_to_lab(uint32_t rgb);

/* same lightness, given hue and chroma; chroma shrinks until it fits sRGB */
uint32_t lch_to_rgb(double l, double chroma, double hue);

/* gray with the given CIE lightness, 0-100 */
uint32_t gray_from_lightness(double l);

#endif
