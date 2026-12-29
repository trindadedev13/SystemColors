#ifndef COLOR_PICKER_H
#define COLOR_PICKER_H

#include <stdbool.h>
#include <stdint.h>

/* Saturation/value square, hue strip and a row with the hex value. */

#define COLOR_PICKER_HEIGHT (168 + 16 + 26 + 14 + 48) /* dp */

struct color_picker {
        float h, s, v;
        uint32_t color; /* 0xRRGGBB */
};

void color_picker_set(struct color_picker *, uint32_t color);

enum picker_result { PICKER_IDLE, PICKER_CHANGED, PICKER_TYPE_HEX };

/* first_id: takes 3 widget ids */
enum picker_result color_picker(struct color_picker *, int first_id, float x,
                                float y, float w);

#endif
