/* Pieces of the interface, put together by ui.c. Only for files in src/ui. */
#ifndef PAGES_H
#define PAGES_H

#include "ui/draw.h"
#include "ui/ui.h"

/* Pages return their height; y already includes the scrolling. */
float editor_page(float x, float y, float w, const struct task_status *);
float themes_page(float x, float y, float w, bool *opened_theme);
float styles_page(float x, float y, float w, const struct task_status *);
void themes_page_reset(void); /* forgets a pending "delete?" question */

/* status message and the Restore and Apply buttons */
float action_bar_height(float w, const struct task_status *);
void action_bar(float x, float y, float w, const struct screen *,
                const struct task_status *);

/* "Accent 1" and 0-1000, as in Android's system_accent1_500 */
const char *palette_row_name(int row);
int palette_tone_name(int tone);

/* ---- sheets: panels that open over the page, one at a time ---- */

enum sheet { SHEET_NONE, SHEET_HEX, SHEET_COLOR, SHEET_SAVE };

enum sheet sheet_current(void);
void sheet_draw(float x, float w, const struct screen *);
/* closes the current sheet; false if none was open */
bool sheet_back(void);

void sheet_open_color(int index); /* edit one palette color */
void sheet_open_seed_hex(void);
void sheet_open_save(void);

/* ---- used between the sheet files ---- */

void sheet_show(enum sheet);

/* return_to: the sheet to go back to, or SHEET_NONE */
void hex_sheet_open(uint32_t color, enum sheet return_to);
enum sheet hex_sheet_return(void);
void color_sheet_type_hex(uint32_t color);

float hex_sheet_height(void);
float color_sheet_height(void);
float save_sheet_height(void);
void hex_sheet(struct rect);
void color_sheet(struct rect);
void save_sheet(struct rect);

#endif
