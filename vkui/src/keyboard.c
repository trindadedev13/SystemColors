#include <string.h>

#include "internal.h"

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

float vkui_keyboard_height(const struct vkui *ui)
{
        return vkui_dp(ui, ROWS * KEY_HEIGHT + (ROWS - 1) * KEY_GAP);
}

static bool key(struct vkui *ui, vkui_id id, struct vkui_rect r,
                const char *label, enum vkui_font font)
{
        bool clicked = vkui_clicked(ui, id, r);

        vkui_draw_rect(ui, r, vkui_dp(ui, 10),
                       vkui_is_held(ui, id) ? vkui_mix(ui->theme.control,
                                                       ui->theme.text, 0.2f) :
                                              ui->theme.control);
        vkui_text_center(ui, font, r, ui->theme.text, label, false);
        return clicked;
}

static bool append(char *text, size_t size, const char *s)
{
        if (strlen(text) + strlen(s) >= size)
                return false;
        strcat(text, s);
        return true;
}

static bool erase_last(char *text)
{
        size_t n = strlen(text);

        while (n > 0 && (text[n - 1] & 0xc0) == 0x80)
                --n;
        if (n == 0)
                return false;
        text[n - 1] = '\0';
        return true;
}

bool vkui_keyboard(struct vkui *ui, vkui_id first, struct vkui_rect r,
                   char *text, size_t size, const char *space_label,
                   const char *erase_label)
{
        struct vkui_memory *m = vkui_remember(ui, first);
        bool changed = false;
        struct vkui_rect row = { r.x, r.y, r.w, vkui_dp(ui, KEY_HEIGHT) };
        struct vkui_rect left, space, right;
        bool upper_case = (m && m->shift) || text[0] == '\0';
        int i, j;

        for (i = 0; i < ROWS - 1; ++i) {
                const char *const *keys = upper_case ? upper[i] : lower[i];
                int n = 0;
                float w = vkui_split(row, 0, KEYS_PER_ROW, vkui_dp(ui, KEY_GAP))
                                  .w +
                          vkui_dp(ui, KEY_GAP);

                while (n < KEYS_PER_ROW && keys[n])
                        ++n;
                for (j = 0; j < n; ++j) {
                        struct vkui_rect k = vkui_split(row, j, KEYS_PER_ROW,
                                                        vkui_dp(ui, KEY_GAP));

                        k.x += w * (float)(KEYS_PER_ROW - n) / 2;
                        if (key(ui, first + (vkui_id)(i * KEYS_PER_ROW + j), k,
                                keys[j], VKUI_FONT_BUTTON)) {
                                changed = append(text, size, keys[j]);
                                if (m)
                                        m->shift = false;
                        }
                }
                row.y += vkui_dp(ui, KEY_HEIGHT + KEY_GAP);
        }

        left = vkui_split(row, 0, 4, vkui_dp(ui, KEY_GAP));
        right = vkui_split(row, 3, 4, vkui_dp(ui, KEY_GAP));
        space = left;
        space.x = left.x + left.w + vkui_dp(ui, KEY_GAP);
        space.w = right.x - vkui_dp(ui, KEY_GAP) - space.x;
        if (key(ui, first + 40, left, upper_case ? "AB" : "Ab",
                VKUI_FONT_BODY) &&
            m)
                m->shift = !m->shift;
        if (key(ui, first + 41, space, space_label, VKUI_FONT_BODY) &&
            text[0] != '\0')
                changed = append(text, size, " ");
        if (key(ui, first + 42, right, erase_label, VKUI_FONT_BODY))
                changed = erase_last(text);
        return changed;
}
