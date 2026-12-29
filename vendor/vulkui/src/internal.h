/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared by the files of the library. */
#ifndef VULKUI_INTERNAL_H
#define VULKUI_INTERNAL_H

#include <vulkui/vulkui.h>

/* must match shaders/ui.frag */
typedef enum VulkUIMode {
        MODE_SHAPE,
        MODE_TEXT,
        MODE_SHADES,
        MODE_HUES
} VulkUIMode;

typedef struct VulkUIVertex {
        float x, y; /* pixels */
        float u, v; /* atlas coordinates, or offset from the shape center */
        float hw, hh, radius, border;
        uint32_t color; /* 0xAABBGGRR */
        uint32_t mode;
} VulkUIVertex;

/* consecutive vertices with the same clip */
typedef struct VulkUIDraw {
        uint32_t first, count;
        VulkUIRect clip;
} VulkUIDraw;

typedef struct VulkUIAtlas {
        uint8_t *pixels; /* 1 byte per pixel */
        uint32_t width, height;
} VulkUIAtlas;

typedef struct VulkUITextState VulkUITextState; /* text.c */
typedef struct VulkUIGPU VulkUIGPU; /* gpu.h */

/* what is remembered about a widget from one frame to the next */
typedef struct VulkUIMemory {
        VulkUIID id;
        float height; /* of the contents */
        float offset, velocity; /* scrolling */
} VulkUIMemory;

/* see spring.c */
typedef struct VulkUIMotion {
        VulkUIID id;
        int part;
        float value, velocity;
        bool seen; /* in this frame */
} VulkUIMotion;

/* parts of the widgets of the library; the ones of the program start at 0 */
enum {
        PART_PRESS = -100,
        PART_ON,
        PART_OPEN,
        PART_FADE,
        PART_BOTTOM,
        PART_LABEL
};

/* The sheet or dialog of the last frame, to fade it out after the program
 * stopped drawing it. */
typedef struct VulkUIGhost {
        VulkUIID id;
        VulkUIModal kind;
        VulkUIRect panel;
        VulkUIVertex *vertices;
        size_t count, cap;
        float fade; /* of the scrim */
        bool closing;
} VulkUIGhost;

/* see edit.c */
typedef struct VulkUIEdit {
        VulkUIID id; /* 0: nothing is being edited */
        VulkUIID wanted; /* gets the focus when it is drawn */
        VulkUIInput kind;
        char text[VULKUI_TEXT_MAX];
        size_t size; /* of the text of the program */
        size_t cursor; /* bytes before it */
        float scroll; /* pixels */
        bool changed; /* the program does not know it yet */
        bool seen, taken; /* in this frame */
        bool reveal; /* has to be scrolled into sight */
        uint32_t revision;
} VulkUIEdit;

#define MAX_CLIPS 8

struct VulkUI {
        VulkUIFrame frame;
        VulkUITheme theme;
        float density;
        double last_time;
        float dt; /* seconds since the previous frame */
        bool animating;
        bool back; /* pressed, and nobody used it yet */
        char error[160];

        /* draw.c */
        VulkUIVertex *vertices;
        size_t vertex_count, vertex_cap;
        VulkUIDraw *draws;
        size_t draw_count, draw_cap;
        VulkUIRect clips[MAX_CLIPS];
        int clip_count;

        /* input.c */
        VulkUITouch real; /* what happened */
        VulkUITouch touch; /* what the widgets see */
        VulkUIID held;
        bool held_is_slider;
        float press_y, last_y;

        /* layout.c */
        VulkUIMemory *memory;
        size_t memory_count, memory_cap;
        VulkUIID list; /* the one being drawn */
        bool modal, had_modal; /* in this frame and in the previous one */

        size_t modal_vertex, modal_draw; /* where it starts */
        VulkUIGhost ghost;

        VulkUIMotion *motions;
        size_t motion_count, motion_cap;
        bool still; /* no animations */

        VulkUIEdit edit;
        VulkUITextState *text;
        VulkUIAtlas atlas;
        VulkUIGPU *gpu; /* NULL while detached */
};

float vulkui_clamp(float v, float min, float max);
/* makes room for one more item; false without memory */
bool vulkui_grow(void **items, size_t *cap, size_t count, size_t size);

/* draw.c */
void vulkui_draw_begin(VulkUI *);
/* scales around a point, moves and fades what was drawn since then */
void vulkui_transform(VulkUI *, size_t first_vertex, size_t first_draw, float x,
                      float y, float scale, float dy, float alpha);
void vulkui_draw_glyph(VulkUI *, VulkUIRect, float u0, float v0, float u1,
                       float v1, VulkUIColor);
VulkUIRect vulkui_clip(const VulkUI *);

/* input.c */
void vulkui_input_begin(VulkUI *, const VulkUITouch *);
void vulkui_input_end(VulkUI *);
/* while muted no widget reacts */
void vulkui_input_mute(VulkUI *, bool);
void vulkui_input_scroll(VulkUI *, VulkUIMemory *, float limit);

/* layout.c: NULL without memory. Valid until the next call. */
VulkUIMemory *vulkui_remember(VulkUI *, VulkUIID);
/* scrolls the current list until the rectangle is inside of it */
void vulkui_reveal(VulkUI *, VulkUIRect);

/* draws the one that is closing, if any */
void vulkui_modal_ghost(VulkUI *);

/* spring.c */
void vulkui_spring_end(VulkUI *);

/* edit.c */
void vulkui_edit_begin(VulkUI *, bool moved); /* moved: the screen changed */
void vulkui_edit_end(VulkUI *);
/* a text field without its box */
bool vulkui_text_edit(VulkUI *, VulkUIID, VulkUIRect, VulkUIFont,
                      float baseline, char *text, size_t size, VulkUIInput);

/* text.c */
bool vulkui_text_create(VulkUI *, const VulkUIConfig *);
void vulkui_text_destroy(VulkUI *);
float vulkui_text_width_n(const VulkUI *, VulkUIFont, const char *, size_t n);
/* packs the glyphs into the atlas */
bool vulkui_text_pack(VulkUI *, float density);

#endif
