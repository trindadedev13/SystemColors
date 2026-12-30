/* SPDX-License-Identifier: GPL-3.0-only */
/* Pieces of the interface, put together by ui.c. Only for files in src/ui. */
#ifndef PAGES_H
#define PAGES_H

#include "ui/ids.h"
#include "ui/ui.h"

/* Pages return their height; y already includes the scrolling. */
float editor_page(VulkUI *, float x, float y, float w,
                  const struct task_status *);
float themes_page(VulkUI *, float x, float y, float w, bool *opened_theme);
float styles_page(VulkUI *, float x, float y, float w,
                  const struct task_status *);
float settings_page(VulkUI *, float x, float y, float w,
                    const struct task_status *);
void themes_page_reset(void); /* forgets a pending "delete?" question */

/* status message and the Restore and Apply buttons */
float action_bar_height(VulkUI *, float w, const struct task_status *);
void action_bar(VulkUI *, float x, float y, float w,
                const struct task_status *);

/* What the quick panel of One UI looks like with these colors. gray: One UI is
 * told that they are no colors. Returns its height. */
float panel_card(VulkUI *, float x, float y, float w,
                 const int32_t colors[PALETTE_SIZE], bool gray, enum access);

/* "Accent 1" and 0-1000, as in Android's system_accent1_500 */
const char *palette_row_name(int row);
int palette_tone_name(int tone);

/* Asks how to get access when there is none: root or Shizuku. Decides by itself
 * whether to appear. */
void access_dialog(VulkUI *, const struct task_status *);

/* Asks for a name and saves the palette as a theme. False if it is not open. */
bool save_dialog(VulkUI *);
void save_dialog_open(void);

/* ---- sheets: panels that open over the page, one at a time ---- */

enum sheet { SHEET_NONE, SHEET_COLOR };

enum sheet sheet_current(void);
void sheet_draw(VulkUI *, float w);
/* closes the current sheet; false if none was open */
bool sheet_back(void);

void sheet_open_color(int index); /* edit one palette color */

/* ---- used between the sheet files ---- */

void sheet_show(enum sheet);

float color_sheet_height(VulkUI *);
void color_sheet(VulkUI *, VulkUIRect);

#endif
