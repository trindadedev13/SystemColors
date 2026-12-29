/* SPDX-License-Identifier: GPL-3.0-only */
/* The text being typed. Only one field at a time has it: the focus.
 *
 * What is typed goes to a copy, because the text of the program is only within
 * reach when vulkui_text_field() is called. */
#include <math.h>
#include <string.h>

#include "internal.h"

/* length of the longest beginning of s that fits, without cutting a character */
static size_t fit(const char *s, size_t length, size_t max)
{
        if (length <= max)
                return length;
        while (max > 0 && ((unsigned char)s[max] & 0xC0) == 0x80)
                --max;
        return max;
}

static size_t previous(const char *s, size_t i)
{
        while (i > 0 && ((unsigned char)s[--i] & 0xC0) == 0x80)
                ;
        return i;
}

static size_t next(const char *s, size_t i)
{
        if (s[i] != '\0')
                ++i;
        while (((unsigned char)s[i] & 0xC0) == 0x80)
                ++i;
        return i;
}

static void set_text(VulkUIEdit *e, const char *text, size_t cursor)
{
        size_t n = fit(text, strlen(text), e->size - 1);

        memmove(e->text, text, n);
        e->text[n] = '\0';
        e->cursor = fit(e->text, cursor, n);
}

/* ---- for who has the keyboard ---- */

bool vulkui_editing(const VulkUI *ui, VulkUIEditing *out)
{
        const VulkUIEdit *e = &ui->edit;

        if (e->id == 0)
                return false;
        out->id = e->id;
        out->text = e->text;
        out->cursor = e->cursor;
        out->max_length = e->size - 1;
        out->kind = e->kind;
        out->revision = e->revision;
        return true;
}

void vulkui_edit_set(VulkUI *ui, const char *text, size_t cursor)
{
        VulkUIEdit *e = &ui->edit;

        if (e->id == 0)
                return;
        if (strcmp(e->text, text) != 0)
                e->changed = true;
        set_text(e, text, cursor);
}

void vulkui_edit_insert(VulkUI *ui, const char *text)
{
        VulkUIEdit *e = &ui->edit;
        size_t length = strlen(e->text), n = strcspn(text, "\r\n");

        if (e->id == 0)
                return;
        n = fit(text, n, e->size - 1 - length);
        if (n == 0)
                return;
        memmove(e->text + e->cursor + n, e->text + e->cursor,
                length - e->cursor + 1);
        memcpy(e->text + e->cursor, text, n);
        e->cursor += n;
        e->changed = true;
}

static void erase(VulkUIEdit *e, size_t from, size_t to)
{
        if (from == to)
                return;
        memmove(e->text + from, e->text + to, strlen(e->text + to) + 1);
        e->cursor = from;
        e->changed = true;
}

void vulkui_edit_key(VulkUI *ui, VulkUIKey key)
{
        VulkUIEdit *e = &ui->edit;

        if (e->id == 0)
                return;
        switch (key) {
        case VULKUI_KEY_BACKSPACE:
                erase(e, previous(e->text, e->cursor), e->cursor);
                break;
        case VULKUI_KEY_DELETE:
                erase(e, e->cursor, next(e->text, e->cursor));
                break;
        case VULKUI_KEY_LEFT:
                e->cursor = previous(e->text, e->cursor);
                break;
        case VULKUI_KEY_RIGHT:
                e->cursor = next(e->text, e->cursor);
                break;
        case VULKUI_KEY_HOME:
                e->cursor = 0;
                break;
        case VULKUI_KEY_END:
                e->cursor = strlen(e->text);
                break;
        case VULKUI_KEY_ENTER:
                vulkui_focus(ui, 0);
                break;
        }
}

/* ---- focus ---- */

void vulkui_focus(VulkUI *ui, VulkUIID id)
{
        ui->edit.wanted = id;
        if (id == 0)
                ui->edit.id = 0;
        else
                vulkui_animate(ui);
}

void vulkui_edit_begin(VulkUI *ui, bool moved)
{
        ui->edit.seen = ui->edit.taken = false;
        if (moved)
                ui->edit.reveal = true;
}

void vulkui_edit_end(VulkUI *ui)
{
        VulkUIEdit *e = &ui->edit;
        /* the tap may be what gave it the focus */
        bool tap = ui->real.released && !e->taken && ui->held != e->id &&
                   fabsf(ui->real.y - ui->press_y) < vulkui_dp(ui, 10);

        /* a tap somewhere else, or the field is gone */
        if (tap || !e->seen)
                e->id = 0;
}

static void take_focus(VulkUIEdit *e, VulkUIID id, const char *text,
                       size_t size, VulkUIInput kind)
{
        e->id = id;
        e->wanted = 0;
        e->taken = true;
        e->kind = kind;
        e->size = size < sizeof e->text ? size : sizeof e->text;
        e->changed = false;
        e->reveal = true;
        e->scroll = 0;
        set_text(e, text, strlen(text));
        ++e->revision;
}

/* text and what is being edited become the same; true if text changed */
static bool sync(VulkUIEdit *e, char *text, size_t size)
{
        if (e->changed) {
                e->changed = false;
                if (strcmp(text, e->text) == 0)
                        return false;
                memcpy(text, e->text, fit(e->text, strlen(e->text), size - 1));
                text[fit(e->text, strlen(e->text), size - 1)] = '\0';
                return true;
        }
        if (strcmp(text, e->text) != 0) { /* the program changed it */
                set_text(e, text, strlen(text));
                ++e->revision;
        }
        return false;
}

/* ---- the field ---- */

/* the position between two characters that is closest to x */
static size_t cursor_at(const VulkUI *ui, VulkUIFont f, const char *s, float x)
{
        size_t i = 0;

        while (s[i] != '\0') {
                size_t j = next(s, i);
                float middle = (vulkui_text_width_n(ui, f, s, i) +
                                vulkui_text_width_n(ui, f, s, j)) /
                               2;

                if (x < middle)
                        break;
                i = j;
        }
        return i;
}

/* baseline: from the top of r */
static void draw(VulkUI *ui, VulkUIFont f, VulkUIRect r, float baseline,
                 const char *text, bool focused)
{
        const VulkUITheme *t = &ui->theme;
        float x = r.x, y = r.y + baseline, h = vulkui_text_size(ui, f) * 1.3f;
        VulkUIRect clip = { r.x - vulkui_dp(ui, 2), r.y, r.w + vulkui_dp(ui, 4),
                            r.h };
        VulkUIRect cursor = { 0, y - h * 0.77f, vulkui_dp(ui, 2), h };
        float at;

        if (!focused) {
                vulkui_text_fit(ui, f, x, y, r.w, t->text, text, false);
                return;
        }
        /* long texts move, to keep the cursor in sight */
        at = vulkui_text_width_n(ui, f, text, ui->edit.cursor);
        ui->edit.scroll = fmaxf(ui->edit.scroll, at - r.w);
        ui->edit.scroll = fminf(ui->edit.scroll, at);
        x -= ui->edit.scroll;
        cursor.x = x + at;
        vulkui_push_clip(ui, clip);
        vulkui_text(ui, f, x, y, t->text, text, false);
        vulkui_draw_rect(ui, cursor, vulkui_dp(ui, 1), t->accent);
        vulkui_pop_clip(ui);
}

bool vulkui_text_edit(VulkUI *ui, VulkUIID id, VulkUIRect r, VulkUIFont f,
                      float baseline, char *text, size_t size, VulkUIInput kind)
{
        VulkUIEdit *e = &ui->edit;
        float pad = vulkui_dp(ui, 16);
        VulkUIRect inner = { r.x + pad, r.y, r.w - 2 * pad, r.h };
        bool clicked = vulkui_clicked(ui, id, r), changed = false;

        if (size == 0)
                return false;
        if (e->id != id && (clicked || e->wanted == id))
                take_focus(e, id, text, size, kind);
        else if (e->id == id)
                changed = sync(e, text, size);

        if (e->id == id) {
                e->seen = true;
                if (clicked) {
                        e->cursor =
                                cursor_at(ui, f, e->text,
                                          ui->touch.x - inner.x + e->scroll);
                        ++e->revision;
                }
                if (e->reveal) {
                        e->reveal = false;
                        vulkui_reveal(ui, r);
                }
        }
        draw(ui, f, inner, baseline, text, e->id == id);
        return changed;
}

/* The label is in the place of the text while there is none, and goes to the
 * top, smaller, to make room for it. */
static void draw_label(VulkUI *ui, VulkUIRect r, const char *label, float up,
                       VulkUIColor color)
{
        float ratio = vulkui_text_size(ui, VULKUI_FONT_LABEL) /
                      vulkui_text_size(ui, VULKUI_FONT_BUTTON);
        float x = r.x + vulkui_dp(ui, 16), y = r.y + r.h / 2 + vulkui_dp(ui, 6);
        size_t vertex = ui->vertex_count;

        vulkui_text_fit(ui, VULKUI_FONT_BUTTON, x, y, r.w - vulkui_dp(ui, 32),
                        color, label, false);
        vulkui_transform(ui, vertex, ui->draw_count, x, y, 1 + (ratio - 1) * up,
                         -vulkui_dp(ui, 14) * up, 1);
}

bool vulkui_text_field(VulkUI *ui, VulkUIID id, VulkUIRect r, char *text,
                       size_t size, const VulkUITextField *field)
{
        static const VulkUITextField plain;
        const VulkUITheme *t = &ui->theme;
        const VulkUITextField *o = field ? field : &plain;
        float middle = r.h / 2 + vulkui_dp(ui, 6), focus, up;
        bool focused, changed;
        VulkUIColor line;

        vulkui_draw_rect(ui, r, vulkui_dp(ui, 16), t->control);
        changed = vulkui_text_edit(ui, id, r, VULKUI_FONT_BUTTON,
                                   middle + (o->label ? vulkui_dp(ui, 9) : 0),
                                   text, size, o->input);
        focused = ui->edit.id == id;
        focus = vulkui_spring(ui, id, PART_ON, focused ? 1 : 0,
                              VULKUI_SPRING_FLAT);
        up = vulkui_spring(ui, id, PART_LABEL,
                           focused || text[0] != '\0' ? 1 : 0, VULKUI_SPRING);
        line = o->error ? t->error : t->accent;
        if (o->label)
                draw_label(ui, r, o->label, up,
                           o->error ? t->error :
                                      vulkui_mix(t->muted, t->accent,
                                                 vulkui_clamp(focus, 0, 1)));
        if (o->hint && text[0] == '\0' && (focused || !o->label))
                vulkui_text_fit(
                        ui, VULKUI_FONT_BUTTON, r.x + vulkui_dp(ui, 16),
                        r.y + middle + (o->label ? vulkui_dp(ui, 9) : 0),
                        r.w - vulkui_dp(ui, 32),
                        vulkui_with_alpha(t->muted, 0.6f), o->hint, false);
        if (o->error || focus > 0.01f)
                vulkui_draw_outline(
                        ui, r, vulkui_dp(ui, 16), vulkui_dp(ui, 2),
                        o->error ? line :
                                   vulkui_with_alpha(line, vulkui_clamp(focus,
                                                                        0, 1)));
        return changed;
}
