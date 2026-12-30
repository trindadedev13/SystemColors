/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef EDITOR_H
#define EDITOR_H

#include "theme/theme.h"

/* The palette being edited. It starts from a seed color, and any color can then
 * be changed by itself: those stay put when the seed or the style changes.
 * Render thread only. */

const struct theme *editor_theme(void);

/* What the generated colors depend on: the device's original palette and
 * whether it is using the dark theme. */
void editor_set_device(const int32_t base[PALETTE_SIZE], bool dark);

void editor_set_seed(uint32_t rgb);
void editor_set_style(enum palette_style);
/* a style that does not exist in this version becomes Tonal Spot */
void editor_set_spec(enum color_spec);
void editor_set_color(int index, uint32_t rgb);
void editor_reset_color(int index); /* back to the generated color */
void editor_reset_all(void);
int editor_edit_count(void);
/* true if the palette has no color at all, which One UI has to know */
bool editor_is_gray(void);

/* true if there are changes that are not in the saved theme */
bool editor_is_modified(void);

void editor_open(const struct theme *);
/* id 0 = save as a new theme */
bool editor_save(int id, const char *name);
/* call when a saved theme is deleted: the draft goes back to unsaved */
void editor_forget(int id);

/* keeps the draft between runs of the app */
void editor_load_draft(const char *path);
void editor_save_draft(const char *path);

#endif
