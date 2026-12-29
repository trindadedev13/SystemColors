/* Puts the pieces together: header, current page, action bar and sheet. */
#include "ui/ui.h"

#include <math.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

#define MAX_WIDTH 520 /* dp, for tablets */
#define TITLE_HEIGHT 72

/* tones of accent 1: 200 for the dark theme, 600 for the light one */
#define ACCENT_DARK 4
#define ACCENT_LIGHT 8

/* the settings are a page without a tab */
enum page {
        PAGE_EDITOR,
        PAGE_STYLES,
        PAGE_THEMES,
        TAB_COUNT,
        PAGE_SETTINGS = TAB_COUNT
};

static enum page current;

bool ui_back(void)
{
        if (sheet_back() || access_dialog_back())
                return true;
        if (current != PAGE_EDITOR) {
                current = PAGE_EDITOR;
                return true;
        }
        return false;
}

/* The accent comes from the palette being edited, so the app itself is a
 * preview of it. */
static void update_theme(struct vkui *ui, bool dark)
{
        const int32_t *colors = editor_theme()->colors;
        uint32_t accent = (uint32_t)colors[dark ? ACCENT_DARK : ACCENT_LIGHT];
        struct vkui_theme theme = vkui_default_theme(dark, accent & 0xffffff);

        vkui_set_theme(ui, &theme);
}

static void open_page(enum page page)
{
        if (page != current)
                themes_page_reset();
        current = page;
}

/* three sliders */
static void settings_button(struct vkui *ui, struct vkui_rect r)
{
        static const float knobs[3] = { 0.7f, 0.3f, 0.6f };
        const struct vkui_theme *t = vkui_theme(ui);
        bool open = current == PAGE_SETTINGS;
        uint32_t back = open ? t->accent : t->control;
        uint32_t front = open ? t->on_accent : t->text;
        struct vkui_rect line = { r.x + vkui_dp(ui, 11), 0, vkui_dp(ui, 18),
                                  vkui_dp(ui, 2) };
        int i;

        if (vkui_clicked(ui, ID_SETTINGS, r))
                open_page(open ? PAGE_EDITOR : PAGE_SETTINGS);
        if (vkui_is_held(ui, ID_SETTINGS))
                back = vkui_mix(back, front, 0.15f);
        vkui_draw_rect(ui, r, r.h / 2, back);
        for (i = 0; i < 3; ++i) {
                float x = line.x + line.w * knobs[i];

                line.y = r.y + vkui_dp(ui, 13 + 6 * (float)i);
                vkui_draw_rect(ui, line, line.h / 2, front);
                vkui_draw_circle(ui, x, line.y + line.h / 2, vkui_dp(ui, 3.5f),
                                 back);
                vkui_draw_circle(ui, x, line.y + line.h / 2, vkui_dp(ui, 2.5f),
                                 front);
        }
}

static void header(struct vkui *ui, struct vkui_column *c)
{
        const char *labels[TAB_COUNT] = { strings_get(R_string_tab_editor),
                                          strings_get(R_string_tab_styles),
                                          strings_get(R_string_tab_themes) };
        struct vkui_rect title = vkui_next(c, vkui_dp(ui, TITLE_HEIGHT));
        struct vkui_rect tabs = vkui_next(c, vkui_dp(ui, 40));
        struct vkui_rect icon = { title.x + title.w - vkui_dp(ui, 40),
                                  title.y + vkui_dp(ui, 18), vkui_dp(ui, 40),
                                  vkui_dp(ui, 40) };

        vkui_text_fit(ui, VKUI_FONT_TITLE, title.x + vkui_dp(ui, 8),
                      title.y + vkui_dp(ui, 48), title.w - vkui_dp(ui, 60),
                      vkui_theme(ui)->text, strings_get(R_string_app_name),
                      true);
        settings_button(ui, icon);
        open_page((enum page)vkui_segmented(ui, ID_TAB, tabs, labels, TAB_COUNT,
                                            (int)current));
        c->y += vkui_dp(ui, 14);
}

static float page_contents(struct vkui *ui, float x, float y, float w,
                           const struct task_status *status)
{
        bool opened = false;
        float h;

        switch (current) {
        case PAGE_STYLES:
                return styles_page(ui, x, y, w, status);
        case PAGE_THEMES:
                h = themes_page(ui, x, y, w, &opened);
                if (opened) {
                        current = PAGE_EDITOR;
                        vkui_scroll_to(ui, ID_PAGE + PAGE_EDITOR, 0);
                }
                return h;
        case PAGE_SETTINGS:
                return settings_page(ui, x, y, w, status);
        default:
                return editor_page(ui, x, y, w, status);
        }
}

void ui_frame(struct vkui *ui, const struct task_status *status)
{
        const struct vkui_frame *f = vkui_current_frame(ui);
        float w = fminf(f->width - vkui_dp(ui, 24), vkui_dp(ui, MAX_WIDTH));
        float x = (f->width - w) / 2, bar;
        enum page page = current; /* a tap may change it */
        struct vkui_rect area = { x, f->inset_top, w, 0 };
        struct vkui_column list;

        editor_set_device(status->original, f->dark);
        update_theme(ui, f->dark);
        bar = f->height - f->inset_bottom - action_bar_height(ui, w, status);
        area.h = bar - area.y;

        list = vkui_scroll_begin(ui, ID_PAGE + page, area, 0);
        header(ui, &list);
        if (current == page)
                list.y += page_contents(ui, x, list.y, w, status) +
                          vkui_dp(ui, 16);
        vkui_scroll_end(ui, ID_PAGE + page, &list);
        action_bar(ui, x, bar, w, status);

        if (sheet_current() != SHEET_NONE)
                sheet_draw(ui, w);
        else
                access_dialog(ui, status);
        if (status->busy)
                vkui_animate(ui);
}
