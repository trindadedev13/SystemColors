/* Asks for a name and saves the palette as a theme. */
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/pages.h"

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

float save_sheet_height(struct vkui *ui)
{
        return vkui_dp(ui, 26 + FIELD_HEIGHT + 12) + vkui_keyboard_height(ui) +
               vkui_dp(ui, 12 + VKUI_BUTTON_HEIGHT);
}

static void save(int id)
{
        if (editor_save(id, name))
                sheet_show(SHEET_NONE);
        else
                failed = true;
}

void save_sheet(struct vkui *ui, struct vkui_rect r)
{
        struct vkui_rect field = { r.x, r.y + vkui_dp(ui, 26), r.w,
                                   vkui_dp(ui, FIELD_HEIGHT) };
        struct vkui_rect keys = { r.x, field.y + field.h + vkui_dp(ui, 12), r.w,
                                  vkui_keyboard_height(ui) };
        struct vkui_rect row = { r.x, keys.y + keys.h + vkui_dp(ui, 12), r.w,
                                 vkui_dp(ui, VKUI_BUTTON_HEIGHT) };
        int id = editor_theme()->id, n = id ? 3 : 2;
        bool valid;

        vkui_text(ui, VKUI_FONT_LABEL, r.x, r.y + vkui_dp(ui, 14),
                  failed ? vkui_theme(ui)->error : vkui_theme(ui)->muted,
                  strings_get(failed ? R_string_themes_save_failed :
                                       R_string_theme_name),
                  false);
        vkui_text_field(ui, field, name);
        vkui_keyboard(ui, ID_KEYBOARD, keys, name, sizeof name,
                      strings_get(R_string_space), strings_get(R_string_erase));

        valid = name[strspn(name, " ")] != '\0';
        if (vkui_button(ui, ID_SHEET_CANCEL,
                        vkui_split(row, 0, n, vkui_dp(ui, 8)),
                        strings_get(R_string_cancel), VKUI_NORMAL, true))
                sheet_back();
        if (id &&
            vkui_button(ui, ID_SHEET_EXTRA,
                        vkui_split(row, 1, n, vkui_dp(ui, 8)),
                        strings_get(R_string_update), VKUI_NORMAL, valid)) {
                save(id);
                return;
        }
        if (vkui_button(ui, ID_SHEET_OK,
                        vkui_split(row, n - 1, n, vkui_dp(ui, 8)),
                        strings_get(id ? R_string_save_new : R_string_save),
                        VKUI_PRIMARY, valid))
                save(0);
}
