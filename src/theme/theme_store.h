/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef THEME_STORE_H
#define THEME_STORE_H

#include "theme/theme.h"

/* The saved themes, in <data dir>/themes/<id>.theme. Render thread only. */

#define MAX_THEMES 100

void theme_store_open(const char *data_dir);

int theme_store_count(void);
const struct theme *theme_store_get(int index); /* newest first */

/* id 0 creates a new theme and fills in its id; otherwise overwrites it */
bool theme_store_save(struct theme *);
bool theme_store_delete(int id);

#endif
