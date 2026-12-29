/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include "material/hct.h"

/* Warm and cool colors: finds the ones that go well with another, with the same
 * chroma and tone. */

/* as warm as the other is cool */
struct hct temperature_complement(uint32_t rgb);
/* the next one, clockwise, when the color wheel has 6 colors */
struct hct temperature_analogous(uint32_t rgb);

#endif
