/* SPDX-License-Identifier: GPL-3.0-only */
/* Appears when a check ends without access, to choose root or Shizuku. */
#include <math.h>

#include "settings.h"
#include "strings.h"
#include "ui/pages.h"

#define WIDTH 440
#define TITLE_HEIGHT 34
#define GAP 10

static bool open, answered;
static bool shizuku; /* the selected option */

static void close_dialog(void)
{
        answered = true;
        open = false;
}

/* once for each check that failed */
static void update(const struct task_status *status)
{
        if (!status->no_access) {
                open = answered = false;
        } else if (!open && !answered) {
                open = true;
                shizuku = settings_access_mode() == ACCESS_MODE_SHIZUKU ||
                          status->message.string_id ==
                                  R_string_error_shizuku_denied;
        }
}

static void contents(VulkUI *ui, VulkUIRect r, const char *reason)
{
        const char *root_about = strings_get(R_string_access_root_about);
        const char *shizuku_about = strings_get(R_string_access_shizuku_about);
        VulkUIColumn c = { r.x, r.y, r.w, vulkui_dp(ui, GAP) };
        VulkUIRect row;

        vulkui_text_fit(ui, VULKUI_FONT_BUTTON, r.x, r.y + vulkui_dp(ui, 17),
                        r.w, vulkui_theme(ui)->on_surface,
                        strings_get(R_string_access_dialog_title), true);
        c.y += vulkui_dp(ui, TITLE_HEIGHT);
        row = vulkui_next(&c, vulkui_paragraph_height(ui, VULKUI_FONT_LABEL,
                                                      r.w, reason));
        vulkui_paragraph(ui, VULKUI_FONT_LABEL, row.x, row.y, row.w,
                         vulkui_theme(ui)->on_surface_variant, reason);
        if (vulkui_option(
                    ui, ID_ACCESS_DIALOG,
                    vulkui_next(&c, vulkui_option_height(ui, r.w, root_about)),
                    strings_get(R_string_access_root), root_about, !shizuku,
                    true))
                shizuku = false;
        if (vulkui_option(ui, ID_ACCESS_DIALOG + 1,
                          vulkui_next(&c, vulkui_option_height(ui, r.w,
                                                               shizuku_about)),
                          strings_get(R_string_access_shizuku), shizuku_about,
                          shizuku, true))
                shizuku = true;

        row = vulkui_next(&c, vulkui_dp(ui, VULKUI_BUTTON_HEIGHT));
        if (vulkui_button(ui, ID_SHEET_CANCEL,
                          vulkui_split(row, 0, 2, vulkui_dp(ui, GAP)),
                          strings_get(R_string_not_now), VULKUI_NORMAL, true))
                close_dialog();
        if (vulkui_button(ui, ID_SHEET_OK,
                          vulkui_split(row, 1, 2, vulkui_dp(ui, GAP)),
                          strings_get(R_string_activate), VULKUI_PRIMARY,
                          true)) {
                close_dialog();
                settings_choose_access(shizuku ? ACCESS_MODE_SHIZUKU :
                                                 ACCESS_MODE_ROOT);
        }
}

void access_dialog(VulkUI *ui, const struct task_status *status)
{
        const char *reason = strings_get(status->message.string_id);
        VulkUIRect r;
        float w, h;

        update(status);
        if (!open)
                return;

        /* the width of the contents: see VULKUI_DIALOG */
        w = fminf(vulkui_current_frame(ui)->width - vulkui_dp(ui, 48),
                  vulkui_dp(ui, WIDTH)) -
            vulkui_dp(ui, 48);
        h = vulkui_dp(ui, TITLE_HEIGHT + 3 * GAP + VULKUI_BUTTON_HEIGHT) +
            vulkui_paragraph_height(ui, VULKUI_FONT_LABEL, w, reason) +
            vulkui_option_height(ui, w,
                                 strings_get(R_string_access_root_about)) +
            vulkui_option_height(ui, w,
                                 strings_get(R_string_access_shizuku_about));
        if (!vulkui_modal_begin(ui, ID_MODAL, VULKUI_DIALOG,
                                vulkui_dp(ui, WIDTH), h, &r)) {
                close_dialog();
                return;
        }
        contents(ui, r, reason);
        vulkui_modal_end(ui);
}
