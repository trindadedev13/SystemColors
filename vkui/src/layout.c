/* Columns, cards, lists that scroll, sheets and dialogs. */
#include <math.h>
#include <string.h>

#include "internal.h"

struct vkui_rect vkui_inset(struct vkui_rect r, float by)
{
        struct vkui_rect o = { r.x + by, r.y + by, r.w - 2 * by, r.h - 2 * by };

        return o;
}

struct vkui_rect vkui_split(struct vkui_rect r, int i, int n, float gap)
{
        float w = (r.w - gap * (float)(n - 1)) / (float)n;
        struct vkui_rect o = { r.x + (w + gap) * (float)i, r.y, w, r.h };

        return o;
}

struct vkui_rect vkui_next(struct vkui_column *c, float height)
{
        struct vkui_rect r = { c->x, c->y, c->w, height };

        c->y += height + c->gap;
        return r;
}

struct vkui_memory *vkui_remember(struct vkui *ui, vkui_id id)
{
        struct vkui_memory *m;
        size_t i;

        for (i = 0; i < ui->memory_count; ++i)
                if (ui->memory[i].id == id)
                        return &ui->memory[i];
        if (!vkui_grow((void **)&ui->memory, &ui->memory_cap, ui->memory_count,
                       sizeof *ui->memory))
                return NULL;
        m = &ui->memory[ui->memory_count++];
        memset(m, 0, sizeof *m);
        m->id = id;
        return m;
}

/* ---- cards ---- */

#define CARD_RADIUS 26
#define CARD_PADDING 16

struct vkui_column vkui_card_begin(struct vkui *ui, vkui_id id,
                                   struct vkui_column *parent, float gap)
{
        const struct vkui_memory *m = vkui_remember(ui, id);
        float pad = vkui_dp(ui, CARD_PADDING);
        struct vkui_rect r = { parent->x, parent->y, parent->w,
                               m ? m->height : 0 };
        struct vkui_column inner = { r.x + pad, r.y + pad, r.w - 2 * pad, gap };

        if (r.h > 0)
                vkui_draw_rect(ui, r, vkui_dp(ui, CARD_RADIUS),
                               ui->theme.surface);
        else /* the next frame knows the height */
                vkui_animate(ui);
        return inner;
}

void vkui_card_end(struct vkui *ui, vkui_id id, struct vkui_column *parent,
                   const struct vkui_column *card)
{
        struct vkui_memory *m = vkui_remember(ui, id);
        float height =
                card->y - card->gap + vkui_dp(ui, CARD_PADDING) - parent->y;

        if (m && m->height != height) {
                m->height = height;
                vkui_animate(ui);
        }
        vkui_next(parent, height);
}

/* ---- scrolling ---- */

struct vkui_column vkui_scroll_begin(struct vkui *ui, vkui_id id,
                                     struct vkui_rect area, float gap)
{
        struct vkui_memory *m = vkui_remember(ui, id);
        struct vkui_column c = { area.x, area.y, area.w, gap };

        /* all the width, so that a finger on the margins also scrolls */
        area.x = 0;
        area.w = ui->frame.width;
        vkui_push_clip(ui, area);
        if (m) {
                vkui_input_scroll(ui, m, fmaxf(0, m->height - area.h));
                c.y -= floorf(m->offset);
        }
        return c;
}

void vkui_scroll_end(struct vkui *ui, vkui_id id, const struct vkui_column *c)
{
        struct vkui_memory *m = vkui_remember(ui, id);

        if (m)
                m->height = c->y - c->gap + floorf(m->offset) - vkui_clip(ui).y;
        vkui_pop_clip(ui);
}

void vkui_scroll_to(struct vkui *ui, vkui_id id, float offset)
{
        struct vkui_memory *m = vkui_remember(ui, id);

        if (m) {
                m->offset = offset;
                m->velocity = 0;
        }
}

/* ---- sheets and dialogs ---- */

#define MODAL_RADIUS 28

bool vkui_modal_begin(struct vkui *ui, vkui_id id, enum vkui_modal kind,
                      float max_width, float height, struct vkui_rect *content)
{
        const struct vkui_frame *f = &ui->frame;
        bool sheet = kind == VKUI_SHEET;
        float margin = vkui_dp(ui, sheet ? 12 : 24);
        float pad = vkui_dp(ui, sheet ? 16 : 24);
        float w = fminf(f->width - margin * 2, max_width);
        struct vkui_rect scrim = { -2, -2, f->width + 4, f->height + 4 };
        struct vkui_rect panel;

        content->x = (f->width - w) / 2 + pad;
        content->w = w - 2 * pad;
        content->h = height;
        if (sheet) {
                content->y =
                        f->height - f->inset_bottom - height - vkui_dp(ui, 12);
                panel.y = content->y - vkui_dp(ui, 20);
                /* goes on behind the navigation bar */
                panel.h = f->height - panel.y + vkui_dp(ui, 30);
        } else {
                float top = f->inset_top, bottom = f->height - f->inset_bottom;

                content->y = top + (bottom - top - height) / 2;
                panel.y = content->y - pad;
                panel.h = height + 2 * pad;
        }
        panel.x = content->x - pad;
        panel.w = w;

        ui->modal = true;
        /* the tap that opened it must not hit it too */
        vkui_input_mute(ui, !ui->had_modal);
        vkui_draw_rect(ui, scrim, 0, 0x80000000);
        vkui_draw_rect(ui, panel, vkui_dp(ui, MODAL_RADIUS), ui->theme.surface);
        if (vkui_clicked(ui, id, scrim)) {
                struct vkui_touch t = ui->touch;

                /* the panel takes its own touches */
                if (!(t.x >= panel.x && t.x < panel.x + panel.w &&
                      t.y >= panel.y && t.y < panel.y + panel.h)) {
                        vkui_input_mute(ui, true);
                        return false;
                }
        }
        vkui_clicked(ui, 0, panel);
        return true;
}

void vkui_modal_end(struct vkui *ui)
{
        vkui_input_mute(ui, true);
}
