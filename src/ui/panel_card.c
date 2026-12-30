/* SPDX-License-Identifier: GPL-3.0-only */
/* The quick panel of One UI with the colors of a palette, before applying it.
 * Only for One UI: other Androids have another panel. */
#include "strings.h"
#include "ui/pages.h"

#include <vulkui/icons.h>

#define PADDING 16
#define PANEL_WIDTH 264 /* dp */

/* The places below are in pixels of a picture of the real panel, this wide. */
#define PICTURE_WIDTH 923.0f
#define PICTURE_TOP 190.0f /* what is above is the status bar */
#define PICTURE_BOTTOM 1905.0f

/* What follows the palette. Samsung does not say which tones it uses: these
 * give the colors of pictures of the panel with a red palette and a gray one. */
#define TONE_ON 5 /* 400 of accent 1 */
#define TONE_CARD 10 /* 800 of accent 1, over the wallpaper */
#define CARD_ALPHA 0.20f
#define OFF_ICON_ALPHA 0.48f

/* with a palette that has no color, what is on is white, with dark icons */
#define GRAY_ON 0xFBFAFF
#define GRAY_ON_ICON 0x313131

/* The rest is glass, and its color comes from the wallpaper. */
#define WALLPAPER 0xC8C8C8
#define TRACK 0xD6D6D6
#define TRACK_EDGE 0xBEBEBE
#define TEXT 0xFCFCFE
#define TEXT_FAINT 0xE0E0E0
#define SIM_CARD 0x3478F6

/* styles of text that the app does not use, with the sizes of the panel */
#define FONT_CLOCK VULKUI_DISPLAY_LARGE
#define FONT_NAME VULKUI_DISPLAY_MEDIUM
#define FONT_SMALL VULKUI_DISPLAY_SMALL

struct panel {
        VulkUI *ui;
        float x, y, scale;
        VulkUIColor on, on_icon, slider_icon;
        VulkUIColor card, card_edge;
        VulkUIColor off, off_icon;
};

static VulkUIRect place(const struct panel *p, float x, float y, float w,
                        float h)
{
        return (VulkUIRect){ p->x + x * p->scale,
                             p->y + (y - PICTURE_TOP) * p->scale, w * p->scale,
                             h * p->scale };
}

/* size: height of the letters in the picture */
static void set_font(const struct panel *p, VulkUIFont font, float size)
{
        float dp = size * p->scale / vulkui_dp(p->ui, 1);
        const VulkUITextStyle style = { .size = dp,
                                        .line_height = dp * 1.3f,
                                        .weight = 400,
                                        .bold_weight = 700 };

        vulkui_set_text_style(p->ui, font, &style);
}

static void text(const struct panel *p, VulkUIFont font, float x, float middle,
                 float w, VulkUIAlign align, uint32_t color, const char *s,
                 bool bold)
{
        vulkui_label(p->ui, font, place(p, x, middle - 25, w, 50), align,
                     vulkui_rgb(color), s, bold);
}

/* x, y: the middle */
static void icon(const struct panel *p, VulkUIIcon i, float x, float y,
                 float size, VulkUIColor color)
{
        vulkui_icon(p->ui, i, place(p, x - size / 2, y - size / 2, size, size),
                    color);
}

static void circle(const struct panel *p, float x, float y, float radius,
                   VulkUIColor color)
{
        VulkUIRect r = place(p, x, y, radius, radius);

        vulkui_draw_circle(p->ui, r.x, r.y, r.w, color);
}

static void glass(const struct panel *p, float x, float y, float w, float h,
                  float radius, VulkUIColor color, VulkUIColor edge)
{
        VulkUIRect r = place(p, x, y, w, h);

        vulkui_draw_rect(p->ui, r, radius * p->scale, color);
        vulkui_draw_outline(p->ui, r, radius * p->scale, 2 * p->scale,
                            edge);
}

/* a wide button: a circle with an icon, a name and what is below it */
static void wide_button(const struct panel *p, float x, float y, VulkUIIcon i,
                        const char *name, const char *about, bool on)
{
        const float middle = y + 85;

        glass(p, x, y, 401, 169, 84, p->card, p->card_edge);
        circle(p, x + 85, middle, 60, on ? p->on : p->off);
        icon(p, i, x + 85, middle, 76, on ? p->on_icon : p->off_icon);
        text(p, FONT_NAME, x + 160, about ? middle - 17 : middle, 225,
             VULKUI_LEFT, TEXT, name, false);
        if (about)
                text(p, FONT_SMALL, x + 160, middle + 22, 225, VULKUI_LEFT,
                     TEXT_FAINT, about, false);
}

static void flashlight(const struct panel *p, float x, float y)
{
        const VulkUIColor color = p->off_icon;

        vulkui_draw_rect(p->ui, place(p, x - 19, y - 24, 38, 22), 5 * p->scale,
                         color);
        vulkui_draw_rect(p->ui, place(p, x - 11, y - 10, 22, 47), 4 * p->scale,
                         color);
        circle(p, x, y + 12, 4, p->off);
}

static void buttons(const struct panel *p)
{
        static const VulkUIIcon icons[2][4] = {
                { VULKUI_ICON_LOCK, VULKUI_ICON_FLIGHT, 0,
                  VULKUI_ICON_SWAP_VERT },
                { VULKUI_ICON_NOTIFICATIONS_OFF, VULKUI_ICON_BATTERY_FULL,
                  VULKUI_ICON_PLACE, VULKUI_ICON_VIDEOCAM }
        };
        int row, i;

        glass(p, 46, 528, 831, 365, 84, p->card, p->card_edge);
        for (row = 0; row < 2; ++row) {
                for (i = 0; i < 4; ++i) {
                        const float x = 176 + 189.7f * (float)i;
                        const float y = 635 + 151 * (float)row;

                        circle(p, x, y, 64, p->off);
                        if (icons[row][i])
                                icon(p, icons[row][i] | VULKUI_ICON_FILLED, x,
                                     y, 76, p->off_icon);
                        else
                                flashlight(p, x, y);
                }
        }
        vulkui_draw_rect(p->ui, place(p, 421, 870, 81, 8), 4 * p->scale,
                         p->card_edge);
}

static void slider(const struct panel *p, float y, float value, VulkUIIcon i,
                   VulkUIIcon side)
{
        const VulkUIRect track = place(p, 46, y, 617, 149);

        glass(p, 46, y, 617, 149, 74.5f, vulkui_rgb(TRACK),
              vulkui_rgb(TRACK_EDGE));
        vulkui_push_round_clip(p->ui, track, track.h / 2);
        vulkui_draw_rect(p->ui, place(p, 46, y, value, 149), track.h / 2,
                         p->on);
        vulkui_pop_clip(p->ui);
        icon(p, i | VULKUI_ICON_FILLED, 128, y + 75, 62, p->slider_icon);
        glass(p, 708, y, 149, 149, 74.5f, p->card, p->card_edge);
        icon(p, side | VULKUI_ICON_FILLED, 782, y + 75, 80,
             vulkui_rgb(TEXT));
}

static void sim_column(const struct panel *p, float middle, const char *name,
                       const char *a, const char *b)
{
        const float w = vulkui_bold_width(p->ui, FONT_NAME, name) / p->scale;
        const float left = middle - (b ? w + 38 : w) / 2;

        if (b) {
                vulkui_draw_rect(p->ui, place(p, left, 1543, 28, 32),
                                 5 * p->scale, vulkui_rgb(SIM_CARD));
                icon(p, VULKUI_ICON_PERSON | VULKUI_ICON_FILLED, left + 14,
                     1559, 24,
                     vulkui_rgb(TEXT));
        }
        text(p, FONT_NAME, b ? left + 38 : left, 1559, w + 4, VULKUI_LEFT, TEXT,
             name, true);
        text(p, FONT_SMALL, middle - 130, 1600, 260, VULKUI_CENTER, TEXT, a,
             false);
        if (b)
                text(p, FONT_SMALL, middle - 130, 1639, 260, VULKUI_CENTER,
                     TEXT_FAINT, b, false);
}

static void draw_panel(const struct panel *p)
{
        const VulkUIRect all = place(p, 0, PICTURE_TOP, PICTURE_WIDTH,
                                     PICTURE_BOTTOM - PICTURE_TOP);
        const char *no_service = strings_get(R_string_panel_no_service);

        set_font(p, FONT_CLOCK, 66);
        set_font(p, FONT_NAME, 34);
        set_font(p, FONT_SMALL, 29);

        vulkui_draw_rect(p->ui, all, vulkui_dp(p->ui, 20),
                         vulkui_rgb(WALLPAPER));
        text(p, FONT_CLOCK, 73, 246, 200, VULKUI_LEFT, TEXT, "3:39", true);
        text(p, FONT_NAME, 235, 251, 320, VULKUI_LEFT, TEXT,
             strings_get(R_string_panel_date), false);
        icon(p, VULKUI_ICON_EDIT | VULKUI_ICON_FILLED, 611, 245, 56,
             vulkui_rgb(TEXT));
        icon(p, VULKUI_ICON_POWER_SETTINGS_NEW, 710, 245, 56,
             vulkui_rgb(TEXT));
        icon(p, VULKUI_ICON_SETTINGS | VULKUI_ICON_FILLED, 808, 245, 56,
             vulkui_rgb(TEXT));

        wide_button(p, 46, 332, VULKUI_ICON_WIFI, "Wi-Fi",
                    strings_get(R_string_panel_connected), true);
        wide_button(p, 475, 332, VULKUI_ICON_BLUETOOTH, "Bluetooth", NULL,
                    false);
        buttons(p);
        slider(p, 932, 187, VULKUI_ICON_LIGHT_MODE, VULKUI_ICON_DARK_MODE);
        slider(p, 1128, 349, VULKUI_ICON_MUSIC_NOTE, VULKUI_ICON_VOLUME_OFF);

        glass(p, 46, 1315, 831, 169, 84, p->card, p->card_edge);
        icon(p, VULKUI_ICON_MUSIC_NOTE, 124, 1400, 50,
             vulkui_rgb(TEXT));
        text(p, FONT_NAME, 169, 1400, 500, VULKUI_LEFT, TEXT,
             strings_get(R_string_panel_play_music), false);
        icon(p, VULKUI_ICON_VOLUME_UP, 797, 1400, 56,
             vulkui_rgb(TEXT));

        glass(p, 46, 1511, 831, 169, 84, p->card, p->card_edge);
        sim_column(p, 200, strings_get(R_string_panel_calls), "SIM 1",
                   no_service);
        sim_column(p, 462, strings_get(R_string_panel_messages), "SIM 1",
                   no_service);
        sim_column(p, 726, strings_get(R_string_panel_mobile_data),
                   strings_get(R_string_panel_turned_off), NULL);
        vulkui_draw_rect(p->ui, place(p, 321, 1550, 2, 92), 0,
                         p->card_edge);
        vulkui_draw_rect(p->ui, place(p, 599, 1550, 2, 92), 0,
                         p->card_edge);

        wide_button(p, 46, 1708, VULKUI_ICON_PLAY_ARROW | VULKUI_ICON_FILLED,
                    "Smart View", strings_get(R_string_panel_mirror), false);
        wide_button(p, 475, 1708, VULKUI_ICON_DARK_MODE | VULKUI_ICON_FILLED,
                    strings_get(R_string_panel_modes), NULL, false);
}

static void set_colors(struct panel *p, const int32_t *colors, bool gray)
{
        const VulkUIColor white = vulkui_rgb(TEXT);
        const VulkUIColor black = vulkui_rgb(0x000000);

        p->on = vulkui_rgb(gray ? GRAY_ON :
                                  (uint32_t)colors[TONE_ON] & 0xffffff);
        p->on_icon = gray ? vulkui_rgb(GRAY_ON_ICON) : white;
        p->slider_icon = vulkui_mix(p->on, p->on_icon, 0.86f);
        p->card = vulkui_mix(vulkui_rgb(WALLPAPER),
                             vulkui_rgb((uint32_t)colors[TONE_CARD] &
                                        0xffffff),
                             CARD_ALPHA);
        p->card_edge = vulkui_mix(p->card, white, 0.17f);
        p->off = vulkui_mix(p->card, black, 0.25f);
        p->off_icon = vulkui_mix(p->off, white, OFF_ICON_ALPHA);
}

float panel_card(VulkUI *ui, float x, float y, float w,
                 const int32_t colors[PALETTE_SIZE], bool gray,
                 enum access access)
{
        const float pad = vulkui_dp(ui, PADDING), iw = w - 2 * pad;
        const float width = iw < vulkui_dp(ui, PANEL_WIDTH) ?
                                    iw :
                                    vulkui_dp(ui, PANEL_WIDTH);
        const char *about = strings_get(access == ACCESS_SHELL ?
                                                R_string_panel_needs_root :
                                                R_string_panel_about);
        const float top = vulkui_dp(ui, 56) +
                          vulkui_paragraph_height(ui, VULKUI_FONT_LABEL, iw,
                                                  about) +
                          vulkui_dp(ui, 12);
        struct panel p = { .ui = ui,
                           .x = x + (w - width) / 2,
                           .y = y + top,
                           .scale = width / PICTURE_WIDTH };
        const VulkUIRect card = {
                x, y, w, top + (PICTURE_BOTTOM - PICTURE_TOP) * p.scale + pad
        };

        vulkui_draw_rect(ui, card, vulkui_dp(ui, 26),
                         vulkui_theme(ui)->surface_container);
        vulkui_text_fit(ui, VULKUI_FONT_BUTTON, x + pad, y + vulkui_dp(ui, 37),
                        iw, vulkui_theme(ui)->on_surface,
                        strings_get(R_string_panel_title), true);
        vulkui_paragraph(ui, VULKUI_FONT_LABEL, x + pad, y + vulkui_dp(ui, 56),
                         iw, vulkui_theme(ui)->on_surface_variant, about);
        set_colors(&p, colors, gray);
        draw_panel(&p);
        return card.h;
}
