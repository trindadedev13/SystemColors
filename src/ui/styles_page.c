/* SPDX-License-Identifier: GPL-3.0-only */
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
static void preview(VulkUI *ui, VulkUIRect r, const int32_t *colors,
                    float opacity)
{
        static const int tones[4] = { 4, 32, 19, 41 }; /* 200, 400, 400, 50 */
        uint32_t c[4];
        float x = r.x + r.w / 2, y = r.y + r.h / 2, radius = r.w / 3;
        VulkUIRect top = { -radius - 1, -radius - 1, 2 * radius + 2,
                           radius + 1 };
        VulkUIRect left = { -radius - 1, 0, radius + 1, radius + 1 };
        VulkUIRect right = { 0, 0, radius + 1, radius + 1 };
        int i;

        for (i = 0; i < 4; ++i)
                c[i] = vulkui_with_alpha(vulkui_rgb((uint32_t)colors[tones[i]] &
                                                    0xffffff),
                                         opacity);
        vulkui_draw_rect(ui, r, vulkui_dp(ui, 14), c[3]);
        vulkui_draw_circle_part(ui, x, y, radius, top, c[0]);
        vulkui_draw_circle_part(ui, x, y, radius, left, c[1]);
        vulkui_draw_circle_part(ui, x, y, radius, right, c[2]);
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

static float style_card(VulkUI *ui, int i, float x, float y, float w,
                        const struct task_status *status)
{
        enum palette_style s = (enum palette_style)i;
        int reason = unavailable(s, status);
        bool enabled = reason == -1;
        const char *about = strings_get(enabled ? texts[i].about : reason);
        float pad = vulkui_dp(ui, PADDING),
              tx = x + pad + vulkui_dp(ui, PREVIEW + 16);
        float tw = x + w - pad - tx;
        float text = vulkui_dp(ui, 22) +
                     vulkui_paragraph_height(ui, VULKUI_FONT_LABEL, tw, about);
        VulkUIRect card = { x, y, w,
                            2 * pad + fmaxf(vulkui_dp(ui, PREVIEW), text) };
        VulkUIRect box = { x + pad, y + (card.h - vulkui_dp(ui, PREVIEW)) / 2,
                           vulkui_dp(ui, PREVIEW), vulkui_dp(ui, PREVIEW) };
        float ty = y + (card.h - text) / 2;

        if (vulkui_clicked(ui, ID_STYLE + (VulkUIID)i, card) && enabled)
                editor_set_style(s);
        vulkui_draw_rect(ui, card, vulkui_dp(ui, 26),
                         vulkui_is_held(ui, ID_STYLE + (VulkUIID)i) && enabled ?
                                 vulkui_mix(vulkui_theme(ui)->surface_container,
                                            vulkui_theme(ui)->on_surface,
                                            0.06f) :
                                 vulkui_theme(ui)->surface_container);
        if (editor_theme()->style == s)
                vulkui_draw_outline(ui, card, vulkui_dp(ui, 26),
                                    vulkui_dp(ui, 2),
                                    vulkui_theme(ui)->primary);
        preview(ui, box,
                preview_colors(i, vulkui_theme(ui)->dark, status->original),
                enabled ? 1 : 0.35f);
        vulkui_text(ui, VULKUI_FONT_BUTTON, tx, ty + vulkui_dp(ui, 16),
                    enabled ? vulkui_theme(ui)->on_surface :
                              vulkui_theme(ui)->on_surface_variant,
                    strings_get(texts[i].name), true);
        vulkui_paragraph(ui, VULKUI_FONT_LABEL, tx, ty + vulkui_dp(ui, 22), tw,
                         vulkui_theme(ui)->on_surface_variant, about);
        return card.h;
}

static float spec_card(VulkUI *ui, float x, float y, float w,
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
        float pad = vulkui_dp(ui, PADDING), iw = w - 2 * pad;
        float text = vulkui_paragraph_height(ui, VULKUI_FONT_LABEL, iw, about);
        VulkUIRect card = { x, y, w,
                            vulkui_dp(ui, 46) + vulkui_dp(ui, 40) +
                                    vulkui_dp(ui, 8) + text + pad };
        VulkUIRect tabs = { x + pad, y + vulkui_dp(ui, 46), iw,
                            vulkui_dp(ui, 40) };

        vulkui_draw_rect(ui, card, vulkui_dp(ui, 26),
                         vulkui_theme(ui)->surface_container);
        vulkui_text(ui, VULKUI_FONT_BUTTON, x + pad, y + vulkui_dp(ui, 32),
                    vulkui_theme(ui)->on_surface,
                    strings_get(R_string_spec_title), true);
        editor_set_spec((enum color_spec)vulkui_segmented(
                ui, ID_SPEC, tabs, years, SPEC_COUNT, (int)spec));
        vulkui_paragraph(ui, VULKUI_FONT_LABEL, x + pad,
                         tabs.y + tabs.h + vulkui_dp(ui, 8), iw,
                         vulkui_theme(ui)->on_surface_variant, about);
        return card.h;
}

float styles_page(VulkUI *ui, float x, float y, float w,
                  const struct task_status *status)
{
        float top = y;
        int i;

        y += spec_card(ui, x, y, w, status) + vulkui_dp(ui, CARD_GAP);
        for (i = 0; i < STYLE_COUNT; ++i)
                y += style_card(ui, i, x, y, w, status) +
                     vulkui_dp(ui, CARD_GAP);
        return y - top - vulkui_dp(ui, CARD_GAP);
}
