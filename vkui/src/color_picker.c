/* Shades, hues and a row with the hex value. */
#include <stdio.h>

#include "internal.h"

void vkui_color_picker_set(struct vkui_color_picker *p, uint32_t color)
{
        if (p->color == color && p->v > 0)
                return; /* keeps the exact position of the handles */
        p->color = color;
        vkui_rgb_to_hsv(color, &p->h, &p->s, &p->v);
}

static bool sat_val_square(struct vkui *ui, struct vkui_color_picker *p,
                           vkui_id id, struct vkui_rect r)
{
        float x, y, tx, ty;
        bool changed = vkui_dragged(ui, id, r, &tx, &ty);

        if (changed) {
                p->s = tx;
                p->v = 1 - ty;
                p->color = vkui_hsv_to_rgb(p->h, p->s, p->v);
        }
        vkui_draw_shades(ui, r, vkui_dp(ui, 14), p->h);
        x = vkui_clamp(r.x + p->s * r.w, r.x + vkui_dp(ui, 12),
                       r.x + r.w - vkui_dp(ui, 12));
        y = vkui_clamp(r.y + (1 - p->v) * r.h, r.y + vkui_dp(ui, 12),
                       r.y + r.h - vkui_dp(ui, 12));
        vkui_draw_circle(ui, x, y, vkui_dp(ui, 12), 0x40000000);
        vkui_draw_circle(ui, x, y, vkui_dp(ui, 11), vkui_rgb(0xFFFFFF));
        vkui_draw_circle(ui, x, y, vkui_dp(ui, 8.5f), vkui_rgb(p->color));
        return changed;
}

static bool hue_strip(struct vkui *ui, struct vkui_color_picker *p, vkui_id id,
                      struct vkui_rect r)
{
        /* taller than the strip, to be easier to hit */
        struct vkui_rect area = { r.x + r.h / 2, r.y - vkui_dp(ui, 8),
                                  r.w - r.h, r.h + vkui_dp(ui, 14) };
        struct vkui_rect hit = { r.x, area.y, r.w, area.h };
        float x, y, tx, ty;
        bool changed = vkui_dragged(ui, id, hit, &tx, &ty);

        if (changed) {
                p->h = vkui_clamp((tx * hit.w - r.h / 2) / area.w, 0, 1);
                p->color = vkui_hsv_to_rgb(p->h, p->s, p->v);
        }
        vkui_draw_hues(ui, r, r.h / 2);
        x = area.x + p->h * area.w;
        y = r.y + r.h / 2;
        vkui_draw_circle(ui, x, y, vkui_dp(ui, 12), vkui_rgb(0xFFFFFF));
        vkui_draw_circle(ui, x, y, vkui_dp(ui, 9),
                         vkui_rgb(vkui_hsv_to_rgb(p->h, 1, 1)));
        return changed;
}

static bool hex_row(struct vkui *ui, struct vkui_color_picker *p, vkui_id id,
                    struct vkui_rect r, const char *hint)
{
        struct vkui_rect sample = { r.x + vkui_dp(ui, 6), r.y + vkui_dp(ui, 6),
                                    vkui_dp(ui, 36), vkui_dp(ui, 36) };
        bool clicked = vkui_clicked(ui, id, r);
        char hex[8];

        vkui_draw_rect(ui, r, vkui_dp(ui, 16),
                       vkui_is_held(ui, id) ? vkui_mix(ui->theme.control,
                                                       ui->theme.text, 0.1f) :
                                              ui->theme.control);
        vkui_draw_rect(ui, sample, vkui_dp(ui, 12), vkui_rgb(p->color));
        vkui_draw_outline(ui, sample, vkui_dp(ui, 12), vkui_dp(ui, 0.75f),
                          vkui_with_alpha(ui->theme.text, 0.14f));
        snprintf(hex, sizeof hex, "#%06X", (unsigned)p->color & 0xffffff);
        vkui_text(ui, VKUI_FONT_HEADING, sample.x + sample.w + vkui_dp(ui, 12),
                  r.y + vkui_dp(ui, 32), ui->theme.text, hex, true);
        vkui_text(ui, VKUI_FONT_BODY,
                  r.x + r.w - vkui_dp(ui, 16) -
                          vkui_text_width(ui, VKUI_FONT_BODY, hint),
                  r.y + vkui_dp(ui, 29), ui->theme.muted, hint, false);
        return clicked;
}

enum vkui_picker_result vkui_color_picker(struct vkui *ui, vkui_id first,
                                          struct vkui_rect r,
                                          struct vkui_color_picker *p,
                                          const char *hint)
{
        struct vkui_column c = { r.x, r.y, r.w, 0 };
        struct vkui_rect square = vkui_next(&c, vkui_dp(ui, 168));
        struct vkui_rect strip, hex;
        bool changed;

        c.y += vkui_dp(ui, 16);
        strip = vkui_next(&c, vkui_dp(ui, 26));
        c.y += vkui_dp(ui, 14);
        hex = vkui_next(&c, vkui_dp(ui, 48));

        changed = sat_val_square(ui, p, first, square);
        changed = hue_strip(ui, p, first + 1, strip) || changed;
        if (hex_row(ui, p, first + 2, hex, hint))
                return VKUI_PICKER_HEX;
        return changed ? VKUI_PICKER_CHANGED : VKUI_PICKER_IDLE;
}
