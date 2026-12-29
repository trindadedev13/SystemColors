/* Puts the pieces together: header, current page, action bar and sheet. */
#include "ui/ui.h"

#include <math.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"
#include "ui/widgets.h"

#define MAX_WIDTH 520 /* dp, for tablets */
#define HEADER_HEIGHT (72 + 40 + 14)

enum page { PAGE_EDITOR, PAGE_STYLES, PAGE_THEMES, PAGE_COUNT };

static enum page current;
static struct scroll scrolls[PAGE_COUNT];
static float page_heights[PAGE_COUNT]; /* from the previous frame */
static double last_time;

bool ui_init(const uint8_t *font, float density, struct atlas *atlas)
{
        draw_density = density > 0 ? density : 1;
        return text_init(font, draw_density, atlas);
}

bool ui_back(void)
{
        if (sheet_back())
                return true;
        if (current != PAGE_EDITOR) {
                current = PAGE_EDITOR;
                return true;
        }
        return false;
}

static float header(float x, float y, float w)
{
        struct rect tabs = { x, y + dp(72), w, dp(40) };
        const char *labels[PAGE_COUNT] = { strings_get(R_string_tab_editor),
                                           strings_get(R_string_tab_styles),
                                           strings_get(R_string_tab_themes) };
        int page;

        text_draw(FONT_TITLE, x + dp(8), y + dp(48), style.text,
                  strings_get(R_string_app_name), true);
        page = segmented(tabs, ID_TAB, labels, PAGE_COUNT, (int)current);
        if (page != (int)current)
                themes_page_reset();
        current = (enum page)page;
        return dp(HEADER_HEIGHT);
}

static float page_contents(float x, float y, float w,
                           const struct task_status *status)
{
        bool opened = false;
        float h;

        switch (current) {
        case PAGE_STYLES:
                return styles_page(x, y, w, status);
        case PAGE_THEMES:
                h = themes_page(x, y, w, &opened);
                if (opened) {
                        current = PAGE_EDITOR;
                        scrolls[PAGE_EDITOR].offset = 0;
                }
                return h;
        default:
                return editor_page(x, y, w, status);
        }
}

static void draw_page(float x, float w, const struct screen *screen,
                      float bottom, const struct task_status *status, float dt)
{
        enum page page = current; /* a tap may change it */
        struct scroll *scroll = &scrolls[page];
        float visible = bottom - screen->top, y, h;

        input_clip(screen->top, bottom);
        input_scroll(scroll, fmaxf(0, page_heights[page] - visible), dt);

        y = screen->top - floorf(scroll->offset);
        h = header(x, y, w);
        if (current == page) {
                h += page_contents(x, y + h, w, status);
                page_heights[page] = h + dp(16);
        }

        /* hides the page behind the status bar */
        if (scroll->offset > 0) {
                struct rect r = { -2, -2, screen->width + 4, screen->top + 2 };

                draw_rect(r, 0, style.background);
        }
}

struct ui_output ui_frame(const struct screen *screen,
                          const struct touch_event *event,
                          const struct task_status *status)
{
        struct ui_output out;
        float w = fminf(screen->width - dp(24), dp(MAX_WIDTH));
        float x = (screen->width - w) / 2;
        float bar =
                screen->height - screen->bottom - action_bar_height(w, status);
        float dt = clampf((float)(screen->time - last_time), 0, 0.05f);
        bool had_sheet = sheet_current() != SHEET_NONE;

        last_time = screen->time;
        editor_set_device(status->original, screen->dark);
        style_update(editor_theme()->colors, screen->dark);
        draw_begin(screen->height);
        input_begin(event);

        /* nothing behind an open sheet can be touched */
        input_mute(had_sheet);
        draw_page(x, w, screen, bar, status, dt);
        input_clip(0, screen->height);
        action_bar(x, bar, w, screen, status);

        if (sheet_current() != SHEET_NONE) {
                /* the tap that opened the sheet must not hit it too */
                input_mute(!had_sheet);
                sheet_draw(x, w, screen);
        }

        out.animating = status->busy || (!(event && event->down) &&
                                         scrolls[current].velocity != 0);
        input_end();
        out.vertices = draw_vertices(&out.count);
        out.background = style.background;
        return out;
}
