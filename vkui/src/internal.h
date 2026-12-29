/* Shared by the files of the library. */
#ifndef VKUI_INTERNAL_H
#define VKUI_INTERNAL_H

#include "vkui/vkui.h"

/* must match shaders/ui.frag */
enum vkui_mode { MODE_SHAPE, MODE_TEXT, MODE_SHADES, MODE_HUES };

struct vkui_vertex {
        float x, y; /* pixels */
        float u, v; /* atlas coordinates, or offset from the shape center */
        float hw, hh, radius, border;
        uint32_t color; /* 0xAABBGGRR */
        uint32_t mode;
};

/* consecutive vertices with the same clip */
struct vkui_draw {
        uint32_t first, count;
        struct vkui_rect clip;
};

struct vkui_atlas {
        uint8_t *pixels; /* 1 byte per pixel */
        uint32_t width, height;
};

struct vkui_text_state; /* text.c */
struct vkui_gpu; /* gpu.h */

/* what is remembered about a widget from one frame to the next */
struct vkui_memory {
        vkui_id id;
        float height; /* of the contents */
        float offset, velocity; /* scrolling */
        bool shift; /* keyboard */
};

#define MAX_CLIPS 8

struct vkui {
        struct vkui_frame frame;
        struct vkui_theme theme;
        float density;
        double last_time;
        float dt; /* seconds since the previous frame */
        bool animating;
        char error[160];

        /* draw.c */
        struct vkui_vertex *vertices;
        size_t vertex_count, vertex_cap;
        struct vkui_draw *draws;
        size_t draw_count, draw_cap;
        struct vkui_rect clips[MAX_CLIPS];
        int clip_count;

        /* input.c */
        struct vkui_touch real; /* what happened */
        struct vkui_touch touch; /* what the widgets see */
        vkui_id held;
        bool held_is_slider;
        float press_y, last_y;

        /* layout.c */
        struct vkui_memory *memory;
        size_t memory_count, memory_cap;
        bool modal, had_modal; /* in this frame and in the previous one */

        struct vkui_text_state *text;
        struct vkui_atlas atlas;
        struct vkui_gpu *gpu; /* NULL while detached */
};

float vkui_clamp(float v, float min, float max);
/* makes room for one more item; false without memory */
bool vkui_grow(void **items, size_t *cap, size_t count, size_t size);

/* draw.c */
void vkui_draw_begin(struct vkui *);
void vkui_draw_glyph(struct vkui *, struct vkui_rect, float u0, float v0,
                     float u1, float v1, vkui_color);
struct vkui_rect vkui_clip(const struct vkui *);

/* input.c */
void vkui_input_begin(struct vkui *, const struct vkui_touch *);
void vkui_input_end(struct vkui *);
/* while muted no widget reacts */
void vkui_input_mute(struct vkui *, bool);
void vkui_input_scroll(struct vkui *, struct vkui_memory *, float limit);

/* layout.c: NULL without memory. Valid until the next call. */
struct vkui_memory *vkui_remember(struct vkui *, vkui_id);

/* text.c */
bool vkui_text_create(struct vkui *, const struct vkui_config *);
void vkui_text_destroy(struct vkui *);
/* packs the glyphs into the atlas */
bool vkui_text_pack(struct vkui *, float density);

#endif
