#include "ui/input.h"

#include <math.h>

static const struct touch_event no_touch = { .x = -1e6f, .y = -1e6f };

static struct touch_event real; /* what happened */
static struct touch_event touch; /* what the widgets see */
static int held = ID_NONE;
static bool held_is_slider;
static float clip_top, clip_bottom;
static float press_y, last_y;

void input_begin(const struct touch_event *e)
{
        real = e ? *e : no_touch;
        if (real.cancelled) {
                held = ID_NONE;
                real = no_touch;
        }
        if (real.pressed) {
                held = ID_NONE;
                held_is_slider = false;
                press_y = last_y = real.y;
        }
        touch = real;
}

void input_end(void)
{
        if (real.released)
                held = ID_NONE;
}

void input_mute(bool muted)
{
        touch = muted ? no_touch : real;
}

void input_clip(float top, float bottom)
{
        clip_top = top;
        clip_bottom = bottom;
}

static bool touches(struct rect r)
{
        return touch.x >= r.x && touch.x < r.x + r.w && touch.y >= r.y &&
               touch.y < r.y + r.h && touch.y >= clip_top &&
               touch.y < clip_bottom;
}

bool input_clicked(int id, struct rect r)
{
        /* the last widget drawn wins, because it is the one on top */
        if (touch.pressed && touches(r)) {
                held = id;
                held_is_slider = false;
        }
        return touch.released && held == id && touches(r);
}

bool input_dragged(int id, struct rect r, float *tx, float *ty)
{
        if (touch.pressed && touches(r)) {
                held = id;
                held_is_slider = true;
        }
        if (held != id || !(touch.down || touch.released))
                return false;
        *tx = clampf((touch.x - r.x) / r.w, 0, 1);
        *ty = clampf((touch.y - r.y) / r.h, 0, 1);
        return true;
}

bool input_is_held(int id)
{
        return held == id;
}

void input_scroll(struct scroll *s, float limit, float dt)
{
        if (touch.pressed) {
                s->velocity = 0;
                if (touch.y >= clip_top && touch.y < clip_bottom)
                        held = ID_PAGE;
        } else if (touch.down) {
                /* moving away from a button turns the gesture into scrolling */
                if (held != ID_NONE && held != ID_PAGE && !held_is_slider &&
                    fabsf(touch.y - press_y) > dp(10)) {
                        held = ID_PAGE;
                        last_y = touch.y;
                }
                if (held == ID_PAGE) {
                        float dy = last_y - touch.y;

                        s->offset += dy;
                        if (dt > 0.001f)
                                s->velocity =
                                        s->velocity * 0.4f + 0.6f * dy / dt;
                        last_y = touch.y;
                }
        } else if (s->velocity != 0) {
                s->offset += s->velocity * dt;
                s->velocity *= expf(-4 * dt);
                if (fabsf(s->velocity) < dp(15) || s->offset <= 0 ||
                    s->offset >= limit)
                        s->velocity = 0;
        }
        s->offset = clampf(s->offset, 0, limit);
}
