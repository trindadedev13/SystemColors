/* Edits a single color of the palette. */
#include <stdio.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/color_picker.h"
#include "ui/pages.h"
#include "ui/widgets.h"

#define TITLE_HEIGHT 40

static int color_index;
/* only goes to the palette with Done, so Cancel has nothing to undo */
static struct color_picker picker;

void sheet_open_color(int index)
{
        color_index = index;
        picker.v = 0; /* forces an update */
        color_picker_set(&picker,
                         (uint32_t)editor_theme()->colors[index] & 0xffffff);
        sheet_show(SHEET_COLOR);
}

void color_sheet_type_hex(uint32_t color)
{
        color_picker_set(&picker, color);
}

float color_sheet_height(void)
{
        return dp(TITLE_HEIGHT + COLOR_PICKER_HEIGHT + 16 + BUTTON_HEIGHT);
}

void color_sheet(struct rect r)
{
        struct rect row = { r.x, r.y + r.h - dp(BUTTON_HEIGHT), r.w,
                            dp(BUTTON_HEIGHT) };
        char title[96];

        snprintf(title, sizeof title, "%s \xc2\xb7 %d",
                 palette_row_name(color_index / PALETTE_TONES),
                 palette_tone_name(color_index % PALETTE_TONES));
        text_draw(FONT_BUTTON, r.x, r.y + dp(20), style.text, title, true);

        if (color_picker(&picker, ID_COLOR_PICKER, r.x, r.y + dp(TITLE_HEIGHT),
                         r.w) == PICKER_TYPE_HEX)
                hex_sheet_open(picker.color, SHEET_COLOR);

        if (button(ID_SHEET_EXTRA, column(row, 0, 3, dp(8)),
                   strings_get(R_string_reset_color), BUTTON_NORMAL,
                   editor_theme()->edited[color_index])) {
                editor_reset_color(color_index);
                sheet_show(SHEET_NONE);
        }
        if (button(ID_SHEET_CANCEL, column(row, 1, 3, dp(8)),
                   strings_get(R_string_cancel), BUTTON_NORMAL, true))
                sheet_back();
        if (button(ID_SHEET_OK, column(row, 2, 3, dp(8)),
                   strings_get(R_string_done), BUTTON_PRIMARY, true)) {
                if (picker.color !=
                    ((uint32_t)editor_theme()->colors[color_index] & 0xffffff))
                        editor_set_color(color_index, picker.color);
                sheet_show(SHEET_NONE);
        }
}
