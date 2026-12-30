/* SPDX-License-Identifier: GPL-3.0-only */
/* Settings: how the app gets access. */
#include "settings.h"
#include "strings.h"
#include "ui/pages.h"

static const struct {
        enum access_mode mode;
        int name, about;
} options[] = {
        { ACCESS_MODE_AUTO, R_string_access_auto, R_string_access_auto_about },
        { ACCESS_MODE_ROOT, R_string_access_root, R_string_access_root_about },
        { ACCESS_MODE_SHIZUKU, R_string_access_shizuku,
          R_string_access_shizuku_about },
};

static int current_access(const struct task_status *status)
{
        return status->busy                   ? R_string_access_now_checking :
               status->access == ACCESS_ROOT  ? R_string_access_now_root :
               status->access == ACCESS_SHELL ? R_string_access_now_shizuku :
                                                R_string_access_now_none;
}

float settings_page(VulkUI *ui, float x, float y, float w,
                    const struct task_status *status)
{
        VulkUIColumn page = { x, y, w, 0 };
        VulkUIColumn card =
                vulkui_card_begin(ui, ID_ACCESS_CARD, &page, vulkui_dp(ui, 10));
        const char *now = strings_get(current_access(status));
        VulkUIRect r = vulkui_next(&card, vulkui_dp(ui, 20));
        int i;

        vulkui_text(ui, VULKUI_FONT_BUTTON, r.x, r.y + vulkui_dp(ui, 15),
                    vulkui_theme(ui)->on_surface,
                    strings_get(R_string_access_title), true);
        r = vulkui_next(&card, vulkui_paragraph_height(ui, VULKUI_FONT_LABEL,
                                                       r.w, now));
        vulkui_paragraph(ui, VULKUI_FONT_LABEL, r.x, r.y, r.w,
                         vulkui_theme(ui)->on_surface_variant, now);
        for (i = 0; i < (int)(sizeof options / sizeof *options); ++i) {
                const char *about = strings_get(options[i].about);

                r = vulkui_next(&card, vulkui_option_height(ui, card.w, about));
                if (vulkui_option(ui, ID_ACCESS + (VulkUIID)i, r,
                                  strings_get(options[i].name), about,
                                  settings_access_mode() == options[i].mode,
                                  !status->busy))
                        settings_choose_access(options[i].mode);
        }
        vulkui_card_end(ui, ID_ACCESS_CARD, &page, &card);
        return page.y - y;
}
