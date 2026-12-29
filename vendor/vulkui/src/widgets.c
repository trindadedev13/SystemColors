/* SPDX-License-Identifier: GPL-3.0-only */
#include <math.h>

#include "internal.h"

bool vulkui_button(VulkUI *ui, VulkUIID id, VulkUIRect r, const char *label,
                   VulkUIButtonKind kind, bool enabled)
{
        const VulkUITheme *t = &ui->theme;
        bool clicked = vulkui_clicked(ui, id, r) && enabled;
        VulkUIColor fill = kind == VULKUI_PRIMARY ? t->accent : t->control;
        VulkUIColor text = kind == VULKUI_PRIMARY ? t->on_accent :
                           kind == VULKUI_DANGER  ? t->error :
                                                    t->text;
        float press, radius;
        bool fits = vulkui_text_width(ui, VULKUI_FONT_BUTTON, label) <=
                    r.w - vulkui_dp(ui, 12);

        if (!enabled) {
                fill = vulkui_mix(t->background, fill, 0.35f);
                text = vulkui_mix(fill, t->text, 0.4f);
        }
        /* a pill that gets squarer while it is held */
        press = vulkui_spring(ui, id, PART_PRESS,
                              enabled && vulkui_is_held(ui, id) ? 1 : 0,
                              VULKUI_SPRING_FAST);
        fill = vulkui_mix(fill, text, 0.12f * vulkui_clamp(press, 0, 1));
        radius =
                r.h / 2 + (fminf(vulkui_dp(ui, 12), r.h / 2) - r.h / 2) * press;
        vulkui_draw_rect(ui, r, vulkui_clamp(radius, 0, r.h / 2), fill);
        vulkui_text_center(ui, fits ? VULKUI_FONT_BUTTON : VULKUI_FONT_LABEL, r,
                           text, label, true);
        return clicked;
}

int vulkui_segmented(VulkUI *ui, VulkUIID first, VulkUIRect r,
                     const char *const *labels, int n, int selected)
{
        const VulkUITheme *t = &ui->theme;
        int i, result = selected;

        vulkui_draw_rect(ui, r, r.h / 2, t->control);
        for (i = 0; i < n; ++i) {
                VulkUIRect part = vulkui_split(r, i, n, 0);
                bool on = i == selected;

                if (vulkui_clicked(ui, first + (VulkUIID)i, part))
                        result = i;
                if (on)
                        vulkui_draw_rect(ui, part, part.h / 2, t->accent);
                vulkui_text_center(ui, VULKUI_FONT_LABEL, part,
                                   on ? t->on_accent : t->muted, labels[i], on);
        }
        return result;
}

/* ---- option ---- */

#define OPTION_PADDING 14
#define OPTION_MARK 22 /* the circle */
#define OPTION_TITLE 22

static float option_text_width(const VulkUI *ui, float width)
{
        return width - vulkui_dp(ui, 3 * OPTION_PADDING + OPTION_MARK);
}

float vulkui_option_height(VulkUI *ui, float width, const char *description)
{
        float h = vulkui_dp(ui, 2 * OPTION_PADDING + OPTION_TITLE);

        if (description)
                h += vulkui_paragraph_height(ui, VULKUI_FONT_LABEL,
                                             option_text_width(ui, width),
                                             description);
        return h;
}

bool vulkui_option(VulkUI *ui, VulkUIID id, VulkUIRect r, const char *title,
                   const char *description, bool selected, bool enabled)
{
        const VulkUITheme *t = &ui->theme;
        bool clicked = vulkui_clicked(ui, id, r) && enabled;
        bool held = vulkui_is_held(ui, id) && enabled;
        float pad = vulkui_dp(ui, OPTION_PADDING);
        float radius = vulkui_dp(ui, OPTION_MARK) / 2;
        float x = r.x + pad + radius, y = r.y + pad + radius;
        float tx = x + radius + pad, w = option_text_width(ui, r.w);

        vulkui_draw_rect(ui, r, vulkui_dp(ui, 18),
                         held ? vulkui_mix(t->control, t->text, 0.1f) :
                                t->control);
        if (selected)
                vulkui_draw_outline(ui, r, vulkui_dp(ui, 18), vulkui_dp(ui, 2),
                                    t->accent);
        vulkui_draw_ring(ui, x, y, radius, vulkui_dp(ui, 2),
                         selected ? t->accent : t->muted);
        if (selected)
                vulkui_draw_circle(ui, x, y, radius - vulkui_dp(ui, 5),
                                   t->accent);
        vulkui_text_fit(ui, VULKUI_FONT_BUTTON, tx,
                        r.y + pad + vulkui_dp(ui, 17), w,
                        enabled ? t->text : t->muted, title, true);
        if (description)
                vulkui_paragraph(ui, VULKUI_FONT_LABEL, tx,
                                 r.y + pad + vulkui_dp(ui, OPTION_TITLE), w,
                                 t->muted, description);
        return clicked;
}

/* ---- switch and slider ---- */

/* dp: diameters of the handle */
#define HANDLE_OFF 16
#define HANDLE_ON 24
#define HANDLE_HELD 28

bool vulkui_switch(VulkUI *ui, VulkUIID id, VulkUIRect r, const char *label,
                   bool *on)
{
        const VulkUITheme *t = &ui->theme;
        bool clicked = vulkui_clicked(ui, id, r);
        float h = vulkui_dp(ui, 32), w = vulkui_dp(ui, 52), y = r.y + r.h / 2;
        VulkUIRect track = { r.x + r.w - w, y - h / 2, w, h };
        float at, fade, size;
        VulkUIColor fill, handle;

        if (clicked)
                *on = !*on;
        /* the handle passes the end a bit, and is bigger while held */
        at = vulkui_spring(ui, id, PART_ON, *on ? 1 : 0, VULKUI_SPRING_FAST);
        size = vulkui_spring(ui, id, PART_PRESS,
                             vulkui_is_held(ui, id) ? HANDLE_HELD :
                             *on                    ? HANDLE_ON :
                                                      HANDLE_OFF,
                             VULKUI_SPRING_FAST);
        fade = vulkui_clamp(at, 0, 1);
        fill = vulkui_mix(t->control, t->accent, fade);
        handle = vulkui_mix(t->muted, t->on_accent, fade);

        vulkui_text_fit(ui, VULKUI_FONT_BODY, r.x,
                        y + vulkui_text_size(ui, VULKUI_FONT_BODY) * 0.35f,
                        r.w - w - vulkui_dp(ui, 12), t->text, label, false);
        vulkui_draw_rect(ui, track, h / 2, fill);
        vulkui_draw_outline(ui, track, h / 2, vulkui_dp(ui, 2),
                            vulkui_mix(t->muted, t->accent, fade));
        vulkui_draw_circle(ui, track.x + h / 2 + (w - h) * at, y,
                           vulkui_dp(ui, size) / 2, handle);
        return clicked;
}

bool vulkui_slider(VulkUI *ui, VulkUIID id, VulkUIRect r, float *value)
{
        const VulkUITheme *t = &ui->theme;
        float handle = vulkui_dp(ui, 11), y = r.y + r.h / 2, tx, ty, x;
        VulkUIRect track = { r.x, y - vulkui_dp(ui, 3), r.w, vulkui_dp(ui, 6) };
        VulkUIRect full = track;
        bool changed = vulkui_dragged(ui, id, r, &tx, &ty);

        if (changed)
                *value = vulkui_clamp((tx * r.w - handle) / (r.w - 2 * handle),
                                      0, 1);
        x = r.x + handle + *value * (r.w - 2 * handle);
        full.w = x - r.x;
        vulkui_draw_rect(ui, track, track.h / 2, t->control);
        vulkui_draw_rect(ui, full, full.h / 2, t->accent);
        vulkui_draw_circle(ui, x, y, handle, t->accent);
        return changed;
}
