/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ANDROID_PALETTE_H
#define ANDROID_PALETTE_H

#include <stdbool.h>
#include <stdint.h>

#include "material/scheme.h"
#include "palette/palette.h"
#include "root/message.h"

/* Any Android that is not One UI, with root. The seed and the style go to the
 * setting, as in material.h, which also keeps the backup. On top of them goes an
 * overlay with every color of the palette, exactly as it was made, and a script
 * puts it back when the device restarts.
 * Everything here blocks: call it from the worker in root/task.c. */

bool android_palette_apply(const int32_t colors[PALETTE_SIZE], uint32_t seed,
                           enum palette_style, progress_fn, struct message *);
bool android_palette_restore(progress_fn, struct message *);

/* Without the overlay, the setting is what counts. Also works from Shizuku. */
void android_palette_hide(void);

#endif
