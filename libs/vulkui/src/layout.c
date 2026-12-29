/* SPDX-License-Identifier: GPL-3.0-only */
/* Columns, cards, lists that scroll, sheets and dialogs. */
#include <math.h>
#include <string.h>

#include "internal.h"

VulkUIRect vulkui_inset(VulkUIRect r, float by)
{
        VulkUIRect o = { r.x + by, r.y + by, r.w - 2 * by, r.h - 2 * by };

        return o;
}

VulkUIRect vulkui_split(VulkUIRect r, int i, int n, float gap)
{
        float w = (r.w - gap * (float)(n - 1)) / (float)n;
        VulkUIRect o = { r.x + (w + gap) * (float)i, r.y, w, r.h };

        return o;
}

VulkUIRect vulkui_next(VulkUIColumn *c, float height)
{
        VulkUIRect r = { c->x, c->y, c->w, height };

        c->y += height + c->gap;
        return r;
}

VulkUIMemory *vulkui_remember(VulkUI *ui, VulkUIID id)
{
        VulkUIMemory *m;
        size_t i;

        for (i = 0; i < ui->memory_count; ++i)
                if (ui->memory[i].id == id)
                        return &ui->memory[i];
        if (!vulkui_grow((void **)&ui->memory, &ui->memory_cap,
                         ui->memory_count, sizeof *ui->memory))
                return NULL;
        m = &ui->memory[ui->memory_count++];
        memset(m, 0, sizeof *m);
        m->id = id;
        return m;
}

/* ---- cards ---- */

#define CARD_RADIUS 26
#define CARD_PADDING 16

VulkUIColumn vulkui_card_begin(VulkUI *ui, VulkUIID id, VulkUIColumn *parent,
                               float gap)
{
        const VulkUIMemory *m = vulkui_remember(ui, id);
        float pad = vulkui_dp(ui, CARD_PADDING);
        VulkUIRect r = { parent->x, parent->y, parent->w, m ? m->height : 0 };
        VulkUIColumn inner = { r.x + pad, r.y + pad, r.w - 2 * pad, gap };

        if (r.h > 0)
                vulkui_draw_rect(ui, r, vulkui_dp(ui, CARD_RADIUS),
                                 ui->theme.surface);
        else /* the next frame knows the height */
                vulkui_animate(ui);
        return inner;
}

void vulkui_card_end(VulkUI *ui, VulkUIID id, VulkUIColumn *parent,
                     const VulkUIColumn *card)
{
        VulkUIMemory *m = vulkui_remember(ui, id);
        float height =
                card->y - card->gap + vulkui_dp(ui, CARD_PADDING) - parent->y;

        if (m && m->height != height) {
                m->height = height;
                vulkui_animate(ui);
        }
        vulkui_next(parent, height);
}

/* ---- scrolling ---- */

VulkUIColumn vulkui_scroll_begin(VulkUI *ui, VulkUIID id, VulkUIRect area,
                                 float gap)
{
        VulkUIMemory *m = vulkui_remember(ui, id);
        VulkUIColumn c = { area.x, area.y, area.w, gap };

        /* all the width, so that a finger on the margins also scrolls */
        area.x = 0;
        area.w = ui->frame.width;
        vulkui_push_clip(ui, area);
        ui->list = id;
        if (m) {
                vulkui_input_scroll(ui, m, fmaxf(0, m->height - area.h));
                c.y -= floorf(m->offset);
        }
        return c;
}

void vulkui_scroll_end(VulkUI *ui, VulkUIID id, const VulkUIColumn *c)
{
        VulkUIMemory *m = vulkui_remember(ui, id);

        if (m)
                m->height =
                        c->y - c->gap + floorf(m->offset) - vulkui_clip(ui).y;
        vulkui_pop_clip(ui);
        ui->list = 0;
}

void vulkui_reveal(VulkUI *ui, VulkUIRect r)
{
        VulkUIMemory *m = ui->list ? vulkui_remember(ui, ui->list) : NULL;
        VulkUIRect area = vulkui_clip(ui);
        float gap = vulkui_dp(ui, 16);
        float below = r.y + r.h + gap - (area.y + area.h);
        float above = area.y - (r.y - gap);

        if (!m || (below <= 0 && above <= 0))
                return;
        m->offset += below > 0 ? below : -above;
        m->velocity = 0;
        vulkui_animate(ui);
}

void vulkui_scroll_to(VulkUI *ui, VulkUIID id, float offset)
{
        VulkUIMemory *m = vulkui_remember(ui, id);

        if (m) {
                m->offset = offset;
                m->velocity = 0;
        }
}
