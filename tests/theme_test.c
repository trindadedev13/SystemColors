/* SPDX-License-Identifier: GPL-3.0-only */
/* The editor and the saved themes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "theme/editor.h"
#include "theme/theme_store.h"

static int failures;

static void check(bool ok, const char *what)
{
        printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        failures += !ok;
}

static uint32_t color(int i)
{
        return (uint32_t)editor_theme()->colors[i] & 0xffffff;
}

/* themes saved by version 2.0 have no style nor version */
static void check_old_theme(const char *dir)
{
        char path[128];
        struct theme t;
        FILE *f;
        int i;

        snprintf(path, sizeof path, "%s/old.theme", dir);
        f = fopen(path, "w");
        fprintf(f, "name=Old\nseed=112233\n");
        for (i = 0; i < PALETTE_SIZE; ++i)
                fprintf(f, "%06X %d\n", i, i == 7);
        fclose(f);
        check(theme_read(path, &t) && t.style == STYLE_CLASSIC &&
                      t.seed == 0x112233 && t.edited[7] &&
                      (t.colors[64] & 0xffffff) == 64,
              "theme from version 2.0");
}

int main(void)
{
        char dir[] = "/tmp/theme_test.XXXXXX", draft[64];
        int32_t base[PALETTE_SIZE], expected[PALETTE_SIZE];
        struct theme saved;
        int i;

        if (!mkdtemp(dir))
                return 2;
        snprintf(draft, sizeof draft, "%s/draft.theme", dir);
        theme_store_open(dir);
        check(theme_store_count() == 0, "starts empty");

        palette_default(base);
        editor_set_device(base, false);
        editor_set_seed(0x2196F3);
        palette_generate(base, 0x2196F3, expected);
        check(memcmp(expected, editor_theme()->colors, sizeof expected) == 0,
              "the seed generates the palette");

        editor_set_color(5, 0x123456);
        editor_set_color(60, 0xABCDEF);
        editor_set_seed(0xFF0000);
        palette_generate(base, 0xFF0000, expected);
        check(color(5) == 0x123456 && color(60) == 0xABCDEF,
              "edits survive a new seed");
        check(editor_theme()->colors[6] == expected[6],
              "the others follow the seed");
        check(editor_edit_count() == 2, "two edits");
        editor_reset_color(5);
        check(editor_theme()->colors[5] == expected[5], "reset one color");

        check(editor_save(0, "Praia ç") && editor_theme()->id == 1, "save new");
        check(!editor_is_modified(), "saved means not modified");
        saved = *editor_theme();
        editor_set_color(0, 0x010101);
        check(editor_is_modified(), "an edit means modified");
        check(editor_save(0, "Second") && editor_theme()->id == 2,
              "save another");

        theme_store_open(dir); /* like opening the app again */
        check(theme_store_count() == 2 && theme_store_get(0)->id == 2,
              "both on disk, newest first");
        check(memcmp(theme_store_get(1), &saved, sizeof saved) == 0,
              "read back the same");

        editor_open(theme_store_get(1));
        for (i = 0; i < PALETTE_SIZE; ++i)
                base[i] = i % 13 ? base[i] ^ 0x00050505 : base[i];
        editor_set_device(base, false);
        check(memcmp(editor_theme()->colors, saved.colors,
                     sizeof saved.colors) == 0,
              "an open theme keeps its exact colors with another base");

        editor_set_color(1, 0x00FF00);
        check(editor_save(1, "Renamed") && theme_store_count() == 2 &&
                      strcmp(theme_store_get(1)->name, "Renamed") == 0,
              "update");

        editor_save_draft(draft);
        editor_reset_all();
        check(editor_edit_count() == 0, "reset all");
        editor_load_draft(draft);
        check(color(1) == 0x00FF00 && editor_theme()->id == 0, "draft");

        editor_reset_all();
        editor_set_color(3, 0x0000AA);
        editor_set_spec(SPEC_2026);
        editor_set_style(STYLE_CMF);
        check(color(3) == 0x0000AA && color(4) != 0x0000AA,
              "edits survive a new style");
        check(editor_save(1, "Renamed"), "save the style");
        theme_store_open(dir);
        check(theme_store_get(1)->style == STYLE_CMF &&
                      theme_store_get(1)->spec == SPEC_2026,
              "the style and version are read back");
        editor_set_spec(SPEC_2025);
        check(editor_theme()->style == STYLE_TONAL_SPOT,
              "CMF only exists in 2026");
        check_old_theme(dir);

        editor_open(theme_store_get(1));
        check(theme_store_delete(1) && theme_store_count() == 1, "delete");
        editor_forget(1);
        check(editor_theme()->id == 0 && editor_save(0, "Third") &&
                      editor_theme()->id == 3,
              "a deleted theme can be saved again");
        while (theme_store_count() < MAX_THEMES && editor_save(0, "x"))
                ;
        check(theme_store_count() == MAX_THEMES && !editor_save(0, "x"),
              "limit");
        while (theme_store_count() > 0)
                theme_store_delete(theme_store_get(0)->id);
        theme_store_open(dir);
        check(theme_store_count() == 0, "all deleted");
        return failures != 0;
}
