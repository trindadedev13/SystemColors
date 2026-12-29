/* SPDX-License-Identifier: GPL-3.0-only */
/* scheme_tool COLOR...: prints every Material You palette of each color as
 * "color spec dark style" and 65 colors, to compare with Google's Java code */
#include <stdio.h>
#include <stdlib.h>

#include "material/scheme.h"

int main(int argc, char **argv)
{
        int32_t base[PALETTE_SIZE], out[PALETTE_SIZE];
        int i, j, spec, dark, style;

        palette_default(base);
        for (i = 1; i < argc; ++i)
                for (spec = 0; spec < SPEC_COUNT; ++spec)
                        for (dark = 0; dark < 2; ++dark)
                                for (style = 1; style < STYLE_COUNT; ++style) {
                                        struct recipe r = {
                                                (uint32_t)strtoul(argv[i], NULL,
                                                                  16),
                                                (enum palette_style)style,
                                                (enum color_spec)spec, dark
                                        };

                                        if (!style_exists_in(r.style, r.spec))
                                                continue;
                                        scheme_generate(&r, base, out);
                                        printf("%s %d %d %d", argv[i], spec,
                                               dark, style);
                                        for (j = 0; j < PALETTE_SIZE; ++j)
                                                printf(" %06x",
                                                       (unsigned)out[j] &
                                                               0xffffff);
                                        putchar('\n');
                                }
        return 0;
}
