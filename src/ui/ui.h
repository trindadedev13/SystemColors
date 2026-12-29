#ifndef UI_H
#define UI_H

#include <stdbool.h>

#include "root/task.h"
#include "vkui/vkui.h"

/* The whole interface, on top of the VkUi library. Call between vkui_begin() and
 * vkui_end(). */
void ui_frame(struct vkui *, const struct task_status *);

/* back button: true if the UI used it (closed something) */
bool ui_back(void);

#endif
