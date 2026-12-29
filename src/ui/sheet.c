/* Shows the current sheet over the page. The contents are in *_sheet.c. */
#include "ui/pages.h"
#include "ui/widgets.h"

static enum sheet current;

static const struct {
        float (*height)(void);
        void (*draw)(struct rect);
} sheets[] = {
        [SHEET_HEX] = { hex_sheet_height, hex_sheet },
        [SHEET_COLOR] = { color_sheet_height, color_sheet },
        [SHEET_SAVE] = { save_sheet_height, save_sheet },
};

enum sheet sheet_current(void)
{
        return current;
}

void sheet_show(enum sheet s)
{
        current = s;
}

bool sheet_back(void)
{
        if (current == SHEET_NONE)
                return false;
        current = current == SHEET_HEX ? hex_sheet_return() : SHEET_NONE;
        return true;
}

void sheet_draw(float x, float w, const struct screen *screen)
{
        struct rect scrim = { -2, -2, screen->width + 4, screen->height + 4 };
        struct rect panel, content;
        float h = sheets[current].height();

        /* the panel goes on behind the navigation bar */
        content.x = x + dp(16);
        content.w = w - dp(32);
        content.y = screen->height - screen->bottom - h - dp(12);
        content.h = h;
        panel.x = x;
        panel.w = w;
        panel.y = content.y - dp(20);
        panel.h = screen->height - panel.y + dp(30);

        draw_rect(scrim, 0, 0x80000000);
        draw_rect(panel, dp(28), style.card);
        /* a tap outside closes it; the panel takes its own touches */
        if (input_clicked(ID_SCRIM, scrim)) {
                sheet_back();
                return;
        }
        input_clicked(ID_NONE, panel);
        sheets[current].draw(content);
}
