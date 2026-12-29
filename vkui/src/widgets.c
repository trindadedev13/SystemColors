#include <math.h>

#include "internal.h"

bool vkui_button(struct vkui *ui, vkui_id id, struct vkui_rect r,
                 const char *label, enum vkui_button_kind kind, bool enabled)
{
        const struct vkui_theme *t = &ui->theme;
        bool clicked = vkui_clicked(ui, id, r) && enabled;
        vkui_color fill = kind == VKUI_PRIMARY ? t->accent : t->control;
        vkui_color text = kind == VKUI_PRIMARY ? t->on_accent :
                          kind == VKUI_DANGER  ? t->error :
                                                 t->text;
        bool fits = vkui_text_width(ui, VKUI_FONT_BUTTON, label) <=
                    r.w - vkui_dp(ui, 12);

        if (!enabled) {
                fill = vkui_mix(t->background, fill, 0.35f);
                text = vkui_mix(fill, t->text, 0.4f);
        } else if (vkui_is_held(ui, id)) {
                fill = vkui_mix(fill, text, 0.15f);
        }
        vkui_draw_rect(ui, r, r.h / 2, fill);
        vkui_text_center(ui, fits ? VKUI_FONT_BUTTON : VKUI_FONT_LABEL, r, text,
                         label, true);
        return clicked;
}

int vkui_segmented(struct vkui *ui, vkui_id first, struct vkui_rect r,
                   const char *const *labels, int n, int selected)
{
        const struct vkui_theme *t = &ui->theme;
        int i, result = selected;

        vkui_draw_rect(ui, r, r.h / 2, t->control);
        for (i = 0; i < n; ++i) {
                struct vkui_rect part = vkui_split(r, i, n, 0);
                bool on = i == selected;

                if (vkui_clicked(ui, first + (vkui_id)i, part))
                        result = i;
                if (on)
                        vkui_draw_rect(ui, part, part.h / 2, t->accent);
                vkui_text_center(ui, VKUI_FONT_LABEL, part,
                                 on ? t->on_accent : t->muted, labels[i], on);
        }
        return result;
}

/* ---- option ---- */

#define OPTION_PADDING 14
#define OPTION_MARK 22 /* the circle */
#define OPTION_TITLE 22

static float option_text_width(const struct vkui *ui, float width)
{
        return width - vkui_dp(ui, 3 * OPTION_PADDING + OPTION_MARK);
}

float vkui_option_height(struct vkui *ui, float width, const char *description)
{
        float h = vkui_dp(ui, 2 * OPTION_PADDING + OPTION_TITLE);

        if (description)
                h += vkui_paragraph_height(ui, VKUI_FONT_LABEL,
                                           option_text_width(ui, width),
                                           description);
        return h;
}

bool vkui_option(struct vkui *ui, vkui_id id, struct vkui_rect r,
                 const char *title, const char *description, bool selected,
                 bool enabled)
{
        const struct vkui_theme *t = &ui->theme;
        bool clicked = vkui_clicked(ui, id, r) && enabled;
        bool held = vkui_is_held(ui, id) && enabled;
        float pad = vkui_dp(ui, OPTION_PADDING);
        float radius = vkui_dp(ui, OPTION_MARK) / 2;
        float x = r.x + pad + radius, y = r.y + pad + radius;
        float tx = x + radius + pad, w = option_text_width(ui, r.w);

        vkui_draw_rect(ui, r, vkui_dp(ui, 18),
                       held ? vkui_mix(t->control, t->text, 0.1f) : t->control);
        if (selected)
                vkui_draw_outline(ui, r, vkui_dp(ui, 18), vkui_dp(ui, 2),
                                  t->accent);
        vkui_draw_ring(ui, x, y, radius, vkui_dp(ui, 2),
                       selected ? t->accent : t->muted);
        if (selected)
                vkui_draw_circle(ui, x, y, radius - vkui_dp(ui, 5), t->accent);
        vkui_text_fit(ui, VKUI_FONT_BUTTON, tx, r.y + pad + vkui_dp(ui, 17), w,
                      enabled ? t->text : t->muted, title, true);
        if (description)
                vkui_paragraph(ui, VKUI_FONT_LABEL, tx,
                               r.y + pad + vkui_dp(ui, OPTION_TITLE), w,
                               t->muted, description);
        return clicked;
}

/* ---- switch and slider ---- */

bool vkui_switch(struct vkui *ui, vkui_id id, struct vkui_rect r,
                 const char *label, bool *on)
{
        const struct vkui_theme *t = &ui->theme;
        bool clicked = vkui_clicked(ui, id, r);
        float h = vkui_dp(ui, 28), w = vkui_dp(ui, 50), y = r.y + r.h / 2;
        struct vkui_rect track = { r.x + r.w - w, y - h / 2, w, h };

        if (clicked)
                *on = !*on;
        vkui_text_fit(ui, VKUI_FONT_BODY, r.x,
                      y + vkui_text_size(ui, VKUI_FONT_BODY) * 0.35f,
                      r.w - w - vkui_dp(ui, 12), t->text, label, false);
        vkui_draw_rect(ui, track, h / 2, *on ? t->accent : t->control);
        vkui_draw_circle(ui, *on ? track.x + w - h / 2 : track.x + h / 2, y,
                         h / 2 - vkui_dp(ui, 4), *on ? t->on_accent : t->muted);
        return clicked;
}

bool vkui_slider(struct vkui *ui, vkui_id id, struct vkui_rect r, float *value)
{
        const struct vkui_theme *t = &ui->theme;
        float handle = vkui_dp(ui, 11), y = r.y + r.h / 2, tx, ty, x;
        struct vkui_rect track = { r.x, y - vkui_dp(ui, 3), r.w,
                                   vkui_dp(ui, 6) };
        struct vkui_rect full = track;
        bool changed = vkui_dragged(ui, id, r, &tx, &ty);

        if (changed)
                *value = vkui_clamp((tx * r.w - handle) / (r.w - 2 * handle), 0,
                                    1);
        x = r.x + handle + *value * (r.w - 2 * handle);
        full.w = x - r.x;
        vkui_draw_rect(ui, track, track.h / 2, t->control);
        vkui_draw_rect(ui, full, full.h / 2, t->accent);
        vkui_draw_circle(ui, x, y, handle, t->accent);
        return changed;
}

/* ---- text field ---- */

void vkui_text_field(struct vkui *ui, struct vkui_rect r, const char *text)
{
        const struct vkui_theme *t = &ui->theme;
        float x = r.x + vkui_dp(ui, 16), w = r.w - vkui_dp(ui, 34);
        float h = vkui_dp(ui, 24);
        float end = x + fminf(vkui_text_width(ui, VKUI_FONT_BUTTON, text), w);
        struct vkui_rect cursor = { end + vkui_dp(ui, 1), r.y + (r.h - h) / 2,
                                    vkui_dp(ui, 2), h };

        vkui_draw_rect(ui, r, vkui_dp(ui, 16), t->control);
        vkui_text_fit(ui, VKUI_FONT_BUTTON, x, r.y + r.h / 2 + vkui_dp(ui, 6),
                      w, t->text, text, false);
        vkui_draw_rect(ui, cursor, vkui_dp(ui, 1), t->accent);
}
