/* SPDX-License-Identifier: GPL-3.0-only */
/* Shapes and clips. They only fill a list; gpu_frame.c draws it. */
#include <math.h>

#include "internal.h"

/* larger than any screen */
#define FAR 1e6f

/* the vertices from now on use another clip */
static void next_draw(VulkUI *ui)
{
        VulkUIDraw *d;

        if (ui->draw_count > 0 && ui->draws[ui->draw_count - 1].count == 0)
                --ui->draw_count;
        if (!vulkui_grow((void **)&ui->draws, &ui->draw_cap, ui->draw_count,
                         sizeof *ui->draws))
                return;
        d = &ui->draws[ui->draw_count++];
        d->first = (uint32_t)ui->vertex_count;
        d->count = 0;
        d->clip = vulkui_clip(ui);
}

void vulkui_draw_begin(VulkUI *ui)
{
        ui->vertex_count = ui->draw_count = 0;
        ui->clip_count = 0;
        next_draw(ui);
}

VulkUIRect vulkui_clip(const VulkUI *ui)
{
        static const VulkUIRect all = { -FAR, -FAR, 2 * FAR, 2 * FAR };
        int n = ui->clip_count < MAX_CLIPS ? ui->clip_count : MAX_CLIPS;

        return n > 0 ? ui->clips[n - 1] : all;
}

void vulkui_push_clip(VulkUI *ui, VulkUIRect r)
{
        VulkUIRect old = vulkui_clip(ui);
        float x = fmaxf(r.x, old.x), y = fmaxf(r.y, old.y);
        float x1 = fminf(r.x + r.w, old.x + old.w);
        float y1 = fminf(r.y + r.h, old.y + old.h);
        VulkUIRect both = { x, y, fmaxf(0, x1 - x), fmaxf(0, y1 - y) };

        /* deeper ones are only counted, so that the pops still match */
        if (ui->clip_count < MAX_CLIPS)
                ui->clips[ui->clip_count] = both;
        ++ui->clip_count;
        next_draw(ui);
}

void vulkui_pop_clip(VulkUI *ui)
{
        if (ui->clip_count > 0)
                --ui->clip_count;
        next_draw(ui);
}

/* uv: top left and bottom right; shape: see VulkUIVertex */
static void quad(VulkUI *ui, VulkUIRect r, const float uv[4],
                 const float shape[4], VulkUIColor color, VulkUIMode mode)
{
        static const int corners[6] = { 0, 1, 2, 2, 1, 3 };
        VulkUIRect clip = vulkui_clip(ui);
        int i;

        if (r.x > clip.x + clip.w || r.x + r.w < clip.x ||
            r.y > clip.y + clip.h || r.y + r.h < clip.y ||
            r.y > ui->frame.height || r.y + r.h < 0 || ui->draw_count == 0 ||
            !vulkui_grow((void **)&ui->vertices, &ui->vertex_cap,
                         ui->vertex_count + 5, sizeof *ui->vertices))
                return;
        for (i = 0; i < 6; ++i) {
                int right = corners[i] & 1, below = corners[i] >> 1;
                VulkUIVertex *v = &ui->vertices[ui->vertex_count++];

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

static void shape(VulkUI *ui, VulkUIRect r, float radius, float border,
                  VulkUIColor color, VulkUIMode mode)
{
        float hw = r.w / 2, hh = r.h / 2;
        float params[4] = { hw, hh, fminf(radius, fminf(hw, hh)), border };
        /* one extra pixel around, for the smooth edge */
        float uv[4] = { -hw - 1, -hh - 1, hw + 1, hh + 1 };

        quad(ui, vulkui_inset(r, -1), uv, params, color, mode);
}

void vulkui_draw_rect(VulkUI *ui, VulkUIRect r, float radius, VulkUIColor color)
{
        shape(ui, r, radius, 0, color, MODE_SHAPE);
}

void vulkui_draw_outline(VulkUI *ui, VulkUIRect r, float radius, float border,
                         VulkUIColor color)
{
        shape(ui, r, radius, border, color, MODE_SHAPE);
}

void vulkui_draw_circle(VulkUI *ui, float x, float y, float radius,
                        VulkUIColor color)
{
        vulkui_draw_ring(ui, x, y, radius, 0, color);
}

void vulkui_draw_ring(VulkUI *ui, float x, float y, float radius, float border,
                      VulkUIColor color)
{
        VulkUIRect r = { x - radius, y - radius, radius * 2, radius * 2 };

        shape(ui, r, radius, border, color, MODE_SHAPE);
}

void vulkui_draw_circle_part(VulkUI *ui, float x, float y, float radius,
                             VulkUIRect clip, VulkUIColor color)
{
        float params[4] = { radius, radius, radius, 0 };
        float uv[4] = { clip.x, clip.y, clip.x + clip.w, clip.y + clip.h };
        VulkUIRect r = { x + clip.x, y + clip.y, clip.w, clip.h };

        quad(ui, r, uv, params, color, MODE_SHAPE);
}

void vulkui_draw_shades(VulkUI *ui, VulkUIRect r, float radius, float hue)
{
        shape(ui, r, radius, 0, vulkui_rgb(vulkui_hsv_to_rgb(hue, 1, 1)),
              MODE_SHADES);
}

void vulkui_draw_hues(VulkUI *ui, VulkUIRect r, float radius)
{
        shape(ui, r, radius, 0, vulkui_rgb(0xFFFFFF), MODE_HUES);
}

void vulkui_draw_glyph(VulkUI *ui, VulkUIRect r, float u0, float v0, float u1,
                       float v1, VulkUIColor color)
{
        static const float no_shape[4];
        float uv[4] = { u0, v0, u1, v1 };

        quad(ui, r, uv, no_shape, color, MODE_TEXT);
}

static VulkUIColor faded(VulkUIColor c, float alpha)
{
        return (c & 0xffffff) | (uint32_t)((float)(c >> 24) * alpha + 0.5f)
                                        << 24;
}

void vulkui_transform(VulkUI *ui, size_t first_vertex, size_t first_draw,
                      float x, float y, float scale, float dy, float alpha)
{
        size_t i;

        for (i = first_vertex; i < ui->vertex_count; ++i) {
                VulkUIVertex *v = &ui->vertices[i];

                v->x = x + (v->x - x) * scale;
                v->y = y + (v->y - y) * scale + dy;
                v->color = faded(v->color, alpha);
                if (v->mode == MODE_TEXT)
                        continue;
                v->u *= scale;
                v->v *= scale;
                v->hw *= scale;
                v->hh *= scale;
                v->radius *= scale;
                v->border *= scale;
        }
        for (i = first_draw; i < ui->draw_count; ++i) {
                VulkUIRect *c = &ui->draws[i].clip;

                c->x = x + (c->x - x) * scale;
                c->y = y + (c->y - y) * scale + dy;
                c->w *= scale;
                c->h *= scale;
        }
}
