#ifndef GALLERY_H
#define GALLERY_H

#include "vkui/vkui.h"

/* One frame of the example. It does not know about Android, so the tests can
 * draw it on a PC too. */
void gallery_frame(struct vkui *, void *);
/* closes what is open; false if there was nothing */
bool gallery_back(void *);

#endif
