#ifndef WIDGETS_H
#define WIDGETS_H

#include "ui/draw.h"
#include "ui/input.h"
#include "ui/style.h"
#include "ui/text.h"

#define BUTTON_HEIGHT 52 /* dp */

enum button_kind { BUTTON_NORMAL, BUTTON_PRIMARY, BUTTON_DANGER };

/* returns true when clicked */
bool button(int id, struct rect, const char *label, enum button_kind,
            bool enabled);

/* n options side by side, with ids from first_id on; returns the selected one,
 * which changes if another was clicked */
int segmented(struct rect, int first_id, const char *const *labels, int n,
              int selected);

/* splits r into n columns with a gap and returns column i */
struct rect column(struct rect r, int i, int n, float gap);

#endif
