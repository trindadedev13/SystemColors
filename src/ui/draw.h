#ifndef DRAW_H
#define DRAW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "vk/renderer.h"

/* Shapes. They go to one vertex list per frame. Positions are in pixels;
 * dp() converts from density-independent units. */

struct rect {
        float x, y, w, h;
};

extern float draw_density;

static inline float dp(float v)
{
        return v * draw_density;
}

void draw_begin(float screen_height);
const struct vertex *draw_vertices(size_t *count);

/* 0xRRGGBB to an opaque vertex color */
uint32_t rgb(uint32_t c);
/* these take and return vertex colors */
uint32_t with_alpha(uint32_t c, float alpha);
uint32_t mix(uint32_t a, uint32_t b, float t);

void draw_rect(struct rect, float radius, uint32_t color);
void draw_outline(struct rect, float radius, float border, uint32_t color);
void draw_circle(float x, float y, float radius, uint32_t color);
void draw_ring(float x, float y, float radius, float border, uint32_t color);
/* the part of a circle inside clip, which is relative to its center */
void draw_circle_part(float x, float y, float radius, struct rect clip,
                      uint32_t color);
/* saturation/value square of a hue color, or the hue strip */
void draw_gradient(struct rect, float radius, uint32_t color, enum draw_mode);

/* one textured quad, for the text */
void draw_glyph(struct rect, float u0, float v0, float u1, float v1,
                uint32_t color);

float clampf(float v, float min, float max);
struct rect inset(struct rect, float by);

#endif
