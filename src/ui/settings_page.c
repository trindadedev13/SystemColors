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

float settings_page(struct vkui *ui, float x, float y, float w,
                    const struct task_status *status)
{
        struct vkui_column page = { x, y, w, 0 };
        struct vkui_column card =
                vkui_card_begin(ui, ID_ACCESS_CARD, &page, vkui_dp(ui, 10));
        const char *now = strings_get(current_access(status));
        struct vkui_rect r = vkui_next(&card, vkui_dp(ui, 20));
        int i;

        vkui_text(ui, VKUI_FONT_BUTTON, r.x, r.y + vkui_dp(ui, 15),
                  vkui_theme(ui)->text, strings_get(R_string_access_title),
                  true);
        r = vkui_next(&card,
                      vkui_paragraph_height(ui, VKUI_FONT_LABEL, r.w, now));
        vkui_paragraph(ui, VKUI_FONT_LABEL, r.x, r.y, r.w,
                       vkui_theme(ui)->muted, now);
        for (i = 0; i < (int)(sizeof options / sizeof *options); ++i) {
                const char *about = strings_get(options[i].about);

                r = vkui_next(&card, vkui_option_height(ui, card.w, about));
                if (vkui_option(ui, ID_ACCESS + (vkui_id)i, r,
                                strings_get(options[i].name), about,
                                settings_access_mode() == options[i].mode,
                                !status->busy))
                        settings_choose_access(options[i].mode);
        }
        vkui_card_end(ui, ID_ACCESS_CARD, &page, &card);
        return page.y - y;
}
