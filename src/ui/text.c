#include "ui/text.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "stb_truetype.h"
#pragma GCC diagnostic pop

#define FIRST_CHAR 32
#define CHAR_COUNT (256 - FIRST_CHAR) /* Latin-1 */
#define ATLAS_WIDTH 2048
#define ATLAS_MAX_HEIGHT 4096
/* denser glyphs do not fit in the atlas: they are scaled up instead */
#define MAX_ATLAS_DENSITY 4.5f

static const float font_size[FONT_COUNT] = { 30, 24, 17, 15, 13 }; /* dp */

static stbtt_packedchar glyphs[FONT_COUNT][CHAR_COUNT];
static uint8_t *atlas_pixels;
static uint32_t atlas_height;
static float atlas_density;

static bool pack(const uint8_t *ttf, float density, uint32_t height)
{
        stbtt_pack_context pc = { 0 };
        stbtt_pack_range ranges[FONT_COUNT] = { 0 };
        int i, ok;

        free(atlas_pixels);
        atlas_pixels = calloc(ATLAS_WIDTH, height);
        if (!atlas_pixels || !stbtt_PackBegin(&pc, atlas_pixels, ATLAS_WIDTH,
                                              (int)height, 0, 1, NULL))
                return false;
        for (i = 0; i < FONT_COUNT; ++i) {
                ranges[i].font_size = STBTT_POINT_SIZE(font_size[i] * density);
                ranges[i].first_unicode_codepoint_in_range = FIRST_CHAR;
                ranges[i].num_chars = CHAR_COUNT;
                ranges[i].chardata_for_range = glyphs[i];
        }
        ok = stbtt_PackFontRanges(&pc, ttf, 0, ranges, FONT_COUNT);
        stbtt_PackEnd(&pc);
        return ok;
}

bool text_init(const uint8_t *ttf, float density, struct atlas *atlas)
{
        density = fminf(density, MAX_ATLAS_DENSITY);
        if (!atlas_pixels || atlas_density != density) {
                atlas_density = density;
                atlas_height = 1024;
                while (!pack(ttf, density, atlas_height)) {
                        atlas_height *= 2;
                        if (!atlas_pixels || atlas_height > ATLAS_MAX_HEIGHT) {
                                free(atlas_pixels);
                                atlas_pixels = NULL;
                                return false;
                        }
                }
        }
        atlas->pixels = atlas_pixels;
        atlas->width = ATLAS_WIDTH;
        atlas->height = atlas_height;
        return true;
}

/* reads one UTF-8 character and returns its glyph index */
static int next_glyph(const char **s)
{
        const unsigned char *p = (const unsigned char *)*s;
        int c = *p++;

        if (c >= 0xc0) {
                int extra = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;

                c &= 0x3f >> extra;
                while (extra-- > 0 && (*p & 0xc0) == 0x80)
                        c = c << 6 | (*p++ & 0x3f);
        }
        *s = (const char *)p;
        return (c < FIRST_CHAR || c > 255 ? '?' : c) - FIRST_CHAR;
}

/* length in bytes of the character that starts at s */
static size_t char_length(const char *s)
{
        size_t n = 1;

        while ((s[n] & 0xc0) == 0x80)
                ++n;
        return n;
}

static float width_n(enum font f, const char *s, size_t n)
{
        const char *end = s + n;
        float w = 0;

        while (s < end)
                w += glyphs[f][next_glyph(&s)].xadvance;
        return w * draw_density / atlas_density;
}

static void draw_n(enum font f, float x, float y, uint32_t color, const char *s,
                   size_t n, bool bold)
{
        const char *end = s + n;
        float k = draw_density / atlas_density, h = (float)atlas_height;

        x = floorf(x + 0.5f);
        y = floorf(y + 0.5f);
        while (s < end) {
                const stbtt_packedchar *g = &glyphs[f][next_glyph(&s)];
                struct rect r = { floorf(x + g->xoff * k + 0.5f),
                                  y + g->yoff * k, (g->xoff2 - g->xoff) * k,
                                  (g->yoff2 - g->yoff) * k };
                int pass;

                /* cheap bold: the same glyph again, slightly to the right */
                for (pass = 0; pass <= bold; ++pass) {
                        draw_glyph(r, (float)g->x0 / ATLAS_WIDTH,
                                   (float)g->y0 / h, (float)g->x1 / ATLAS_WIDTH,
                                   (float)g->y1 / h, color);
                        r.x += dp(0.35f);
                }
                x += g->xadvance * k;
        }
}

float text_height(enum font f)
{
        return dp(font_size[f]);
}

float text_width(enum font f, const char *s)
{
        return width_n(f, s, strlen(s));
}

void text_draw(enum font f, float x, float y, uint32_t color, const char *s,
               bool bold)
{
        draw_n(f, x, y, color, s, strlen(s), bold);
}

void text_draw_fit(enum font f, float x, float y, float max_width,
                   uint32_t color, const char *s, bool bold)
{
        float dots = text_width(f, "...");
        size_t n = 0;

        if (text_width(f, s) <= max_width) {
                text_draw(f, x, y, color, s, bold);
                return;
        }
        while (s[n] &&
               width_n(f, s, n + char_length(s + n)) + dots <= max_width)
                n += char_length(s + n);
        draw_n(f, x, y, color, s, n, bold);
        text_draw(f, x + width_n(f, s, n), y, color, "...", bold);
}

void text_center(enum font f, struct rect r, uint32_t color, const char *s,
                 bool bold)
{
        text_draw(f, r.x + (r.w - text_width(f, s)) / 2,
                  r.y + r.h / 2 + text_height(f) * 0.31f, color, s, bold);
}

/* how many bytes of s fit in one line */
static size_t line_length(enum font f, float width, const char *s)
{
        size_t n = 0, space = 0;

        while (s[n]) {
                size_t next = n + char_length(s + n);

                if (n > 0 && width_n(f, s, next) > width)
                        return space ? space : n; /* no space: cut the word */
                if (s[n] == ' ')
                        space = n;
                n = next;
        }
        return n;
}

static float paragraph(enum font f, float x, float y, float width,
                       uint32_t color, const char *s, bool visible)
{
        float h = 0;

        while (*s) {
                size_t n = line_length(f, width, s);

                if (visible)
                        draw_n(f, x, y + h + text_height(f), color, s, n,
                               false);
                h += text_height(f) * 1.35f;
                s += n;
                while (*s == ' ')
                        ++s;
        }
        return h;
}

float text_paragraph(enum font f, float x, float y, float width, uint32_t color,
                     const char *s)
{
        return paragraph(f, x, y, width, color, s, true);
}

float text_paragraph_height(enum font f, float width, const char *s)
{
        return paragraph(f, 0, 0, width, 0, s, false);
}
