/* SPDX-License-Identifier: GPL-3.0-only */
/* palette_tool COLOR... < last_palette.txt: prints the generated palettes */
#include <stdio.h>
#include <stdlib.h>

#include "palette/palette.h"

int main(int argc, char **argv)
{
        static char text[16384];
        struct palette_file p;
        int32_t out[PALETTE_SIZE];
        int i, j;

        text[fread(text, 1, sizeof text - 1, stdin)] = '\0';
        if (!palette_parse(&p, text))
                return 1;
        for (i = 1; i < argc; ++i) {
                palette_generate(p.samsung,
                                 (uint32_t)strtoul(argv[i], NULL, 16), out);
                for (j = 0; j < PALETTE_SIZE; ++j)
                        printf("%d\n", out[j]);
        }
        return 0;
}
