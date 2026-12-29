/* Fixed at the bottom: what the root task is doing, Restore and Apply. */
#include <math.h>
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

static const char *status_text(const struct task_status *status)
{
        static char text[640];

        return strings_format(text, sizeof text, status->message.string_id,
                              status->message.arg);
}

static void start_apply(void)
{
        const struct theme *t = editor_theme();
        struct palette_request r = { .seed = t->seed, .style = t->style };

        memcpy(r.colors, t->colors, sizeof r.colors);
        r.gray = t->style == STYLE_MONOCHROME && editor_edit_count() == 0;
        task_start(TASK_APPLY, &r);
}

float action_bar_height(struct vkui *ui, float w,
                        const struct task_status *status)
{
        return vkui_dp(ui, 14) +
               vkui_paragraph_height(ui, VKUI_FONT_BODY, w - vkui_dp(ui, 24),
                                     status_text(status)) +
               vkui_dp(ui, 12) + vkui_dp(ui, VKUI_BUTTON_HEIGHT) +
               vkui_dp(ui, 14);
}

void action_bar(struct vkui *ui, float x, float y, float w,
                const struct task_status *status)
{
        const struct vkui_frame *f = vkui_current_frame(ui);
        struct vkui_rect back = { -2, y, f->width + 4, f->height - y + 2 };
        struct vkui_rect line = { -2, y, f->width + 4,
                                  fmaxf(1, vkui_dp(ui, 0.5f)) };
        struct vkui_rect row = { x, y + vkui_dp(ui, 14), w,
                                 vkui_dp(ui, VKUI_BUTTON_HEIGHT) };
        uint32_t text = status->failed ? vkui_theme(ui)->error :
                                         vkui_theme(ui)->text;
        uint32_t dot = status->failed ? vkui_theme(ui)->error :
                                        vkui_theme(ui)->accent;
        bool can_apply = status->ready || status->busy;

        vkui_draw_rect(ui, back, 0, vkui_theme(ui)->background);
        vkui_draw_rect(ui, line, 0,
                       vkui_with_alpha(vkui_theme(ui)->text, 0.12f));
        if (status->busy)
                dot = vkui_with_alpha(dot,
                                      0.6f + 0.4f * (float)sin(f->time * 6));
        vkui_draw_circle(ui, x + vkui_dp(ui, 6), row.y + vkui_dp(ui, 10),
                         vkui_dp(ui, 5), dot);
        row.y += vkui_paragraph(ui, VKUI_FONT_BODY, x + vkui_dp(ui, 22), row.y,
                                w - vkui_dp(ui, 24), text,
                                status_text(status)) +
                 vkui_dp(ui, 12);

        if (vkui_button(ui, ID_RESTORE, vkui_split(row, 0, 2, vkui_dp(ui, 10)),
                        strings_get(R_string_restore), VKUI_NORMAL,
                        status->ready && status->has_backup && !status->busy))
                task_start(TASK_RESTORE, NULL);
        if (vkui_button(ui, ID_APPLY, vkui_split(row, 1, 2, vkui_dp(ui, 10)),
                        strings_get(can_apply ? R_string_apply :
                                                R_string_try_again),
                        VKUI_PRIMARY, !status->busy)) {
                if (status->ready)
                        start_apply();
                else
                        task_start(TASK_CHECK, NULL);
        }
}
