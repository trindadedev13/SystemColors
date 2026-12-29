#include "android_internal.h"

/* only the first finger counts; returns true if the event was used */
static bool read_touch(struct vkui_android *a, AInputEvent *event)
{
        int32_t id = AMotionEvent_getPointerId(event, 0);
        struct vkui_touch e = { .x = AMotionEvent_getX(event, 0),
                                .y = AMotionEvent_getY(event, 0) };

        switch (AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK) {
        case AMOTION_EVENT_ACTION_DOWN:
                a->finger = id;
                e.pressed = e.down = true;
                break;
        case AMOTION_EVENT_ACTION_MOVE:
                if (id != a->finger)
                        return true;
                e.down = true;
                break;
        case AMOTION_EVENT_ACTION_UP:
                e.released = id == a->finger;
                e.cancelled = id != a->finger;
                break;
        case AMOTION_EVENT_ACTION_CANCEL:
                e.cancelled = true;
                break;
        default:
                return true;
        }
        vkui_android_touch(a, &e);
        return true;
}

static bool read_key(struct vkui_android *a, AInputEvent *event)
{
        if (AKeyEvent_getKeyCode(event) != AKEYCODE_BACK)
                return false;
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN &&
            AKeyEvent_getRepeatCount(event) == 0) {
                a->back_used = a->app->back && a->app->back(a->app->user);
                a->dirty = true;
        }
        return a->back_used;
}

void vkui_android_read_events(struct vkui_android *a)
{
        AInputEvent *event;

        while (a->queue && AInputQueue_getEvent(a->queue, &event) >= 0) {
                bool used = false;

                if (AInputQueue_preDispatchEvent(a->queue, event))
                        continue;
                if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION)
                        used = read_touch(a, event);
                else if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY)
                        used = read_key(a, event);
                AInputQueue_finishEvent(a->queue, event, used);
        }
}
