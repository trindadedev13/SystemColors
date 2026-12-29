/* ui_test FONT.ttf strings.xml OUTPUT_DIR: uses the interface through touches
 * and saves pictures of it (PPM). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "capture.h"
#include "strings.h"
#include "test_strings.h"
#include "theme/editor.h"
#include "theme/theme_store.h"
#include "ui/draw.h"
#include "ui/pages.h"
#include "ui/text.h"
#include "ui/ui.h"

static struct screen screen = { .top = 90, .bottom = 60 };
static struct task_status status;
static uint8_t *font;
static const char *out_dir;
static int failures;

static void check(bool ok, const char *what)
{
        printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        failures += !ok;
}

static VkResult headless(VkInstance instance, PFN_vkGetInstanceProcAddr get,
                         void *arg, VkSurfaceKHR *surface)
{
        VkHeadlessSurfaceCreateInfoEXT info = {
                .sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT
        };

        (void)arg;
        return ((PFN_vkCreateHeadlessSurfaceEXT)get(
                instance, "vkCreateHeadlessSurfaceEXT"))(instance, &info, NULL,
                                                         surface);
}

static void open_screen(int width, int height, float density)
{
        struct atlas atlas;
        struct renderer_platform p = { VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME,
                                       headless,
                                       NULL,
                                       (uint32_t)width,
                                       (uint32_t)height,
                                       true };

        screen.width = (float)width;
        screen.height = (float)height;
        if (!ui_init(font, density, &atlas) || !renderer_init(&p, &atlas)) {
                printf("FAIL Vulkan: %s\n", renderer_error());
                exit(1);
        }
}

static struct ui_output frame(const struct touch_event *e)
{
        screen.time += 0.016;
        return ui_frame(&screen, e, &status);
}

static void picture(const char *name)
{
        struct ui_output o;
        char path[512];
        uint32_t w, h, i;
        uint8_t *px;
        FILE *f;

        /* several frames, to go through all the swapchain images */
        for (i = 0; i < 6; ++i) {
                o = frame(NULL);
                if (renderer_draw(o.vertices, o.count, o.background) ==
                    RENDER_FAILED) {
                        printf("FAIL draw: %s\n", renderer_error());
                        exit(1);
                }
        }
        printf("     %s: %zu of %d vertices\n", name, o.count, MAX_VERTICES);
        check(o.count < MAX_VERTICES, "the frame fits");
        px = renderer_capture(&w, &h);
        snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
        f = fopen(path, "wb");
        fprintf(f, "P6\n%u %u\n255\n", w, h);
        for (i = 0; i < w * h; ++i)
                fwrite(px + i * 4, 1, 3, f);
        fclose(f);
        free(px);
}

static void touch(float x, float y, bool pressed, bool released)
{
        struct touch_event e = { x, y, !released, pressed, released, false };

        frame(&e);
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

/* Finds a text on the screen: the atlas coordinates identify the glyphs. */
static bool find_label(const char *s, float *x, float *y)
{
        static struct vertex now[MAX_VERTICES], glyphs[1024];
        const struct vertex *v;
        size_t n, count, i, j;
        int size;

        v = draw_vertices(&count);
        memcpy(now, v, count * sizeof *v);
        for (size = 0; size < FONT_COUNT; ++size) {
                draw_begin(screen.height);
                text_draw((enum font)size, 100, 100, 0xffffffff, s, false);
                v = draw_vertices(&n);
                if (n > 1024)
                        return false;
                memcpy(glyphs, v, n * sizeof *v);
                /* the last match is the one on top; bold text has each glyph twice */
                for (i = count; i-- > 0;) {
                        for (j = 0; j < n; j += 6) {
                                size_t a = i + j, b = i + 2 * j;
                                bool plain = a < count &&
                                             now[a].u == glyphs[j].u &&
                                             now[a].v == glyphs[j].v &&
                                             now[a].mode == MODE_TEXT;
                                bool bold = b < count &&
                                            now[b].u == glyphs[j].u &&
                                            now[b].v == glyphs[j].v &&
                                            now[b].mode == MODE_TEXT;
                                if (!plain && !bold)
                                        break;
                        }
                        if (j >= n && n > 0 && i % 6 == 0) {
                                *x = now[i].x + 4;
                                *y = now[i].y + 4;
                                return true;
                        }
                }
        }
        return false;
}

static bool find_text(int string_id, float *x, float *y)
{
        frame(NULL);
        return find_label(strings_get(string_id), x, y);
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
        float left = dp(12 + 16), width = screen.width - 2 * left;

        check(find_text(rows[index / PALETTE_TONES], x, y), "row label");
        *x = left +
             width * ((float)(index % PALETTE_TONES) + 0.5f) / PALETTE_TONES;
        *y += dp(26);
}

static void type_hex(const char *hex)
{
        static const char keys[] = "1234567890ABCDEF";
        float left = dp(12 + 16), width = screen.width - 2 * left;
        float bottom = screen.height - screen.bottom - dp(12);

        for (; *hex; ++hex) {
                int i = (int)(strchr(keys, *hex) - keys);

                tap(left + width * ((float)(i % 4) + 0.5f) / 4,
                    bottom - dp(50 + 58 * (4 - (float)(i / 4))) + dp(25));
        }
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

        tap_text(R_string_type_hex);
        check(sheet_current() == SHEET_HEX, "opens the hex keypad");
        type_hex("12AB");
        picture("hex");
        tap_text(R_string_use);
        check(sheet_current() == SHEET_HEX && editor_theme()->seed == seed,
              "4 digits are not a color");
        type_hex("9F");
        tap_text(R_string_use);
        check(sheet_current() == SHEET_NONE && editor_theme()->seed == 0x12AB9F,
              "types #12AB9F");

        drag(540, 1400, 300);
        picture("palette");
        swatch_position(3 * 13 + 4, &x, &y);
        tap(x, y);
        check(sheet_current() == SHEET_COLOR, "opens a single color");
        picture("color");
        tap_text(R_string_type_hex);
        type_hex("FF8800");
        tap_text(R_string_use);
        check(sheet_current() == SHEET_COLOR, "returns to the color");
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

static void test_themes(void)
{
        int i;

        tap_text(R_string_save_theme);
        check(sheet_current() == SHEET_SAVE, "opens the save sheet");
        /* erases "Tema 1" and types another name */
        for (i = 0; i < 10; ++i)
                tap_text(R_string_erase);
        for (i = 0; i < 4; ++i)
                tap(dp(12 + 16) + (screen.width - 2 * dp(12 + 16)) *
                                          ((float)i + 0.5f) / 10,
                    screen.height - screen.bottom -
                            dp(12 + 52 + 12 + 3 * 49 + 22));
        picture("save");
        tap_text(R_string_save);
        check(sheet_current() == SHEET_NONE && theme_store_count() == 1,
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
        check(shows(R_string_type_hex) &&
                      editor_theme()->id == theme_store_get(0)->id,
              "opens a theme in the editor");
        tap_text(R_string_tab_themes);
        check(ui_back() && shows(R_string_type_hex) && !ui_back(),
              "back goes to the editor, then out");
}

/* the buttons with the versions are below their title */
static float spec_y(void)
{
        float x, y;

        check(find_text(R_string_spec_title, &x, &y), "version title");
        return y + dp(14 + 20);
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

static void test_many_themes(void)
{
        while (editor_save(0, "Um nome de tema bem comprido, que não cabe"))
                ;
        tap_text(R_string_tab_themes);
        picture("themes_many");
        drag(360, 900, 200);
        picture("themes_scrolled");
        while (theme_store_count() > 0)
                theme_store_delete(theme_store_get(0)->id);
        frame(NULL);
        picture("themes_empty");
        ui_back();
}

int main(int argc, char **argv)
{
        char dir[] = "/tmp/ui_test.XXXXXX";
        FILE *f = argc > 3 ? fopen(argv[1], "rb") : NULL;
        uint32_t seed;

        if (!f || !mkdtemp(dir))
                return 2;
        font = malloc(4 << 20);
        if (fread(font, 1, 4 << 20, f) == 0)
                return 2;
        fclose(f);
        out_dir = argv[3];
        check(test_strings_load(argv[2]) == R_string_count,
              "the translation is complete");
        theme_store_open(dir);

        palette_default(status.original);
        status.access = ACCESS_ROOT;
        status.ready = status.has_original = status.has_backup = true;
        status.message.string_id = R_string_status_ready_backup;
        open_screen(1080, 2340, 2.8125f);
        test_editor();
        test_themes();
        test_styles();
        renderer_request_resize();
        picture("after_resize");
        renderer_shutdown();

        /* small screen, no root, long message */
        screen.dark = false;
        screen.top = 48;
        screen.bottom = 96;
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
        renderer_shutdown();

        status.failed = false;
        status.busy = true;
        status.message.string_id = R_string_status_applying;
        open_screen(2560, 1600, 5);
        renderer_shutdown();
        open_screen(2560, 1600, 2);
        picture("tablet");
        renderer_shutdown();
        return failures != 0;
}
