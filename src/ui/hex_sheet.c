/* Keypad to type a color as RRGGBB. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"
#include "ui/widgets.h"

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

float hex_sheet_height(void)
{
        return dp(HEADER_HEIGHT + 5 * KEY_HEIGHT + 4 * KEY_GAP);
}

static void header(struct rect r, size_t n)
{
        struct rect sample = { r.x, r.y + dp(4), dp(44), dp(44) };
        float x = sample.x + sample.w + dp(16),
              digit = text_width(FONT_TITLE, "0");
        char text[8];

        /* it is not a color yet with less than 6 digits: show the old one */
        draw_rect(sample, dp(14),
                  rgb(n == 6 ? (uint32_t)strtoul(digits, NULL, 16) :
                               old_color));
        snprintf(text, sizeof text, "#%s", digits);
        text_draw(FONT_TITLE, x, r.y + dp(37), style.text, text, true);
        x += text_width(FONT_TITLE, text) + dp(2);
        for (; n < 6; ++n) {
                struct rect blank = { x, r.y + dp(35), digit - dp(4), dp(2) };

                draw_rect(blank, dp(1), style.muted);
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

void hex_sheet(struct rect r)
{
        static const char keys[] = "1234567890ABCDEF";
        struct rect row = { r.x, r.y + dp(HEADER_HEIGHT), r.w, dp(KEY_HEIGHT) };
        size_t n = strlen(digits);
        int i;

        header(r, n);
        for (i = 0; i < 16; ++i) {
                struct rect key = column(row, i % 4, 4, dp(KEY_GAP));
                char label[2] = { keys[i], '\0' };

                if (input_clicked(ID_KEY + i, key) && n < 6) {
                        digits[n] = keys[i];
                        digits[n + 1] = '\0';
                }
                draw_rect(key, dp(16),
                          input_is_held(ID_KEY + i) ?
                                  mix(style.key, style.text, 0.2f) :
                                  style.key);
                text_center(FONT_VALUE, key, style.text, label, false);
                if (i % 4 == 3)
                        row.y += dp(KEY_HEIGHT + KEY_GAP);
        }

        if (button(ID_ERASE, column(row, 0, 3, dp(KEY_GAP)),
                   strings_get(R_string_erase), BUTTON_NORMAL, n > 0))
                digits[n - 1] = '\0';
        if (button(ID_SHEET_CANCEL, column(row, 1, 3, dp(KEY_GAP)),
                   strings_get(R_string_cancel), BUTTON_NORMAL, true))
                sheet_back();
        if (button(ID_SHEET_OK, column(row, 2, 3, dp(KEY_GAP)),
                   strings_get(R_string_use), BUTTON_PRIMARY, n == 6))
                use_color();
}
