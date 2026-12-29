/* VkUi: a small immediate-mode UI library in C, drawn with Vulkan.
 *
 * Immediate mode means that there are no widget objects. For every frame the
 * program describes the whole interface again, and each widget function draws
 * it, looks at the touch and returns what happened:
 *
 *      vkui_begin(ui, &frame);
 *      if (vkui_button(ui, ID_SAVE, rect, "Save", VKUI_PRIMARY, true))
 *              save();
 *      vkui_end(ui);
 *      vkui_present(ui);
 *
 * - Everything lives in a struct vkui; there are no global variables. Use each
 *   one from a single thread.
 * - Positions and sizes are in pixels, from the top left corner. vkui_dp()
 *   converts from density-independent units.
 * - Texts are UTF-8. Characters outside Latin-1 are drawn as "?".
 *
 * This header needs neither Vulkan nor Android. vulkan.h says how to connect a
 * struct vkui to a surface, and android.h does all of it for a NativeActivity.
 */
#ifndef VKUI_H
#define VKUI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VKUI_VERSION_MAJOR 0
#define VKUI_VERSION_MINOR 1

struct vkui;

/* Chosen by the program, one for each widget on the screen. Lists add their
 * index to a base value. 0 means no widget. */
typedef uint32_t vkui_id;

/* Made by vkui_rgb(). */
typedef uint32_t vkui_color;

struct vkui_rect {
        float x, y, w, h;
};

/* ---- life cycle ---- */

enum vkui_font {
        VKUI_FONT_TITLE,
        VKUI_FONT_HEADING,
        VKUI_FONT_BUTTON,
        VKUI_FONT_BODY,
        VKUI_FONT_LABEL,
        VKUI_FONT_COUNT
};

struct vkui_config {
        /* contents of a TrueType file (.ttf); copied */
        const void *font;
        size_t font_size;
        /* pixels per dp: 1 is 160 dpi. 0 means 1. */
        float density;
        /* in dp; 0 keeps the default: 30, 24, 17, 15 and 13 */
        float text_sizes[VKUI_FONT_COUNT];
};

/* NULL if the font is not usable or there is no memory. */
struct vkui *vkui_create(const struct vkui_config *);
/* also accepts NULL */
void vkui_destroy(struct vkui *);

/* Only while detached (see vulkan.h). If it fails, the old one is kept. */
bool vkui_set_density(struct vkui *, float density);

/* what went wrong in the last function that failed */
const char *vkui_error(const struct vkui *);

/* ---- frames ---- */

struct vkui_touch {
        float x, y;
        bool down; /* the finger is on the screen */
        bool pressed, released; /* it just happened */
        bool cancelled; /* the system took over the gesture */
};

struct vkui_frame {
        float width, height;
        float inset_top, inset_bottom; /* covered by system bars */
        bool dark; /* the system is using a dark theme */
        double time; /* seconds, from any monotonic clock */
        const struct vkui_touch *touch; /* NULL: nothing new */
};

/* Run one frame for each touch event, and one without touch after a finger was
 * lifted. Only the last one has to be presented. */
void vkui_begin(struct vkui *, const struct vkui_frame *);
void vkui_end(struct vkui *);

/* the one being drawn; touch is not available here */
const struct vkui_frame *vkui_current_frame(const struct vkui *);

/* Asks for another frame even if nothing is touched. */
void vkui_animate(struct vkui *);
/* After vkui_end(): true if the program, or a list still moving, asked. */
bool vkui_is_animating(const struct vkui *);

/* ---- colors ---- */

vkui_color vkui_rgb(uint32_t rgb); /* 0xRRGGBB */
vkui_color vkui_with_alpha(vkui_color, float alpha);
/* t from 0 (a) to 1 (b); the result is opaque */
vkui_color vkui_mix(vkui_color a, vkui_color b, float t);
/* true if black text reads better than white on it */
bool vkui_is_light(vkui_color);

/* 0xRRGGBB; h, s and v go from 0 to 1. For grays h, and for black also s, are
 * left as they were. */
void vkui_rgb_to_hsv(uint32_t rgb, float *h, float *s, float *v);
uint32_t vkui_hsv_to_rgb(float h, float s, float v);

/* ---- theme ---- */

struct vkui_theme {
        bool dark;
        vkui_color background; /* the whole window */
        vkui_color surface; /* cards, sheets and dialogs */
        vkui_color control; /* buttons and keys */
        vkui_color text, muted, error;
        vkui_color accent, on_accent;
};

/* accent: 0xRRGGBB */
struct vkui_theme vkui_default_theme(bool dark, uint32_t accent);
/* from now on; may be called in the middle of a frame */
void vkui_set_theme(struct vkui *, const struct vkui_theme *);
const struct vkui_theme *vkui_theme(const struct vkui *);

/* ---- layout ---- */

float vkui_dp(const struct vkui *, float dp);

struct vkui_rect vkui_inset(struct vkui_rect, float by);
/* splits r into n equal parts, side by side, and returns part i */
struct vkui_rect vkui_split(struct vkui_rect r, int i, int n, float gap);

/* Hands out rectangles from top to bottom. It is just a value: copy it or
 * change y at will. */
struct vkui_column {
        float x, y, w;
        float gap; /* between the rectangles */
};

struct vkui_rect vkui_next(struct vkui_column *, float height);

/* A rounded box around what is drawn until vkui_card_end(). Its height is the
 * one of the previous frame, so it does not have to be known. */
struct vkui_column vkui_card_begin(struct vkui *, vkui_id,
                                   struct vkui_column *parent, float gap);
void vkui_card_end(struct vkui *, vkui_id, struct vkui_column *parent,
                   const struct vkui_column *card);

/* A list that scrolls inside area. The next frames remember its position.
 *
 *      struct vkui_column list = vkui_scroll_begin(ui, ID_LIST, area, gap);
 *      ... vkui_next(&list, height) ...
 *      vkui_scroll_end(ui, ID_LIST, &list);
 */
struct vkui_column vkui_scroll_begin(struct vkui *, vkui_id,
                                     struct vkui_rect area, float gap);
void vkui_scroll_end(struct vkui *, vkui_id, const struct vkui_column *list);
void vkui_scroll_to(struct vkui *, vkui_id, float offset);

/* Until the matching pop, nothing is drawn or touched outside of the rectangle
 * (nor outside of the ones already pushed). */
void vkui_push_clip(struct vkui *, struct vkui_rect);
void vkui_pop_clip(struct vkui *);

/* ---- sheets and dialogs ---- */

enum vkui_modal {
        VKUI_SHEET, /* comes from the bottom of the screen */
        VKUI_DIALOG /* in the center */
};

/* Something that has to be answered before going on. Draw it after the rest of
 * the frame, one at a time: while it is there, what is behind does not react.
 *
 * height is the one of the contents, and content receives where to put them.
 * Returns false when there was a tap outside: then stop showing it, and do not
 * call vkui_modal_end(). */
bool vkui_modal_begin(struct vkui *, vkui_id, enum vkui_modal, float max_width,
                      float height, struct vkui_rect *content);
void vkui_modal_end(struct vkui *);

/* ---- widgets ---- */

#define VKUI_BUTTON_HEIGHT 52 /* dp, a good one */

enum vkui_button_kind { VKUI_NORMAL, VKUI_PRIMARY, VKUI_DANGER };

/* true when clicked */
bool vkui_button(struct vkui *, vkui_id, struct vkui_rect, const char *label,
                 enum vkui_button_kind, bool enabled);

/* A few options side by side. Takes n ids, from the first one on. Returns the
 * selected option, which is another one if it was clicked. */
int vkui_segmented(struct vkui *, vkui_id first, struct vkui_rect,
                   const char *const *labels, int n, int selected);

/* One option of a list where only one can be selected, with a description that
 * may be NULL. True when clicked. */
bool vkui_option(struct vkui *, vkui_id, struct vkui_rect, const char *title,
                 const char *description, bool selected, bool enabled);
float vkui_option_height(struct vkui *, float width, const char *description);

/* true when it changed */
bool vkui_switch(struct vkui *, vkui_id, struct vkui_rect, const char *label,
                 bool *on);
/* value goes from 0 to 1; true while it changes */
bool vkui_slider(struct vkui *, vkui_id, struct vkui_rect, float *value);

#define VKUI_COLOR_PICKER_HEIGHT 272 /* dp */

struct vkui_color_picker {
        float h, s, v;
        uint32_t color; /* 0xRRGGBB */
};

enum vkui_picker_result {
        VKUI_PICKER_IDLE,
        VKUI_PICKER_CHANGED,
        VKUI_PICKER_HEX /* the row with the hex value was clicked */
};

/* Call before the first vkui_color_picker(), or to change its color. */
void vkui_color_picker_set(struct vkui_color_picker *, uint32_t rgb);
/* Takes 3 ids. hint is shown next to the hex value. */
enum vkui_picker_result vkui_color_picker(struct vkui *, vkui_id first,
                                          struct vkui_rect,
                                          struct vkui_color_picker *,
                                          const char *hint);

/* a line of text with a cursor at the end */
void vkui_text_field(struct vkui *, struct vkui_rect, const char *text);

/* A keyboard on the screen, for programs that cannot use the one of the system,
 * such as a NativeActivity. Takes VKUI_KEYBOARD_IDS ids. Edits the text in
 * place; size is the one of the buffer, in bytes. True when it changed. */
#define VKUI_KEYBOARD_IDS 43
bool vkui_keyboard(struct vkui *, vkui_id first, struct vkui_rect, char *text,
                   size_t size, const char *space, const char *erase);
float vkui_keyboard_height(const struct vkui *);

/* ---- text ---- */

float vkui_text_size(const struct vkui *, enum vkui_font);
float vkui_text_width(const struct vkui *, enum vkui_font, const char *);

/* y is the baseline */
void vkui_text(struct vkui *, enum vkui_font, float x, float y, vkui_color,
               const char *, bool bold);
/* ends in "..." if it does not fit */
void vkui_text_fit(struct vkui *, enum vkui_font, float x, float y,
                   float max_width, vkui_color, const char *, bool bold);
void vkui_text_center(struct vkui *, enum vkui_font, struct vkui_rect,
                      vkui_color, const char *, bool bold);

/* Breaks the text into lines. y is the top; returns the height. */
float vkui_paragraph(struct vkui *, enum vkui_font, float x, float y,
                     float width, vkui_color, const char *);
float vkui_paragraph_height(const struct vkui *, enum vkui_font, float width,
                            const char *);

/* ---- shapes ---- */

void vkui_draw_rect(struct vkui *, struct vkui_rect, float radius, vkui_color);
void vkui_draw_outline(struct vkui *, struct vkui_rect, float radius,
                       float thickness, vkui_color);
void vkui_draw_circle(struct vkui *, float x, float y, float radius,
                      vkui_color);
void vkui_draw_ring(struct vkui *, float x, float y, float radius,
                    float thickness, vkui_color);
/* the part of a circle inside a rectangle, which is relative to its center */
void vkui_draw_circle_part(struct vkui *, float x, float y, float radius,
                           struct vkui_rect part, vkui_color);
/* all colors with a certain hue, and all hues */
void vkui_draw_shades(struct vkui *, struct vkui_rect, float radius, float hue);
void vkui_draw_hues(struct vkui *, struct vkui_rect, float radius);

/* ---- to make new widgets ---- */

/* true when the finger is lifted over the widget it pressed */
bool vkui_clicked(struct vkui *, vkui_id, struct vkui_rect);
/* True while the finger moves something, even if it leaves the rectangle; tx
 * and ty are the position inside of it, from 0 to 1. */
bool vkui_dragged(struct vkui *, vkui_id, struct vkui_rect, float *tx,
                  float *ty);
/* the finger is holding this widget */
bool vkui_is_held(const struct vkui *, vkui_id);

/* ---- for automated tests ---- */

/* Looks for a text in the last frame. Finds the topmost one, wherever it is, and
 * gives a point to touch. */
bool vkui_find_text(struct vkui *, const char *, float *x, float *y);

#ifdef __cplusplus
}
#endif

#endif
