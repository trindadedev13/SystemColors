/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef HCT_H
#define HCT_H

#include <stdint.h>

/* HCT, the color space of Material You: hue (0-360) and chroma from CAM16, tone
 * (0-100) from CIE L*. Colors are 0xRRGGBB. */

struct hct {
        double hue, chroma, tone;
};

struct hct hct_from_rgb(uint32_t rgb);

/* the closest sRGB color; if the chroma is too high for sRGB it is lowered */
uint32_t hct_to_rgb(double hue, double chroma, double tone);

/* CIE a* and b*. Not the same as rgb_to_lab(), which has the constants of the
 * classic style. */
void hct_lab_ab(uint32_t rgb, double *a, double *b);

double degrees_wrap(double degrees); /* to 0-360 */

#endif
