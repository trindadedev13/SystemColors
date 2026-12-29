/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef RENDERER_H
#define RENDERER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "vk/vk_api.h"

/* must match shaders/ui.frag */
enum draw_mode { MODE_RECT, MODE_TEXT, MODE_SAT_VAL, MODE_HUE };

struct vertex {
        float x, y; /* pixels */
        float u, v; /* atlas coordinates, or offset from the shape center */
        float hw, hh, radius, border;
        uint32_t color; /* 0xAABBGGRR */
        uint32_t mode;
};

#define MAX_VERTICES 16384

/* how to create the surface: an Android window, or headless in the tests */
struct renderer_platform {
        const char *extension;
        VkResult (*create_surface)(VkInstance, PFN_vkGetInstanceProcAddr,
                                   void *arg, VkSurfaceKHR *);
        void *arg;
        uint32_t width, height; /* used when the surface has no size */
        bool validate;
};

struct atlas {
        const uint8_t *pixels; /* 1 byte per pixel */
        uint32_t width, height;
};

/* on failure returns false and renderer_error() tells why */
bool renderer_init(const struct renderer_platform *, const struct atlas *);
void renderer_shutdown(void);
void renderer_size(uint32_t *width, uint32_t *height);
const char *renderer_error(void);

/* recreates the swapchain on the next frame */
void renderer_request_resize(void);

enum render_result {
        RENDER_OK,
        RENDER_RETRY, /* the size may have changed: build the frame again */
        RENDER_FAILED
};
enum render_result renderer_draw(const struct vertex *, size_t count,
                                 uint32_t background);

#endif
