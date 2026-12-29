#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "root/task.h"
#include "vk/renderer.h"

/* The whole interface. It is immediate mode: ui_frame() handles one touch event
 * and rebuilds the triangle list every time. */

struct touch_event {
        float x, y; /* pixels */
        bool down; /* the finger is on the screen */
        bool pressed, released; /* it just happened */
        bool cancelled; /* the system took over the gesture */
};

struct screen {
        float width, height; /* pixels */
        float top, bottom; /* system bars, pixels */
        bool dark;
        double time; /* seconds, monotonic clock */
};

struct ui_output {
        const struct vertex *vertices;
        size_t count;
        uint32_t background;
        bool animating; /* draw again without waiting for an event */
};

/* font: contents of a .ttf. May be called again when the density changes. */
bool ui_init(const uint8_t *font, float density, struct atlas *);

/* event may be NULL, to just redraw */
struct ui_output ui_frame(const struct screen *, const struct touch_event *,
                          const struct task_status *);

/* back button: true if the UI used it (closed something) */
bool ui_back(void);

#endif
