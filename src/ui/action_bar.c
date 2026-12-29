/* Fixed at the bottom: what the root task is doing, Restore and Apply. */
#include <math.h>
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"
#include "ui/widgets.h"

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

float action_bar_height(float w, const struct task_status *status)
{
        return dp(14) +
               text_paragraph_height(FONT_BODY, w - dp(24),
                                     status_text(status)) +
               dp(12) + dp(BUTTON_HEIGHT) + dp(14);
}

void action_bar(float x, float y, float w, const struct screen *screen,
                const struct task_status *status)
{
        struct rect back = { -2, y, screen->width + 4, screen->height - y + 2 };
        struct rect line = { -2, y, screen->width + 4, fmaxf(1, dp(0.5f)) };
        struct rect row = { x, y + dp(14), w, dp(BUTTON_HEIGHT) };
        uint32_t text = status->failed ? style.error : style.text;
        uint32_t dot = status->failed ? style.error : style.accent;
        bool can_apply = status->ready || status->busy;

        draw_rect(back, 0, style.background);
        draw_rect(line, 0, with_alpha(style.text, 0.12f));
        if (status->busy)
                dot = with_alpha(dot,
                                 0.6f + 0.4f * (float)sin(screen->time * 6));
        draw_circle(x + dp(6), row.y + dp(10), dp(5), dot);
        row.y += text_paragraph(FONT_BODY, x + dp(22), row.y, w - dp(24), text,
                                status_text(status)) +
                 dp(12);

        if (button(ID_RESTORE, column(row, 0, 2, dp(10)),
                   strings_get(R_string_restore), BUTTON_NORMAL,
                   status->ready && status->has_backup && !status->busy))
                task_start(TASK_RESTORE, NULL);
        if (button(ID_APPLY, column(row, 1, 2, dp(10)),
                   strings_get(can_apply ? R_string_apply : R_string_try_again),
                   BUTTON_PRIMARY, !status->busy)) {
                if (status->ready)
                        start_apply();
                else
                        task_start(TASK_CHECK, NULL);
        }
}
