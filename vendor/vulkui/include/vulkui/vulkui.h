/* SPDX-License-Identifier: GPL-3.0-only
 *
 * VulkUI: a small immediate-mode UI library in C, drawn with Vulkan.
 *
 * Immediate mode means that there are no widget objects. For every frame the
 * program describes the whole interface again, and each widget function draws
 * it, looks at the touch and returns what happened:
 *
 *      vulkui_begin(ui, &frame);
 *      if (vulkui_button(ui, ID_SAVE, rect, "Save", VULKUI_PRIMARY, true))
 *              save();
 *      vulkui_end(ui);
 *      vulkui_present(ui);
 *
 * - Everything lives in a VulkUI; there are no global variables. Use each
 *   one from a single thread.
 * - Positions and sizes are in pixels, from the top left corner. vulkui_dp()
 *   converts from density-independent units.
 * - Texts are UTF-8. Characters outside Latin-1 are drawn as "?".
 *
 * This header needs neither Vulkan nor any system. app.h runs a program on
 * Android, Windows, Linux and macOS; vulkan.h is for who already has a window.
 */
#ifndef VULKUI_H
#define VULKUI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VULKUI_VERSION_MAJOR 0
#define VULKUI_VERSION_MINOR 1

typedef struct VulkUI VulkUI;

/* Chosen by the program, one for each widget on the screen. Lists add their
 * index to a base value. 0 means no widget. */
typedef uint32_t VulkUIID;

/* Made by vulkui_rgb(). */
typedef uint32_t VulkUIColor;

typedef struct VulkUIRect {
        float x, y, w, h;
} VulkUIRect;

/* ---- life cycle ---- */

typedef enum VulkUIFont {
        VULKUI_FONT_TITLE,
        VULKUI_FONT_HEADING,
        VULKUI_FONT_BUTTON,
        VULKUI_FONT_BODY,
        VULKUI_FONT_LABEL,
        VULKUI_FONT_COUNT
} VulkUIFont;

typedef struct VulkUIConfig {
        /* contents of a TrueType file (.ttf); copied */
        const void *font;
        size_t font_size;
        /* pixels per dp: 1 is 160 dpi. 0 means 1. */
        float density;
        /* in dp; 0 keeps the default: 30, 24, 17, 15 and 13 */
        float text_sizes[VULKUI_FONT_COUNT];
} VulkUIConfig;

/* NULL if the font is not usable or there is no memory. */
VulkUI *vulkui_create(const VulkUIConfig *);
/* also accepts NULL */
void vulkui_destroy(VulkUI *);

/* Only while detached (see vulkan.h). If it fails, the old one is kept. */
bool vulkui_set_density(VulkUI *, float density);

/* what went wrong in the last function that failed */
const char *vulkui_error(const VulkUI *);

/* ---- frames ---- */

typedef struct VulkUITouch {
        float x, y;
        bool down; /* the finger is on the screen */
        bool pressed, released; /* it just happened */
        bool cancelled; /* the system took over the gesture */
        float scroll; /* pixels, from a mouse wheel; the finger is up */
} VulkUITouch;

typedef struct VulkUIFrame {
        float width, height;
        float inset_top, inset_bottom; /* covered by system bars */
        float inset_keyboard; /* covered by the keyboard, from the bottom */
        bool dark; /* the system is using a dark theme */
        double time; /* seconds, from any monotonic clock */
        bool back; /* the back button, or Esc, was pressed */
        const VulkUITouch *touch; /* NULL: nothing new */
} VulkUIFrame;

/* Run one frame for each touch event, and one without touch after a finger was
 * lifted. Only the last one has to be presented. */
void vulkui_begin(VulkUI *, const VulkUIFrame *);
void vulkui_end(VulkUI *);

/* the one being drawn; touch is not available here */
const VulkUIFrame *vulkui_current_frame(const VulkUI *);

/* True if the back button was pressed and nobody used it yet: from now on it is
 * used. So ask only if there is something to close, from the front to the back.
 * Sheets and dialogs already do it. */
bool vulkui_back_pressed(VulkUI *);

/* Asks for another frame even if nothing is touched. */
void vulkui_animate(VulkUI *);
/* After vulkui_end(): true if the program, or a list still moving, asked. */
bool vulkui_is_animating(const VulkUI *);

/* ---- colors ---- */

VulkUIColor vulkui_rgb(uint32_t rgb); /* 0xRRGGBB */
VulkUIColor vulkui_with_alpha(VulkUIColor, float alpha);
/* t from 0 (a) to 1 (b); the result is opaque */
VulkUIColor vulkui_mix(VulkUIColor a, VulkUIColor b, float t);
/* true if black text reads better than white on it */
bool vulkui_is_light(VulkUIColor);

/* 0xRRGGBB; h, s and v go from 0 to 1. For grays h, and for black also s, are
 * left as they were. */
void vulkui_rgb_to_hsv(uint32_t rgb, float *h, float *s, float *v);
uint32_t vulkui_hsv_to_rgb(float h, float s, float v);

/* ---- theme ---- */

typedef struct VulkUITheme {
        bool dark;
        VulkUIColor background; /* the whole window */
        VulkUIColor surface; /* cards, sheets and dialogs */
        VulkUIColor control; /* buttons and keys */
        VulkUIColor text, muted, error;
        VulkUIColor accent, on_accent;
} VulkUITheme;

/* accent: 0xRRGGBB */
VulkUITheme vulkui_default_theme(bool dark, uint32_t accent);
/* from now on; may be called in the middle of a frame */
void vulkui_set_theme(VulkUI *, const VulkUITheme *);
const VulkUITheme *vulkui_theme(const VulkUI *);

/* ---- layout ---- */

float vulkui_dp(const VulkUI *, float dp);

VulkUIRect vulkui_inset(VulkUIRect, float by);
/* splits r into n equal parts, side by side, and returns part i */
VulkUIRect vulkui_split(VulkUIRect r, int i, int n, float gap);

/* Hands out rectangles from top to bottom. It is just a value: copy it or
 * change y at will. */
typedef struct VulkUIColumn {
        float x, y, w;
        float gap; /* between the rectangles */
} VulkUIColumn;

VulkUIRect vulkui_next(VulkUIColumn *, float height);

/* A rounded box around what is drawn until vulkui_card_end(). Its height is the
 * one of the previous frame, so it does not have to be known. */
VulkUIColumn vulkui_card_begin(VulkUI *, VulkUIID, VulkUIColumn *parent,
                               float gap);
void vulkui_card_end(VulkUI *, VulkUIID, VulkUIColumn *parent,
                     const VulkUIColumn *card);

/* A list that scrolls inside area. The next frames remember its position.
 *
 *      VulkUIColumn list = vulkui_scroll_begin(ui, ID_LIST, area, gap);
 *      ... vulkui_next(&list, height) ...
 *      vulkui_scroll_end(ui, ID_LIST, &list);
 */
VulkUIColumn vulkui_scroll_begin(VulkUI *, VulkUIID, VulkUIRect area,
                                 float gap);
void vulkui_scroll_end(VulkUI *, VulkUIID, const VulkUIColumn *list);
void vulkui_scroll_to(VulkUI *, VulkUIID, float offset);

/* Until the matching pop, nothing is drawn or touched outside of the rectangle
 * (nor outside of the ones already pushed). */
void vulkui_push_clip(VulkUI *, VulkUIRect);
void vulkui_pop_clip(VulkUI *);

/* ---- animations ---- */

/* Springs, with the values of Material 3 Expressive. */
typedef enum VulkUISpring {
        VULKUI_SPRING, /* passes the target a bit: for what crosses the screen */
        VULKUI_SPRING_FAST, /* passes more: for small things */
        VULKUI_SPRING_FLAT /* never passes: for colors and transparency */
} VulkUISpring;

/* A value that goes to target by itself, frame after frame. Each one is known
 * by the widget and by part, a number from 0 on for the ones of the same widget.
 * It starts at the first target:
 *
 *      size = vulkui_spring(ui, ID_HEART, 0, liked ? 32 : 24, VULKUI_SPRING_FAST);
 */
float vulkui_spring(VulkUI *, VulkUIID, int part, float target, VulkUISpring);
/* the same, but it starts moving, from another value */
float vulkui_spring_from(VulkUI *, VulkUIID, int part, float from, float target,
                         VulkUISpring);

/* On by default. For who asked the system for less movement. */
void vulkui_set_animations(VulkUI *, bool on);

/* ---- sheets and dialogs ---- */

typedef enum VulkUIModal {
        VULKUI_SHEET, /* comes from the bottom of the screen */
        VULKUI_DIALOG /* in the center */
} VulkUIModal;

/* Something that has to be answered before going on. Draw it after the rest of
 * the frame, one at a time: while it is there, what is behind does not react.
 *
 * height is the one of the contents, and content receives where to put them.
 * Returns false when there was a tap outside or the back button: then stop showing it, and do not
 * call vulkui_modal_end(). */
bool vulkui_modal_begin(VulkUI *, VulkUIID, VulkUIModal, float max_width,
                        float height, VulkUIRect *content);
void vulkui_modal_end(VulkUI *);

/* ---- widgets ---- */

#define VULKUI_BUTTON_HEIGHT 52 /* dp, a good one */

typedef enum VulkUIButtonKind {
        VULKUI_NORMAL,
        VULKUI_PRIMARY,
        VULKUI_DANGER
} VulkUIButtonKind;

/* true when clicked */
bool vulkui_button(VulkUI *, VulkUIID, VulkUIRect, const char *label,
                   VulkUIButtonKind, bool enabled);

/* A few options side by side. Takes n ids, from the first one on. Returns the
 * selected option, which is another one if it was clicked. */
int vulkui_segmented(VulkUI *, VulkUIID first, VulkUIRect,
                     const char *const *labels, int n, int selected);

/* One option of a list where only one can be selected, with a description that
 * may be NULL. True when clicked. */
bool vulkui_option(VulkUI *, VulkUIID, VulkUIRect, const char *title,
                   const char *description, bool selected, bool enabled);
float vulkui_option_height(VulkUI *, float width, const char *description);

/* true when it changed */
bool vulkui_switch(VulkUI *, VulkUIID, VulkUIRect, const char *label, bool *on);
/* value goes from 0 to 1; true while it changes */
bool vulkui_slider(VulkUI *, VulkUIID, VulkUIRect, float *value);

#define VULKUI_COLOR_PICKER_HEIGHT 272 /* dp */

typedef struct VulkUIColorPicker {
        float h, s, v;
        uint32_t color; /* 0xRRGGBB */
        char hex[12]; /* being typed */
} VulkUIColorPicker;

/* Call before the first vulkui_color_picker(), or to change its color. */
void vulkui_color_picker_set(VulkUIColorPicker *, uint32_t rgb);
/* Takes 3 ids. True when the color changed. */
bool vulkui_color_picker(VulkUI *, VulkUIID first, VulkUIRect,
                         VulkUIColorPicker *);

/* ---- typing ---- */

#define VULKUI_TEXT_FIELD_HEIGHT 56 /* dp, a good one */
#define VULKUI_TEXT_MAX 1024 /* bytes; the end of longer texts is lost */

/* which keyboard to ask for */
typedef enum VulkUIInput {
        VULKUI_INPUT_TEXT,
        VULKUI_INPUT_CODE /* no suggestions nor corrections */
} VulkUIInput;

/* All of it is optional. */
typedef struct VulkUITextField {
        const char *label; /* goes to the top when there is a text */
        const char *hint; /* shown while there is no text */
        VulkUIInput input;
        bool error; /* what is there is not valid */
} VulkUITextField;

/* A line of text. A tap on it opens the keyboard of the system. The text is
 * changed in place; size is the one of the buffer, in bytes. True when it
 * changed. The last parameter may be NULL.
 *
 *      vulkui_text_field(ui, ID_NAME, r, name, sizeof name,
 *                        &(VulkUITextField){ .label = "Name" });
 */
bool vulkui_text_field(VulkUI *, VulkUIID, VulkUIRect, char *text, size_t size,
                       const VulkUITextField *);

/* Starts typing in a field, as if it was tapped. 0 closes the keyboard. */
void vulkui_focus(VulkUI *, VulkUIID);

/* ---- text ---- */

float vulkui_text_size(const VulkUI *, VulkUIFont);
float vulkui_text_width(const VulkUI *, VulkUIFont, const char *);

/* y is the baseline */
void vulkui_text(VulkUI *, VulkUIFont, float x, float y, VulkUIColor,
                 const char *, bool bold);
/* ends in "..." if it does not fit */
void vulkui_text_fit(VulkUI *, VulkUIFont, float x, float y, float max_width,
                     VulkUIColor, const char *, bool bold);
void vulkui_text_center(VulkUI *, VulkUIFont, VulkUIRect, VulkUIColor,
                        const char *, bool bold);

/* Breaks the text into lines. y is the top; returns the height. */
float vulkui_paragraph(VulkUI *, VulkUIFont, float x, float y, float width,
                       VulkUIColor, const char *);
float vulkui_paragraph_height(const VulkUI *, VulkUIFont, float width,
                              const char *);

/* ---- shapes ---- */

void vulkui_draw_rect(VulkUI *, VulkUIRect, float radius, VulkUIColor);
void vulkui_draw_outline(VulkUI *, VulkUIRect, float radius, float thickness,
                         VulkUIColor);
void vulkui_draw_circle(VulkUI *, float x, float y, float radius, VulkUIColor);
void vulkui_draw_ring(VulkUI *, float x, float y, float radius, float thickness,
                      VulkUIColor);
/* the part of a circle inside a rectangle, which is relative to its center */
void vulkui_draw_circle_part(VulkUI *, float x, float y, float radius,
                             VulkUIRect part, VulkUIColor);
/* all colors with a certain hue, and all hues */
void vulkui_draw_shades(VulkUI *, VulkUIRect, float radius, float hue);
void vulkui_draw_hues(VulkUI *, VulkUIRect, float radius);

/* ---- to make new widgets ---- */

/* true when the finger is lifted over the widget it pressed */
bool vulkui_clicked(VulkUI *, VulkUIID, VulkUIRect);
/* True while the finger moves something, even if it leaves the rectangle; tx
 * and ty are the position inside of it, from 0 to 1. */
bool vulkui_dragged(VulkUI *, VulkUIID, VulkUIRect, float *tx, float *ty);
/* the finger is holding this widget */
bool vulkui_is_held(const VulkUI *, VulkUIID);

/* ---- to connect a keyboard (app.h already does it) ---- */

typedef struct VulkUIEditing {
        VulkUIID id;
        const char *text;
        size_t cursor; /* bytes before it */
        size_t max_length; /* bytes */
        VulkUIInput kind;
        /* changes when text or cursor were changed by something other than the
         * functions below */
        uint32_t revision;
} VulkUIEditing;

/* After vulkui_end(): false if the keyboard should not be on the screen. */
bool vulkui_editing(const VulkUI *, VulkUIEditing *);

typedef enum VulkUIKey {
        VULKUI_KEY_BACKSPACE,
        VULKUI_KEY_DELETE,
        VULKUI_KEY_LEFT,
        VULKUI_KEY_RIGHT,
        VULKUI_KEY_HOME,
        VULKUI_KEY_END,
        VULKUI_KEY_ENTER
} VulkUIKey;

/* What was typed. Call before vulkui_begin(), and run a frame after each one. */
void vulkui_edit_set(VulkUI *, const char *text, size_t cursor); /* all of it */
void vulkui_edit_insert(VulkUI *, const char *text); /* at the cursor */
void vulkui_edit_key(VulkUI *, VulkUIKey);

/* After vulkui_end(): the back button was pressed and there was nothing to
 * close. */
bool vulkui_back_is_unused(const VulkUI *);

/* ---- for automated tests ---- */

/* Looks for a text in the last frame. Finds the topmost one, wherever it is, and
 * gives a point to touch. */
bool vulkui_find_text(VulkUI *, const char *, float *x, float *y);

#ifdef __cplusplus
}
#endif

#endif
