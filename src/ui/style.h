#ifndef STYLE_H
#define STYLE_H

#include <stdbool.h>
#include <stdint.h>

#include "palette/palette.h"

/* Vertex colors of the interface. The accent comes from the palette being
 * edited, so the app itself is a preview of it. */
struct style {
        bool dark;
        uint32_t background, card, text, muted, key;
        uint32_t accent, on_accent, error;
};

extern struct style style;

void style_update(const int32_t colors[PALETTE_SIZE], bool dark);

#endif
