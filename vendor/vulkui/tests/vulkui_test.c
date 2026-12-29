/* SPDX-License-Identifier: GPL-3.0-only */
/* vulkui_test FONT.ttf OUTPUT_DIR: uses the gallery through touches, and tries
 * what it does not cover. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gallery.h"
#include "headless.h"

static VulkUI *ui;
static Gallery gallery = { .follow_system = true, .volume = 0.4f };
static void draw_gallery(VulkUI *u)
{
        gallery_draw(&gallery, u);
}

static void (*program)(VulkUI *) = draw_gallery;
static VulkUIFrame frame = { .width = 1080,
                             .height = 2340,
                             .inset_top = 90,
                             .inset_bottom = 60,
                             .dark = true };
static const char *out_dir;
static int failures;

static void check(bool ok, const char *what)
{
        printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        failures += !ok;
}

static void run(const VulkUITouch *t)
{
        frame.time += 0.016;
        frame.touch = t;
        vulkui_begin(ui, &frame);
        program(ui);
        vulkui_end(ui);
}

/* until the animations end */
static void settle(void)
{
        int i;

        run(NULL);
        for (i = 0; i < 300 && vulkui_is_animating(ui); ++i)
                run(NULL);
        if (i == 300)
                check(false, "the animations end");
}

static void touch(float x, float y, bool pressed, bool released)
{
        VulkUITouch t = { x, y, !released, pressed, released, false, 0 };

        run(&t);
        if (released)
                run(NULL);
}

static void tap(float x, float y)
{
        touch(x, y, true, false);
        touch(x, y, false, true);
}

static bool shows(const char *text)
{
        float x, y;

        settle();
        return vulkui_find_text(ui, text, &x, &y);
}

static void tap_text(const char *text)
{
        float x, y;

        settle();
        if (vulkui_find_text(ui, text, &x, &y))
                tap(x, y);
        else
                check(false, text);
}

static void picture(const char *name)
{
        char path[512];
        int i;

        /* several frames, to go through all the swapchain images */
        for (i = 0; i < 6; ++i) {
                run(NULL);
                if (vulkui_present(ui) == VULKUI_FAILED) {
                        printf("FAIL %s\n", vulkui_error(ui));
                        exit(1);
                }
        }
        snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
        check(headless_save(ui, path), name);
}

/* ---- the gallery ---- */

static void check_text(const char *expected, size_t cursor, const char *what)
{
        VulkUIEditing e = { 0 };

        run(NULL);
        check(vulkui_editing(ui, &e) && strcmp(e.text, expected) == 0 &&
                      strcmp(gallery.name, expected) == 0 && e.cursor == cursor,
              what);
}

static void test_typing(void)
{
        VulkUIEditing e = { 0 }, before = { 0 };
        float x, y, below;

        check(!vulkui_editing(ui, &e), "no keyboard before a tap");
        strcpy(gallery.name, "Ab");
        run(NULL);
        tap(540, frame.height - frame.inset_bottom - vulkui_dp(ui, 12 + 52 + 40));
        check(vulkui_editing(ui, &before) && strcmp(before.text, "Ab") == 0 &&
                      before.cursor == 2,
              "a tap opens it, with the cursor at the end");
        check(shows("Done") && vulkui_find_text(ui, "Done", &x, &below), "field");
        frame.inset_keyboard = 900;
        settle();
        check(vulkui_find_text(ui, "Done", &x, &y) && y < below - 700,
              "the sheet goes above the keyboard");
        vulkui_edit_insert(ui, "\xc3\xa7\xc3\xa3o");
        check_text("Ab\xc3\xa7\xc3\xa3o", 7, "types");
        vulkui_edit_key(ui, VULKUI_KEY_LEFT);
        vulkui_edit_key(ui, VULKUI_KEY_LEFT);
        check_text("Ab\xc3\xa7\xc3\xa3o", 4, "moves by characters");
        vulkui_edit_key(ui, VULKUI_KEY_BACKSPACE);
        vulkui_edit_key(ui, VULKUI_KEY_DELETE);
        check_text("Abo", 2, "erases them whole");
        vulkui_editing(ui, &e);
        check(e.revision == before.revision, "the keyboard is not disturbed");
        strcpy(gallery.name, "New");
        check_text("New", 3, "the program changes it");
        vulkui_editing(ui, &e);
        check(e.revision != before.revision, "and the keyboard is told");
        vulkui_edit_set(ui, "From the system", 4);
        check_text("From the system", 4, "all at once");
        picture("sheet");
        check(vulkui_find_text(ui, "From the system", &x, &y),
              "shows what was typed");
        vulkui_edit_set(ui, "0123456789012345678901234567890\xc3\xa7", 99);
        check_text("0123456789012345678901234567890", 31, "the end is cut");
        vulkui_edit_key(ui, VULKUI_KEY_BACKSPACE);
        vulkui_edit_insert(ui, "\xc3\xa7");
        check_text("012345678901234567890123456789", 30,
                   "never half a character");
        vulkui_edit_set(ui, "VulkUI", 6);
        run(NULL);
        tap(540, 300);
        frame.inset_keyboard = 0;
        settle();
        check(!vulkui_editing(ui, &e) && gallery.showing == NOTHING,
              "a tap outside closes everything");
        tap_text("Sheet");
        settle();
}


static void test_gallery(void)
{
        uint32_t accent;
        VulkUIEditing e;
        float x, y;
        int i;

        run(NULL);
        check(vulkui_is_animating(ui), "a new card asks for another frame");
        run(NULL);
        run(NULL);
        check(!vulkui_is_animating(ui), "and then it stops");
        picture("gallery");
        tap_text("Disabled");
        check(!shows("Close"), "a disabled button does nothing");
        tap_text("Dialog");
        run(NULL);
        run(NULL);
        picture("dialog_opening");
        check(shows("Close"), "opens a dialog");
        picture("dialog");
        tap_text("Sheet");
        check(!shows("Done"), "what is behind does not react");
        tap_text("Dialog");
        tap_text("Close");
        run(NULL);
        check(vulkui_is_animating(ui) && vulkui_find_text(ui, "Close", &x, &y),
              "it fades out");
        tap(x, y);
        check(gallery.showing == NOTHING, "without reacting");
        check(!shows("Close"), "closes it with the button");
        tap_text("Dialog");
        tap(540, 200);
        check(!shows("Close"), "a tap outside closes it");
        tap_text("Sheet");
        check(shows("Done"), "and the next tap already works");
        test_typing();
        frame.back = true;
        run(NULL);
        check(!vulkui_back_is_unused(ui), "back closes it");
        run(NULL);
        check(vulkui_back_is_unused(ui), "and then it is for the system");
        frame.back = false;
        check(!shows("Done"), "it is closed");
        tap_text("Dark theme");
        check(!vulkui_theme(ui)->dark, "switch");
        tap_text("Dark theme");

        /* dragging a button scrolls the list, and it does not click */
        accent = vulkui_theme(ui)->accent;
        touch(300, 1800, true, false);
        for (i = 1; i <= 10; ++i)
                touch(300, 1800 - 15 * (float)i, false, false);
        touch(300, 1650, false, true);
        for (i = 0; i < 300 && vulkui_is_animating(ui); ++i)
                run(NULL);
        check(i > 2 && i < 300, "the list goes on for a while and stops");
        /* to the end; not over the color picker, which takes the drag */
        touch(300, 1000, true, false);
        touch(300, 600, false, false);
        touch(300, 100, false, false);
        touch(300, 100, false, true);
        check(vulkui_theme(ui)->accent == accent && shows("#7C5CFF"),
              "scrolling changes nothing else");
        picture("gallery_end");

        /* a field in a list goes to where it can be seen */
        check(vulkui_find_text(ui, "#7C5CFF", &x, &y), "color field");
        tap(x, y);
        check(vulkui_editing(ui, &e) && strcmp(e.text, "#7C5CFF") == 0,
              "types a color");
        frame.inset_keyboard = 1000;
        settle();
        vulkui_edit_set(ui, "#12AB", 5);
        check(shows("#12AB") && gallery.picker.color == 0x7C5CFF,
              "it is not one yet");
        check(vulkui_find_text(ui, "#12AB", &x, &y) && y < 1340 && y > 90,
              "above the keyboard");
        vulkui_edit_set(ui, "12ab9f", 6);
        run(NULL);
        check(gallery.picker.color == 0x12AB9F, "now it is");
        picture("typing_color");
        vulkui_focus(ui, 0);
        frame.inset_keyboard = 0;
        check(shows("#12AB9F"), "and it is shown as the others");

        /* wheel */
        for (i = 0; i < 40; ++i)
                run(&(VulkUITouch){ .x = 500, .y = 500, .scroll = -100 });
        check(shows("Buttons"), "the wheel goes to the top");
        run(&(VulkUITouch){ .x = 500, .y = 500, .scroll = 1e5f });
        check(!shows("Buttons"), "and to the end");

        vulkui_set_animations(ui, false);
        gallery.showing = DIALOG;
        run(NULL);
        run(NULL);
        check(!vulkui_is_animating(ui), "without animations");
        gallery.showing = NOTHING;
        settle();
        vulkui_set_animations(ui, true);
        vulkui_scroll_to(ui, 1, 0);
}

/* ---- what the gallery does not have ---- */

static int clicks;

static void clipped(VulkUI *u)
{
        VulkUIRect all = { 100, 100, 800, 800 };
        VulkUIRect half = { 100, 100, 400, 800 };
        int i;

        vulkui_push_clip(u, half);
        vulkui_draw_rect(u, all, 0, vulkui_rgb(0xFF0000));
        clicks += vulkui_clicked(u, 1, all);
        vulkui_pop_clip(u);
        /* more than the library keeps: they still have to match */
        for (i = 0; i < 20; ++i)
                vulkui_push_clip(u, half);
        for (i = 0; i < 20; ++i)
                vulkui_pop_clip(u);
        vulkui_pop_clip(u); /* one too many */
        vulkui_draw_circle(u, 900, 1500, 50, vulkui_rgb(0x00FF00));
}

static void many(VulkUI *u)
{
        int i;

        for (i = 0; i < 20000; ++i) {
                VulkUIRect r = { (float)(i % 100) * 10, (float)(i / 100) * 10,
                                 8, 8 };

                vulkui_draw_rect(u, r, 2, vulkui_rgb(0x00FF00));
        }
}

static uint32_t pixel(int x, int y)
{
        uint32_t w, h, c = 0;
        uint8_t *p = vulkui_capture(ui, &w, &h);

        if (p)
                memcpy(&c, p + ((uint32_t)y * w + (uint32_t)x) * 4, 4);
        free(p);
        return c;
}

static void test_drawing(void)
{
        program = clipped;
        picture("clip");
        check(pixel(499, 500) == vulkui_rgb(0xFF0000) &&
                      pixel(501, 500) == vulkui_theme(ui)->background,
              "clips what is drawn");
        check(pixel(900, 1500) == vulkui_rgb(0x00FF00), "and only that");
        tap(700, 500);
        check(clicks == 0, "and what is touched");
        tap(300, 500);
        check(clicks == 1, "inside it works");

        program = many;
        picture("many");
        check(pixel(994, 1994) == vulkui_rgb(0x00FF00),
              "draws 20000 shapes in a frame");
}

static void test_text(void)
{
        float w = vulkui_text_width(ui, VULKUI_FONT_BODY, "word word");
        float one = vulkui_paragraph_height(ui, VULKUI_FONT_BODY, w + 1,
                                            "word word");

        check(vulkui_paragraph_height(ui, VULKUI_FONT_BODY, w - 1,
                                      "word word") == 2 * one,
              "breaks lines at spaces");
        check(vulkui_paragraph_height(ui, VULKUI_FONT_BODY, 1e5f, "a\nb") ==
                      2 * one,
              "and at \\n");
        check(vulkui_paragraph_height(ui, VULKUI_FONT_BODY, 1, "abc") ==
                      3 * one,
              "a width of nothing still ends");
        check(vulkui_paragraph_height(ui, VULKUI_FONT_BODY, 100, "") == 0,
              "an empty text has no height");
        check(vulkui_text_width(ui, VULKUI_FONT_BODY, "\xe2\x82\xac") ==
                      vulkui_text_width(ui, VULKUI_FONT_BODY, "?"),
              "a character that is not in the atlas");
}

static void test_colors(void)
{
        float h, s, v;
        uint32_t c;
        bool same = true;

        for (c = 0; c < 0x1000000; c += 4099) {
                h = s = v = 0;
                vulkui_rgb_to_hsv(c, &h, &s, &v);
                same = same && vulkui_hsv_to_rgb(h, s, v) == c;
        }
        check(same, "RGB to HSV and back");
        check(vulkui_mix(vulkui_rgb(0), vulkui_rgb(0xFFFFFF), 0.5f) ==
                      vulkui_rgb(0x808080),
              "mixes colors");
        check(vulkui_is_light(vulkui_rgb(0xFFEB3B)) &&
                      !vulkui_is_light(vulkui_rgb(0x1A237E)),
              "light and dark colors");
}

static void test_life_cycle(void *font, size_t size)
{
        VulkUIConfig bad = { .font = "not a font at all", .font_size = 18 };
        VulkUIConfig good = { .font = font, .font_size = size };
        VulkUI *other;

        check(!vulkui_create(&bad), "refuses a bad font");
        check(!vulkui_set_density(ui, 2), "no new density while attached");
        other = vulkui_create(&good);
        check(other && headless_attach(other, 300, 200),
              "two at the same time");
        check(vulkui_present(ui) != VULKUI_FAILED &&
                      vulkui_present(other) != VULKUI_FAILED,
              "both draw");
        vulkui_destroy(other);

        vulkui_surface_changed(ui, 0, 0);
        check(vulkui_present(ui) == VULKUI_RETRY &&
                      vulkui_present(ui) == VULKUI_OK,
              "after a new size");
        vulkui_detach(ui);
        vulkui_detach(ui);
        check(vulkui_present(ui) == VULKUI_FAILED, "nothing to draw on");
        check(vulkui_set_density(ui, 1.5f) && vulkui_set_density(ui, 8) &&
                      headless_attach(ui, 1080, 2340),
              "new density and new surface");
        vulkui_destroy(NULL);
}

int main(int argc, char **argv)
{
        VulkUIConfig config = { .density = 2.8125f };
        void *font = argc > 2 ? headless_read_file(argv[1], &config.font_size) :
                                NULL;

        if (!font)
                return 2;
        out_dir = argv[2];
        config.font = font;
        ui = vulkui_create(&config);
        if (!ui || !headless_attach(ui, 1080, 2340)) {
                printf("FAIL %s\n", ui ? vulkui_error(ui) : "font");
                return 1;
        }
        test_gallery();
        test_drawing();
        test_text();
        test_colors();
        test_life_cycle(font, config.font_size);
        vulkui_destroy(ui);
        free(font);
        return failures != 0;
}
