/* Asks for a name and saves the palette as a theme. */
#include <math.h>
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/keyboard.h"
#include "ui/pages.h"
#include "ui/widgets.h"

#define FIELD_HEIGHT 52

static char name[THEME_NAME_SIZE];
static bool failed;

void sheet_open_save(void)
{
        const struct theme *t = editor_theme();
        int last = theme_store_count() > 0 ? theme_store_get(0)->id : 0;

        failed = false;
        if (t->id)
                strcpy(name, t->name);
        else
                strings_format(name, sizeof name, R_string_theme_default_name,
                               last + 1);
        sheet_show(SHEET_SAVE);
}

float save_sheet_height(void)
{
        return dp(26 + FIELD_HEIGHT + 12) + keyboard_height() +
               dp(12 + BUTTON_HEIGHT);
}

static void save(int id)
{
        if (editor_save(id, name))
                sheet_show(SHEET_NONE);
        else
                failed = true;
}

void save_sheet(struct rect r)
{
        struct rect field = { r.x, r.y + dp(26), r.w, dp(FIELD_HEIGHT) };
        struct rect keys = { r.x, field.y + field.h + dp(12), r.w,
                             keyboard_height() };
        struct rect row = { r.x, keys.y + keys.h + dp(12), r.w,
                            dp(BUTTON_HEIGHT) };
        struct rect cursor = { 0, field.y + dp(14), dp(2), dp(24) };
        int id = editor_theme()->id, n = id ? 3 : 2;
        float text_w = field.w - dp(34);
        bool valid;

        text_draw(FONT_LABEL, r.x, r.y + dp(14),
                  failed ? style.error : style.muted,
                  strings_get(failed ? R_string_themes_save_failed :
                                       R_string_theme_name),
                  false);
        draw_rect(field, dp(16), style.key);
        text_draw_fit(FONT_BUTTON, field.x + dp(16), field.y + dp(32), text_w,
                      style.text, name, false);
        cursor.x =
                field.x + dp(17) + fminf(text_width(FONT_BUTTON, name), text_w);
        draw_rect(cursor, dp(1), style.accent);

        keyboard(keys, name, sizeof name);

        valid = name[strspn(name, " ")] != '\0';
        if (button(ID_SHEET_CANCEL, column(row, 0, n, dp(8)),
                   strings_get(R_string_cancel), BUTTON_NORMAL, true))
                sheet_back();
        if (id && button(ID_SHEET_EXTRA, column(row, 1, n, dp(8)),
                         strings_get(R_string_update), BUTTON_NORMAL, valid)) {
                save(id);
                return;
        }
        if (button(ID_SHEET_OK, column(row, n - 1, n, dp(8)),
                   strings_get(id ? R_string_save_new : R_string_save),
                   BUTTON_PRIMARY, valid))
                save(0);
}
