/* The list of saved themes. */
#include "strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/pages.h"
#include "ui/widgets.h"

#define PREVIEW_ROWS 3 /* only the accents */
#define CARD_HEIGHT (46 + 54 + 12 + 44 + 16)

static int confirm_delete; /* theme id, or 0 */

void themes_page_reset(void)
{
        confirm_delete = 0;
}

static void preview(struct rect r, const struct theme *t)
{
        float h = r.h / PREVIEW_ROWS;
        int row, tone;

        for (row = 0; row < PREVIEW_ROWS; ++row) {
                struct rect line = { r.x, r.y + h * (float)row, r.w,
                                     h - dp(2) };

                for (tone = 0; tone < PALETTE_TONES; ++tone)
                        draw_rect(column(line, tone, PALETTE_TONES, dp(2)),
                                  dp(4),
                                  rgb((uint32_t)t->colors[row * PALETTE_TONES +
                                                          tone]));
        }
}

/* returns true if the theme was deleted, and the list moved */
static bool theme_card(struct rect r, int index, bool *opened)
{
        const struct theme *t = theme_store_get(index);
        float pad = dp(16);
        struct rect colors = { r.x + pad, r.y + dp(46), r.w - 2 * pad, dp(54) };
        struct rect row = { colors.x, r.y + r.h - pad - dp(44), colors.w,
                            dp(44) };
        bool confirming = confirm_delete == t->id;

        draw_rect(r, dp(26), style.card);
        if (editor_theme()->id == t->id)
                draw_outline(r, dp(26), dp(2), style.accent);
        text_draw_fit(FONT_BUTTON, colors.x, r.y + dp(32), colors.w, style.text,
                      t->name, true);
        preview(colors, t);

        if (button(ID_THEME_OPEN + index, column(row, 1, 2, dp(10)),
                   strings_get(R_string_open), BUTTON_PRIMARY, true)) {
                editor_open(t);
                *opened = true;
        }
        if (button(ID_THEME_DELETE + index, column(row, 0, 2, dp(10)),
                   strings_get(confirming ? R_string_delete_confirm :
                                            R_string_delete),
                   confirming ? BUTTON_DANGER : BUTTON_NORMAL, true)) {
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

float themes_page(float x, float y, float w, bool *opened_theme)
{
        float step = dp(CARD_HEIGHT + 12);
        int i, n = theme_store_count();

        *opened_theme = false;
        if (n == 0) {
                const char *s = strings_get(R_string_themes_empty);
                struct rect card = {
                        x, y, w,
                        text_paragraph_height(FONT_BODY, w - dp(40), s) + dp(40)
                };

                draw_rect(card, dp(26), style.card);
                text_paragraph(FONT_BODY, x + dp(20), y + dp(18), w - dp(40),
                               style.muted, s);
                return card.h;
        }
        for (i = 0; i < n; ++i) {
                struct rect r = { x, y + step * (float)i, w, dp(CARD_HEIGHT) };

                if (theme_card(r, i, opened_theme))
                        break; /* the next frame draws the new list */
        }
        return step * (float)n;
}
