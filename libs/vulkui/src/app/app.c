/* SPDX-License-Identifier: GPL-3.0-only */
/* The loop: turns what happens into frames, the same way in every system. */
#include "app_internal.h"

#include <stdlib.h>
#include <string.h>

#define MAX_FAILURES 3

/* ---- events ---- */

static VulkUIEvent *last_event(VulkUIApp *app)
{
        return app->event_count > app->event_first ?
                       &app->events[app->event_count - 1] :
                       NULL;
}

static bool is_move(const VulkUIEvent *e)
{
        return e && e->kind == EVENT_TOUCH && e->touch.down &&
               !e->touch.pressed && !e->touch.cancelled;
}

void vulkui_app_push(VulkUIApp *app, const VulkUIEvent *e)
{
        VulkUIEvent *last = last_event(app);

        /* of a drag, only where the finger is now matters */
        if (is_move(last) && is_move(e)) {
                *last = *e;
                return;
        }
        if (app->event_first == app->event_count)
                app->event_first = app->event_count = 0;
        if (app->event_count == app->event_cap) {
                size_t cap = app->event_cap ? app->event_cap * 2 : 32;
                VulkUIEvent *more = realloc(app->events, cap * sizeof *more);

                if (!more) {
                        free(e->text);
                        return;
                }
                app->events = more;
                app->event_cap = cap;
        }
        app->events[app->event_count++] = *e;
}

void vulkui_app_event(VulkUIApp *app, VulkUIEventKind kind)
{
        vulkui_app_push(app, &(VulkUIEvent){ .kind = kind });
}

void vulkui_app_touch(VulkUIApp *app, const VulkUITouch *touch)
{
        vulkui_app_push(app,
                        &(VulkUIEvent){ .kind = EVENT_TOUCH, .touch = *touch });
        if (touch->released)
                vulkui_app_event(app, EVENT_NOTHING);
}

/* ---- life cycle ---- */

VulkUI *vulkui_open(VulkUIApp *app, const VulkUIAppConfig *config)
{
        VulkUIConfig c = { 0 };
        void *font = NULL;
        bool still = false;

        if (config)
                app->config = *config;
        if (!app->config.title)
                app->config.title = "VulkUI";
        if (!vulkui_os_open(app, &c.density, &still))
                return NULL;

        c.font = app->config.font;
        c.font_size = app->config.font_size;
        memcpy(c.text_sizes, app->config.text_sizes, sizeof c.text_sizes);
        if (!c.font)
                c.font = font = vulkui_os_font(&c.font_size);
        if (c.font)
                app->ui = vulkui_create(&c);
        free(font);
        app->config.font = NULL; /* it was copied */
        if (!app->ui) {
                vulkui_os_log(app, "No usable font");
                return NULL;
        }
        vulkui_set_animations(app->ui, !still);
        app->dirty = true;
        return app->ui;
}

void vulkui_app_close(VulkUIApp *app)
{
        for (; app->event_first < app->event_count; ++app->event_first)
                free(app->events[app->event_first].text);
        free(app->events);
        app->events = NULL;
        app->event_first = app->event_count = app->event_cap = 0;
        vulkui_destroy(app->ui);
        app->ui = NULL;
}

void vulkui_app_attach(VulkUIApp *app)
{
        VulkUISurface surface = { 0 };

        vulkui_detach(app->ui);
        if (!vulkui_os_surface(app, &surface))
                return;
        while (app->failures < MAX_FAILURES &&
               !vulkui_attach(app->ui, &surface)) {
                vulkui_os_log(app, vulkui_error(app->ui));
                ++app->failures;
        }
        if (!vulkui_is_attached(app->ui))
                app->quit = true;
        app->dirty = true;
}

/* ---- frames ---- */

/* the keyboard only has to know what it did not do itself */
static void update_keyboard(VulkUIApp *app)
{
        VulkUIEditing e = { 0 };
        bool editing = vulkui_editing(app->ui, &e);

        if (e.id == app->edited && e.revision == app->revision)
                return;
        if (editing || app->edited != 0)
                vulkui_os_keyboard(app, editing ? &e : NULL);
        app->edited = e.id;
        app->revision = e.revision;
}

static void present(VulkUIApp *app)
{
        switch (vulkui_present(app->ui)) {
        case VULKUI_OK:
                app->dirty = vulkui_is_animating(app->ui);
                app->shown = true;
                app->failures = 0;
                break;
        case VULKUI_RETRY:
                app->dirty = true;
                break;
        case VULKUI_FAILED: /* the GPU may be lost: start again */
                vulkui_os_log(app, vulkui_error(app->ui));
                ++app->failures;
                vulkui_app_attach(app);
                break;
        }
}

static void end_frame(VulkUIApp *app)
{
        app->drawing = false;
        vulkui_end(app->ui);
        if (vulkui_back_is_unused(app->ui))
                vulkui_os_back(app);
        update_keyboard(app);
        if (app->presenting)
                present(app);
        else
                app->dirty = true;
        free(app->current.text);
        app->current.text = NULL;
}

static void begin_frame(VulkUIApp *app, const VulkUIEvent *e, bool presenting)
{
        VulkUIFrame frame = { 0 };
        uint32_t width, height;

        app->current = *e;
        app->presenting = presenting;
        app->drawing = true;
        if (e->kind != EVENT_NOTHING)
                app->left = e->kind == EVENT_LEAVE;

        switch (e->kind) {
        case EVENT_TEXT:
                vulkui_edit_set(app->ui, e->text, e->cursor);
                break;
        case EVENT_INSERT:
                vulkui_edit_insert(app->ui, e->text);
                break;
        case EVENT_KEY:
                vulkui_edit_key(app->ui, e->key);
                break;
        case EVENT_KEYBOARD_CLOSED:
                vulkui_focus(app->ui, 0);
                break;
        default:
                break;
        }

        if (vulkui_is_attached(app->ui)) {
                vulkui_surface_size(app->ui, &width, &height);
                frame.width = (float)width;
                frame.height = (float)height;
        } else { /* leaving */
                frame = *vulkui_current_frame(app->ui);
        }
        vulkui_os_frame(app, &frame);
        frame.touch = e->kind == EVENT_TOUCH ? &app->current.touch : NULL;
        frame.back = e->kind == EVENT_BACK;
        vulkui_begin(app->ui, &frame);
}

bool vulkui_next_frame(VulkUIApp *app)
{
        static const VulkUIEvent nothing = { .kind = EVENT_NOTHING };

        if (!app->ui)
                return false;
        if (app->drawing)
                end_frame(app);
        for (;;) {
                bool visible = vulkui_os_is_visible(app);
                bool idle = app->event_first == app->event_count &&
                            !(app->dirty && visible) && !app->quit;

                vulkui_os_poll(app, idle);
                visible = vulkui_os_is_visible(app);
                if (app->event_first < app->event_count) {
                        VulkUIEvent e = app->events[app->event_first++];

                        /* before the first frame there is nothing to touch,
                         * nor to save */
                        if (app->shown && (visible || e.kind == EVENT_LEAVE ||
                                           e.kind == EVENT_SETTINGS)) {
                                begin_frame(app, &e, false);
                                return true;
                        }
                        free(e.text);
                } else if (app->quit) {
                        VulkUIEvent leave = { .kind = EVENT_LEAVE };

                        if (!app->shown || app->left)
                                return false;
                        begin_frame(app, &leave, false);
                        return true;
                } else if (app->dirty && visible) {
                        begin_frame(app, &nothing, true);
                        return true;
                }
        }
}

bool vulkui_is_leaving(const VulkUIApp *app)
{
        return app->current.kind == EVENT_LEAVE;
}

bool vulkui_settings_changed(const VulkUIApp *app)
{
        return app->current.kind == EVENT_SETTINGS;
}
