/* SPDX-License-Identifier: GPL-3.0-only */
/* Asks for a name and saves the palette as a theme. */
#include <math.h>
#include <string.h>
#include <vulkui/adaptive.h>

#include "strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/pages.h"

#define WIDTH 440
#define TITLE_GAP 16
#define FIELD_GAP 24
#define BUTTON_GAP 8
#define BUTTON_HEIGHT 48 /* with the space around it */

struct action {
        enum widget_id id;
        const char *label;
};

static char name[THEME_NAME_SIZE];
static bool open, failed;
static bool opening; /* the keyboard comes with the dialog */

void save_dialog_open(void)
{
        const struct theme *t = editor_theme();
        int last = theme_store_count() > 0 ? theme_store_get(0)->id : 0;

        failed = false;
        open = opening = true;
        if (t->id)
                strcpy(name, t->name);
        else
                strings_format(name, sizeof name, R_string_theme_default_name,
                               last + 1);
}

static void save(int id)
{
        if (editor_save(id, name))
                open = false;
        else
                failed = true;
}

/* From the most important one, which goes on the right. A saved theme can be
 * updated too. */
static int get_actions(struct action actions[3])
{
        int n = 0;

        if (editor_theme()->id) {
                actions[n++] =
                        (struct action){ ID_SHEET_OK,
                                         strings_get(R_string_save_new) };
                actions[n++] = (struct action){ ID_SHEET_EXTRA,
                                                strings_get(R_string_update) };
        } else {
                actions[n++] = (struct action){ ID_SHEET_OK,
                                                strings_get(R_string_save) };
        }
        actions[n++] = (struct action){ ID_SHEET_CANCEL,
                                        strings_get(R_string_cancel) };
        return n;
}

/* Puts them from the right to the left, in more lines if they do not fit in one.
 * Returns how many lines. */
static int place_buttons(VulkUI *ui, const struct action *actions, int n,
                         float w, VulkUIRect places[3])
{
        const float h = m3_button_height(ui, M3_SMALL);
        const float line = vulkui_dp(ui, BUTTON_HEIGHT);
        const M3Button o = { .style = M3_TEXT };
        float right = w;
        int i, lines = 1;

        for (i = 0; i < n; ++i) {
                float width = m3_button_width(ui, actions[i].label, &o);

                if (right < w && width > right) {
                        right = w;
                        ++lines;
                }
                places[i].x = right - width;
                places[i].y = (float)(lines - 1) * line + (line - h) / 2;
                places[i].w = width;
                places[i].h = h;
                right -= width + vulkui_dp(ui, BUTTON_GAP);
        }
        return lines;
}

/* returns the id of the one that was clicked, or 0 */
static int buttons(VulkUI *ui, float x, float y, const struct action *actions,
                   const VulkUIRect *places, int n)
{
        const bool valid = name[strspn(name, " ")] != '\0';
        int i, clicked = 0;

        for (i = 0; i < n; ++i) {
                VulkUIRect r = places[i];
                M3Button o = { .style = M3_TEXT,
                               .disabled = !valid &&
                                           actions[i].id != ID_SHEET_CANCEL };

                r.x += x;
                r.y += y;
                if (m3_button(ui, actions[i].id, r, actions[i].label, &o))
                        clicked = (int)actions[i].id;
        }
        return clicked;
}

bool save_dialog(VulkUI *ui)
{
        const M3TextField o = {
                .outlined = true,
                .label = strings_get(R_string_theme_name),
                .supporting = failed ?
                                      strings_get(R_string_themes_save_failed) :
                                      NULL,
                .error = failed
        };
        struct action actions[3];
        VulkUIRect places[3], r, line;
        float w, title, field, h;
        int n, lines;

        if (!open)
                return false;

        /* the width of the contents: see VULKUI_DIALOG */
        w = fminf(vulkui_current_frame(ui)->width - vulkui_dp(ui, 96),
                  vulkui_dp(ui, WIDTH));
        n = get_actions(actions);
        lines = place_buttons(ui, actions, n, w, places);
        title = vulkui_line_height(ui, VULKUI_HEADLINE_SMALL);
        field = m3_text_field_height(ui, w, &o);
        h = title + vulkui_dp(ui, TITLE_GAP) + field +
            vulkui_dp(ui, FIELD_GAP) +
            (float)lines * vulkui_dp(ui, BUTTON_HEIGHT);
        if (!vulkui_modal_begin(ui, ID_MODAL, VULKUI_DIALOG, w, h, &r)) {
                open = false;
                return true;
        }

        line = (VulkUIRect){ r.x, r.y, r.w, title };
        vulkui_label(ui, VULKUI_HEADLINE_SMALL, line, VULKUI_LEFT,
                     vulkui_theme(ui)->on_surface,
                     strings_get(R_string_save_theme), false);
        line.y += title + vulkui_dp(ui, TITLE_GAP);
        line.h = field;
        if (opening)
                vulkui_focus(ui, ID_THEME_NAME);
        opening = false;
        if (m3_text_field(ui, ID_THEME_NAME, line, name, sizeof name, &o))
                failed = false;
        line.y += field + vulkui_dp(ui, FIELD_GAP);
        switch (buttons(ui, line.x, line.y, actions, places, n)) {
        case ID_SHEET_OK:
                save(0);
                break;
        case ID_SHEET_EXTRA:
                save(editor_theme()->id);
                break;
        case ID_SHEET_CANCEL:
                open = false;
                break;
        }
        vulkui_modal_end(ui);
        return true;
}
