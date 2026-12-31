/* SPDX-License-Identifier: GPL-3.0-only */
/* Puts the pieces together: header, current page, action bar, sheet and
 * dialogs. */
#include "ui/ui.h"

#include <math.h>
#include <vulkui/adaptive.h>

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

/* The colors of the apps of One UI: cards over a black or gray background. */
static VulkUITheme one_ui_theme(bool dark, uint32_t accent)
{
        VulkUITheme t = vulkui_default_theme(dark, accent);
        VulkUIColor card = vulkui_rgb(dark ? 0x17171A : 0xFFFFFF);
        VulkUIColor control = vulkui_rgb(dark ? 0x2A2A2F : 0xE9E9EE);
        VulkUIColor text = vulkui_rgb(dark ? 0xF5F5F7 : 0x111114);

        t.background = t.surface = vulkui_rgb(dark ? 0x000000 : 0xF1F1F4);
        t.on_background = t.on_surface = text;
        t.on_surface_variant = vulkui_rgb(dark ? 0xA3A3AA : 0x63636B);
        t.surface_container_low = t.surface_container = card;
        t.surface_container_high = card;
        t.surface_container_highest = control;
        t.error = vulkui_rgb(dark ? 0xFF8A80 : 0xC62828);
        /* what is selected has the accent as it is, and the buttons that do
         * not matter so much are gray */
        t.primary = t.secondary = vulkui_rgb(accent);
        t.on_primary =
                vulkui_rgb(vulkui_is_light(t.primary) ? 0x111114 : 0xFFFFFF);
        t.on_secondary = t.on_primary;
        t.secondary_container = t.error_container = control;
        t.on_secondary_container = text;
        t.on_error_container = t.error;
        return t;
}

/* The accent comes from the palette being edited, so the app itself is a
 * preview of it. */
static void update_theme(VulkUI *ui, bool dark)
{
        const int32_t *colors = editor_theme()->colors;
        uint32_t accent = (uint32_t)colors[dark ? ACCENT_DARK : ACCENT_LIGHT];
        VulkUITheme theme = one_ui_theme(dark, accent & 0xffffff);

        vulkui_set_theme(ui, &theme);
}

static void open_page(enum page page)
{
        if (page != current)
                themes_page_reset();
        current = page;
}

/* three sliders */
static void settings_button(VulkUI *ui, VulkUIRect r)
{
        static const float knobs[3] = { 0.7f, 0.3f, 0.6f };
        const VulkUITheme *t = vulkui_theme(ui);
        bool open = current == PAGE_SETTINGS;
        uint32_t back = open ? t->primary : t->surface_container_highest;
        uint32_t front = open ? t->on_primary : t->on_surface;
        VulkUIRect line = { r.x + vulkui_dp(ui, 11), 0, vulkui_dp(ui, 18),
                            vulkui_dp(ui, 2) };
        int i;

        if (vulkui_clicked(ui, ID_SETTINGS, r))
                open_page(open ? PAGE_EDITOR : PAGE_SETTINGS);
        if (vulkui_is_held(ui, ID_SETTINGS))
                back = vulkui_mix(back, front, 0.15f);
        vulkui_draw_rect(ui, r, r.h / 2, back);
        for (i = 0; i < 3; ++i) {
                float x = line.x + line.w * knobs[i];

                line.y = r.y + vulkui_dp(ui, 13 + 6 * (float)i);
                vulkui_draw_rect(ui, line, line.h / 2, front);
                vulkui_draw_circle(ui, x, line.y + line.h / 2,
                                   vulkui_dp(ui, 3.5f), back);
                vulkui_draw_circle(ui, x, line.y + line.h / 2,
                                   vulkui_dp(ui, 2.5f), front);
        }
}

static float tabs_height(VulkUI *ui)
{
        const M3Item item = { .label = "" };

        return m3_tabs_height(ui, &item, 1, NULL);
}

/* how much of the title a page hides by scrolling */
static float hidden_by(VulkUI *ui, int page)
{
        return fminf(floorf(vulkui_scroll_offset(ui, ID_PAGE + (VulkUIID)page,
                                                 NULL)),
                     vulkui_dp(ui, TITLE_HEIGHT));
}

/* Over the pages: the title leaves with the list, and the tabs stay. While a
 * finger goes from one page to another it is between what each one hides. */
static void header(VulkUI *ui, VulkUIRect area, float x, float w)
{
        const M3Item items[TAB_COUNT] = {
                { .label = strings_get(R_string_tab_editor) },
                { .label = strings_get(R_string_tab_styles) },
                { .label = strings_get(R_string_tab_themes) }
        };
        const float position = vulkui_pager_position(ui, ID_PAGER);
        const bool paged = current != PAGE_SETTINGS;
        const M3Tabs o = { .position = paged ? &position : NULL };
        VulkUIColumn c = { x, area.y, w, 0 };
        VulkUIRect back = area, title, tabs, icon;
        int clicked;

        if (paged) {
                int left = (int)position;
                float from = hidden_by(ui, left);
                float to = left + 1 < TAB_COUNT ? hidden_by(ui, left + 1) :
                                                  from;

                c.y -= roundf(from + (to - from) * (position - (float)left));
        } else {
                c.y -= hidden_by(ui, PAGE_SETTINGS);
        }
        title = vulkui_next(&c, vulkui_dp(ui, TITLE_HEIGHT));
        tabs = vulkui_next(&c, tabs_height(ui));
        icon = (VulkUIRect){ title.x + title.w - vulkui_dp(ui, 40),
                             title.y + vulkui_dp(ui, 18), vulkui_dp(ui, 40),
                             vulkui_dp(ui, 40) };
        back.h = c.y - back.y;

        vulkui_push_clip(ui, back);
        vulkui_draw_rect(ui, back, 0, vulkui_theme(ui)->background);
        vulkui_text_fit(ui, VULKUI_FONT_TITLE, title.x + vulkui_dp(ui, 8),
                        title.y + vulkui_dp(ui, 48),
                        title.w - vulkui_dp(ui, 60),
                        vulkui_theme(ui)->on_surface,
                        strings_get(R_string_app_name), true);
        settings_button(ui, icon);
        clicked = m3_tabs(ui, ID_TAB, tabs, items, TAB_COUNT, (int)current, &o);
        if (clicked >= 0)
                open_page((enum page)clicked);
        vulkui_pop_clip(ui);
}

/* A page and its scrolling. Returns the page to show from now on. */
static enum page draw_page(VulkUI *ui, enum page page, VulkUIRect area, float w,
                           const struct task_status *status)
{
        VulkUIRect inner = { area.x + (area.w - w) / 2, area.y, w, area.h };
        VulkUIColumn list = vulkui_scroll_begin(ui, ID_PAGE + page, inner, 0);
        bool opened = false;

        /* the header goes over this */
        list.y += vulkui_dp(ui, TITLE_HEIGHT) + tabs_height(ui) +
                  vulkui_dp(ui, 14);
        switch (page) {
        case PAGE_STYLES:
                list.y += styles_page(ui, list.x, list.y, w, status);
                break;
        case PAGE_THEMES:
                list.y += themes_page(ui, list.x, list.y, w, &opened);
                break;
        case PAGE_SETTINGS:
                list.y += settings_page(ui, list.x, list.y, w, status);
                break;
        default:
                list.y += editor_page(ui, list.x, list.y, w, status);
        }
        list.y += vulkui_dp(ui, 16);
        vulkui_scroll_end(ui, ID_PAGE + page, &list);
        if (!opened)
                return page;
        vulkui_scroll_to(ui, ID_PAGE + PAGE_EDITOR, 0);
        return PAGE_EDITOR;
}

static void pages(VulkUI *ui, VulkUIRect area, float w,
                  const struct task_status *status)
{
        int tab = (int)current;
        VulkUIPages p;

        if (current == PAGE_SETTINGS) {
                draw_page(ui, current, area, w, status);
                return;
        }
        p = vulkui_pager(ui, ID_PAGER, area, TAB_COUNT, &tab);
        while (vulkui_next_page(ui, &p)) {
                enum page page = (enum page)p.i;
                enum page next = draw_page(ui, page, p.area, w, status);

                if (next != page)
                        tab = (int)next;
        }
        open_page((enum page)tab);
}

void ui_frame(VulkUI *ui, const struct task_status *status)
{
        const VulkUIFrame *f = vulkui_current_frame(ui);
        float w = fminf(f->width - vulkui_dp(ui, 24), vulkui_dp(ui, MAX_WIDTH));
        float x = (f->width - w) / 2, bar, bottom;
        VulkUIRect area = { 0, f->inset_top, f->width, 0 }, below;

        editor_set_device(status->original, f->dark);
        update_theme(ui, f->dark);
        bar = f->height - f->inset_bottom - action_bar_height(ui, w, status);
        /* the keyboard goes over the bar */
        bottom = fminf(bar, f->height - f->inset_keyboard);
        area.h = bottom - area.y;

        /* what goes behind the tabs can't be touched */
        below = area;
        below.y += tabs_height(ui);
        below.h -= tabs_height(ui);
        vulkui_push_clip(ui, below);
        pages(ui, area, w, status);
        vulkui_pop_clip(ui);
        header(ui, area, x, w);
        action_bar(ui, x, bar, w, status);

        if (sheet_current() != SHEET_NONE)
                sheet_draw(ui, w);
        else if (!save_dialog(ui))
                access_dialog(ui, status);
        /* the sheet and the dialogs go first */
        if (current != PAGE_EDITOR && vulkui_back_pressed(ui))
                open_page(PAGE_EDITOR);
        if (status->busy)
                vulkui_animate(ui);
}
