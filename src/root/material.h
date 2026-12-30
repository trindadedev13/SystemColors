/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MATERIAL_H
#define MATERIAL_H

#include <stdbool.h>
#include <stdint.h>

#include "material/scheme.h"
#include "root/message.h"

/* What can be done without root, from Shizuku's shell: change the setting where
 * Android keeps the Material You color. Android then makes the palette by
 * itself, so there is only a seed color and a style. One UI's own apps have
 * another palette, which only the system can change (see overlay.h).
 * With root, android_palette.h adds every single color.
 * Everything here blocks: call it from the worker in root/task.c. */

/* where to keep the backup; call before the first task */
void material_set_dir(const char *data_dir);

/* API level of the device, or 0 */
int material_android_sdk(void);

bool material_apply(uint32_t seed, enum palette_style, progress_fn,
                    struct message *);
bool material_restore(progress_fn, struct message *);
bool material_has_backup(void);

#endif
