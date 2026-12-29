/* Life cycle, frames and theme. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "vkui/vulkan.h"

struct vkui *vkui_create(const struct vkui_config *config)
{
        struct vkui *ui = calloc(1, sizeof *ui);

        if (!ui)
                return NULL;
        ui->theme = vkui_default_theme(false, 0x2196F3);
        if (vkui_text_create(ui, config) &&
            vkui_set_density(ui, config->density > 0 ? config->density : 1))
                return ui;
        vkui_destroy(ui);
        return NULL;
}

void vkui_destroy(struct vkui *ui)
{
        if (!ui)
                return;
        vkui_detach(ui);
        vkui_text_destroy(ui);
        free(ui->vertices);
        free(ui->draws);
        free(ui->memory);
        free(ui);
}

bool vkui_set_density(struct vkui *ui, float density)
{
        if (vkui_is_attached(ui)) {
                strcpy(ui->error, "The density can only change while detached");
                return false;
        }
        if (!(density > 0) || !vkui_text_pack(ui, density)) {
                strcpy(ui->error, "The font does not fit in the atlas");
                return false;
        }
        ui->density = density;
        return true;
}

const char *vkui_error(const struct vkui *ui)
{
        return ui->error;
}

void vkui_begin(struct vkui *ui, const struct vkui_frame *frame)
{
        ui->frame = *frame;
        ui->frame.touch = NULL;
        ui->dt = vkui_clamp((float)(frame->time - ui->last_time), 0, 0.05f);
        ui->last_time = frame->time;
        ui->animating = false;
        ui->had_modal = ui->modal;
        ui->modal = false;
        vkui_draw_begin(ui);
        vkui_input_begin(ui, frame->touch);
        vkui_input_mute(ui, ui->had_modal);
}

void vkui_end(struct vkui *ui)
{
        vkui_input_end(ui);
}

const struct vkui_frame *vkui_current_frame(const struct vkui *ui)
{
        return &ui->frame;
}

void vkui_animate(struct vkui *ui)
{
        ui->animating = true;
}

bool vkui_is_animating(const struct vkui *ui)
{
        return ui->animating;
}

struct vkui_theme vkui_default_theme(bool dark, uint32_t accent)
{
        struct vkui_theme t = { .dark = dark };

        if (dark) {
                t.background = vkui_rgb(0x000000);
                t.surface = vkui_rgb(0x17171A);
                t.text = vkui_rgb(0xF5F5F7);
                t.muted = vkui_rgb(0xA3A3AA);
                t.control = vkui_rgb(0x2A2A2F);
                t.error = vkui_rgb(0xFF8A80);
        } else {
                t.background = vkui_rgb(0xF1F1F4);
                t.surface = vkui_rgb(0xFFFFFF);
                t.text = vkui_rgb(0x111114);
                t.muted = vkui_rgb(0x63636B);
                t.control = vkui_rgb(0xE9E9EE);
                t.error = vkui_rgb(0xC62828);
        }
        t.accent = vkui_rgb(accent);
        t.on_accent = vkui_rgb(vkui_is_light(t.accent) ? 0x111114 : 0xFFFFFF);
        return t;
}

void vkui_set_theme(struct vkui *ui, const struct vkui_theme *t)
{
        ui->theme = *t;
}

const struct vkui_theme *vkui_theme(const struct vkui *ui)
{
        return &ui->theme;
}

float vkui_dp(const struct vkui *ui, float dp)
{
        return dp * ui->density;
}

float vkui_clamp(float v, float min, float max)
{
        return v < min ? min : v > max ? max : v;
}

bool vkui_grow(void **items, size_t *cap, size_t count, size_t size)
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
