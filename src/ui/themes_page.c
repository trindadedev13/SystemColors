/* SPDX-License-Identifier: GPL-3.0-only */
/* The list of saved themes. */
#include "strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/pages.h"

#define PREVIEW_ROWS 3 /* only the accents */
#define CARD_HEIGHT (46 + 54 + 12 + 44 + 16)

static int confirm_delete; /* theme id, or 0 */

void themes_page_reset(void)
{
        confirm_delete = 0;
}

static void preview(VulkUI *ui, VulkUIRect r, const struct theme *t)
{
        float h = r.h / PREVIEW_ROWS;
        int row, tone;

        for (row = 0; row < PREVIEW_ROWS; ++row) {
                VulkUIRect line = { r.x, r.y + h * (float)row, r.w,
                                    h - vulkui_dp(ui, 2) };

                for (tone = 0; tone < PALETTE_TONES; ++tone)
                        vulkui_draw_rect(
                                ui,
                                vulkui_split(line, tone, PALETTE_TONES,
                                             vulkui_dp(ui, 2)),
                                vulkui_dp(ui, 4),
                                vulkui_rgb(
                                        (uint32_t)t->colors[row * PALETTE_TONES +
                                                            tone]));
        }
}

/* returns true if the theme was deleted, and the list moved */
static bool theme_card(VulkUI *ui, VulkUIRect r, int index, bool *opened)
{
        const struct theme *t = theme_store_get(index);
        float pad = vulkui_dp(ui, 16);
        VulkUIRect colors = { r.x + pad, r.y + vulkui_dp(ui, 46), r.w - 2 * pad,
                              vulkui_dp(ui, 54) };
        VulkUIRect row = { colors.x, r.y + r.h - pad - vulkui_dp(ui, 44),
                           colors.w, vulkui_dp(ui, 44) };
        bool confirming = confirm_delete == t->id;

        vulkui_draw_rect(ui, r, vulkui_dp(ui, 26),
                         vulkui_theme(ui)->surface_container);
        if (editor_theme()->id == t->id)
                vulkui_draw_outline(ui, r, vulkui_dp(ui, 26), vulkui_dp(ui, 2),
                                    vulkui_theme(ui)->primary);
        vulkui_text_fit(ui, VULKUI_FONT_BUTTON, colors.x,
                        r.y + vulkui_dp(ui, 32), colors.w,
                        vulkui_theme(ui)->on_surface, t->name, true);
        preview(ui, colors, t);

        if (vulkui_button(ui, ID_THEME_OPEN + (VulkUIID)index,
                          vulkui_split(row, 1, 2, vulkui_dp(ui, 10)),
                          strings_get(R_string_open), VULKUI_PRIMARY, true)) {
                editor_open(t);
                *opened = true;
        }
        if (vulkui_button(ui, ID_THEME_DELETE + (VulkUIID)index,
                          vulkui_split(row, 0, 2, vulkui_dp(ui, 10)),
                          strings_get(confirming ? R_string_delete_confirm :
                                                   R_string_delete),
                          confirming ? VULKUI_DANGER : VULKUI_NORMAL, true)) {
                int id = t->id;

                if (!confirming) {
                        confirm_delete = id;
                } else if (theme_store_delete(id)) {
                        editor_forget(id);
                        confirm_delete = 0;
                        return true;
                }
        }
        return false;
}

float themes_page(VulkUI *ui, float x, float y, float w, bool *opened_theme)
{
        float step = vulkui_dp(ui, CARD_HEIGHT + 12);
        int i, n = theme_store_count();

        *opened_theme = false;
        if (n == 0) {
                const char *s = strings_get(R_string_themes_empty);
                VulkUIRect card = { x, y, w,
                                    vulkui_paragraph_height(
                                            ui, VULKUI_FONT_BODY,
                                            w - vulkui_dp(ui, 40), s) +
                                            vulkui_dp(ui, 40) };

                vulkui_draw_rect(ui, card, vulkui_dp(ui, 26),
                                 vulkui_theme(ui)->surface_container);
                vulkui_paragraph(ui, VULKUI_FONT_BODY, x + vulkui_dp(ui, 20),
                                 y + vulkui_dp(ui, 18), w - vulkui_dp(ui, 40),
                                 vulkui_theme(ui)->on_surface_variant, s);
                return card.h;
        }
        for (i = 0; i < n; ++i) {
                VulkUIRect r = { x, y + step * (float)i, w,
                                 vulkui_dp(ui, CARD_HEIGHT) };

                if (theme_card(ui, r, i, opened_theme))
                        break; /* the next frame draws the new list */
        }
        return step * (float)n;
}
