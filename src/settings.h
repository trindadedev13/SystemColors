/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SETTINGS_H
#define SETTINGS_H

#include "root/access.h"

/* What the user chose, kept in <dir>/settings.txt. UI thread only. */

void settings_open(const char *dir);

enum access_mode settings_access_mode(void);
/* saves it and checks right away if it works */
void settings_choose_access(enum access_mode);

#endif
