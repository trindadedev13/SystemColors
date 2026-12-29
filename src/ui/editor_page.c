/* The page with the seed color and the palette. */
#include <stdio.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/color_picker.h"
#include "ui/pages.h"
#include "ui/widgets.h"

static const uint32_t presets[] = { 0xFF4081, 0xF44336, 0xFF9800, 0xFFC107,
                                    0x4CAF50, 0x009688, 0x2196F3, 0x673AB7 };
#define PRESET_COUNT ((int)(sizeof presets / sizeof *presets))

#define CARD_RADIUS 26
#define PADDING 16
#define ROW_LABEL_HEIGHT 22
#define SWATCH_HEIGHT 32
#define SWATCH_GAP 2

static struct color_picker seed_picker;
static int showing = 1; /* 0: the original palette, 1: the new one */

const char *palette_row_name(int row)
{
        static const int names[PALETTE_ROWS] = {
                R_string_accent_1, R_string_accent_2, R_string_accent_3,
                R_string_neutral_1, R_string_neutral_2
        };

        return strings_get(names[row]);
}

int palette_tone_name(int tone)
{
        static const int names[PALETTE_TONES] = { 0,   10,  50,  100, 200,
                                                  300, 400, 500, 600, 700,
                                                  800, 900, 1000 };

        return names[tone];
}

static void preset_row(struct rect r)
{
        int i;

        for (i = 0; i < PRESET_COUNT; ++i) {
                struct rect c = column(r, i, PRESET_COUNT, 0);
                float x = c.x + c.w / 2, y = c.y + c.h / 2;
                float radius = clampf(c.w / 2 - dp(4), 0, dp(16));

                if (input_clicked(ID_PRESET + i, c))
                        editor_set_seed(presets[i]);
                draw_circle(x, y, radius, rgb(presets[i]));
                if (editor_theme()->seed == presets[i])
                        draw_ring(x, y, radius + dp(4), dp(2), style.text);
        }
}

static float seed_card(float x, float y, float w)
{
        float pad = dp(PADDING), picker = dp(COLOR_PICKER_HEIGHT);
        struct rect card = { x, y, w, pad + picker + dp(9) + dp(44) + dp(13) };
        struct rect row = { x + pad, y + pad + picker + dp(9), w - 2 * pad,
                            dp(44) };

        draw_rect(card, dp(CARD_RADIUS), style.card);
        color_picker_set(&seed_picker, editor_theme()->seed);
        switch (color_picker(&seed_picker, ID_SEED_PICKER, x + pad, y + pad,
                             w - 2 * pad)) {
        case PICKER_CHANGED:
                editor_set_seed(seed_picker.color);
                break;
        case PICKER_TYPE_HEX:
                sheet_open_seed_hex();
                break;
        case PICKER_IDLE:
                break;
        }
        preset_row(row);
        return card.h;
}

static void swatch(int index, struct rect r, const struct theme *t,
                   const int32_t *original)
{
        bool show_original = showing == 0;
        uint32_t color =
                (uint32_t)(show_original ? original : t->colors)[index];

        if (input_clicked(ID_SWATCH + index, r) && !show_original)
                sheet_open_color(index);
        draw_rect(r, dp(6), rgb(color));
        /* white and black would vanish on the card */
        draw_outline(r, dp(6), dp(0.75f), with_alpha(style.text, 0.14f));
        if (!show_original && t->edited[index]) {
                draw_circle(r.x + r.w / 2, r.y + r.h / 2, dp(5), rgb(0xFFFFFF));
                draw_circle(r.x + r.w / 2, r.y + r.h / 2, dp(3.5f),
                            rgb(0x111114));
        }
}

static float swatch_rows(float x, float y, float w, const int32_t *original)
{
        const struct theme *t = editor_theme();
        float top = y;
        int row, tone;

        for (row = 0; row < PALETTE_ROWS; ++row) {
                struct rect r = { x, y + dp(ROW_LABEL_HEIGHT), w,
                                  dp(SWATCH_HEIGHT) };

                text_draw(FONT_LABEL, x, y + dp(16), style.muted,
                          palette_row_name(row), false);
                for (tone = 0; tone < PALETTE_TONES; ++tone)
                        swatch(row * PALETTE_TONES + tone,
                               column(r, tone, PALETTE_TONES, dp(SWATCH_GAP)),
                               t, original);
                y = r.y + r.h;
        }
        return y - top;
}

static float palette_card(float x, float y, float w,
                          const struct task_status *status)
{
        static float height; /* from the previous frame */
        const struct theme *t = editor_theme();
        float pad = dp(PADDING), iw = w - 2 * pad, top = y;
        struct rect card = { x, y, w, height };
        struct rect tabs = { x + w - pad - dp(152), y + dp(14), dp(152),
                             dp(34) };
        char title[THEME_NAME_SIZE + 4];
        const char *options[] = { strings_get(R_string_palette_original),
                                  strings_get(R_string_palette_new) };
        const char *hint = strings_get(
                status->access == ACCESS_SHELL ? R_string_palette_shizuku :
                status->has_original           ? R_string_palette_hint :
                                                 R_string_palette_approximate);

        x += pad;
        draw_rect(card, dp(CARD_RADIUS), style.card);
        snprintf(title, sizeof title, "%s%s",
                 t->id ? t->name : strings_get(R_string_palette),
                 t->id && editor_is_modified() ? " *" : "");
        text_draw_fit(FONT_BUTTON, x, y + dp(37), iw - tabs.w - dp(10),
                      style.text, title, true);
        showing = segmented(tabs, ID_SHOW, options, 2, showing);
        y += dp(56);

        y += text_paragraph(FONT_LABEL, x, y, iw, style.muted, hint) + dp(4);
        y += swatch_rows(x, y, iw, status->original) + dp(16);

        {
                struct rect row = { x, y, iw, dp(44) };

                if (button(ID_CLEAR_EDITS, column(row, 0, 2, dp(10)),
                           strings_get(R_string_clear_edits), BUTTON_NORMAL,
                           editor_edit_count() > 0))
                        editor_reset_all();
                if (button(ID_SAVE_THEME, column(row, 1, 2, dp(10)),
                           strings_get(R_string_save_theme), BUTTON_NORMAL,
                           true))
                        sheet_open_save();
                y += row.h + pad;
        }
        height = y - top;
        return height;
}

float editor_page(float x, float y, float w, const struct task_status *status)
{
        float top = y;

        y += seed_card(x, y, w) + dp(12);
        y += palette_card(x, y, w, status);
        return y - top;
}
