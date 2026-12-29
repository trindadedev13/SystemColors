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

static void preview(struct vkui *ui, struct vkui_rect r, const struct theme *t)
{
        float h = r.h / PREVIEW_ROWS;
        int row, tone;

        for (row = 0; row < PREVIEW_ROWS; ++row) {
                struct vkui_rect line = { r.x, r.y + h * (float)row, r.w,
                                          h - vkui_dp(ui, 2) };

                for (tone = 0; tone < PALETTE_TONES; ++tone)
                        vkui_draw_rect(
                                ui,
                                vkui_split(line, tone, PALETTE_TONES,
                                           vkui_dp(ui, 2)),
                                vkui_dp(ui, 4),
                                vkui_rgb((uint32_t)
                                                 t->colors[row * PALETTE_TONES +
                                                           tone]));
        }
}

/* returns true if the theme was deleted, and the list moved */
static bool theme_card(struct vkui *ui, struct vkui_rect r, int index,
                       bool *opened)
{
        const struct theme *t = theme_store_get(index);
        float pad = vkui_dp(ui, 16);
        struct vkui_rect colors = { r.x + pad, r.y + vkui_dp(ui, 46),
                                    r.w - 2 * pad, vkui_dp(ui, 54) };
        struct vkui_rect row = { colors.x, r.y + r.h - pad - vkui_dp(ui, 44),
                                 colors.w, vkui_dp(ui, 44) };
        bool confirming = confirm_delete == t->id;

        vkui_draw_rect(ui, r, vkui_dp(ui, 26), vkui_theme(ui)->surface);
        if (editor_theme()->id == t->id)
                vkui_draw_outline(ui, r, vkui_dp(ui, 26), vkui_dp(ui, 2),
                                  vkui_theme(ui)->accent);
        vkui_text_fit(ui, VKUI_FONT_BUTTON, colors.x, r.y + vkui_dp(ui, 32),
                      colors.w, vkui_theme(ui)->text, t->name, true);
        preview(ui, colors, t);

        if (vkui_button(ui, ID_THEME_OPEN + (vkui_id)index,
                        vkui_split(row, 1, 2, vkui_dp(ui, 10)),
                        strings_get(R_string_open), VKUI_PRIMARY, true)) {
                editor_open(t);
                *opened = true;
        }
        if (vkui_button(ui, ID_THEME_DELETE + (vkui_id)index,
                        vkui_split(row, 0, 2, vkui_dp(ui, 10)),
                        strings_get(confirming ? R_string_delete_confirm :
                                                 R_string_delete),
                        confirming ? VKUI_DANGER : VKUI_NORMAL, true)) {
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

float themes_page(struct vkui *ui, float x, float y, float w,
                  bool *opened_theme)
{
        float step = vkui_dp(ui, CARD_HEIGHT + 12);
        int i, n = theme_store_count();

        *opened_theme = false;
        if (n == 0) {
                const char *s = strings_get(R_string_themes_empty);
                struct vkui_rect card = { x, y, w,
                                          vkui_paragraph_height(
                                                  ui, VKUI_FONT_BODY,
                                                  w - vkui_dp(ui, 40), s) +
                                                  vkui_dp(ui, 40) };

                vkui_draw_rect(ui, card, vkui_dp(ui, 26),
                               vkui_theme(ui)->surface);
                vkui_paragraph(ui, VKUI_FONT_BODY, x + vkui_dp(ui, 20),
                               y + vkui_dp(ui, 18), w - vkui_dp(ui, 40),
                               vkui_theme(ui)->muted, s);
                return card.h;
        }
        for (i = 0; i < n; ++i) {
                struct vkui_rect r = { x, y + step * (float)i, w,
                                       vkui_dp(ui, CARD_HEIGHT) };

                if (theme_card(ui, r, i, opened_theme))
                        break; /* the next frame draws the new list */
        }
        return step * (float)n;
}
