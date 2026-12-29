/* SPDX-License-Identifier: GPL-3.0-only */
/* Shows the current sheet over the page. The contents are in *_sheet.c. */
#include "ui/pages.h"

static enum sheet current;

static const struct {
        float (*height)(VulkUI *);
        void (*draw)(VulkUI *, VulkUIRect);
} sheets[] = {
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
        current = SHEET_NONE;
        return true;
}

void sheet_draw(VulkUI *ui, float w)
{
        const enum sheet sheet = current;
        VulkUIRect content;

        if (!vulkui_modal_begin(ui, ID_MODAL, VULKUI_SHEET, w,
                                sheets[sheet].height(ui), &content)) {
                sheet_back();
                return;
        }
        sheets[sheet].draw(ui, content);
        vulkui_modal_end(ui);
}
