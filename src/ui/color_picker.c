#include "ui/color_picker.h"

#include <stdio.h>

#include "palette/color.h"
#include "strings.h"
#include "ui/widgets.h"

void color_picker_set(struct color_picker *p, uint32_t color)
{
        if (p->color == color && p->v > 0)
                return; /* keeps the exact position of the handles */
        p->color = color;
        rgb_to_hsv(color, &p->h, &p->s, &p->v);
}

static bool sat_val_square(struct color_picker *p, int id, struct rect r)
{
        float x, y, tx, ty;
        bool changed = input_dragged(id, r, &tx, &ty);

        if (changed) {
                p->s = tx;
                p->v = 1 - ty;
                p->color = hsv_to_rgb(p->h, p->s, p->v);
        }
        draw_gradient(r, dp(14), rgb(hsv_to_rgb(p->h, 1, 1)), MODE_SAT_VAL);
        x = clampf(r.x + p->s * r.w, r.x + dp(12), r.x + r.w - dp(12));
        y = clampf(r.y + (1 - p->v) * r.h, r.y + dp(12), r.y + r.h - dp(12));
        draw_circle(x, y, dp(12), 0x40000000);
        draw_circle(x, y, dp(11), rgb(0xFFFFFF));
        draw_circle(x, y, dp(8.5f), rgb(p->color));
        return changed;
}

static bool hue_strip(struct color_picker *p, int id, struct rect r)
{
        /* taller than the strip, to be easier to hit */
        struct rect area = { r.x + r.h / 2, r.y - dp(8), r.w - r.h,
                             r.h + dp(14) };
        struct rect hit = { r.x, area.y, r.w, area.h };
        float x, y, tx, ty;
        bool changed = input_dragged(id, hit, &tx, &ty);

        if (changed) {
                p->h = clampf((tx * hit.w - r.h / 2) / area.w, 0, 1);
                p->color = hsv_to_rgb(p->h, p->s, p->v);
        }
        draw_gradient(r, r.h / 2, rgb(0xFFFFFF), MODE_HUE);
        x = area.x + p->h * area.w;
        y = r.y + r.h / 2;
        draw_circle(x, y, dp(12), rgb(0xFFFFFF));
        draw_circle(x, y, dp(9), rgb(hsv_to_rgb(p->h, 1, 1)));
        return changed;
}

static bool hex_row(struct color_picker *p, int id, struct rect r)
{
        struct rect sample = { r.x + dp(6), r.y + dp(6), dp(36), dp(36) };
        const char *hint = strings_get(R_string_type_hex);
        bool clicked = input_clicked(id, r);
        char hex[8];

        draw_rect(r, dp(16),
                  input_is_held(id) ? mix(style.key, style.text, 0.1f) :
                                      style.key);
        draw_rect(sample, dp(12), rgb(p->color));
        draw_outline(sample, dp(12), dp(0.75f), with_alpha(style.text, 0.14f));
        snprintf(hex, sizeof hex, "#%06X", (unsigned)p->color & 0xffffff);
        text_draw(FONT_VALUE, sample.x + sample.w + dp(12), r.y + dp(32),
                  style.text, hex, true);
        text_draw(FONT_BODY, r.x + r.w - dp(16) - text_width(FONT_BODY, hint),
                  r.y + dp(29), style.muted, hint, false);
        return clicked;
}

enum picker_result color_picker(struct color_picker *p, int first_id, float x,
                                float y, float w)
{
        struct rect square = { x, y, w, dp(168) };
        struct rect strip = { x, square.y + square.h + dp(16), w, dp(26) };
        struct rect hex = { x, strip.y + strip.h + dp(14), w, dp(48) };
        bool changed = sat_val_square(p, first_id, square);

        changed = hue_strip(p, first_id + 1, strip) || changed;
        if (hex_row(p, first_id + 2, hex))
                return PICKER_TYPE_HEX;
        return changed ? PICKER_CHANGED : PICKER_IDLE;
}
