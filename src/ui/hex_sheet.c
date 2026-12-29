/* Keypad to type a color as RRGGBB. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

#define KEY_HEIGHT 50
#define KEY_GAP 8
#define HEADER_HEIGHT 64

static char digits[7];
static uint32_t old_color;
static enum sheet return_to;

void hex_sheet_open(uint32_t color, enum sheet back)
{
        digits[0] = '\0';
        old_color = color;
        return_to = back;
        sheet_show(SHEET_HEX);
}

enum sheet hex_sheet_return(void)
{
        return return_to;
}

void sheet_open_seed_hex(void)
{
        hex_sheet_open(editor_theme()->seed, SHEET_NONE);
}

float hex_sheet_height(struct vkui *ui)
{
        return vkui_dp(ui, HEADER_HEIGHT + 5 * KEY_HEIGHT + 4 * KEY_GAP);
}

static void header(struct vkui *ui, struct vkui_rect r, size_t n)
{
        struct vkui_rect sample = { r.x, r.y + vkui_dp(ui, 4), vkui_dp(ui, 44),
                                    vkui_dp(ui, 44) };
        float x = sample.x + sample.w + vkui_dp(ui, 16),
              digit = vkui_text_width(ui, VKUI_FONT_TITLE, "0");
        char text[8];

        /* it is not a color yet with less than 6 digits: show the old one */
        vkui_draw_rect(ui, sample, vkui_dp(ui, 14),
                       vkui_rgb(n == 6 ? (uint32_t)strtoul(digits, NULL, 16) :
                                         old_color));
        snprintf(text, sizeof text, "#%s", digits);
        vkui_text(ui, VKUI_FONT_TITLE, x, r.y + vkui_dp(ui, 37),
                  vkui_theme(ui)->text, text, true);
        x += vkui_text_width(ui, VKUI_FONT_TITLE, text) + vkui_dp(ui, 2);
        for (; n < 6; ++n) {
                struct vkui_rect blank = { x, r.y + vkui_dp(ui, 35),
                                           digit - vkui_dp(ui, 4),
                                           vkui_dp(ui, 2) };

                vkui_draw_rect(ui, blank, vkui_dp(ui, 1),
                               vkui_theme(ui)->muted);
                x += digit;
        }
}

static void use_color(void)
{
        uint32_t color = (uint32_t)strtoul(digits, NULL, 16);

        if (return_to == SHEET_COLOR)
                color_sheet_type_hex(color);
        else
                editor_set_seed(color);
        sheet_show(return_to);
}

void hex_sheet(struct vkui *ui, struct vkui_rect r)
{
        static const char keys[] = "1234567890ABCDEF";
        struct vkui_rect row = { r.x, r.y + vkui_dp(ui, HEADER_HEIGHT), r.w,
                                 vkui_dp(ui, KEY_HEIGHT) };
        size_t n = strlen(digits);
        int i;

        header(ui, r, n);
        for (i = 0; i < 16; ++i) {
                struct vkui_rect key =
                        vkui_split(row, i % 4, 4, vkui_dp(ui, KEY_GAP));
                char label[2] = { keys[i], '\0' };

                if (vkui_clicked(ui, ID_KEY + (vkui_id)i, key) && n < 6) {
                        digits[n] = keys[i];
                        digits[n + 1] = '\0';
                }
                vkui_draw_rect(ui, key, vkui_dp(ui, 16),
                               vkui_is_held(ui, ID_KEY + (vkui_id)i) ?
                                       vkui_mix(vkui_theme(ui)->control,
                                                vkui_theme(ui)->text, 0.2f) :
                                       vkui_theme(ui)->control);
                vkui_text_center(ui, VKUI_FONT_HEADING, key,
                                 vkui_theme(ui)->text, label, false);
                if (i % 4 == 3)
                        row.y += vkui_dp(ui, KEY_HEIGHT + KEY_GAP);
        }

        if (vkui_button(ui, ID_ERASE,
                        vkui_split(row, 0, 3, vkui_dp(ui, KEY_GAP)),
                        strings_get(R_string_erase), VKUI_NORMAL, n > 0))
                digits[n - 1] = '\0';
        if (vkui_button(ui, ID_SHEET_CANCEL,
                        vkui_split(row, 1, 3, vkui_dp(ui, KEY_GAP)),
                        strings_get(R_string_cancel), VKUI_NORMAL, true))
                sheet_back();
        if (vkui_button(ui, ID_SHEET_OK,
                        vkui_split(row, 2, 3, vkui_dp(ui, KEY_GAP)),
                        strings_get(R_string_use), VKUI_PRIMARY, n == 6))
                use_color();
}
