#include "android/app.h"

/* only the first finger counts; returns true if the event was used */
static bool read_touch(struct app *app, AInputEvent *event)
{
        static int32_t finger = -1;
        int32_t id = AMotionEvent_getPointerId(event, 0);
        struct touch_event e = { .x = AMotionEvent_getX(event, 0),
                                 .y = AMotionEvent_getY(event, 0) };

        switch (AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK) {
        case AMOTION_EVENT_ACTION_DOWN:
                finger = id;
                e.pressed = e.down = true;
                break;
        case AMOTION_EVENT_ACTION_MOVE:
                if (id != finger)
                        return true;
                e.down = true;
                break;
        case AMOTION_EVENT_ACTION_UP:
                e.released = id == finger;
                e.cancelled = id != finger;
                break;
        case AMOTION_EVENT_ACTION_CANCEL:
                e.cancelled = true;
                break;
        default:
                return true;
        }
        app_handle_touch(app, &e);
        return true;
}

static bool read_key(struct app *app, AInputEvent *event)
{
        static bool used; /* the release goes where the press went */

        if (AKeyEvent_getKeyCode(event) != AKEYCODE_BACK)
                return false;
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN &&
            AKeyEvent_getRepeatCount(event) == 0) {
                used = ui_back();
                app->dirty = true;
        }
        return used;
}

void events_read(struct app *app)
{
        AInputEvent *event;

        while (app->queue && AInputQueue_getEvent(app->queue, &event) >= 0) {
                bool used = false;

                if (AInputQueue_preDispatchEvent(app->queue, event))
                        continue;
                if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION)
                        used = read_touch(app, event);
                else if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY)
                        used = read_key(app, event);
                AInputQueue_finishEvent(app->queue, event, used);
        }
}
