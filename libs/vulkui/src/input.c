/* SPDX-License-Identifier: GPL-3.0-only */
/* Turns the touch into clicks, drags and scrolling. */
#include <math.h>

#include "internal.h"

/* never inside of anything */
static const VulkUITouch no_touch = { .x = -1e9f, .y = -1e9f };

void vulkui_input_begin(VulkUI *ui, const VulkUITouch *t)
{
        ui->real = t ? *t : no_touch;
        if (ui->real.cancelled) {
                ui->held = 0;
                ui->real = no_touch;
        }
        if (ui->real.pressed) {
                ui->held = 0;
                ui->held_is_slider = false;
                ui->press_y = ui->last_y = ui->real.y;
        }
        ui->touch = ui->real;
}

void vulkui_input_end(VulkUI *ui)
{
        if (ui->real.released)
                ui->held = 0;
}

void vulkui_input_mute(VulkUI *ui, bool muted)
{
        ui->touch = muted ? no_touch : ui->real;
}

static bool inside(VulkUIRect r, float x, float y)
{
        return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static bool touches(const VulkUI *ui, VulkUIRect r)
{
        return inside(r, ui->touch.x, ui->touch.y) &&
               inside(vulkui_clip(ui), ui->touch.x, ui->touch.y);
}

bool vulkui_clicked(VulkUI *ui, VulkUIID id, VulkUIRect r)
{
        /* the last widget drawn wins, because it is the one on top */
        if (ui->touch.pressed && touches(ui, r)) {
                ui->held = id;
                ui->held_is_slider = false;
        }
        return ui->touch.released && id != 0 && ui->held == id &&
               touches(ui, r);
}

bool vulkui_dragged(VulkUI *ui, VulkUIID id, VulkUIRect r, float *tx, float *ty)
{
        if (ui->touch.pressed && touches(ui, r)) {
                ui->held = id;
                ui->held_is_slider = true;
        }
        if (ui->held != id || !(ui->touch.down || ui->touch.released))
                return false;
        *tx = vulkui_clamp((ui->touch.x - r.x) / r.w, 0, 1);
        *ty = vulkui_clamp((ui->touch.y - r.y) / r.h, 0, 1);
        return true;
}

bool vulkui_is_held(const VulkUI *ui, VulkUIID id)
{
        return id != 0 && ui->held == id;
}

void vulkui_input_scroll(VulkUI *ui, VulkUIMemory *m, float limit)
{
        const VulkUITouch *t = &ui->touch;

        if (t->scroll != 0 && inside(vulkui_clip(ui), t->x, t->y)) {
                m->offset += t->scroll;
                m->velocity = 0;
        }

        if (t->pressed) {
                if (inside(vulkui_clip(ui), t->x, t->y)) {
                        m->velocity = 0;
                        ui->held = m->id;
                }
        } else if (t->down) {
                /* moving away from a button turns the gesture into scrolling */
                if (ui->held != 0 && ui->held != m->id && !ui->held_is_slider &&
                    inside(vulkui_clip(ui), t->x, ui->press_y) &&
                    fabsf(t->y - ui->press_y) > vulkui_dp(ui, 10)) {
                        ui->held = m->id;
                        ui->last_y = t->y;
                }
                if (ui->held == m->id) {
                        float dy = ui->last_y - t->y;

                        m->offset += dy;
                        if (ui->dt > 0.001f)
                                m->velocity =
                                        m->velocity * 0.4f + 0.6f * dy / ui->dt;
                        ui->last_y = t->y;
                }
        } else if (m->velocity != 0) {
                m->offset += m->velocity * ui->dt;
                m->velocity *= expf(-4 * ui->dt);
                if (fabsf(m->velocity) < vulkui_dp(ui, 15) || m->offset <= 0 ||
                    m->offset >= limit)
                        m->velocity = 0;
                else
                        vulkui_animate(ui);
        }
        m->offset = vulkui_clamp(m->offset, 0, limit);
}
