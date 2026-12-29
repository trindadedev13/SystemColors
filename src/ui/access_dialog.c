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

bool access_dialog_back(void)
{
        bool was_open = open;

        answered = answered || open;
        open = false;
        return was_open;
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

static void contents(struct vkui *ui, struct vkui_rect r, const char *reason)
{
        const char *root_about = strings_get(R_string_access_root_about);
        const char *shizuku_about = strings_get(R_string_access_shizuku_about);
        struct vkui_column c = { r.x, r.y, r.w, vkui_dp(ui, GAP) };
        struct vkui_rect row;

        vkui_text_fit(ui, VKUI_FONT_BUTTON, r.x, r.y + vkui_dp(ui, 17), r.w,
                      vkui_theme(ui)->text,
                      strings_get(R_string_access_dialog_title), true);
        c.y += vkui_dp(ui, TITLE_HEIGHT);
        row = vkui_next(&c, vkui_paragraph_height(ui, VKUI_FONT_LABEL, r.w,
                                                  reason));
        vkui_paragraph(ui, VKUI_FONT_LABEL, row.x, row.y, row.w,
                       vkui_theme(ui)->muted, reason);
        if (vkui_option(ui, ID_ACCESS_DIALOG,
                        vkui_next(&c, vkui_option_height(ui, r.w, root_about)),
                        strings_get(R_string_access_root), root_about, !shizuku,
                        true))
                shizuku = false;
        if (vkui_option(ui, ID_ACCESS_DIALOG + 1,
                        vkui_next(&c,
                                  vkui_option_height(ui, r.w, shizuku_about)),
                        strings_get(R_string_access_shizuku), shizuku_about,
                        shizuku, true))
                shizuku = true;

        row = vkui_next(&c, vkui_dp(ui, VKUI_BUTTON_HEIGHT));
        if (vkui_button(ui, ID_SHEET_CANCEL,
                        vkui_split(row, 0, 2, vkui_dp(ui, GAP)),
                        strings_get(R_string_not_now), VKUI_NORMAL, true))
                access_dialog_back();
        if (vkui_button(ui, ID_SHEET_OK,
                        vkui_split(row, 1, 2, vkui_dp(ui, GAP)),
                        strings_get(R_string_activate), VKUI_PRIMARY, true)) {
                access_dialog_back();
                settings_choose_access(shizuku ? ACCESS_MODE_SHIZUKU :
                                                 ACCESS_MODE_ROOT);
        }
}

void access_dialog(struct vkui *ui, const struct task_status *status)
{
        const char *reason = strings_get(status->message.string_id);
        struct vkui_rect r;
        float w, h;

        update(status);
        if (!open)
                return;

        /* the width of the contents: see VKUI_DIALOG */
        w = fminf(vkui_current_frame(ui)->width - vkui_dp(ui, 48),
                  vkui_dp(ui, WIDTH)) -
            vkui_dp(ui, 48);
        h = vkui_dp(ui, TITLE_HEIGHT + 3 * GAP + VKUI_BUTTON_HEIGHT) +
            vkui_paragraph_height(ui, VKUI_FONT_LABEL, w, reason) +
            vkui_option_height(ui, w, strings_get(R_string_access_root_about)) +
            vkui_option_height(ui, w,
                               strings_get(R_string_access_shizuku_about));
        if (!vkui_modal_begin(ui, ID_MODAL, VKUI_DIALOG, vkui_dp(ui, WIDTH), h,
                              &r)) {
                access_dialog_back();
                return;
        }
        contents(ui, r, reason);
        vkui_modal_end(ui);
}
