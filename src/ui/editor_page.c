/* The page with the seed color and the palette. */
#include <math.h>
#include <stdio.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

static const uint32_t presets[] = { 0xFF4081, 0xF44336, 0xFF9800, 0xFFC107,
                                    0x4CAF50, 0x009688, 0x2196F3, 0x673AB7 };
#define PRESET_COUNT ((int)(sizeof presets / sizeof *presets))

#define CARD_RADIUS 26
#define PADDING 16
#define ROW_LABEL_HEIGHT 22
#define SWATCH_HEIGHT 32
#define SWATCH_GAP 2

static struct vkui_color_picker seed_picker;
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

static void preset_row(struct vkui *ui, struct vkui_rect r)
{
        int i;

        for (i = 0; i < PRESET_COUNT; ++i) {
                struct vkui_rect c = vkui_split(r, i, PRESET_COUNT, 0);
                float x = c.x + c.w / 2, y = c.y + c.h / 2;
                float radius = fminf(c.w / 2 - vkui_dp(ui, 4), vkui_dp(ui, 16));

                if (vkui_clicked(ui, ID_PRESET + (vkui_id)i, c))
                        editor_set_seed(presets[i]);
                vkui_draw_circle(ui, x, y, radius, vkui_rgb(presets[i]));
                if (editor_theme()->seed == presets[i])
                        vkui_draw_ring(ui, x, y, radius + vkui_dp(ui, 4),
                                       vkui_dp(ui, 2), vkui_theme(ui)->text);
        }
}

static float seed_card(struct vkui *ui, float x, float y, float w)
{
        float pad = vkui_dp(ui, PADDING),
              picker = vkui_dp(ui, VKUI_COLOR_PICKER_HEIGHT);
        struct vkui_rect card = { x, y, w,
                                  pad + picker + vkui_dp(ui, 9) +
                                          vkui_dp(ui, 44) + vkui_dp(ui, 13) };
        struct vkui_rect place = { x + pad, y + pad, w - 2 * pad, picker };
        struct vkui_rect row = { x + pad, y + pad + picker + vkui_dp(ui, 9),
                                 w - 2 * pad, vkui_dp(ui, 44) };

        vkui_draw_rect(ui, card, vkui_dp(ui, CARD_RADIUS),
                       vkui_theme(ui)->surface);
        vkui_color_picker_set(&seed_picker, editor_theme()->seed);
        switch (vkui_color_picker(ui, ID_SEED_PICKER, place, &seed_picker,
                                  strings_get(R_string_type_hex))) {
        case VKUI_PICKER_CHANGED:
                editor_set_seed(seed_picker.color);
                break;
        case VKUI_PICKER_HEX:
                sheet_open_seed_hex();
                break;
        case VKUI_PICKER_IDLE:
                break;
        }
        preset_row(ui, row);
        return card.h;
}

static void swatch(struct vkui *ui, int index, struct vkui_rect r,
                   const struct theme *t, const int32_t *original)
{
        bool show_original = showing == 0;
        uint32_t color =
                (uint32_t)(show_original ? original : t->colors)[index];

        if (vkui_clicked(ui, ID_SWATCH + (vkui_id)index, r) && !show_original)
                sheet_open_color(index);
        vkui_draw_rect(ui, r, vkui_dp(ui, 6), vkui_rgb(color));
        /* white and black would vanish on the card */
        vkui_draw_outline(ui, r, vkui_dp(ui, 6), vkui_dp(ui, 0.75f),
                          vkui_with_alpha(vkui_theme(ui)->text, 0.14f));
        if (!show_original && t->edited[index]) {
                vkui_draw_circle(ui, r.x + r.w / 2, r.y + r.h / 2,
                                 vkui_dp(ui, 5), vkui_rgb(0xFFFFFF));
                vkui_draw_circle(ui, r.x + r.w / 2, r.y + r.h / 2,
                                 vkui_dp(ui, 3.5f), vkui_rgb(0x111114));
        }
}

static float swatch_rows(struct vkui *ui, float x, float y, float w,
                         const int32_t *original)
{
        const struct theme *t = editor_theme();
        float top = y;
        int row, tone;

        for (row = 0; row < PALETTE_ROWS; ++row) {
                struct vkui_rect r = { x, y + vkui_dp(ui, ROW_LABEL_HEIGHT), w,
                                       vkui_dp(ui, SWATCH_HEIGHT) };

                vkui_text(ui, VKUI_FONT_LABEL, x, y + vkui_dp(ui, 16),
                          vkui_theme(ui)->muted, palette_row_name(row), false);
                for (tone = 0; tone < PALETTE_TONES; ++tone)
                        swatch(ui, row * PALETTE_TONES + tone,
                               vkui_split(r, tone, PALETTE_TONES,
                                          vkui_dp(ui, SWATCH_GAP)),
                               t, original);
                y = r.y + r.h;
        }
        return y - top;
}

static float palette_card(struct vkui *ui, float x, float y, float w,
                          const struct task_status *status)
{
        static float height; /* from the previous frame */
        const struct theme *t = editor_theme();
        float pad = vkui_dp(ui, PADDING), iw = w - 2 * pad, top = y;
        struct vkui_rect card = { x, y, w, height };
        struct vkui_rect tabs = { x + w - pad - vkui_dp(ui, 152),
                                  y + vkui_dp(ui, 14), vkui_dp(ui, 152),
                                  vkui_dp(ui, 34) };
        char title[THEME_NAME_SIZE + 4];
        const char *options[] = { strings_get(R_string_palette_original),
                                  strings_get(R_string_palette_new) };
        const char *hint = strings_get(
                status->access == ACCESS_SHELL ? R_string_palette_shizuku :
                status->has_original           ? R_string_palette_hint :
                                                 R_string_palette_approximate);

        x += pad;
        vkui_draw_rect(ui, card, vkui_dp(ui, CARD_RADIUS),
                       vkui_theme(ui)->surface);
        snprintf(title, sizeof title, "%s%s",
                 t->id ? t->name : strings_get(R_string_palette),
                 t->id && editor_is_modified() ? " *" : "");
        vkui_text_fit(ui, VKUI_FONT_BUTTON, x, y + vkui_dp(ui, 37),
                      iw - tabs.w - vkui_dp(ui, 10), vkui_theme(ui)->text,
                      title, true);
        showing = vkui_segmented(ui, ID_SHOW, tabs, options, 2, showing);
        y += vkui_dp(ui, 56);

        y += vkui_paragraph(ui, VKUI_FONT_LABEL, x, y, iw,
                            vkui_theme(ui)->muted, hint) +
             vkui_dp(ui, 4);
        y += swatch_rows(ui, x, y, iw, status->original) + vkui_dp(ui, 16);

        {
                struct vkui_rect row = { x, y, iw, vkui_dp(ui, 44) };

                if (vkui_button(ui, ID_CLEAR_EDITS,
                                vkui_split(row, 0, 2, vkui_dp(ui, 10)),
                                strings_get(R_string_clear_edits), VKUI_NORMAL,
                                editor_edit_count() > 0))
                        editor_reset_all();
                if (vkui_button(ui, ID_SAVE_THEME,
                                vkui_split(row, 1, 2, vkui_dp(ui, 10)),
                                strings_get(R_string_save_theme), VKUI_NORMAL,
                                true))
                        sheet_open_save();
                y += row.h + pad;
        }
        height = y - top;
        return height;
}

float editor_page(struct vkui *ui, float x, float y, float w,
                  const struct task_status *status)
{
        float top = y;

        y += seed_card(ui, x, y, w) + vkui_dp(ui, 12);
        y += palette_card(ui, x, y, w, status);
        return y - top;
}
