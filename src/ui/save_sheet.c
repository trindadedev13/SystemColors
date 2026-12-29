/* SPDX-License-Identifier: GPL-3.0-only */
/* Asks for a name and saves the palette as a theme. */
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/pages.h"

#define GAP 12

static char name[THEME_NAME_SIZE];
static bool failed;
static bool opening; /* the keyboard comes with the sheet */

void sheet_open_save(void)
{
        const struct theme *t = editor_theme();
        int last = theme_store_count() > 0 ? theme_store_get(0)->id : 0;

        failed = false;
        opening = true;
        if (t->id)
                strcpy(name, t->name);
        else
                strings_format(name, sizeof name, R_string_theme_default_name,
                               last + 1);
        sheet_show(SHEET_SAVE);
}

float save_sheet_height(VulkUI *ui)
{
        return vulkui_dp(ui,
                         VULKUI_TEXT_FIELD_HEIGHT + GAP + VULKUI_BUTTON_HEIGHT);
}

static void save(int id)
{
        if (editor_save(id, name))
                sheet_show(SHEET_NONE);
        else
                failed = true;
}

void save_sheet(VulkUI *ui, VulkUIRect r)
{
        VulkUIColumn c = { r.x, r.y, r.w, vulkui_dp(ui, GAP) };
        VulkUIRect field =
                vulkui_next(&c, vulkui_dp(ui, VULKUI_TEXT_FIELD_HEIGHT));
        VulkUIRect row = vulkui_next(&c, vulkui_dp(ui, VULKUI_BUTTON_HEIGHT));
        int id = editor_theme()->id, n = id ? 3 : 2;
        bool valid;

        if (opening)
                vulkui_focus(ui, ID_THEME_NAME);
        opening = false;
        if (vulkui_text_field(
                    ui, ID_THEME_NAME, field, name, sizeof name,
                    &(VulkUITextField){
                            .label = strings_get(
                                    failed ? R_string_themes_save_failed :
                                             R_string_theme_name),
                            .error = failed }))
                failed = false;

        valid = name[strspn(name, " ")] != '\0';
        if (vulkui_button(ui, ID_SHEET_CANCEL,
                          vulkui_split(row, 0, n, vulkui_dp(ui, 8)),
                          strings_get(R_string_cancel), VULKUI_NORMAL, true))
                sheet_back();
        if (id &&
            vulkui_button(ui, ID_SHEET_EXTRA,
                          vulkui_split(row, 1, n, vulkui_dp(ui, 8)),
                          strings_get(R_string_update), VULKUI_NORMAL, valid)) {
                save(id);
                return;
        }
        if (vulkui_button(ui, ID_SHEET_OK,
                          vulkui_split(row, n - 1, n, vulkui_dp(ui, 8)),
                          strings_get(id ? R_string_save_new : R_string_save),
                          VULKUI_PRIMARY, valid))
                save(0);
}
