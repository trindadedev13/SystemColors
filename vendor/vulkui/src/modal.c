/* SPDX-License-Identifier: GPL-3.0-only */
/* Sheets and dialogs. */
#include <math.h>
#include <string.h>

#include "internal.h"

#define MODAL_RADIUS 28
#define SCRIM 0.5f

static void scrim(VulkUI *ui, float fade)
{
        VulkUIRect all = { -2, -2, ui->frame.width + 4, ui->frame.height + 4 };

        vulkui_draw_rect(ui, all, 0,
                         vulkui_with_alpha(vulkui_rgb(0), SCRIM * fade));
}

/* open: 0 to 1, or a bit more because of the spring */
static void place(VulkUI *ui, VulkUIModal kind, VulkUIRect p, float open,
                  float fade)
{
        if (kind == VULKUI_SHEET)
                vulkui_transform(ui, ui->modal_vertex, ui->modal_draw, 0, 0, 1,
                                 (1 - open) * (ui->frame.height - p.y), 1);
        else
                vulkui_transform(ui, ui->modal_vertex, ui->modal_draw,
                                 p.x + p.w / 2, p.y + p.h / 2,
                                 0.7f + 0.3f * open, 0, fade);
}

/* where the contents and the panel go */
static VulkUIRect layout(VulkUI *ui, VulkUIID id, VulkUIModal kind,
                         float max_width, float height, VulkUIRect *content)
{
        const VulkUIFrame *f = &ui->frame;
        bool sheet = kind == VULKUI_SHEET;
        float margin = vulkui_dp(ui, sheet ? 12 : 24);
        float pad = vulkui_dp(ui, sheet ? 16 : 24);
        float w = fminf(f->width - margin * 2, max_width);
        float covered = vulkui_spring(ui, id, PART_BOTTOM,
                                      fmaxf(f->inset_bottom, f->inset_keyboard),
                                      VULKUI_SPRING_FLAT);
        float top = f->inset_top, bottom = f->height - covered;
        VulkUIRect panel = { (f->width - w) / 2, 0, w, 0 };

        content->x = panel.x + pad;
        content->w = w - 2 * pad;
        content->h = height;
        if (sheet) {
                /* what does not fit is what goes behind the keyboard */
                content->y = fmaxf(bottom - height - vulkui_dp(ui, 12),
                                   top + vulkui_dp(ui, 20));
                panel.y = content->y - vulkui_dp(ui, 20);
                /* goes on behind the navigation bar */
                panel.h = f->height - panel.y + vulkui_dp(ui, 60);
        } else {
                content->y =
                        fmaxf(top + (bottom - top - height) / 2, top + pad);
                panel.y = content->y - pad;
                panel.h = height + 2 * pad;
        }
        return panel;
}

bool vulkui_modal_begin(VulkUI *ui, VulkUIID id, VulkUIModal kind,
                        float max_width, float height, VulkUIRect *content)
{
        VulkUIRect panel = layout(ui, id, kind, max_width, height, content);
        VulkUIRect all = { 0, 0, ui->frame.width, ui->frame.height };
        VulkUIGhost *g = &ui->ghost;
        bool outside;

        ui->modal = true;
        g->fade = vulkui_clamp(vulkui_spring_from(ui, id, PART_FADE, 0, 1,
                                                  VULKUI_SPRING_FLAT),
                               0, 1);
        g->id = id;
        g->kind = kind;
        g->panel = panel;
        g->closing = false;

        /* the tap that opened it must not hit it too */
        vulkui_input_mute(ui, !ui->had_modal);
        scrim(ui, g->fade);
        /* a draw of its own, to move it apart from the rest */
        vulkui_push_clip(ui, vulkui_clip(ui));
        ui->modal_vertex = ui->vertex_count;
        ui->modal_draw = ui->draw_count - 1;
        vulkui_draw_rect(ui, panel, vulkui_dp(ui, MODAL_RADIUS),
                         ui->theme.surface);

        outside = vulkui_clicked(ui, id, all) &&
                  !(ui->touch.x >= panel.x && ui->touch.x < panel.x + panel.w &&
                    ui->touch.y >= panel.y && ui->touch.y < panel.y + panel.h);
        if (outside || (ui->had_modal && vulkui_back_pressed(ui))) {
                vulkui_modal_end(ui);
                return false;
        }
        /* the panel takes its own touches */
        vulkui_clicked(ui, 0, panel);
        return true;
}

/* keeps what was drawn, before it is moved */
static void keep(VulkUI *ui)
{
        VulkUIGhost *g = &ui->ghost;
        size_t n = ui->vertex_count - ui->modal_vertex;

        while (g->cap < n)
                if (!vulkui_grow((void **)&g->vertices, &g->cap, g->cap,
                                 sizeof *g->vertices)) {
                        n = 0;
                        break;
                }
        if (n > 0)
                memcpy(g->vertices, ui->vertices + ui->modal_vertex,
                       n * sizeof *g->vertices);
        g->count = n;
}

void vulkui_modal_end(VulkUI *ui)
{
        VulkUIGhost *g = &ui->ghost;

        vulkui_pop_clip(ui);
        keep(ui);
        place(ui, g->kind, g->panel,
              vulkui_spring_from(ui, g->id, PART_OPEN, 0, 1, VULKUI_SPRING),
              g->fade);
        vulkui_input_mute(ui, true);
}

void vulkui_modal_ghost(VulkUI *ui)
{
        VulkUIGhost *g = &ui->ghost;
        float open, fade;
        size_t i;

        if (ui->modal || g->count == 0)
                return;
        if (!g->closing && !ui->had_modal)
                return;
        g->closing = true;
        /* without overshoot: what leaves does not come back */
        open = vulkui_clamp(vulkui_spring_from(ui, g->id, PART_OPEN, 1, 0,
                                               VULKUI_SPRING_FLAT),
                            0, 1);
        fade = vulkui_clamp(vulkui_spring_from(ui, g->id, PART_FADE, 1, 0,
                                               VULKUI_SPRING_FLAT),
                            0, 1);
        if (open <= 0 && fade <= 0) {
                g->closing = false;
                g->count = 0;
                return;
        }
        scrim(ui, fade);
        vulkui_push_clip(ui, vulkui_clip(ui));
        ui->modal_vertex = ui->vertex_count;
        ui->modal_draw = ui->draw_count - 1;
        while (ui->vertex_cap < ui->vertex_count + g->count)
                if (!vulkui_grow((void **)&ui->vertices, &ui->vertex_cap,
                                 ui->vertex_cap, sizeof *ui->vertices))
                        return;
        for (i = 0; i < g->count; ++i)
                ui->vertices[ui->vertex_count++] = g->vertices[i];
        ui->draws[ui->draw_count - 1].count = (uint32_t)g->count;
        place(ui, g->kind, g->panel, open, fade);
        vulkui_pop_clip(ui);
}
