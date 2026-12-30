/* SPDX-License-Identifier: GPL-3.0-only */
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

static VulkUIColorPicker seed_picker;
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

static void preset_row(VulkUI *ui, VulkUIRect r)
{
        int i;

        for (i = 0; i < PRESET_COUNT; ++i) {
                VulkUIRect c = vulkui_split(r, i, PRESET_COUNT, 0);
                float x = c.x + c.w / 2, y = c.y + c.h / 2;
                float radius =
                        fminf(c.w / 2 - vulkui_dp(ui, 4), vulkui_dp(ui, 16));

                if (vulkui_clicked(ui, ID_PRESET + (VulkUIID)i, c))
                        editor_set_seed(presets[i]);
                vulkui_draw_circle(ui, x, y, radius, vulkui_rgb(presets[i]));
                if (editor_theme()->seed == presets[i])
                        vulkui_draw_ring(ui, x, y, radius + vulkui_dp(ui, 4),
                                         vulkui_dp(ui, 2),
                                         vulkui_theme(ui)->on_surface);
        }
}

static float seed_card(VulkUI *ui, float x, float y, float w)
{
        float pad = vulkui_dp(ui, PADDING),
              picker = vulkui_dp(ui, VULKUI_COLOR_PICKER_HEIGHT);
        VulkUIRect card = { x, y, w,
                            pad + picker + vulkui_dp(ui, 9) +
                                    vulkui_dp(ui, 44) + vulkui_dp(ui, 13) };
        VulkUIRect place = { x + pad, y + pad, w - 2 * pad, picker };
        VulkUIRect row = { x + pad, y + pad + picker + vulkui_dp(ui, 9),
                           w - 2 * pad, vulkui_dp(ui, 44) };

        vulkui_draw_rect(ui, card, vulkui_dp(ui, CARD_RADIUS),
                         vulkui_theme(ui)->surface_container);
        vulkui_color_picker_set(&seed_picker, editor_theme()->seed);
        if (vulkui_color_picker(ui, ID_SEED_PICKER, place, &seed_picker))
                editor_set_seed(seed_picker.color);
        preset_row(ui, row);
        return card.h;
}

static void swatch(VulkUI *ui, int index, VulkUIRect r, const struct theme *t,
                   const int32_t *original)
{
        bool show_original = showing == 0;
        uint32_t color =
                (uint32_t)(show_original ? original : t->colors)[index];

        if (vulkui_clicked(ui, ID_SWATCH + (VulkUIID)index, r) &&
            !show_original)
                sheet_open_color(index);
        vulkui_draw_rect(ui, r, vulkui_dp(ui, 6), vulkui_rgb(color));
        /* white and black would vanish on the card */
        vulkui_draw_outline(ui, r, vulkui_dp(ui, 6), vulkui_dp(ui, 0.75f),
                            vulkui_with_alpha(vulkui_theme(ui)->on_surface,
                                              0.14f));
        if (!show_original && t->edited[index]) {
                vulkui_draw_circle(ui, r.x + r.w / 2, r.y + r.h / 2,
                                   vulkui_dp(ui, 5), vulkui_rgb(0xFFFFFF));
                vulkui_draw_circle(ui, r.x + r.w / 2, r.y + r.h / 2,
                                   vulkui_dp(ui, 3.5f), vulkui_rgb(0x111114));
        }
}

static float swatch_rows(VulkUI *ui, float x, float y, float w,
                         const int32_t *original)
{
        const struct theme *t = editor_theme();
        float top = y;
        int row, tone;

        for (row = 0; row < PALETTE_ROWS; ++row) {
                VulkUIRect r = { x, y + vulkui_dp(ui, ROW_LABEL_HEIGHT), w,
                                 vulkui_dp(ui, SWATCH_HEIGHT) };

                vulkui_text(ui, VULKUI_FONT_LABEL, x, y + vulkui_dp(ui, 16),
                            vulkui_theme(ui)->on_surface_variant,
                            palette_row_name(row), false);
                for (tone = 0; tone < PALETTE_TONES; ++tone)
                        swatch(ui, row * PALETTE_TONES + tone,
                               vulkui_split(r, tone, PALETTE_TONES,
                                            vulkui_dp(ui, SWATCH_GAP)),
                               t, original);
                y = r.y + r.h;
        }
        return y - top;
}

/* the original palette does not come with that information */
static bool has_no_color(const int32_t *colors)
{
        int i;

        for (i = 0; i < PALETTE_TONES; ++i) {
                const uint32_t c = (uint32_t)colors[i];

                if ((c & 0xff) != (c >> 8 & 0xff) ||
                    (c & 0xff) != (c >> 16 & 0xff))
                        return false;
        }
        return true;
}

static float palette_card(VulkUI *ui, float x, float y, float w,
                          const struct task_status *status)
{
        static float height; /* from the previous frame */
        const struct theme *t = editor_theme();
        float pad = vulkui_dp(ui, PADDING), iw = w - 2 * pad, top = y;
        VulkUIRect card = { x, y, w, height };
        VulkUIRect tabs = { x + w - pad - vulkui_dp(ui, 152),
                            y + vulkui_dp(ui, 14), vulkui_dp(ui, 152),
                            vulkui_dp(ui, 34) };
        char title[THEME_NAME_SIZE + 4];
        const char *options[] = { strings_get(R_string_palette_original),
                                  strings_get(R_string_palette_new) };
        const char *hint = strings_get(
                status->access == ACCESS_SHELL ?
                        R_string_palette_shizuku :
                        /* the new one goes out exactly as it is drawn */
                        status->has_original ||
                                (status->access == ACCESS_ROOT && showing) ?
                        R_string_palette_hint :
                        R_string_palette_approximate);

        x += pad;
        vulkui_draw_rect(ui, card, vulkui_dp(ui, CARD_RADIUS),
                         vulkui_theme(ui)->surface_container);
        snprintf(title, sizeof title, "%s%s",
                 t->id ? t->name : strings_get(R_string_palette),
                 t->id && editor_is_modified() ? " *" : "");
        vulkui_text_fit(ui, VULKUI_FONT_BUTTON, x, y + vulkui_dp(ui, 37),
                        iw - tabs.w - vulkui_dp(ui, 10),
                        vulkui_theme(ui)->on_surface, title, true);
        showing = vulkui_segmented(ui, ID_SHOW, tabs, options, 2, showing);
        y += vulkui_dp(ui, 56);

        y += vulkui_paragraph(ui, VULKUI_FONT_LABEL, x, y, iw,
                              vulkui_theme(ui)->on_surface_variant, hint) +
             vulkui_dp(ui, 4);
        y += swatch_rows(ui, x, y, iw, status->original) + vulkui_dp(ui, 16);

        {
                VulkUIRect row = { x, y, iw, vulkui_dp(ui, 44) };

                if (vulkui_button(ui, ID_CLEAR_EDITS,
                                  vulkui_split(row, 0, 2, vulkui_dp(ui, 10)),
                                  strings_get(R_string_clear_edits),
                                  VULKUI_NORMAL, editor_edit_count() > 0))
                        editor_reset_all();
                if (vulkui_button(ui, ID_SAVE_THEME,
                                  vulkui_split(row, 1, 2, vulkui_dp(ui, 10)),
                                  strings_get(R_string_save_theme),
                                  VULKUI_NORMAL, true))
                        save_dialog_open();
                y += row.h + pad;
        }
        height = y - top;
        return height;
}

float editor_page(VulkUI *ui, float x, float y, float w,
                  const struct task_status *status)
{
        float top = y;

        y += seed_card(ui, x, y, w) + vulkui_dp(ui, 12);
        if (status->one_ui)
                y += panel_card(ui, x, y, w,
                                showing ? editor_theme()->colors :
                                          status->original,
                                showing ? editor_is_gray() :
                                          has_no_color(status->original),
                                status->access) +
                     vulkui_dp(ui, 12);
        y += palette_card(ui, x, y, w, status);
        return y - top;
}
