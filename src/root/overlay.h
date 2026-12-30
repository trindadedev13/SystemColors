/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef OVERLAY_H
#define OVERLAY_H

#include <stdbool.h>
#include <stdint.h>

#include "palette/palette.h"
#include "root/message.h"

/* Talks to One UI's "overlay" service (applyWallpaperColor) and handles the
 * backup of the original palette. Everything here blocks: call it from the
 * worker in root/task.c, with root (see access.h). */

/* false in other Androids, which have android_palette.h */
bool overlay_is_one_ui(void);

bool overlay_check(struct message *);
/* gray: tells One UI that the palette has no color */
bool overlay_apply(const int32_t colors[PALETTE_SIZE], bool gray, progress_fn,
                   struct message *);
bool overlay_restore(progress_fn, struct message *);

bool overlay_has_backup(void);
/* the palette from before the app changed it; false if it can't be read */
bool overlay_read_original(int32_t colors[PALETTE_SIZE]);

#endif
