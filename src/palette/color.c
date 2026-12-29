/* The formulas and constants match the awk code in tests/oneui_cores.sh, so both
 * produce the same palette bit by bit. */
#include "palette/color.h"

#include <math.h>

struct linear_rgb {
        double r, g, b;
};

static double to_linear(double c)
{
        c /= 255;
        return c <= 0.04045 ? c / 12.92 : exp(2.4 * log((c + 0.055) / 1.055));
}

static double to_gamma(double c)
{
        if (c <= 0.0031308)
                return c * 12.92;
        return 1.055 * exp(log(c) / 2.4) - 0.055;
}

static double lab_f(double t)
{
        return t > 0.008856452 ? exp(log(t) / 3) : t * 7.787037 + 16.0 / 116;
}

static double lab_f_inverse(double t)
{
        return t > 0.206896552 ? t * t * t : (t - 16.0 / 116) / 7.787037;
}

struct lab rgb_to_lab(uint32_t rgb)
{
        double r = to_linear((rgb >> 16) & 255);
        double g = to_linear((rgb >> 8) & 255);
        double b = to_linear(rgb & 255);
        double x = lab_f((0.4124564 * r + 0.3575761 * g + 0.1804375 * b) /
                         0.95047);
        double y = lab_f(0.2126729 * r + 0.7151522 * g + 0.0721750 * b);
        double z = lab_f((0.0193339 * r + 0.1191920 * g + 0.9503041 * b) /
                         1.08883);
        struct lab o = { 116 * y - 16, 500 * (x - y), 200 * (y - z) };

        return o;
}

static bool in_gamut(double c)
{
        return c > -0.0005 && c < 1.0005;
}

static bool lch_to_linear(double l, double chroma, double hue,
                          struct linear_rgb *o)
{
        double a = chroma * cos(hue), b = chroma * sin(hue);
        double fy = (l + 16) / 116;
        double x = 0.95047 * lab_f_inverse(fy + a / 500);
        double y = lab_f_inverse(fy);
        double z = 1.08883 * lab_f_inverse(fy - b / 200);

        o->r = 3.2404542 * x - 1.5371385 * y - 0.4985314 * z;
        o->g = -0.9692660 * x + 1.8760108 * y + 0.0415560 * z;
        o->b = 0.0556434 * x - 0.2040259 * y + 1.0572252 * z;
        return in_gamut(o->r) && in_gamut(o->g) && in_gamut(o->b);
}

static uint32_t to_byte(double c)
{
        int v = (int)(to_gamma(c < 0 ? 0 : (c > 1 ? 1 : c)) * 255 + 0.5);

        return (uint32_t)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

uint32_t lch_to_rgb(double l, double chroma, double hue)
{
        struct linear_rgb o;
        double lo = 0, hi = chroma;
        int i;

        if (lch_to_linear(l, chroma, hue, &o)) {
                lo = chroma;
        } else {
                for (i = 0; i < 20; ++i) {
                        double mid = (lo + hi) / 2;

                        if (lch_to_linear(l, mid, hue, &o))
                                lo = mid;
                        else
                                hi = mid;
                }
        }
        lch_to_linear(l, lo, hue, &o);
        return to_byte(o.r) << 16 | to_byte(o.g) << 8 | to_byte(o.b);
}

uint32_t gray_from_lightness(double l)
{
        return to_byte(lab_f_inverse((l + 16) / 116)) * 0x010101u;
}

void rgb_to_hsv(uint32_t rgb, float *h, float *s, float *v)
{
        float r = (float)((rgb >> 16) & 255) / 255;
        float g = (float)((rgb >> 8) & 255) / 255;
        float b = (float)(rgb & 255) / 255;
        float max = fmaxf(r, fmaxf(g, b)), d = max - fminf(r, fminf(g, b));

        *v = max;
        if (max > 0)
                *s = d / max;
        if (d <= 0)
                return;
        if (max == r)
                *h = (g - b) / d;
        else if (max == g)
                *h = 2 + (b - r) / d;
        else
                *h = 4 + (r - g) / d;
        *h /= 6;
        if (*h < 0)
                *h += 1;
}

static uint32_t hsv_channel(float h, float s, float v, float offset)
{
        float k = fmodf(h * 6 + offset, 6);
        float m = fmaxf(fminf(k, fminf(4 - k, 1)), 0);

        return (uint32_t)((v - v * s * m) * 255 + 0.5f);
}

uint32_t hsv_to_rgb(float h, float s, float v)
{
        return hsv_channel(h, s, v, 5) << 16 | hsv_channel(h, s, v, 3) << 8 |
               hsv_channel(h, s, v, 1);
}

bool color_is_light(uint32_t rgb)
{
        return rgb_to_lab(rgb).l > 60;
}
