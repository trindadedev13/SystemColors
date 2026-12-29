/* Every widget of VkUi, in one screen that scrolls. */
#include "gallery.h"

#include <stdio.h>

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
        /* these take more than one */
        ID_BUTTON = 100,
        ID_TAB = 200,
        ID_OPTION = 300,
        ID_PICKER = 400,
        ID_KEYBOARD = 500
};

static enum { NOTHING, DIALOG, SHEET } showing;
static int tab, option;
static bool dark = true, follow_system = true;
static float value = 0.4f;
static struct vkui_color_picker picker;
static char name[32] = "VkUi";

static void title(struct vkui *ui, struct vkui_column *c, const char *text)
{
        struct vkui_rect r = vkui_next(c, vkui_dp(ui, 20));

        vkui_text(ui, VKUI_FONT_BUTTON, r.x, r.y + vkui_dp(ui, 15),
                  vkui_theme(ui)->text, text, true);
}

static void buttons(struct vkui *ui, struct vkui_column *list)
{
        struct vkui_column c =
                vkui_card_begin(ui, ID_BUTTONS, list, vkui_dp(ui, 10));
        float gap = vkui_dp(ui, 10);
        struct vkui_rect row;

        title(ui, &c, "Buttons");
        row = vkui_next(&c, vkui_dp(ui, VKUI_BUTTON_HEIGHT));
        if (vkui_button(ui, ID_BUTTON, vkui_split(row, 0, 2, gap), "Dialog",
                        VKUI_PRIMARY, true))
                showing = DIALOG;
        if (vkui_button(ui, ID_BUTTON + 1, vkui_split(row, 1, 2, gap), "Sheet",
                        VKUI_NORMAL, true))
                showing = SHEET;
        row = vkui_next(&c, vkui_dp(ui, VKUI_BUTTON_HEIGHT));
        vkui_button(ui, ID_BUTTON + 2, vkui_split(row, 0, 2, gap), "Danger",
                    VKUI_DANGER, true);
        vkui_button(ui, ID_BUTTON + 3, vkui_split(row, 1, 2, gap), "Disabled",
                    VKUI_NORMAL, false);
        vkui_card_end(ui, ID_BUTTONS, list, &c);
}

static void choices(struct vkui *ui, struct vkui_column *list)
{
        static const char *const tabs[] = { "One", "Two", "Three" };
        static const char *const about[] = {
                "The description can take as many lines as it needs, and the "
                "card grows with it.",
                NULL
        };
        struct vkui_column c =
                vkui_card_begin(ui, ID_CHOICES, list, vkui_dp(ui, 10));
        int i;

        title(ui, &c, "Choices");
        tab = vkui_segmented(ui, ID_TAB, vkui_next(&c, vkui_dp(ui, 40)), tabs,
                             3, tab);
        for (i = 0; i < 2; ++i) {
                float h = vkui_option_height(ui, c.w, about[i]);

                if (vkui_option(ui, ID_OPTION + (vkui_id)i, vkui_next(&c, h),
                                i == 0 ? "Option with a description" :
                                         "Short option",
                                about[i], option == i, true))
                        option = i;
        }
        vkui_card_end(ui, ID_CHOICES, list, &c);
}

static void values(struct vkui *ui, struct vkui_column *list)
{
        struct vkui_column c =
                vkui_card_begin(ui, ID_VALUES, list, vkui_dp(ui, 10));
        char text[32];

        snprintf(text, sizeof text, "Slider: %d%%", (int)(value * 100 + 0.5f));
        title(ui, &c, text);
        vkui_slider(ui, ID_SLIDER, vkui_next(&c, vkui_dp(ui, 32)), &value);
        if (vkui_switch(ui, ID_DARK, vkui_next(&c, vkui_dp(ui, 36)),
                        "Dark theme", &dark))
                follow_system = false;
        vkui_card_end(ui, ID_VALUES, list, &c);
}

static void dialog(struct vkui *ui)
{
        static const char text[] = "Everything behind a dialog stops reacting "
                                   "until it is closed. A tap outside also "
                                   "closes it.";
        float width = vkui_dp(ui, 400), inner;
        struct vkui_rect r, button;

        inner = vkui_current_frame(ui)->width - vkui_dp(ui, 96);
        if (inner > width - vkui_dp(ui, 48))
                inner = width - vkui_dp(ui, 48);
        if (!vkui_modal_begin(ui, ID_MODAL, VKUI_DIALOG, width,
                              vkui_paragraph_height(ui, VKUI_FONT_BODY, inner,
                                                    text) +
                                      vkui_dp(ui, 34 + 20 + VKUI_BUTTON_HEIGHT),
                              &r)) {
                showing = NOTHING;
                return;
        }
        vkui_text(ui, VKUI_FONT_HEADING, r.x, r.y + vkui_dp(ui, 22),
                  vkui_theme(ui)->text, "Dialog", true);
        vkui_paragraph(ui, VKUI_FONT_BODY, r.x, r.y + vkui_dp(ui, 34), r.w,
                       vkui_theme(ui)->muted, text);
        button = r;
        button.h = vkui_dp(ui, VKUI_BUTTON_HEIGHT);
        button.y = r.y + r.h - button.h;
        if (vkui_button(ui, ID_CLOSE, button, "Close", VKUI_PRIMARY, true))
                showing = NOTHING;
        vkui_modal_end(ui);
}

static void sheet(struct vkui *ui)
{
        float field = vkui_dp(ui, 52), gap = vkui_dp(ui, 12);
        struct vkui_column c;
        struct vkui_rect r;

        if (!vkui_modal_begin(ui, ID_MODAL, VKUI_SHEET, vkui_dp(ui, 520),
                              field + gap + vkui_keyboard_height(ui), &r)) {
                showing = NOTHING;
                return;
        }
        c = (struct vkui_column){ r.x, r.y, r.w, gap };
        vkui_text_field(ui, vkui_next(&c, field), name);
        vkui_keyboard(ui, ID_KEYBOARD, vkui_next(&c, vkui_keyboard_height(ui)),
                      name, sizeof name, "Space", "Erase");
        vkui_modal_end(ui);
}

void gallery_frame(struct vkui *ui, void *user)
{
        const struct vkui_frame *f = vkui_current_frame(ui);
        float w = f->width - vkui_dp(ui, 24), top = f->inset_top;
        struct vkui_theme theme;
        struct vkui_column list, card;
        struct vkui_rect area, r;

        (void)user;
        if (follow_system)
                dark = f->dark;
        if (picker.color == 0)
                vkui_color_picker_set(&picker, 0x7C5CFF);
        theme = vkui_default_theme(dark, picker.color);
        vkui_set_theme(ui, &theme);

        if (w > vkui_dp(ui, 520))
                w = vkui_dp(ui, 520);
        area = (struct vkui_rect){ (f->width - w) / 2, top, w,
                                   f->height - top - f->inset_bottom };
        list = vkui_scroll_begin(ui, ID_LIST, area, vkui_dp(ui, 12));

        r = vkui_next(&list, vkui_dp(ui, 60));
        vkui_text(ui, VKUI_FONT_TITLE, r.x + vkui_dp(ui, 8),
                  r.y + vkui_dp(ui, 44), theme.text, name, true);
        buttons(ui, &list);
        choices(ui, &list);
        values(ui, &list);
        card = vkui_card_begin(ui, ID_COLOR, &list, vkui_dp(ui, 10));
        vkui_color_picker(ui, ID_PICKER,
                          vkui_next(&card,
                                    vkui_dp(ui, VKUI_COLOR_PICKER_HEIGHT)),
                          &picker, "Accent");
        vkui_card_end(ui, ID_COLOR, &list, &card);
        vkui_scroll_end(ui, ID_LIST, &list);

        if (showing == DIALOG)
                dialog(ui);
        else if (showing == SHEET)
                sheet(ui);
}

bool gallery_back(void *user)
{
        bool open = showing != NOTHING;

        (void)user;
        showing = NOTHING;
        return open;
}
