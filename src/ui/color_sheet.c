/* Edits a single color of the palette. */
#include <stdio.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

#define TITLE_HEIGHT 40

static int color_index;
/* only goes to the palette with Done, so Cancel has nothing to undo */
static struct vkui_color_picker picker;

void sheet_open_color(int index)
{
        color_index = index;
        picker.v = 0; /* forces an update */
        vkui_color_picker_set(&picker, (uint32_t)editor_theme()->colors[index] &
                                               0xffffff);
        sheet_show(SHEET_COLOR);
}

void color_sheet_type_hex(uint32_t color)
{
        vkui_color_picker_set(&picker, color);
}

float color_sheet_height(struct vkui *ui)
{
        return vkui_dp(ui, TITLE_HEIGHT + VKUI_COLOR_PICKER_HEIGHT + 16 +
                                   VKUI_BUTTON_HEIGHT);
}

void color_sheet(struct vkui *ui, struct vkui_rect r)
{
        struct vkui_rect row = { r.x,
                                 r.y + r.h - vkui_dp(ui, VKUI_BUTTON_HEIGHT),
                                 r.w, vkui_dp(ui, VKUI_BUTTON_HEIGHT) };
        struct vkui_rect place = { r.x, r.y + vkui_dp(ui, TITLE_HEIGHT), r.w,
                                   vkui_dp(ui, VKUI_COLOR_PICKER_HEIGHT) };
        char title[96];

        snprintf(title, sizeof title, "%s \xc2\xb7 %d",
                 palette_row_name(color_index / PALETTE_TONES),
                 palette_tone_name(color_index % PALETTE_TONES));
        vkui_text(ui, VKUI_FONT_BUTTON, r.x, r.y + vkui_dp(ui, 20),
                  vkui_theme(ui)->text, title, true);

        if (vkui_color_picker(ui, ID_COLOR_PICKER, place, &picker,
                              strings_get(R_string_type_hex)) ==
            VKUI_PICKER_HEX)
                hex_sheet_open(picker.color, SHEET_COLOR);

        if (vkui_button(ui, ID_SHEET_EXTRA,
                        vkui_split(row, 0, 3, vkui_dp(ui, 8)),
                        strings_get(R_string_reset_color), VKUI_NORMAL,
                        editor_theme()->edited[color_index])) {
                editor_reset_color(color_index);
                sheet_show(SHEET_NONE);
        }
        if (vkui_button(ui, ID_SHEET_CANCEL,
                        vkui_split(row, 1, 3, vkui_dp(ui, 8)),
                        strings_get(R_string_cancel), VKUI_NORMAL, true))
                sheet_back();
        if (vkui_button(ui, ID_SHEET_OK, vkui_split(row, 2, 3, vkui_dp(ui, 8)),
                        strings_get(R_string_done), VKUI_PRIMARY, true)) {
                if (picker.color !=
                    ((uint32_t)editor_theme()->colors[color_index] & 0xffffff))
                        editor_set_color(color_index, picker.color);
                sheet_show(SHEET_NONE);
        }
}
