/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef UI_H
#define UI_H

#include <stdbool.h>

#include "root/task.h"
#include <vulkui/adaptive.h>

/* The whole interface, on top of the VulkUI library. Call between vulkui_begin() and
 * vulkui_end(). */
void ui_frame(VulkUI *, const struct task_status *);

#endif
