/* SPDX-License-Identifier: GPL-3.0-only */
/* Life cycle, frames and theme. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include <vulkui/vulkan.h>

VulkUI *vulkui_create(const VulkUIConfig *config)
{
        VulkUI *ui = calloc(1, sizeof *ui);

        if (!ui)
                return NULL;
        ui->theme = vulkui_default_theme(false, 0x2196F3);
        if (vulkui_text_create(ui, config) &&
            vulkui_set_density(ui, config->density > 0 ? config->density : 1))
                return ui;
        vulkui_destroy(ui);
        return NULL;
}

void vulkui_destroy(VulkUI *ui)
{
        if (!ui)
                return;
        vulkui_detach(ui);
        vulkui_text_destroy(ui);
        free(ui->vertices);
        free(ui->draws);
        free(ui->memory);
        free(ui->motions);
        free(ui->ghost.vertices);
        free(ui);
}

bool vulkui_set_density(VulkUI *ui, float density)
{
        if (vulkui_is_attached(ui)) {
                strcpy(ui->error, "The density can only change while detached");
                return false;
        }
        if (!(density > 0) || !vulkui_text_pack(ui, density)) {
                strcpy(ui->error, "The font does not fit in the atlas");
                return false;
        }
        ui->density = density;
        return true;
}

const char *vulkui_error(const VulkUI *ui)
{
        return ui->error;
}

void vulkui_begin(VulkUI *ui, const VulkUIFrame *frame)
{
        const bool moved = ui->frame.width != frame->width ||
                           ui->frame.height != frame->height ||
                           ui->frame.inset_keyboard != frame->inset_keyboard;

        ui->frame = *frame;
        ui->frame.touch = NULL;
        ui->dt = vulkui_clamp((float)(frame->time - ui->last_time), 0, 0.05f);
        ui->last_time = frame->time;
        if (!ui->animating) /* it was waiting, not moving */
                ui->dt = fminf(ui->dt, 0.016f);
        ui->animating = false;
        ui->back = frame->back;
        ui->list = 0;
        ui->had_modal = ui->modal;
        ui->modal = false;
        vulkui_draw_begin(ui);
        vulkui_input_begin(ui, frame->touch);
        vulkui_edit_begin(ui, moved);
        vulkui_input_mute(ui, ui->had_modal);
}

void vulkui_end(VulkUI *ui)
{
        vulkui_modal_ghost(ui);
        vulkui_edit_end(ui);
        vulkui_spring_end(ui);
        vulkui_input_end(ui);
}

bool vulkui_back_pressed(VulkUI *ui)
{
        bool back = ui->back;

        ui->back = false;
        return back;
}

bool vulkui_back_is_unused(const VulkUI *ui)
{
        return ui->back;
}

const VulkUIFrame *vulkui_current_frame(const VulkUI *ui)
{
        return &ui->frame;
}

void vulkui_animate(VulkUI *ui)
{
        ui->animating = true;
}

bool vulkui_is_animating(const VulkUI *ui)
{
        return ui->animating;
}

VulkUITheme vulkui_default_theme(bool dark, uint32_t accent)
{
        VulkUITheme t = { .dark = dark };

        if (dark) {
                t.background = vulkui_rgb(0x000000);
                t.surface = vulkui_rgb(0x17171A);
                t.text = vulkui_rgb(0xF5F5F7);
                t.muted = vulkui_rgb(0xA3A3AA);
                t.control = vulkui_rgb(0x2A2A2F);
                t.error = vulkui_rgb(0xFF8A80);
        } else {
                t.background = vulkui_rgb(0xF1F1F4);
                t.surface = vulkui_rgb(0xFFFFFF);
                t.text = vulkui_rgb(0x111114);
                t.muted = vulkui_rgb(0x63636B);
                t.control = vulkui_rgb(0xE9E9EE);
                t.error = vulkui_rgb(0xC62828);
        }
        t.accent = vulkui_rgb(accent);
        t.on_accent =
                vulkui_rgb(vulkui_is_light(t.accent) ? 0x111114 : 0xFFFFFF);
        return t;
}

void vulkui_set_theme(VulkUI *ui, const VulkUITheme *t)
{
        ui->theme = *t;
}

const VulkUITheme *vulkui_theme(const VulkUI *ui)
{
        return &ui->theme;
}

float vulkui_dp(const VulkUI *ui, float dp)
{
        return dp * ui->density;
}

float vulkui_clamp(float v, float min, float max)
{
        return v < min ? min : v > max ? max : v;
}

bool vulkui_grow(void **items, size_t *cap, size_t count, size_t size)
{
        size_t more = *cap ? *cap * 2 : 64;
        void *p;

        if (count < *cap)
                return true;
        p = realloc(*items, more * size);
        if (!p)
                return false;
        *items = p;
        *cap = more;
        return true;
}
