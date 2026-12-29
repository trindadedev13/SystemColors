/* Text: glyphs packed by stb_truetype into one texture. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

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
#define LINE_HEIGHT 1.35f

static const float default_sizes[VKUI_FONT_COUNT] = { 30, 24, 17, 15, 13 };

struct vkui_text_state {
        uint8_t *font;
        float sizes[VKUI_FONT_COUNT]; /* dp */
        float density; /* of the atlas */
        stbtt_packedchar glyphs[VKUI_FONT_COUNT][CHAR_COUNT];
};

bool vkui_text_create(struct vkui *ui, const struct vkui_config *config)
{
        struct vkui_text_state *t = calloc(1, sizeof *t);
        int i;

        ui->text = t;
        /* only plain TrueType: starts with 00 01 00 00 */
        if (!t || !config->font || config->font_size < 1024 ||
            memcmp(config->font, "\0\1\0\0", 4) != 0)
                return false;
        t->font = malloc(config->font_size);
        if (!t->font)
                return false;
        memcpy(t->font, config->font, config->font_size);
        for (i = 0; i < VKUI_FONT_COUNT; ++i)
                t->sizes[i] = config->text_sizes[i] > 0 ?
                                      config->text_sizes[i] :
                                      default_sizes[i];
        return true;
}

void vkui_text_destroy(struct vkui *ui)
{
        if (ui->text)
                free(ui->text->font);
        free(ui->text);
        free(ui->atlas.pixels);
}

static bool pack(const struct vkui_text_state *t, float density,
                 const struct vkui_atlas *atlas,
                 stbtt_packedchar glyphs[VKUI_FONT_COUNT][CHAR_COUNT])
{
        stbtt_pack_context pc = { 0 };
        stbtt_pack_range ranges[VKUI_FONT_COUNT] = { 0 };
        int i, ok;

        if (!stbtt_PackBegin(&pc, atlas->pixels, (int)atlas->width,
                             (int)atlas->height, 0, 1, NULL))
                return false;
        for (i = 0; i < VKUI_FONT_COUNT; ++i) {
                ranges[i].font_size = STBTT_POINT_SIZE(t->sizes[i] * density);
                ranges[i].first_unicode_codepoint_in_range = FIRST_CHAR;
                ranges[i].num_chars = CHAR_COUNT;
                ranges[i].chardata_for_range = glyphs[i];
        }
        ok = stbtt_PackFontRanges(&pc, t->font, 0, ranges, VKUI_FONT_COUNT);
        stbtt_PackEnd(&pc);
        return ok;
}

bool vkui_text_pack(struct vkui *ui, float density)
{
        struct vkui_text_state *t = ui->text;
        struct vkui_atlas atlas = { .width = ATLAS_WIDTH, .height = 1024 };
        stbtt_packedchar(*glyphs)[CHAR_COUNT] = malloc(sizeof t->glyphs);
        bool ok = false;

        density = fminf(density, MAX_ATLAS_DENSITY);
        if (t->density == density) {
                free(glyphs);
                return true;
        }
        for (; glyphs && !ok && atlas.height <= ATLAS_MAX_HEIGHT;
             atlas.height *= 2) {
                atlas.pixels = calloc(atlas.width, atlas.height);
                ok = atlas.pixels && pack(t, density, &atlas, glyphs);
                if (ok)
                        break;
                free(atlas.pixels);
        }
        if (ok) {
                memcpy(t->glyphs, glyphs, sizeof t->glyphs);
                t->density = density;
                free(ui->atlas.pixels);
                ui->atlas = atlas;
        }
        free(glyphs);
        return ok;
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

static float width_n(const struct vkui *ui, enum vkui_font f, const char *s,
                     size_t n)
{
        const char *end = s + n;
        float w = 0;

        while (s < end)
                w += ui->text->glyphs[f][next_glyph(&s)].xadvance;
        return w * ui->density / ui->text->density;
}

static void draw_n(struct vkui *ui, enum vkui_font f, float x, float y,
                   vkui_color color, const char *s, size_t n, bool bold)
{
        const char *end = s + n;
        float k = ui->density / ui->text->density, h = (float)ui->atlas.height;

        x = floorf(x + 0.5f);
        y = floorf(y + 0.5f);
        while (s < end) {
                const stbtt_packedchar *g =
                        &ui->text->glyphs[f][next_glyph(&s)];
                struct vkui_rect r = { floorf(x + g->xoff * k + 0.5f),
                                       y + g->yoff * k,
                                       (g->xoff2 - g->xoff) * k,
                                       (g->yoff2 - g->yoff) * k };
                int pass;

                /* cheap bold: the same glyph again, slightly to the right */
                for (pass = 0; pass <= bold; ++pass) {
                        vkui_draw_glyph(ui, r, (float)g->x0 / ATLAS_WIDTH,
                                        (float)g->y0 / h,
                                        (float)g->x1 / ATLAS_WIDTH,
                                        (float)g->y1 / h, color);
                        r.x += vkui_dp(ui, 0.35f);
                }
                x += g->xadvance * k;
        }
}

float vkui_text_size(const struct vkui *ui, enum vkui_font f)
{
        return vkui_dp(ui, ui->text->sizes[f]);
}

float vkui_text_width(const struct vkui *ui, enum vkui_font f, const char *s)
{
        return width_n(ui, f, s, strlen(s));
}

void vkui_text(struct vkui *ui, enum vkui_font f, float x, float y,
               vkui_color color, const char *s, bool bold)
{
        draw_n(ui, f, x, y, color, s, strlen(s), bold);
}

void vkui_text_fit(struct vkui *ui, enum vkui_font f, float x, float y,
                   float max_width, vkui_color color, const char *s, bool bold)
{
        float dots = vkui_text_width(ui, f, "...");
        size_t n = 0;

        if (vkui_text_width(ui, f, s) <= max_width) {
                vkui_text(ui, f, x, y, color, s, bold);
                return;
        }
        while (s[n] &&
               width_n(ui, f, s, n + char_length(s + n)) + dots <= max_width)
                n += char_length(s + n);
        draw_n(ui, f, x, y, color, s, n, bold);
        vkui_text(ui, f, x + width_n(ui, f, s, n), y, color, "...", bold);
}

void vkui_text_center(struct vkui *ui, enum vkui_font f, struct vkui_rect r,
                      vkui_color color, const char *s, bool bold)
{
        vkui_text(ui, f, r.x + (r.w - vkui_text_width(ui, f, s)) / 2,
                  r.y + r.h / 2 + vkui_text_size(ui, f) * 0.31f, color, s,
                  bold);
}

/* how many bytes of s fit in one line */
static size_t line_length(const struct vkui *ui, enum vkui_font f, float width,
                          const char *s)
{
        size_t n = 0, space = 0;

        while (s[n] && s[n] != '\n') {
                size_t next = n + char_length(s + n);

                if (n > 0 && width_n(ui, f, s, next) > width)
                        return space ? space : n; /* no space: cut the word */
                if (s[n] == ' ')
                        space = n;
                n = next;
        }
        return n;
}

/* takes one line from *s and returns its length in bytes */
static size_t next_line(const struct vkui *ui, enum vkui_font f, float width,
                        const char **s)
{
        size_t n = line_length(ui, f, width, *s);

        *s += n;
        while (**s == ' ' || **s == '\n')
                ++*s;
        return n;
}

float vkui_paragraph(struct vkui *ui, enum vkui_font f, float x, float y,
                     float width, vkui_color color, const char *s)
{
        float h = 0;

        while (*s) {
                const char *line = s;
                size_t n = next_line(ui, f, width, &s);

                draw_n(ui, f, x, y + h + vkui_text_size(ui, f), color, line, n,
                       false);
                h += vkui_text_size(ui, f) * LINE_HEIGHT;
        }
        return h;
}

float vkui_paragraph_height(const struct vkui *ui, enum vkui_font f,
                            float width, const char *s)
{
        float h = 0;

        while (*s) {
                next_line(ui, f, width, &s);
                h += vkui_text_size(ui, f) * LINE_HEIGHT;
        }
        return h;
}

static bool same_glyph(const struct vkui *ui, size_t i,
                       const struct vkui_vertex *glyph)
{
        const struct vkui_vertex *v = &ui->vertices[i];

        return i < ui->vertex_count && v->mode == MODE_TEXT &&
               v->u == glyph->u && v->v == glyph->v;
}

/* the texture coordinates tell which glyphs are on the screen */
bool vkui_find_text(struct vkui *ui, const char *s, float *x, float *y)
{
        struct vkui look = *ui; /* writes the text apart */
        size_t i, j, found = 0;
        int f;

        look.vertices = NULL;
        look.vertex_cap = 0;
        look.draws = NULL;
        look.draw_cap = 0;
        for (f = 0; f < VKUI_FONT_COUNT && !found; ++f) {
                vkui_draw_begin(&look);
                vkui_text(&look, (enum vkui_font)f, 0, ui->frame.height / 2, 0,
                          s, false);
                /* the last match is the one on top */
                for (i = ui->vertex_count; i >= 6 && !found;) {
                        bool plain = look.vertex_count > 0, bold = plain;

                        i -= 6;
                        for (j = 0; j < look.vertex_count; j += 6) {
                                const struct vkui_vertex *g = &look.vertices[j];

                                plain = plain && same_glyph(ui, i + j, g);
                                /* bold has each glyph twice */
                                bold = bold && same_glyph(ui, i + 2 * j, g);
                        }
                        if (plain || bold)
                                found = i + 1;
                }
        }
        if (found) {
                *x = ui->vertices[found - 1].x + 4;
                *y = ui->vertices[found - 1].y + 4;
        }
        free(look.vertices);
        free(look.draws);
        return found != 0;
}
