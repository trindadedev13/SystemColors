/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef STRINGS_H
#define STRINGS_H

#include <stddef.h>

#include "R.h"

/* Texts from res/values/strings.xml. Use only from the render thread. */

/* like getString(); returns the resource name if it was not loaded */
const char *strings_get(int id);

/* for strings with %1$s, %2$d... */
const char *strings_format(char *buf, size_t cap, int id, ...);

/* called by the platform code that reads the resources */
void strings_set(int id, const char *text);

#endif
