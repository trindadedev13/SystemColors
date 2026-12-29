/* vkui_test FONT.ttf OUTPUT_DIR: uses the gallery through touches, and tries
 * what it does not cover. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gallery.h"
#include "headless.h"

static struct vkui *ui;
static void (*program)(struct vkui *, void *) = gallery_frame;
static struct vkui_frame frame = { .width = 1080,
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

static void run(const struct vkui_touch *t)
{
        frame.time += 0.016;
        frame.touch = t;
        vkui_begin(ui, &frame);
        program(ui, NULL);
        vkui_end(ui);
}

static void touch(float x, float y, bool pressed, bool released)
{
        struct vkui_touch t = { x, y, !released, pressed, released, false };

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

        run(NULL);
        return vkui_find_text(ui, text, &x, &y);
}

static void tap_text(const char *text)
{
        float x, y;

        run(NULL);
        if (vkui_find_text(ui, text, &x, &y))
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
                if (vkui_present(ui) == VKUI_FAILED) {
                        printf("FAIL %s\n", vkui_error(ui));
                        exit(1);
                }
        }
        snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
        check(headless_save(ui, path), name);
}

/* ---- the gallery ---- */

static void test_gallery(void)
{
        uint32_t accent;
        int i;

        run(NULL);
        check(vkui_is_animating(ui), "a new card asks for another frame");
        run(NULL);
        run(NULL);
        check(!vkui_is_animating(ui), "and then it stops");
        picture("gallery");
        tap_text("Disabled");
        check(!shows("Close"), "a disabled button does nothing");
        tap_text("Dialog");
        check(shows("Close"), "opens a dialog");
        picture("dialog");
        tap_text("Sheet");
        check(!shows("Space"), "what is behind does not react");
        tap_text("Dialog");
        tap_text("Close");
        check(!shows("Close"), "closes it with the button");
        tap_text("Dialog");
        tap(540, 200);
        check(!shows("Close"), "a tap outside closes it");
        tap_text("Sheet");
        check(shows("Space"), "and the next tap already works");
        tap_text("Erase");
        tap_text("q");
        check(shows("VkUq"), "types");
        tap_text("Ab");
        tap_text("Q");
        check(shows("VkUqQ"), "types in upper case");
        picture("sheet");
        check(gallery_back(NULL) && !gallery_back(NULL), "back closes it");
        tap_text("Dark theme");
        check(!vkui_theme(ui)->dark, "switch");
        tap_text("Dark theme");

        /* dragging a button scrolls the list, and it does not click */
        accent = vkui_theme(ui)->accent;
        touch(300, 1800, true, false);
        for (i = 1; i <= 10; ++i)
                touch(300, 1800 - 15 * (float)i, false, false);
        touch(300, 1650, false, true);
        for (i = 0; i < 300 && vkui_is_animating(ui); ++i)
                run(NULL);
        check(i > 2 && i < 300, "the list goes on for a while and stops");
        /* to the end; not over the color picker, which takes the drag */
        touch(300, 1000, true, false);
        touch(300, 600, false, false);
        touch(300, 100, false, false);
        touch(300, 100, false, true);
        check(vkui_theme(ui)->accent == accent && shows("Accent"),
              "scrolling changes nothing else");
        picture("gallery_end");
}

/* ---- what the gallery does not have ---- */

static int clicks;

static void clipped(struct vkui *u, void *user)
{
        struct vkui_rect all = { 100, 100, 800, 800 };
        struct vkui_rect half = { 100, 100, 400, 800 };
        int i;

        (void)user;
        vkui_push_clip(u, half);
        vkui_draw_rect(u, all, 0, vkui_rgb(0xFF0000));
        clicks += vkui_clicked(u, 1, all);
        vkui_pop_clip(u);
        /* more than the library keeps: they still have to match */
        for (i = 0; i < 20; ++i)
                vkui_push_clip(u, half);
        for (i = 0; i < 20; ++i)
                vkui_pop_clip(u);
        vkui_pop_clip(u); /* one too many */
        vkui_draw_circle(u, 900, 1500, 50, vkui_rgb(0x00FF00));
}

static void many(struct vkui *u, void *user)
{
        int i;

        (void)user;
        for (i = 0; i < 20000; ++i) {
                struct vkui_rect r = { (float)(i % 100) * 10,
                                       (float)(i / 100) * 10, 8, 8 };

                vkui_draw_rect(u, r, 2, vkui_rgb(0x00FF00));
        }
}

static uint32_t pixel(int x, int y)
{
        uint32_t w, h, c = 0;
        uint8_t *p = vkui_capture(ui, &w, &h);

        if (p)
                memcpy(&c, p + ((uint32_t)y * w + (uint32_t)x) * 4, 4);
        free(p);
        return c;
}

static void test_drawing(void)
{
        program = clipped;
        picture("clip");
        check(pixel(499, 500) == vkui_rgb(0xFF0000) &&
                      pixel(501, 500) == vkui_theme(ui)->background,
              "clips what is drawn");
        check(pixel(900, 1500) == vkui_rgb(0x00FF00), "and only that");
        tap(700, 500);
        check(clicks == 0, "and what is touched");
        tap(300, 500);
        check(clicks == 1, "inside it works");

        program = many;
        picture("many");
        check(pixel(994, 1994) == vkui_rgb(0x00FF00),
              "draws 20000 shapes in a frame");
}

static void test_text(void)
{
        float w = vkui_text_width(ui, VKUI_FONT_BODY, "word word");
        float one =
                vkui_paragraph_height(ui, VKUI_FONT_BODY, w + 1, "word word");

        check(vkui_paragraph_height(ui, VKUI_FONT_BODY, w - 1, "word word") ==
                      2 * one,
              "breaks lines at spaces");
        check(vkui_paragraph_height(ui, VKUI_FONT_BODY, 1e5f, "a\nb") ==
                      2 * one,
              "and at \\n");
        check(vkui_paragraph_height(ui, VKUI_FONT_BODY, 1, "abc") == 3 * one,
              "a width of nothing still ends");
        check(vkui_paragraph_height(ui, VKUI_FONT_BODY, 100, "") == 0,
              "an empty text has no height");
        check(vkui_text_width(ui, VKUI_FONT_BODY, "\xe2\x82\xac") ==
                      vkui_text_width(ui, VKUI_FONT_BODY, "?"),
              "a character that is not in the atlas");
}

static void test_colors(void)
{
        float h, s, v;
        uint32_t c;
        bool same = true;

        for (c = 0; c < 0x1000000; c += 4099) {
                h = s = v = 0;
                vkui_rgb_to_hsv(c, &h, &s, &v);
                same = same && vkui_hsv_to_rgb(h, s, v) == c;
        }
        check(same, "RGB to HSV and back");
        check(vkui_mix(vkui_rgb(0), vkui_rgb(0xFFFFFF), 0.5f) ==
                      vkui_rgb(0x808080),
              "mixes colors");
        check(vkui_is_light(vkui_rgb(0xFFEB3B)) &&
                      !vkui_is_light(vkui_rgb(0x1A237E)),
              "light and dark colors");
}

static void test_life_cycle(void *font, size_t size)
{
        struct vkui_config bad = { .font = "not a font at all",
                                   .font_size = 18 };
        struct vkui_config good = { .font = font, .font_size = size };
        struct vkui *other;

        check(!vkui_create(&bad), "refuses a bad font");
        check(!vkui_set_density(ui, 2), "no new density while attached");
        other = vkui_create(&good);
        check(other && headless_attach(other, 300, 200),
              "two at the same time");
        check(vkui_present(ui) != VKUI_FAILED &&
                      vkui_present(other) != VKUI_FAILED,
              "both draw");
        vkui_destroy(other);

        vkui_surface_changed(ui);
        check(vkui_present(ui) == VKUI_RETRY && vkui_present(ui) == VKUI_OK,
              "after a new size");
        vkui_detach(ui);
        vkui_detach(ui);
        check(vkui_present(ui) == VKUI_FAILED, "nothing to draw on");
        check(vkui_set_density(ui, 1.5f) && vkui_set_density(ui, 8) &&
                      headless_attach(ui, 1080, 2340),
              "new density and new surface");
        vkui_destroy(NULL);
}

int main(int argc, char **argv)
{
        struct vkui_config config = { .density = 2.8125f };
        void *font = argc > 2 ? headless_read_file(argv[1], &config.font_size) :
                                NULL;

        if (!font)
                return 2;
        out_dir = argv[2];
        config.font = font;
        ui = vkui_create(&config);
        if (!ui || !headless_attach(ui, 1080, 2340)) {
                printf("FAIL %s\n", ui ? vkui_error(ui) : "font");
                return 1;
        }
        test_gallery();
        test_drawing();
        test_text();
        test_colors();
        test_life_cycle(font, config.font_size);
        vkui_destroy(ui);
        free(font);
        return failures != 0;
}
