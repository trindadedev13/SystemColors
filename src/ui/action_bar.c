/* SPDX-License-Identifier: GPL-3.0-only */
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

float action_bar_height(VulkUI *ui, float w, const struct task_status *status)
{
        return vulkui_dp(ui, 14) +
               vulkui_paragraph_height(ui, VULKUI_FONT_BODY,
                                       w - vulkui_dp(ui, 24),
                                       status_text(status)) +
               vulkui_dp(ui, 12) + vulkui_dp(ui, VULKUI_BUTTON_HEIGHT) +
               vulkui_dp(ui, 14);
}

void action_bar(VulkUI *ui, float x, float y, float w,
                const struct task_status *status)
{
        const VulkUIFrame *f = vulkui_current_frame(ui);
        VulkUIRect back = { -2, y, f->width + 4, f->height - y + 2 };
        VulkUIRect line = { -2, y, f->width + 4,
                            fmaxf(1, vulkui_dp(ui, 0.5f)) };
        VulkUIRect row = { x, y + vulkui_dp(ui, 14), w,
                           vulkui_dp(ui, VULKUI_BUTTON_HEIGHT) };
        uint32_t text = status->failed ? vulkui_theme(ui)->error :
                                         vulkui_theme(ui)->on_surface;
        uint32_t dot = status->failed ? vulkui_theme(ui)->error :
                                        vulkui_theme(ui)->primary;
        bool can_apply = status->ready || status->busy;

        vulkui_draw_rect(ui, back, 0, vulkui_theme(ui)->background);
        vulkui_draw_rect(ui, line, 0,
                         vulkui_with_alpha(vulkui_theme(ui)->on_surface,
                                           0.12f));
        if (status->busy)
                dot = vulkui_with_alpha(dot,
                                        0.6f + 0.4f * (float)sin(f->time * 6));
        vulkui_draw_circle(ui, x + vulkui_dp(ui, 6), row.y + vulkui_dp(ui, 10),
                           vulkui_dp(ui, 5), dot);
        row.y += vulkui_paragraph(ui, VULKUI_FONT_BODY, x + vulkui_dp(ui, 22),
                                  row.y, w - vulkui_dp(ui, 24), text,
                                  status_text(status)) +
                 vulkui_dp(ui, 12);

        if (vulkui_button(ui, ID_RESTORE,
                          vulkui_split(row, 0, 2, vulkui_dp(ui, 10)),
                          strings_get(R_string_restore), VULKUI_NORMAL,
                          status->ready && status->has_backup && !status->busy))
                task_start(TASK_RESTORE, NULL);
        if (vulkui_button(ui, ID_APPLY,
                          vulkui_split(row, 1, 2, vulkui_dp(ui, 10)),
                          strings_get(can_apply ? R_string_apply :
                                                  R_string_try_again),
                          VULKUI_PRIMARY, !status->busy)) {
                if (status->ready)
                        start_apply();
                else
                        task_start(TASK_CHECK, NULL);
        }
}
