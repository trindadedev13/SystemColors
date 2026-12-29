/* The page that chooses how the palette is made from the main color. */
#include <math.h>
#include <string.h>

#include "strings.h"
#include "theme/editor.h"
#include "ui/pages.h"

#define PADDING 16
#define PREVIEW 56
#define CARD_GAP 10

static const struct {
        int name, about;
} texts[STYLE_COUNT] = {
        [STYLE_CLASSIC] = { R_string_style_classic,
                            R_string_style_classic_about },
        [STYLE_NEUTRAL] = { R_string_style_neutral,
                            R_string_style_neutral_about },
        [STYLE_MONOCHROME] = { R_string_style_monochrome,
                               R_string_style_monochrome_about },
        [STYLE_TONAL_SPOT] = { R_string_style_tonal_spot,
                               R_string_style_tonal_spot_about },
        [STYLE_VIBRANT] = { R_string_style_vibrant,
                            R_string_style_vibrant_about },
        [STYLE_RAINBOW] = { R_string_style_rainbow,
                            R_string_style_rainbow_about },
        [STYLE_EXPRESSIVE] = { R_string_style_expressive,
                               R_string_style_expressive_about },
        [STYLE_FIDELITY] = { R_string_style_fidelity,
                             R_string_style_fidelity_about },
        [STYLE_CONTENT] = { R_string_style_content,
                            R_string_style_content_about },
        [STYLE_FRUIT_SALAD] = { R_string_style_fruit_salad,
                                R_string_style_fruit_salad_about },
        [STYLE_CMF] = { R_string_style_cmf, R_string_style_cmf_about },
};

/* The palettes of all styles, for the previews. Made again only when what they
 * depend on changes, because it takes a few milliseconds. */
static const int32_t *preview_colors(int i, bool dark, const int32_t *original)
{
        static struct {
                bool valid;
                struct recipe recipe;
                int32_t original[PALETTE_SIZE];
        } made;
        static int32_t colors[STYLE_COUNT][PALETTE_SIZE];
        const struct theme *t = editor_theme();
        struct recipe r = { t->seed, STYLE_CLASSIC, t->spec, dark };

        if (!made.valid || made.recipe.seed != r.seed ||
            made.recipe.spec != r.spec || made.recipe.dark != r.dark ||
            memcmp(made.original, original, sizeof made.original) != 0) {
                int s;

                made.valid = true;
                made.recipe = r;
                memcpy(made.original, original, sizeof made.original);
                for (s = 0; s < STYLE_COUNT; ++s) {
                        r.style = (enum palette_style)s;
                        scheme_generate(&r, original, colors[s]);
                }
        }
        return colors[i];
}

/* a circle: accent 1 on top, then accents 3 and 2 */
static void preview(struct vkui *ui, struct vkui_rect r, const int32_t *colors,
                    float opacity)
{
        static const int tones[4] = { 4, 32, 19, 41 }; /* 200, 400, 400, 50 */
        uint32_t c[4];
        float x = r.x + r.w / 2, y = r.y + r.h / 2, radius = r.w / 3;
        struct vkui_rect top = { -radius - 1, -radius - 1, 2 * radius + 2,
                                 radius + 1 };
        struct vkui_rect left = { -radius - 1, 0, radius + 1, radius + 1 };
        struct vkui_rect right = { 0, 0, radius + 1, radius + 1 };
        int i;

        for (i = 0; i < 4; ++i)
                c[i] = vkui_with_alpha(vkui_rgb((uint32_t)colors[tones[i]] &
                                                0xffffff),
                                       opacity);
        vkui_draw_rect(ui, r, vkui_dp(ui, 14), c[3]);
        vkui_draw_circle_part(ui, x, y, radius, top, c[0]);
        vkui_draw_circle_part(ui, x, y, radius, left, c[1]);
        vkui_draw_circle_part(ui, x, y, radius, right, c[2]);
}

/* why the style can't be used now: a string id, or -1 if it can */
static int unavailable(enum palette_style s, const struct task_status *status)
{
        int sdk = style_android_sdk(s);

        if (status->access == ACCESS_SHELL)
                return sdk == 0 ? R_string_style_needs_root :
                       sdk > status->android_sdk ?
                                  R_string_style_needs_android :
                                  -1;
        return style_exists_in(s, editor_theme()->spec) ?
                       -1 :
                       R_string_style_needs_2026;
}

static float style_card(struct vkui *ui, int i, float x, float y, float w,
                        const struct task_status *status)
{
        enum palette_style s = (enum palette_style)i;
        int reason = unavailable(s, status);
        bool enabled = reason == -1;
        const char *about = strings_get(enabled ? texts[i].about : reason);
        float pad = vkui_dp(ui, PADDING),
              tx = x + pad + vkui_dp(ui, PREVIEW + 16);
        float tw = x + w - pad - tx;
        float text = vkui_dp(ui, 22) +
                     vkui_paragraph_height(ui, VKUI_FONT_LABEL, tw, about);
        struct vkui_rect card = { x, y, w,
                                  2 * pad + fmaxf(vkui_dp(ui, PREVIEW), text) };
        struct vkui_rect box = { x + pad,
                                 y + (card.h - vkui_dp(ui, PREVIEW)) / 2,
                                 vkui_dp(ui, PREVIEW), vkui_dp(ui, PREVIEW) };
        float ty = y + (card.h - text) / 2;

        if (vkui_clicked(ui, ID_STYLE + (vkui_id)i, card) && enabled)
                editor_set_style(s);
        vkui_draw_rect(ui, card, vkui_dp(ui, 26),
                       vkui_is_held(ui, ID_STYLE + (vkui_id)i) && enabled ?
                               vkui_mix(vkui_theme(ui)->surface,
                                        vkui_theme(ui)->text, 0.06f) :
                               vkui_theme(ui)->surface);
        if (editor_theme()->style == s)
                vkui_draw_outline(ui, card, vkui_dp(ui, 26), vkui_dp(ui, 2),
                                  vkui_theme(ui)->accent);
        preview(ui, box,
                preview_colors(i, vkui_theme(ui)->dark, status->original),
                enabled ? 1 : 0.35f);
        vkui_text(ui, VKUI_FONT_BUTTON, tx, ty + vkui_dp(ui, 16),
                  enabled ? vkui_theme(ui)->text : vkui_theme(ui)->muted,
                  strings_get(texts[i].name), true);
        vkui_paragraph(ui, VKUI_FONT_LABEL, tx, ty + vkui_dp(ui, 22), tw,
                       vkui_theme(ui)->muted, about);
        return card.h;
}

static float spec_card(struct vkui *ui, float x, float y, float w,
                       const struct task_status *status)
{
        static const char *const years[SPEC_COUNT] = { "2021", "2025", "2026" };
        static const int abouts[SPEC_COUNT] = { R_string_spec_2021_about,
                                                R_string_spec_2025_about,
                                                R_string_spec_2026_about };
        enum color_spec spec = editor_theme()->spec;
        const char *about = strings_get(status->access == ACCESS_SHELL ?
                                                R_string_styles_shizuku :
                                                abouts[spec]);
        float pad = vkui_dp(ui, PADDING), iw = w - 2 * pad;
        float text = vkui_paragraph_height(ui, VKUI_FONT_LABEL, iw, about);
        struct vkui_rect card = { x, y, w,
                                  vkui_dp(ui, 46) + vkui_dp(ui, 40) +
                                          vkui_dp(ui, 8) + text + pad };
        struct vkui_rect tabs = { x + pad, y + vkui_dp(ui, 46), iw,
                                  vkui_dp(ui, 40) };

        vkui_draw_rect(ui, card, vkui_dp(ui, 26), vkui_theme(ui)->surface);
        vkui_text(ui, VKUI_FONT_BUTTON, x + pad, y + vkui_dp(ui, 32),
                  vkui_theme(ui)->text, strings_get(R_string_spec_title), true);
        editor_set_spec((enum color_spec)vkui_segmented(
                ui, ID_SPEC, tabs, years, SPEC_COUNT, (int)spec));
        vkui_paragraph(ui, VKUI_FONT_LABEL, x + pad,
                       tabs.y + tabs.h + vkui_dp(ui, 8), iw,
                       vkui_theme(ui)->muted, about);
        return card.h;
}

float styles_page(struct vkui *ui, float x, float y, float w,
                  const struct task_status *status)
{
        float top = y;
        int i;

        y += spec_card(ui, x, y, w, status) + vkui_dp(ui, CARD_GAP);
        for (i = 0; i < STYLE_COUNT; ++i)
                y += style_card(ui, i, x, y, w, status) + vkui_dp(ui, CARD_GAP);
        return y - top - vkui_dp(ui, CARD_GAP);
}
