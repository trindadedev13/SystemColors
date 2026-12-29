#ifndef TEXT_H
#define TEXT_H

#include "ui/draw.h"

enum font {
        FONT_TITLE,
        FONT_VALUE,
        FONT_BUTTON,
        FONT_BODY,
        FONT_LABEL,
        FONT_COUNT
};

/* packs the glyphs for this density; keeps the old atlas if nothing changed */
bool text_init(const uint8_t *ttf, float density, struct atlas *);

float text_height(enum font); /* font size in pixels */
float text_width(enum font, const char *);

/* y is the baseline */
void text_draw(enum font, float x, float y, uint32_t color, const char *,
               bool bold);
/* like text_draw, but ends in "..." if wider than max_width */
void text_draw_fit(enum font, float x, float y, float max_width, uint32_t color,
                   const char *, bool bold);
void text_center(enum font, struct rect, uint32_t color, const char *,
                 bool bold);

/* wraps the text and returns its height; y is the top */
float text_paragraph(enum font, float x, float y, float width, uint32_t color,
                     const char *);
float text_paragraph_height(enum font, float width, const char *);

#endif
