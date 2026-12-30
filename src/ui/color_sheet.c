/* SPDX-License-Identifier: GPL-3.0-only */
/* Edits a single color of the palette. */
#include <stdio.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

#define TITLE_HEIGHT 40

static int color_index;
/* only goes to the palette with Done, so Cancel has nothing to undo */
static VulkUIColorPicker picker;

void sheet_open_color(int index)
{
        color_index = index;
        picker.v = 0; /* forces an update */
        vulkui_color_picker_set(
                &picker, (uint32_t)editor_theme()->colors[index] & 0xffffff);
        sheet_show(SHEET_COLOR);
}

float color_sheet_height(VulkUI *ui)
{
        return vulkui_dp(ui, TITLE_HEIGHT + VULKUI_COLOR_PICKER_HEIGHT + 16 +
                                     VULKUI_BUTTON_HEIGHT);
}

void color_sheet(VulkUI *ui, VulkUIRect r)
{
        VulkUIRect row = { r.x, r.y + r.h - vulkui_dp(ui, VULKUI_BUTTON_HEIGHT),
                           r.w, vulkui_dp(ui, VULKUI_BUTTON_HEIGHT) };
        VulkUIRect place = { r.x, r.y + vulkui_dp(ui, TITLE_HEIGHT), r.w,
                             vulkui_dp(ui, VULKUI_COLOR_PICKER_HEIGHT) };
        char title[96];

        snprintf(title, sizeof title, "%s \xc2\xb7 %d",
                 palette_row_name(color_index / PALETTE_TONES),
                 palette_tone_name(color_index % PALETTE_TONES));
        vulkui_text(ui, VULKUI_FONT_BUTTON, r.x, r.y + vulkui_dp(ui, 20),
                    vulkui_theme(ui)->on_surface, title, true);

        vulkui_color_picker(ui, ID_COLOR_PICKER, place, &picker);

        if (vulkui_button(ui, ID_SHEET_EXTRA,
                          vulkui_split(row, 0, 3, vulkui_dp(ui, 8)),
                          strings_get(R_string_reset_color), VULKUI_NORMAL,
                          editor_theme()->edited[color_index])) {
                editor_reset_color(color_index);
                sheet_show(SHEET_NONE);
        }
        if (vulkui_button(ui, ID_SHEET_CANCEL,
                          vulkui_split(row, 1, 3, vulkui_dp(ui, 8)),
                          strings_get(R_string_cancel), VULKUI_NORMAL, true))
                sheet_back();
        if (vulkui_button(ui, ID_SHEET_OK,
                          vulkui_split(row, 2, 3, vulkui_dp(ui, 8)),
                          strings_get(R_string_done), VULKUI_PRIMARY, true)) {
                if (picker.color !=
                    ((uint32_t)editor_theme()->colors[color_index] & 0xffffff))
                        editor_set_color(color_index, picker.color);
                sheet_show(SHEET_NONE);
        }
}
