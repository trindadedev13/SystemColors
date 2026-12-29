/* Shows the current sheet over the page. The contents are in *_sheet.c. */
#include "ui/pages.h"

static enum sheet current;

static const struct {
        float (*height)(struct vkui *);
        void (*draw)(struct vkui *, struct vkui_rect);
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

void sheet_draw(struct vkui *ui, float w)
{
        const enum sheet sheet = current;
        struct vkui_rect content;

        if (!vkui_modal_begin(ui, ID_MODAL, VKUI_SHEET, w,
                              sheets[sheet].height(ui), &content)) {
                sheet_back();
                return;
        }
        sheets[sheet].draw(ui, content);
        vkui_modal_end(ui);
}
