#include "ui/keyboard.h"

#include <string.h>

#include "strings.h"
#include "ui/widgets.h"

#define KEY_HEIGHT 44
#define KEY_GAP 5
#define ROWS 5
#define KEYS_PER_ROW 10

/* the letters are UTF-8, so each key is a string; shorter rows are centered */
static const char *const lower[ROWS - 1][KEYS_PER_ROW] = {
        { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" },
        { "q", "w", "e", "r", "t", "y", "u", "i", "o", "p" },
        { "a", "s", "d", "f", "g", "h", "j", "k", "l", "\xc3\xa7" },
        { "z", "x", "c", "v", "b", "n", "m", "-", "." }
};
static const char *const upper[ROWS - 1][KEYS_PER_ROW] = {
        { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" },
        { "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P" },
        { "A", "S", "D", "F", "G", "H", "J", "K", "L", "\xc3\x87" },
        { "Z", "X", "C", "V", "B", "N", "M", "-", "." }
};

static bool shift;

float keyboard_height(void)
{
        return dp(ROWS * KEY_HEIGHT + (ROWS - 1) * KEY_GAP);
}

static bool key(int id, struct rect r, const char *label, enum font font)
{
        bool clicked = input_clicked(id, r);

        draw_rect(r, dp(10),
                  input_is_held(id) ? mix(style.key, style.text, 0.2f) :
                                      style.key);
        text_center(font, r, style.text, label, false);
        return clicked;
}

static void append(char *text, size_t cap, const char *s)
{
        if (strlen(text) + strlen(s) < cap)
                strcat(text, s);
}

static void erase_last(char *text)
{
        size_t n = strlen(text);

        while (n > 0 && (text[n - 1] & 0xc0) == 0x80)
                --n;
        if (n > 0)
                text[n - 1] = '\0';
}

void keyboard(struct rect r, char *text, size_t cap)
{
        struct rect row = { r.x, r.y, r.w, dp(KEY_HEIGHT) };
        struct rect left, space, right;
        bool upper_case = shift || text[0] == '\0';
        int i, j;

        for (i = 0; i < ROWS - 1; ++i) {
                const char *const *keys = upper_case ? upper[i] : lower[i];
                int n = 0;
                float w = column(row, 0, KEYS_PER_ROW, dp(KEY_GAP)).w +
                          dp(KEY_GAP);

                while (n < KEYS_PER_ROW && keys[n])
                        ++n;
                for (j = 0; j < n; ++j) {
                        struct rect k =
                                column(row, j, KEYS_PER_ROW, dp(KEY_GAP));

                        k.x += w * (float)(KEYS_PER_ROW - n) / 2;
                        if (key(ID_KEY + i * KEYS_PER_ROW + j, k, keys[j],
                                FONT_BUTTON)) {
                                append(text, cap, keys[j]);
                                shift = false;
                        }
                }
                row.y += dp(KEY_HEIGHT + KEY_GAP);
        }

        left = column(row, 0, 4, dp(KEY_GAP));
        right = column(row, 3, 4, dp(KEY_GAP));
        space = left;
        space.x = left.x + left.w + dp(KEY_GAP);
        space.w = right.x - dp(KEY_GAP) - space.x;
        if (key(ID_SHIFT, left, upper_case ? "AB" : "Ab", FONT_BODY))
                shift = !shift;
        if (key(ID_SPACE, space, strings_get(R_string_space), FONT_BODY) &&
            text[0] != '\0')
                append(text, cap, " ");
        if (key(ID_ERASE, right, strings_get(R_string_erase), FONT_BODY))
                erase_last(text);
}
