#ifndef COLOR_H
#define COLOR_H

#include <stdbool.h>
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

/* h, s and v go from 0 to 1. For grays h (and for black s) is left untouched. */
void rgb_to_hsv(uint32_t rgb, float *h, float *s, float *v);
uint32_t hsv_to_rgb(float h, float s, float v);

/* true if black text reads better than white on this color */
bool color_is_light(uint32_t rgb);

#endif
