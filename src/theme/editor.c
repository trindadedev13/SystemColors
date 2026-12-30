/* SPDX-License-Identifier: GPL-3.0-only */
#include "theme/editor.h"

#include <string.h>

#include "theme/theme_store.h"

static struct theme draft = { .seed = 0xFF4081 };
static int32_t base[PALETTE_SIZE];
static bool has_base, dark;
/* opened from a file: exact colors, not to be regenerated for a new base */
static bool opened;
static bool modified;

const struct theme *editor_theme(void)
{
        return &draft;
}

static void generate(int32_t colors[PALETTE_SIZE])
{
        struct recipe r = { draft.seed, draft.style, draft.spec, dark };

        scheme_generate(&r, base, colors);
}

static void regenerate(void)
{
        int32_t colors[PALETTE_SIZE];
        int i;

        generate(colors);
        for (i = 0; i < PALETTE_SIZE; ++i)
                if (!draft.edited[i])
                        draft.colors[i] = colors[i];
}

/* the user chose something else to generate the palette from */
static void recipe_changed(void)
{
        opened = false;
        modified = true;
        regenerate();
}

void editor_set_device(const int32_t new_base[PALETTE_SIZE], bool new_dark)
{
        if (has_base && dark == new_dark &&
            memcmp(base, new_base, sizeof base) == 0)
                return;
        dark = new_dark;
        memcpy(base, new_base, sizeof base);
        has_base = true;
        if (!opened)
                regenerate();
}

void editor_set_seed(uint32_t rgb)
{
        if (rgb == draft.seed)
                return;
        draft.seed = rgb;
        recipe_changed();
}

void editor_set_style(enum palette_style style)
{
        if (style == draft.style)
                return;
        draft.style = style;
        recipe_changed();
}

void editor_set_spec(enum color_spec spec)
{
        if (spec == draft.spec)
                return;
        draft.spec = spec;
        if (!style_exists_in(draft.style, spec))
                draft.style = STYLE_TONAL_SPOT;
        recipe_changed();
}

void editor_set_color(int index, uint32_t rgb)
{
        draft.colors[index] = (int32_t)(rgb | 0xff000000u);
        draft.edited[index] = true;
        modified = true;
}

void editor_reset_color(int index)
{
        int32_t colors[PALETTE_SIZE];

        generate(colors);
        draft.colors[index] = colors[index];
        draft.edited[index] = false;
        modified = true;
}

void editor_reset_all(void)
{
        memset(draft.edited, 0, sizeof draft.edited);
        recipe_changed();
}

int editor_edit_count(void)
{
        int i, n = 0;

        for (i = 0; i < PALETTE_SIZE; ++i)
                n += draft.edited[i];
        return n;
}

bool editor_is_gray(void)
{
        return editor_theme()->style == STYLE_MONOCHROME &&
               editor_edit_count() == 0;
}

bool editor_is_modified(void)
{
        return modified;
}

void editor_open(const struct theme *t)
{
        draft = *t;
        opened = true;
        modified = false;
}

bool editor_save(int id, const char *name)
{
        struct theme t = draft;

        t.id = id;
        strncpy(t.name, name, sizeof t.name - 1);
        t.name[sizeof t.name - 1] = '\0';
        if (!theme_store_save(&t))
                return false;
        draft = t;
        modified = false;
        return true;
}

void editor_forget(int id)
{
        if (draft.id == id) {
                draft.id = 0;
                draft.name[0] = '\0';
        }
}

void editor_load_draft(const char *path)
{
        struct theme t;

        if (theme_read(path, &t)) {
                draft = t;
                draft.name[0] = '\0';
                /* without edits it can simply follow the current base */
                opened = editor_edit_count() > 0;
        }
}

void editor_save_draft(const char *path)
{
        theme_write(path, &draft);
}
