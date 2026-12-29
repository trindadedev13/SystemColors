#ifndef INPUT_H
#define INPUT_H

#include "ui/draw.h"
#include "ui/ui.h"

/* Who is under the finger. Lists of similar widgets add their index to a base
 * value, so the bases need room between them. */
enum widget_id {
        ID_NONE,
        ID_PAGE, /* scrolling */
        ID_SCRIM,
        ID_APPLY,
        ID_RESTORE,
        ID_CLEAR_EDITS,
        ID_SAVE_THEME,
        /* sheet buttons */
        ID_SHEET_CANCEL,
        ID_SHEET_OK,
        ID_SHEET_EXTRA,
        ID_SHIFT,
        ID_SPACE,
        ID_ERASE,
        /* bases */
        ID_TAB = 50,
        ID_SHOW = 60,
        ID_SPEC = 70,
        ID_STYLE = 80,
        ID_SEED_PICKER = 100,
        ID_COLOR_PICKER = 200,
        ID_PRESET = 300,
        ID_KEY = 400,
        ID_SWATCH = 500,
        ID_THEME_OPEN = 1000,
        ID_THEME_DELETE = 2000
};

/* event may be NULL */
void input_begin(const struct touch_event *);
void input_end(void);

/* while muted no widget reacts: used for what is behind an open sheet */
void input_mute(bool);
/* widgets only react to touches between these heights */
void input_clip(float top, float bottom);

/* true when the finger is lifted over the widget it pressed */
bool input_clicked(int id, struct rect);
/* true while the finger moves a slider, even outside of it; gives the position
 * inside r, from 0 to 1 */
bool input_dragged(int id, struct rect r, float *tx, float *ty);
/* the finger is holding this widget */
bool input_is_held(int id);

struct scroll {
        float offset, velocity;
};

/* Call before the widgets of the page. limit is the largest offset. */
void input_scroll(struct scroll *, float limit, float dt);

#endif
