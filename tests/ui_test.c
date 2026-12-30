/* SPDX-License-Identifier: GPL-3.0-only */
/* ui_test FONT.ttf strings.xml OUTPUT_DIR: uses the interface through touches
 * and saves pictures of it (PPM). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "headless.h"
#include "root/shell.h"
#include "root/task.h"
#include "settings.h"
#include "strings.h"
#include "test_strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/pages.h"
#include "ui/ui.h"

static VulkUI *ui;
static VulkUIFrame screen = { .inset_top = 90, .inset_bottom = 60 };
static struct task_status status;
static VulkUIConfig config;
static const char *out_dir;
static int failures;

static void check(bool ok, const char *what)
{
        printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        failures += !ok;
}

static void open_screen(int width, int height, float density)
{
        screen.width = (float)width;
        screen.height = (float)height;
        if (!ui) {
                config.density = density;
                ui = vulkui_create(&config);
        }
        if (!ui || !vulkui_set_density(ui, density) ||
            !headless_attach(ui, (uint32_t)width, (uint32_t)height)) {
                printf("FAIL %s\n", ui ? vulkui_error(ui) : "vulkui_create");
                exit(1);
        }
}

static void frame(const VulkUITouch *touch)
{
        screen.time += 0.016;
        screen.touch = touch;
        vulkui_begin(ui, &screen);
        ui_frame(ui, &status);
        vulkui_end(ui);
}

/* until the animations end */
static void settle(void)
{
        int i;

        frame(NULL);
        for (i = 0; i < 300 && vulkui_is_animating(ui); ++i)
                frame(NULL);
}

/* true if the app used it */
static bool back(void)
{
        bool used;

        settle();
        screen.back = true;
        frame(NULL);
        screen.back = false;
        used = !vulkui_back_is_unused(ui);
        settle();
        return used;
}

static void picture(const char *name)
{
        char path[512];
        int i;

        settle();
        /* several frames, to go through all the swapchain images */
        for (i = 0; i < 6; ++i) {
                frame(NULL);
                if (vulkui_present(ui) == VULKUI_FAILED) {
                        printf("FAIL draw: %s\n", vulkui_error(ui));
                        exit(1);
                }
        }
        snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
        check(headless_save(ui, path), name);
}

static void touch(float x, float y, bool pressed, bool released)
{
        VulkUITouch t = { .x = x,
                          .y = y,
                          .down = !released,
                          .pressed = pressed,
                          .released = released };

        frame(&t);
        if (released)
                frame(NULL);
}

static void tap(float x, float y)
{
        touch(x, y, true, false);
        touch(x, y, false, true);
}

static void drag(float x, float y0, float y1)
{
        int i;

        touch(x, y0, true, false);
        for (i = 1; i <= 10; ++i)
                touch(x, y0 + (y1 - y0) * (float)i / 10, false, false);
        touch(x, y1, false, true);
        for (i = 0; i < 200; ++i)
                frame(NULL);
}

static bool find_text(int string_id, float *x, float *y)
{
        settle();
        return vulkui_find_text(ui, strings_get(string_id), x, y);
}

static void tap_text(int string_id)
{
        float x, y;

        if (find_text(string_id, &x, &y))
                tap(x, y);
        else
                check(false, strings_get(string_id));
}

static bool shows(int string_id)
{
        float x, y;

        return find_text(string_id, &x, &y);
}

static uint32_t color(int i)
{
        return (uint32_t)editor_theme()->colors[i] & 0xffffff;
}

/* position of a palette color on the page, from the label of its row */
static void swatch_position(int index, float *x, float *y)
{
        static const int rows[] = { R_string_accent_1, R_string_accent_2,
                                    R_string_accent_3, R_string_neutral_1,
                                    R_string_neutral_2 };
        float left = vulkui_dp(ui, 12 + 16), width = screen.width - 2 * left;

        check(find_text(rows[index / PALETTE_TONES], x, y), "row label");
        *x = left +
             width * ((float)(index % PALETTE_TONES) + 0.5f) / PALETTE_TONES;
        *y += vulkui_dp(ui, 26);
}

static void type(const char *text)
{
        VulkUIEditing e;

        check(vulkui_editing(ui, &e), "a field is being edited");
        vulkui_edit_set(ui, text, strlen(text));
        settle();
}

static void tap_label(const char *label)
{
        float x, y;

        settle();
        if (vulkui_find_text(ui, label, &x, &y))
                tap(x, y);
        else
                check(false, label);
}

static void test_editor(void)
{
        float x, y;
        uint32_t seed = editor_theme()->seed;

        picture("editor_light");
        screen.dark = true;
        picture("editor_dark");

        tap(540, 5);
        check(editor_theme()->seed == seed, "the status bar does nothing");

        tap_label("#FF4081");
        screen.inset_keyboard = 900;
        type("12AB");
        check(editor_theme()->seed == seed, "4 digits are not a color");
        type("#12AB9F");
        picture("hex");
        check(editor_theme()->seed == 0x12AB9F, "types #12AB9F");
        vulkui_focus(ui, 0);
        screen.inset_keyboard = 0;

        drag(540, 1400, 300);
        picture("palette");
        swatch_position(3 * 13 + 4, &x, &y);
        tap(x, y);
        check(sheet_current() == SHEET_COLOR, "opens a single color");
        picture("color");
        tap_label("#C6C6C6");
        screen.inset_keyboard = 900;
        type("FF8800");
        picture("color_typing");
        screen.inset_keyboard = 0;
        check(sheet_current() == SHEET_COLOR, "still in the color");
        check(editor_edit_count() == 0, "nothing changes before Done");
        tap_text(R_string_done);
        check(color(3 * 13 + 4) == 0xFF8800 && editor_edit_count() == 1,
              "changes only that color");

        swatch_position(3 * 13 + 5, &x, &y);
        tap(x, y);
        tap(540, 200);
        check(sheet_current() == SHEET_NONE && editor_edit_count() == 1,
              "a tap outside cancels");
}

/* the color drawn there, 0xRRGGBB */
static uint32_t pixel(const char *picture_name, float x, float y)
{
        char path[512];
        unsigned char c[3] = { 0 };
        int w = 0, h = 0;
        FILE *f;

        snprintf(path, sizeof path, "%s/%s.ppm", out_dir, picture_name);
        f = fopen(path, "rb");
        if (!f)
                return 0;
        if (fscanf(f, "P6 %d %d 255", &w, &h) != 2 || fgetc(f) == EOF ||
            fseek(f, ((long)y * w + (long)x) * 3, SEEK_CUR) != 0 ||
            fread(c, 1, 3, f) != 3)
                w = 0;
        fclose(f);
        return w ? (uint32_t)(c[0] << 16 | c[1] << 8 | c[2]) : 0;
}

/* the button of the Wi-Fi, between the icon and the edge */
static uint32_t panel_button(const char *picture_name)
{
        float x, y;

        picture(picture_name);
        check(find_text(R_string_panel_connected, &x, &y), "its Wi-Fi");
        x = screen.width / 2 - vulkui_dp(ui, 132) +
            vulkui_dp(ui, 264) * 85 / 923;
        return pixel(picture_name, x, y - vulkui_dp(ui, 8));
}

/* the colors are the ones of pictures of a real panel */
static void test_panel(void)
{
        const struct theme before = *editor_theme();

        check(!shows(R_string_panel_title), "no panel out of One UI");
        status.one_ui = true;
        editor_set_seed(0xC10000);
        editor_set_style(STYLE_VIBRANT);
        check(shows(R_string_panel_title), "One UI has the panel");
        drag(540, 1400, 700);
        check(panel_button("panel") == 0xFF8A78, "red, as in One UI");
        editor_set_style(STYLE_MONOCHROME);
        check(panel_button("panel_gray") == 0xFBFAFF, "without color");
        status.access = ACCESS_SHELL;
        drag(540, 500, 2200);
        picture("panel_shizuku"); /* says that it needs root */
        status.access = ACCESS_ROOT;
        editor_set_seed(before.seed);
        editor_set_style(before.style);
        status.one_ui = false;
        settle();
}

static void test_themes(void)
{
        tap_text(R_string_save_theme);
        check(shows(R_string_theme_name), "opens the save dialog");
        screen.inset_keyboard = 900;
        type("Qwer");
        picture("save");
        screen.inset_keyboard = 0;
        tap_text(R_string_save);
        check(!shows(R_string_theme_name) && theme_store_count() == 1,
              "saves the theme");
        printf("     name: %s\n", editor_theme()->name);
        check(strcmp(theme_store_get(0)->name, "Qwer") == 0,
              "with the typed name");
        check(theme_store_get(0)->colors[43] == (int32_t)0xFFFF8800,
              "with the edited color");
        picture("palette_edited");

        tap_text(R_string_clear_edits);
        check(editor_edit_count() == 0, "undoes the edits");
        tap_text(R_string_save_theme);
        picture("save_existing");
        type(" ");
        tap_text(R_string_save_new);
        check(theme_store_count() == 1, "a name is needed");
        check(back() && !shows(R_string_theme_name), "back closes the dialog");
        tap_text(R_string_save_theme);
        type("Asdf");
        tap_text(R_string_update);
        check(theme_store_count() == 1 &&
                      strcmp(theme_store_get(0)->name, "Asdf") == 0,
              "updates the theme");
        tap_text(R_string_save_theme);
        tap_text(R_string_save_new);
        check(theme_store_count() == 2, "saves a copy");

        drag(540, 800, 2200);
        tap_text(R_string_tab_themes);
        check(shows(R_string_open), "shows the list");
        picture("themes");
        tap_text(R_string_delete);
        check(theme_store_count() == 2 && shows(R_string_delete_confirm),
              "asks before deleting");
        picture("themes_confirm");
        tap_text(R_string_delete_confirm);
        check(theme_store_count() == 1, "deletes");
        tap_text(R_string_open);
        check(shows(R_string_palette_hint) &&
                      editor_theme()->id == theme_store_get(0)->id,
              "opens a theme in the editor");
        tap_text(R_string_tab_themes);
        check(back() && shows(R_string_palette_hint) && !back(),
              "back goes to the editor, then out");
}

static void swipe(float x, float y, float dx, int steps)
{
        int i;

        touch(x, y, true, false);
        for (i = 1; i <= steps; ++i)
                touch(x + dx * (float)i / (float)steps, y, false, false);
        touch(x + dx, y, false, true);
        settle();
}

static void test_swipes(void)
{
        uint32_t seed = editor_theme()->seed;
        float x, y;

        check(shows(R_string_palette_hint), "starts in the editor");
        swipe(900, 700, -600, 8);
        check(shows(R_string_palette_hint) && editor_theme()->seed != seed,
              "in the shades a finger only changes the color");
        editor_set_seed(seed);
        check(find_text(R_string_palette_hint, &x, &y), "the palette");
        touch(900, y, true, false);
        touch(840, y, false, false);
        touch(500, y, false, false);
        picture("swipe");
        touch(500, y, false, true);
        check(shows(R_string_palette_hint), "a short swipe comes back");
        swipe(900, y, -500, 5);
        check(!shows(R_string_palette_hint) && shows(R_string_spec_title),
              "a swipe goes to the styles");
        swipe(900, 1200, -500, 5);
        check(!shows(R_string_spec_title), "and to the themes");
        swipe(900, 1200, -500, 5);
        check(!shows(R_string_spec_title), "which are the last");
        touch(900, 1200, true, false);
        touch(840, 1200, false, false);
        touch(300, 1200, false, false);
        picture("swipe_edge");
        touch(300, 1200, false, true);
        settle();
        swipe(200, 1200, 500, 5);
        swipe(200, 1200, 500, 5);
        check(shows(R_string_palette_hint), "and back to the editor");

        /* the tabs stay when a page scrolls */
        drag(540, 1500, 300);
        tap_text(R_string_tab_styles);
        picture("tabs_after_scroll");
        check(shows(R_string_spec_title), "the tabs stay on the screen");
        check(editor_theme()->seed == seed, "nothing behind them is touched");
        tap_text(R_string_tab_editor);
        settle();
        drag(540, 900, 2300);
}

/* the buttons with the versions are below their title */
static float spec_y(void)
{
        float x, y;

        check(find_text(R_string_spec_title, &x, &y), "version title");
        return y + vulkui_dp(ui, 14 + 20);
}

static void test_styles(void)
{
        uint32_t classic;
        int i;

        editor_reset_all();
        classic = color(4);
        tap_text(R_string_tab_styles);
        picture("styles");
        tap_text(R_string_style_neutral);
        check(editor_theme()->style == STYLE_NEUTRAL && color(4) != classic,
              "chooses a style");
        drag(540, 1500, 100);
        picture("styles_scrolled");
        tap_text(R_string_style_cmf);
        check(editor_theme()->style == STYLE_NEUTRAL, "CMF is locked in 2021");
        drag(540, 500, 2200);
        tap(screen.width * 0.8f, spec_y());
        check(editor_theme()->spec == SPEC_2026, "chooses the version");
        drag(540, 1500, 100);
        tap_text(R_string_style_cmf);
        check(editor_theme()->style == STYLE_CMF, "CMF works in 2026");
        picture("styles_cmf");
        drag(540, 500, 2200);

        /* Shizuku */
        status.access = ACCESS_SHELL;
        status.android_sdk = 33;
        status.message.string_id = R_string_status_ready_shizuku;
        picture("styles_shizuku");
        tap_text(R_string_style_monochrome);
        check(editor_theme()->style == STYLE_CMF,
              "Monochrome needs Android 14");
        tap_text(R_string_style_tonal_spot);
        check(editor_theme()->style == STYLE_TONAL_SPOT, "Tonal Spot works");
        tap_text(R_string_tab_editor);
        for (i = 0; i < 2; ++i)
                drag(540, 1500, 300);
        picture("editor_shizuku");
        for (i = 0; i < 2; ++i)
                drag(540, 500, 2200);
        status.access = ACCESS_ROOT;
        status.message.string_id = R_string_status_ready_backup;
}

/* the choice starts a real check, which must end before the next one */
static struct task_status wait_task(void)
{
        struct task_status s;

        do {
                usleep(5000);
                task_get_status(&s);
        } while (s.busy);
        return s;
}

static bool saved(const char *dir, const char *expected)
{
        char path[256], line[64] = "";
        FILE *f;

        snprintf(path, sizeof path, "%s/settings.txt", dir);
        f = fopen(path, "r");
        if (!f)
                return false;
        if (!fgets(line, sizeof line, f))
                line[0] = '\0';
        fclose(f);
        return strcmp(line, expected) == 0;
}

static void test_settings(const char *dir)
{
        const struct task_status before = status;
        const float icon_x = screen.width - vulkui_dp(ui, 12 + 20);
        const float icon_y = screen.inset_top + vulkui_dp(ui, 18 + 20);

        while (back())
                ;
        tap(icon_x, icon_y);
        check(shows(R_string_access_title) && shows(R_string_access_now_root),
              "opens the settings");
        picture("settings");
        tap_text(R_string_access_root);
        wait_task();
        check(settings_access_mode() == ACCESS_MODE_ROOT &&
                      saved(dir, "access=root\n"),
              "chooses root");
        tap_text(R_string_access_auto);
        wait_task();
        settings_open(dir);
        check(settings_access_mode() == ACCESS_MODE_AUTO, "and automatic");
        status.busy = true;
        tap_text(R_string_access_root);
        check(settings_access_mode() == ACCESS_MODE_AUTO,
              "not while something is running");
        status.busy = false;
        check(back() && !shows(R_string_access_title), "back closes it");

        /* without access */
        status.access = ACCESS_NONE;
        status.no_access = status.failed = true;
        status.ready = false;
        status.message.string_id = R_string_error_no_access;
        check(shows(R_string_access_dialog_title), "asks for an access");
        picture("access_dialog");
        tap_text(R_string_tab_styles);
        check(!shows(R_string_access_dialog_title) &&
                      !shows(R_string_spec_title),
              "a tap outside only closes the dialog");
        status.no_access = false;
        frame(NULL);
        status.no_access = true;
        tap_text(R_string_not_now);
        check(!shows(R_string_access_dialog_title), "can be refused");
        frame(NULL);
        check(!shows(R_string_access_dialog_title), "and does not insist");

        status.no_access = false; /* tries again */
        frame(NULL);
        status.no_access = true;
        tap_text(R_string_access_shizuku);
        picture("access_dialog_shizuku");
        tap_text(R_string_activate);
        check(settings_access_mode() == ACCESS_MODE_SHIZUKU &&
                      saved(dir, "access=shizuku\n"),
              "chooses Shizuku");
        check(wait_task().no_access, "which is not there");
        status.no_access = false;
        frame(NULL);
        status = wait_task();
        check(status.message.string_id == R_string_error_shizuku_not_running &&
                      shows(R_string_access_dialog_title),
              "so it asks again");
        picture("access_dialog_again");
        check(back() && !shows(R_string_access_dialog_title),
              "back closes the dialog");
        status = before;
        frame(NULL);
}

static int no_shizuku(int *in, int *out)
{
        (void)in;
        (void)out;
        return R_string_error_shizuku_not_running;
}

static void test_many_themes(void)
{
        while (editor_save(0, "Um nome de tema bem comprido, que não cabe"))
                ;
        drag(360, 170, -1900);
        tap_text(R_string_save_theme);
        screen.inset_keyboard = 560;
        picture("save_small");
        tap_text(R_string_save_new);
        picture("save_failed");
        check(shows(R_string_themes_save_failed), "says that it is full");
        screen.inset_keyboard = 0;
        back();
        drag(360, 100, 2500);
        tap_text(R_string_tab_themes);
        picture("themes_many");
        drag(360, 900, 200);
        picture("themes_scrolled");
        while (theme_store_count() > 0)
                theme_store_delete(theme_store_get(0)->id);
        frame(NULL);
        picture("themes_empty");
        back();
}

int main(int argc, char **argv)
{
        char dir[] = "/tmp/ui_test.XXXXXX";
        void *font = argc > 3 ? headless_read_file(argv[1], &config.font_size) :
                                NULL;
        uint32_t seed;

        if (!font || !mkdtemp(dir))
                return 2;
        config.font = font;
        out_dir = argv[3];
        check(test_strings_load(argv[2]) == R_string_count,
              "the translation is complete");
        theme_store_open(dir);
        shell_set_shizuku(no_shizuku);
        settings_open(dir);

        palette_default(status.original);
        status.access = ACCESS_ROOT;
        status.ready = status.has_original = status.has_backup = true;
        status.message.string_id = R_string_status_ready_backup;
        open_screen(1080, 2340, 2.8125f);
        test_swipes();
        test_editor();
        test_themes();
        test_styles();
        test_panel();
        test_settings(dir);
        vulkui_surface_changed(ui, 0, 0);
        picture("after_resize");
        vulkui_detach(ui);

        /* small screen, no root, long message */
        screen.dark = false;
        screen.inset_top = 48;
        screen.inset_bottom = 96;
        status.access = ACCESS_ROOT;
        status.ready = status.has_original = status.has_backup = false;
        status.failed = true;
        status.message.string_id = R_string_error_no_palette;
        strcpy(status.message.arg,
               "/data/overlays/wallpapertheme/last_palette.txt");
        open_screen(720, 1280, 2);
        test_many_themes();
        seed = editor_theme()->seed;
        picture("small");
        drag(200, 860, 300);
        check(editor_theme()->seed == seed,
              "scrolling does not change the color");
        picture("small_scrolled");
        vulkui_detach(ui);

        status.failed = false;
        status.busy = true;
        status.message.string_id = R_string_status_applying;
        open_screen(2560, 1600, 5);
        vulkui_detach(ui);
        open_screen(2560, 1600, 2);
        picture("tablet");
        vulkui_detach(ui);
        vulkui_destroy(ui);
        free(font);
        return failures != 0;
}
