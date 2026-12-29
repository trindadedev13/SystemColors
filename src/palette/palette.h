/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef PALETTE_H
#define PALETTE_H

#include <stdbool.h>
#include <stdint.h>

/* One UI palettes have 5 rows (accent 1-3, neutral 1-2) of 13 tones each. */
#define PALETTE_TONES 13
#define PALETTE_ROWS 5
#define PALETTE_SIZE (PALETTE_TONES * PALETTE_ROWS)

/* Contents of One UI's last_palette.txt. Colors are 0xFFRRGGBB as signed ints,
 * the way the overlay service receives them. */
struct palette_file {
        int32_t samsung[PALETTE_SIZE]; /* lines 1-65 */
        int32_t google[PALETTE_SIZE]; /* lines 66-130 */
        char gray[8]; /* line 131: 0 or 1 */
        char style[64]; /* line 132, without the @ */
        bool style_ok; /* only A-Z a-z 0-9 _ : safe inside a shell command */
};

/* false unless the first 130 lines are all integers */
bool palette_parse(struct palette_file *, const char *text);

/* Recolors the accent rows of base with the hue and chroma of seed, keeping the
 * lightness of every tone. White, black and the neutral rows are kept. */
void palette_generate(const int32_t base[PALETTE_SIZE], uint32_t seed,
                      int32_t out[PALETTE_SIZE]);

/* gray palette with the standard tones, for previews without root */
void palette_default(int32_t out[PALETTE_SIZE]);

#endif
