#ifndef CAPTURE_H
#define CAPTURE_H

#include <stdint.h>

/* RGBA pixels of the last frame; the caller frees them */
uint8_t *renderer_capture(uint32_t *width, uint32_t *height);

#endif
