/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef GALLERY_H
#define GALLERY_H

#include <vulkui/vulkui.h>

typedef enum GalleryModal { NOTHING, DIALOG, SHEET } GalleryModal;

typedef struct Gallery {
        GalleryModal showing;
        int tab, option;
        bool dark, follow_system;
        float volume;
        VulkUIColorPicker picker;
        char name[32], email[64];
} Gallery;

/* It does not know about windows, so the tests can draw it without one. */
void gallery_draw(Gallery *, VulkUI *);

#endif
