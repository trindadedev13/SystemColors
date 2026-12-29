/* SPDX-License-Identifier: GPL-3.0-only */
/* Values that move like a spring until they get where they should be. */
#include <math.h>

#include "internal.h"

/* The ones of Material 3 Expressive. */
static const struct {
        float damping, stiffness;
} springs[] = {
        [VULKUI_SPRING_FAST] = { 0.6f, 800 },
        [VULKUI_SPRING] = { 0.8f, 380 },
        [VULKUI_SPRING_FLAT] = { 1.0f, 1600 },
};

#define STEP 0.004f /* seconds; short enough for the stiffest one */
#define CLOSE 0.002f

static void move(VulkUIMotion *m, float target, VulkUISpring kind, float dt)
{
        float k = springs[kind].stiffness;
        float c = 2 * springs[kind].damping * sqrtf(k);

        while (dt > 0) {
                float h = fminf(dt, STEP);

                m->velocity += (k * (target - m->value) - c * m->velocity) * h;
                m->value += m->velocity * h;
                dt -= h;
        }
}

float vulkui_spring_from(VulkUI *ui, VulkUIID id, int part, float from,
                         float target, VulkUISpring kind)
{
        VulkUIMotion *m = NULL;
        size_t i;

        for (i = 0; i < ui->motion_count && !m; ++i)
                if (ui->motions[i].id == id && ui->motions[i].part == part)
                        m = &ui->motions[i];
        if (!m) {
                if (!vulkui_grow((void **)&ui->motions, &ui->motion_cap,
                                 ui->motion_count, sizeof *ui->motions))
                        return target;
                m = &ui->motions[ui->motion_count++];
                m->id = id;
                m->part = part;
                m->value = from;
                m->velocity = 0;
        } else if (!m->seen) { /* only once a frame */
                move(m, target, kind, ui->dt);
        }
        m->seen = true;
        if (ui->still || (fabsf(m->value - target) < CLOSE &&
                          fabsf(m->velocity) < CLOSE * 10)) {
                m->value = target;
                m->velocity = 0;
        } else {
                vulkui_animate(ui);
        }
        return m->value;
}

float vulkui_spring(VulkUI *ui, VulkUIID id, int part, float target,
                    VulkUISpring kind)
{
        return vulkui_spring_from(ui, id, part, target, target, kind);
}

void vulkui_set_animations(VulkUI *ui, bool on)
{
        ui->still = !on;
}

/* forgets what was not on the screen */
void vulkui_spring_end(VulkUI *ui)
{
        size_t i, n = 0;

        for (i = 0; i < ui->motion_count; ++i) {
                if (!ui->motions[i].seen)
                        continue;
                ui->motions[n] = ui->motions[i];
                ui->motions[n++].seen = false;
        }
        ui->motion_count = n;
}
