/* To test a program made with VkUi without a screen. */
#ifndef VKUI_HEADLESS_H
#define VKUI_HEADLESS_H

#include "vkui/vulkan.h"

/* a whole file, to be freed, or NULL */
void *headless_read_file(const char *path, size_t *size);
/* with the validation layers and vkui_capture() on */
bool headless_attach(struct vkui *, uint32_t width, uint32_t height);
/* saves the last presented frame as PPM */
bool headless_save(struct vkui *, const char *path);

#endif
