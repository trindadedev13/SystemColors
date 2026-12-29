#include "ui/widgets.h"

bool button(int id, struct rect r, const char *label, enum button_kind kind,
            bool enabled)
{
        bool clicked = input_clicked(id, r) && enabled;
        uint32_t fill = kind == BUTTON_PRIMARY ? style.accent : style.key;
        uint32_t text = kind == BUTTON_PRIMARY ? style.on_accent :
                        kind == BUTTON_DANGER  ? style.error :
                                                 style.text;

        if (!enabled) {
                fill = mix(style.background, fill, 0.35f);
                text = mix(fill, style.text, 0.4f);
        } else if (input_is_held(id)) {
                fill = mix(fill, text, 0.15f);
        }
        draw_rect(r, r.h / 2, fill);
        text_center(text_width(FONT_BUTTON, label) > r.w - dp(12) ? FONT_LABEL :
                                                                    FONT_BUTTON,
                    r, text, label, true);
        return clicked;
}

static bool segment(int id, struct rect r, const char *label, bool selected)
{
        bool clicked = input_clicked(id, r);

        if (selected)
                draw_rect(r, r.h / 2, style.accent);
        text_center(FONT_LABEL, r, selected ? style.on_accent : style.muted,
                    label, selected);
        return clicked;
}

int segmented(struct rect r, int first_id, const char *const *labels, int n,
              int selected)
{
        int i, clicked = selected;

        draw_rect(r, r.h / 2, style.key);
        for (i = 0; i < n; ++i)
                if (segment(first_id + i, column(r, i, n, 0), labels[i],
                            i == selected))
                        clicked = i;
        return clicked;
}

struct rect column(struct rect r, int i, int n, float gap)
{
        float w = (r.w - gap * (float)(n - 1)) / (float)n;
        struct rect o = { r.x + (w + gap) * (float)i, r.y, w, r.h };

        return o;
}
