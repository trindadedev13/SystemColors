/* SPDX-License-Identifier: GPL-3.0-only */
#include "palette/palette.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "palette/color.h"

void palette_generate(const int32_t base[PALETTE_SIZE], uint32_t seed,
                      int32_t out[PALETTE_SIZE])
{
        static const double row_chroma[3] = { 1, 0.4, 0.6 };
        static const double row_hue_shift[3] = { 0, 0, 1.0472 };
        struct lab s = rgb_to_lab(seed);
        double hue = atan2(s.b, s.a), chroma = sqrt(s.a * s.a + s.b * s.b);
        int i;

        for (i = 0; i < PALETTE_SIZE; ++i) {
                uint32_t rgb = (uint32_t)base[i] & 0xffffff;
                int row = i / PALETTE_TONES, tone = i % PALETTE_TONES;

                if (row < 3 && rgb != 0 && rgb != 0xffffff) {
                        double c = chroma * row_chroma[row];

                        /* the lightest tones are almost white */
                        if (tone == 1)
                                c *= 0.1;
                        else if (tone == 2)
                                c *= 0.25;
                        else if (tone == 3)
                                c *= 0.5;
                        rgb = lch_to_rgb(rgb_to_lab(rgb).l, c,
                                         hue + row_hue_shift[row]);
                }
                out[i] = (int32_t)(rgb | 0xff000000u);
        }
}

/* copies one line into buf (truncated to cap) and returns its full length */
static size_t next_line(const char **text, char *buf, size_t cap)
{
        size_t n = strcspn(*text, "\n"), copy = n < cap - 1 ? n : cap - 1;

        memcpy(buf, *text, copy);
        buf[copy] = '\0';
        *text += n + ((*text)[n] == '\n');
        return n;
}

static void parse_gray(struct palette_file *p, const char *line)
{
        size_t n = 0;

        for (; *line; ++line)
                if ((*line == '0' || *line == '1') && n < sizeof p->gray - 1)
                        p->gray[n++] = *line;
        if (n == 0)
                p->gray[0] = '0';
}

static void parse_style(struct palette_file *p, const char *line)
{
        size_t n = 0;

        for (; *line && n < sizeof p->style - 1; ++line) {
                char c = *line;

                if (c == '@' || c == ' ')
                        continue;
                if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '_'))
                        p->style_ok = false;
                p->style[n++] = c;
        }
}

bool palette_parse(struct palette_file *p, const char *text)
{
        char line[128];
        int i;

        memset(p, 0, sizeof *p);
        for (i = 0; i < 2 * PALETTE_SIZE; ++i) {
                size_t n = next_line(&text, line, sizeof line);
                const char *digits = line + (line[0] == '-');

                if (n > 11 || !*digits ||
                    strspn(digits, "0123456789") != strlen(digits))
                        return false;
                /* accepts both signed and unsigned (0xFFRRGGBB) values */
                (i < PALETTE_SIZE ? p->samsung : p->google)[i % PALETTE_SIZE] =
                        (int32_t)(uint32_t)strtoll(line, NULL, 10);
        }

        next_line(&text, line, sizeof line);
        parse_gray(p, line);
        p->style_ok = next_line(&text, line, sizeof line) < sizeof p->style;
        parse_style(p, line);
        return true;
}

void palette_default(int32_t out[PALETTE_SIZE])
{
        static const uint8_t lightness[PALETTE_TONES] = { 100, 99, 95, 90, 80,
                                                          70,  60, 49, 40, 30,
                                                          20,  10, 0 };
        int i;

        for (i = 0; i < PALETTE_SIZE; ++i)
                out[i] = (int32_t)(0xff000000u |
                                   gray_from_lightness(
                                           lightness[i % PALETTE_TONES]));
}
