#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "ui/draw.h"

/* On-screen keyboard: a NativeActivity gets no text from the system one. */

float keyboard_height(void);
/* edits the UTF-8 text in place; cap is its size in bytes */
void keyboard(struct rect, char *text, size_t cap);

#endif
