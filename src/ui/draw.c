#include "ui/draw.h"

#include <math.h>

float draw_density = 1;

static struct vertex vertices[MAX_VERTICES];
static size_t vertex_count;
static float screen_h;

void draw_begin(float screen_height)
{
        vertex_count = 0;
        screen_h = screen_height;
}

const struct vertex *draw_vertices(size_t *count)
{
        *count = vertex_count;
        return vertices;
}

float clampf(float v, float min, float max)
{
        return v < min ? min : v > max ? max : v;
}

struct rect inset(struct rect r, float by)
{
        struct rect o = { r.x + by, r.y + by, r.w - 2 * by, r.h - 2 * by };

        return o;
}

uint32_t rgb(uint32_t c)
{
        return 0xff000000u | (c & 255) << 16 | (c & 0xff00) | (c >> 16 & 255);
}

uint32_t with_alpha(uint32_t c, float alpha)
{
        return (c & 0xffffff) | (uint32_t)(alpha * 255 + 0.5f) << 24;
}

uint32_t mix(uint32_t a, uint32_t b, float t)
{
        uint32_t o = 0xff000000u;
        int i;

        for (i = 0; i < 24; i += 8) {
                float x = (float)(a >> i & 255), y = (float)(b >> i & 255);

                o |= (uint32_t)(x + (y - x) * t + 0.5f) << i;
        }
        return o;
}

/* uv: top left and bottom right; shape: see struct vertex */
static void quad(struct rect r, const float uv[4], const float shape[4],
                 uint32_t color, enum draw_mode mode)
{
        static const int corners[6] = { 0, 1, 2, 2, 1, 3 };
        int i;

        if (r.y > screen_h || r.y + r.h < 0 || vertex_count + 6 > MAX_VERTICES)
                return;
        for (i = 0; i < 6; ++i) {
                int right = corners[i] & 1, below = corners[i] >> 1;
                struct vertex *v = &vertices[vertex_count++];

                v->x = r.x + (right ? r.w : 0);
                v->y = r.y + (below ? r.h : 0);
                v->u = uv[right ? 2 : 0];
                v->v = uv[below ? 3 : 1];
                v->hw = shape[0];
                v->hh = shape[1];
                v->radius = shape[2];
                v->border = shape[3];
                v->color = color;
                v->mode = mode;
        }
}

static void shape(struct rect r, float radius, float border, uint32_t color,
                  enum draw_mode mode)
{
        float hw = r.w / 2, hh = r.h / 2;
        float params[4] = { hw, hh, fminf(radius, fminf(hw, hh)), border };
        /* one extra pixel around, for the smooth edge */
        float uv[4] = { -hw - 1, -hh - 1, hw + 1, hh + 1 };

        quad(inset(r, -1), uv, params, color, mode);
}

void draw_rect(struct rect r, float radius, uint32_t color)
{
        shape(r, radius, 0, color, MODE_RECT);
}

void draw_outline(struct rect r, float radius, float border, uint32_t color)
{
        shape(r, radius, border, color, MODE_RECT);
}

void draw_circle(float x, float y, float radius, uint32_t color)
{
        draw_ring(x, y, radius, 0, color);
}

void draw_ring(float x, float y, float radius, float border, uint32_t color)
{
        struct rect r = { x - radius, y - radius, radius * 2, radius * 2 };

        shape(r, radius, border, color, MODE_RECT);
}

void draw_circle_part(float x, float y, float radius, struct rect clip,
                      uint32_t color)
{
        float params[4] = { radius, radius, radius, 0 };
        float uv[4] = { clip.x, clip.y, clip.x + clip.w, clip.y + clip.h };
        struct rect r = { x + clip.x, y + clip.y, clip.w, clip.h };

        quad(r, uv, params, color, MODE_RECT);
}

void draw_gradient(struct rect r, float radius, uint32_t color,
                   enum draw_mode mode)
{
        shape(r, radius, 0, color, mode);
}

void draw_glyph(struct rect r, float u0, float v0, float u1, float v1,
                uint32_t color)
{
        static const float no_shape[4];
        float uv[4] = { u0, v0, u1, v1 };

        quad(r, uv, no_shape, color, MODE_TEXT);
}
