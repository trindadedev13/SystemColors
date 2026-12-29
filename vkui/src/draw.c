/* Shapes and clips. They only fill a list; gpu_frame.c draws it. */
#include <math.h>

#include "internal.h"

/* larger than any screen */
#define FAR 1e6f

/* the vertices from now on use another clip */
static void next_draw(struct vkui *ui)
{
        struct vkui_draw *d;

        if (ui->draw_count > 0 && ui->draws[ui->draw_count - 1].count == 0)
                --ui->draw_count;
        if (!vkui_grow((void **)&ui->draws, &ui->draw_cap, ui->draw_count,
                       sizeof *ui->draws))
                return;
        d = &ui->draws[ui->draw_count++];
        d->first = (uint32_t)ui->vertex_count;
        d->count = 0;
        d->clip = vkui_clip(ui);
}

void vkui_draw_begin(struct vkui *ui)
{
        ui->vertex_count = ui->draw_count = 0;
        ui->clip_count = 0;
        next_draw(ui);
}

struct vkui_rect vkui_clip(const struct vkui *ui)
{
        static const struct vkui_rect all = { -FAR, -FAR, 2 * FAR, 2 * FAR };
        int n = ui->clip_count < MAX_CLIPS ? ui->clip_count : MAX_CLIPS;

        return n > 0 ? ui->clips[n - 1] : all;
}

void vkui_push_clip(struct vkui *ui, struct vkui_rect r)
{
        struct vkui_rect old = vkui_clip(ui);
        float x = fmaxf(r.x, old.x), y = fmaxf(r.y, old.y);
        float x1 = fminf(r.x + r.w, old.x + old.w);
        float y1 = fminf(r.y + r.h, old.y + old.h);
        struct vkui_rect both = { x, y, fmaxf(0, x1 - x), fmaxf(0, y1 - y) };

        /* deeper ones are only counted, so that the pops still match */
        if (ui->clip_count < MAX_CLIPS)
                ui->clips[ui->clip_count] = both;
        ++ui->clip_count;
        next_draw(ui);
}

void vkui_pop_clip(struct vkui *ui)
{
        if (ui->clip_count > 0)
                --ui->clip_count;
        next_draw(ui);
}

/* uv: top left and bottom right; shape: see struct vkui_vertex */
static void quad(struct vkui *ui, struct vkui_rect r, const float uv[4],
                 const float shape[4], vkui_color color, enum vkui_mode mode)
{
        static const int corners[6] = { 0, 1, 2, 2, 1, 3 };
        struct vkui_rect clip = vkui_clip(ui);
        int i;

        if (r.x > clip.x + clip.w || r.x + r.w < clip.x ||
            r.y > clip.y + clip.h || r.y + r.h < clip.y ||
            r.y > ui->frame.height || r.y + r.h < 0 || ui->draw_count == 0 ||
            !vkui_grow((void **)&ui->vertices, &ui->vertex_cap,
                       ui->vertex_count + 5, sizeof *ui->vertices))
                return;
        for (i = 0; i < 6; ++i) {
                int right = corners[i] & 1, below = corners[i] >> 1;
                struct vkui_vertex *v = &ui->vertices[ui->vertex_count++];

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
        ui->draws[ui->draw_count - 1].count += 6;
}

static void shape(struct vkui *ui, struct vkui_rect r, float radius,
                  float border, vkui_color color, enum vkui_mode mode)
{
        float hw = r.w / 2, hh = r.h / 2;
        float params[4] = { hw, hh, fminf(radius, fminf(hw, hh)), border };
        /* one extra pixel around, for the smooth edge */
        float uv[4] = { -hw - 1, -hh - 1, hw + 1, hh + 1 };

        quad(ui, vkui_inset(r, -1), uv, params, color, mode);
}

void vkui_draw_rect(struct vkui *ui, struct vkui_rect r, float radius,
                    vkui_color color)
{
        shape(ui, r, radius, 0, color, MODE_SHAPE);
}

void vkui_draw_outline(struct vkui *ui, struct vkui_rect r, float radius,
                       float border, vkui_color color)
{
        shape(ui, r, radius, border, color, MODE_SHAPE);
}

void vkui_draw_circle(struct vkui *ui, float x, float y, float radius,
                      vkui_color color)
{
        vkui_draw_ring(ui, x, y, radius, 0, color);
}

void vkui_draw_ring(struct vkui *ui, float x, float y, float radius,
                    float border, vkui_color color)
{
        struct vkui_rect r = { x - radius, y - radius, radius * 2, radius * 2 };

        shape(ui, r, radius, border, color, MODE_SHAPE);
}

void vkui_draw_circle_part(struct vkui *ui, float x, float y, float radius,
                           struct vkui_rect clip, vkui_color color)
{
        float params[4] = { radius, radius, radius, 0 };
        float uv[4] = { clip.x, clip.y, clip.x + clip.w, clip.y + clip.h };
        struct vkui_rect r = { x + clip.x, y + clip.y, clip.w, clip.h };

        quad(ui, r, uv, params, color, MODE_SHAPE);
}

void vkui_draw_shades(struct vkui *ui, struct vkui_rect r, float radius,
                      float hue)
{
        shape(ui, r, radius, 0, vkui_rgb(vkui_hsv_to_rgb(hue, 1, 1)),
              MODE_SHADES);
}

void vkui_draw_hues(struct vkui *ui, struct vkui_rect r, float radius)
{
        shape(ui, r, radius, 0, vkui_rgb(0xFFFFFF), MODE_HUES);
}

void vkui_draw_glyph(struct vkui *ui, struct vkui_rect r, float u0, float v0,
                     float u1, float v1, vkui_color color)
{
        static const float no_shape[4];
        float uv[4] = { u0, v0, u1, v1 };

        quad(ui, r, uv, no_shape, color, MODE_TEXT);
}
