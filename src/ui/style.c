#include "ui/style.h"

#include "palette/color.h"
#include "ui/draw.h"

/* tones of accent 1: 200 for the dark theme, 600 for the light one */
#define ACCENT_DARK 4
#define ACCENT_LIGHT 8

struct style style;

void style_update(const int32_t colors[PALETTE_SIZE], bool dark)
{
        uint32_t accent = (uint32_t)colors[dark ? ACCENT_DARK : ACCENT_LIGHT] &
                          0xffffff;

        style.dark = dark;
        if (dark) {
                style.background = rgb(0x000000);
                style.card = rgb(0x17171A);
                style.text = rgb(0xF5F5F7);
                style.muted = rgb(0xA3A3AA);
                style.key = rgb(0x2A2A2F);
                style.error = rgb(0xFF8A80);
        } else {
                style.background = rgb(0xF1F1F4);
                style.card = rgb(0xFFFFFF);
                style.text = rgb(0x111114);
                style.muted = rgb(0x63636B);
                style.key = rgb(0xE9E9EE);
                style.error = rgb(0xC62828);
        }
        style.accent = rgb(accent);
        /* the user may choose any accent: keep the text on it readable */
        style.on_accent = rgb(color_is_light(accent) ? 0x111114 : 0xFFFFFF);
}
