/* SPDX-License-Identifier: GPL-3.0-only */
/* Every widget of VulkUI, in one screen that scrolls. */
#include "gallery.h"

#include <stdio.h>
#include <string.h>

enum {
        ID_LIST = 1,
        ID_BUTTONS,
        ID_CHOICES,
        ID_VALUES,
        ID_COLOR,
        ID_MODAL,
        ID_CLOSE,
        ID_DARK,
        ID_SLIDER,
        ID_TYPING,
        ID_NAME,
        ID_EMAIL,
        ID_SHEET_NAME,
        /* these take more than one */
        ID_BUTTON = 100,
        ID_TAB = 200,
        ID_OPTION = 300,
        ID_PICKER = 400
};

static void title(VulkUI *ui, VulkUIColumn *c, const char *text)
{
        VulkUIRect r = vulkui_next(c, vulkui_dp(ui, 20));

        vulkui_text(ui, VULKUI_FONT_BUTTON, r.x, r.y + vulkui_dp(ui, 15),
                    vulkui_theme(ui)->text, text, true);
}

static void buttons(Gallery *g, VulkUI *ui, VulkUIColumn *list)
{
        VulkUIColumn c =
                vulkui_card_begin(ui, ID_BUTTONS, list, vulkui_dp(ui, 10));
        float gap = vulkui_dp(ui, 10);
        VulkUIRect row;

        title(ui, &c, "Buttons");
        row = vulkui_next(&c, vulkui_dp(ui, VULKUI_BUTTON_HEIGHT));
        if (vulkui_button(ui, ID_BUTTON, vulkui_split(row, 0, 2, gap), "Dialog",
                          VULKUI_PRIMARY, true))
                g->showing = DIALOG;
        if (vulkui_button(ui, ID_BUTTON + 1, vulkui_split(row, 1, 2, gap),
                          "Sheet", VULKUI_NORMAL, true))
                g->showing = SHEET;
        row = vulkui_next(&c, vulkui_dp(ui, VULKUI_BUTTON_HEIGHT));
        vulkui_button(ui, ID_BUTTON + 2, vulkui_split(row, 0, 2, gap), "Danger",
                      VULKUI_DANGER, true);
        vulkui_button(ui, ID_BUTTON + 3, vulkui_split(row, 1, 2, gap),
                      "Disabled", VULKUI_NORMAL, false);
        vulkui_card_end(ui, ID_BUTTONS, list, &c);
}

static void choices(Gallery *g, VulkUI *ui, VulkUIColumn *list)
{
        static const char *const tabs[] = { "One", "Two", "Three" };
        static const char *const about[] = {
                "The description can take as many lines as it needs, and the "
                "card grows with it.",
                NULL
        };
        VulkUIColumn c =
                vulkui_card_begin(ui, ID_CHOICES, list, vulkui_dp(ui, 10));
        int i;

        title(ui, &c, "Choices");
        g->tab = vulkui_segmented(ui, ID_TAB,
                                  vulkui_next(&c, vulkui_dp(ui, 40)), tabs, 3,
                                  g->tab);
        for (i = 0; i < 2; ++i) {
                float h = vulkui_option_height(ui, c.w, about[i]);

                if (vulkui_option(ui, ID_OPTION + (VulkUIID)i,
                                  vulkui_next(&c, h),
                                  i == 0 ? "Option with a description" :
                                           "Short option",
                                  about[i], g->option == i, true))
                        g->option = i;
        }
        vulkui_card_end(ui, ID_CHOICES, list, &c);
}

static void values(Gallery *g, VulkUI *ui, VulkUIColumn *list)
{
        VulkUIColumn c =
                vulkui_card_begin(ui, ID_VALUES, list, vulkui_dp(ui, 10));
        char text[32];

        snprintf(text, sizeof text, "Slider: %d%%",
                 (int)(g->volume * 100 + 0.5f));
        title(ui, &c, text);
        vulkui_slider(ui, ID_SLIDER, vulkui_next(&c, vulkui_dp(ui, 32)),
                      &g->volume);
        if (vulkui_switch(ui, ID_DARK, vulkui_next(&c, vulkui_dp(ui, 36)),
                          "Dark theme", &g->dark))
                g->follow_system = false;
        vulkui_card_end(ui, ID_VALUES, list, &c);
}

static void dialog(Gallery *g, VulkUI *ui)
{
        static const char text[] = "Everything behind a dialog stops reacting "
                                   "until it is closed. A tap outside also "
                                   "closes it.";
        float width = vulkui_dp(ui, 400), inner;
        VulkUIRect r, button;

        inner = vulkui_current_frame(ui)->width - vulkui_dp(ui, 96);
        if (inner > width - vulkui_dp(ui, 48))
                inner = width - vulkui_dp(ui, 48);
        if (!vulkui_modal_begin(
                    ui, ID_MODAL, VULKUI_DIALOG, width,
                    vulkui_paragraph_height(ui, VULKUI_FONT_BODY, inner, text) +
                            vulkui_dp(ui, 34 + 20 + VULKUI_BUTTON_HEIGHT),
                    &r)) {
                g->showing = NOTHING;
                return;
        }
        vulkui_text(ui, VULKUI_FONT_HEADING, r.x, r.y + vulkui_dp(ui, 22),
                    vulkui_theme(ui)->text, "Dialog", true);
        vulkui_paragraph(ui, VULKUI_FONT_BODY, r.x, r.y + vulkui_dp(ui, 34),
                         r.w, vulkui_theme(ui)->muted, text);
        button = r;
        button.h = vulkui_dp(ui, VULKUI_BUTTON_HEIGHT);
        button.y = r.y + r.h - button.h;
        if (vulkui_button(ui, ID_CLOSE, button, "Close", VULKUI_PRIMARY, true))
                g->showing = NOTHING;
        vulkui_modal_end(ui);
}

static void typing(Gallery *g, VulkUI *ui, VulkUIColumn *list)
{
        VulkUIColumn c =
                vulkui_card_begin(ui, ID_TYPING, list, vulkui_dp(ui, 10));
        float h = vulkui_dp(ui, VULKUI_TEXT_FIELD_HEIGHT);

        title(ui, &c, "Text fields");
        vulkui_text_field(ui, ID_NAME, vulkui_next(&c, h), g->name,
                          sizeof g->name,
                          &(VulkUITextField){ .label = "Name" });
        vulkui_text_field(
                ui, ID_EMAIL, vulkui_next(&c, h), g->email, sizeof g->email,
                &(VulkUITextField){ .label = "Email",
                                    .hint = "someone@example.com",
                                    .input = VULKUI_INPUT_CODE,
                                    .error = g->email[0] != '\0' &&
                                             !strchr(g->email, '@') });
        vulkui_card_end(ui, ID_TYPING, list, &c);
}

static void sheet(Gallery *g, VulkUI *ui)
{
        float field = vulkui_dp(ui, VULKUI_TEXT_FIELD_HEIGHT);
        float button = vulkui_dp(ui, VULKUI_BUTTON_HEIGHT);
        VulkUIColumn c;
        VulkUIRect r;

        if (!vulkui_modal_begin(ui, ID_MODAL, VULKUI_SHEET, vulkui_dp(ui, 520),
                                field + vulkui_dp(ui, 12) + button, &r)) {
                g->showing = NOTHING;
                return;
        }
        c = (VulkUIColumn){ r.x, r.y, r.w, vulkui_dp(ui, 12) };
        vulkui_text_field(ui, ID_SHEET_NAME, vulkui_next(&c, field), g->name,
                          sizeof g->name,
                          &(VulkUITextField){ .label = "Name" });
        if (vulkui_button(ui, ID_CLOSE, vulkui_next(&c, button), "Done",
                          VULKUI_PRIMARY, true))
                g->showing = NOTHING;
        vulkui_modal_end(ui);
}

void gallery_draw(Gallery *g, VulkUI *ui)
{
        const VulkUIFrame *f = vulkui_current_frame(ui);
        float w = f->width - vulkui_dp(ui, 24), top = f->inset_top;
        /* the list ends where the keyboard starts */
        float bottom = f->inset_keyboard > f->inset_bottom ? f->inset_keyboard :
                                                             f->inset_bottom;
        VulkUITheme theme;
        VulkUIColumn list, card;
        VulkUIRect area, r;

        if (g->follow_system)
                g->dark = f->dark;
        if (g->picker.color == 0)
                vulkui_color_picker_set(&g->picker, 0x7C5CFF);
        theme = vulkui_default_theme(g->dark, g->picker.color);
        vulkui_set_theme(ui, &theme);

        if (w > vulkui_dp(ui, 520))
                w = vulkui_dp(ui, 520);
        area = (VulkUIRect){ (f->width - w) / 2, top, w,
                             f->height - top - bottom };
        list = vulkui_scroll_begin(ui, ID_LIST, area, vulkui_dp(ui, 12));

        r = vulkui_next(&list, vulkui_dp(ui, 60));
        vulkui_text_fit(ui, VULKUI_FONT_TITLE, r.x + vulkui_dp(ui, 8),
                        r.y + vulkui_dp(ui, 44), r.w, theme.text,
                        g->name[0] ? g->name : "VulkUI", true);
        buttons(g, ui, &list);
        choices(g, ui, &list);
        values(g, ui, &list);
        typing(g, ui, &list);
        card = vulkui_card_begin(ui, ID_COLOR, &list, vulkui_dp(ui, 10));
        vulkui_color_picker(
                ui, ID_PICKER,
                vulkui_next(&card, vulkui_dp(ui, VULKUI_COLOR_PICKER_HEIGHT)),
                &g->picker);
        vulkui_card_end(ui, ID_COLOR, &list, &card);
        vulkui_scroll_end(ui, ID_LIST, &list);

        if (g->showing == DIALOG)
                dialog(g, ui);
        else if (g->showing == SHEET)
                sheet(g, ui);
}
