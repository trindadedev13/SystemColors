/* SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0 */
/* Port of Google's material-color-utilities (Copyright 2021-2025 Google LLC) to
 * C. Licensed under the Apache License, Version 2.0; see
 * third_party/material-color-utilities/LICENSE. */
#include "material/temperature.h"

#include <math.h>
#include <stdbool.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DIVISIONS 6

struct wheel {
        struct hct input;
        double input_temp; /* relative: 0 = coldest, 1 = warmest */
        uint32_t colors[361]; /* one per degree of hue */
        double temps[361]; /* relative too */
        double coldest_hue, warmest_hue;
};

static double raw_temperature(uint32_t rgb)
{
        double a, b, hue;

        hct_lab_ab(rgb, &a, &b);
        hue = degrees_wrap(atan2(b, a) * 180 / M_PI);
        return -0.5 + 0.02 * pow(hypot(a, b), 1.07) *
                              cos(degrees_wrap(hue - 50) * M_PI / 180);
}

static void wheel_init(struct wheel *w, uint32_t rgb)
{
        double coldest, warmest, range;
        uint32_t cold = rgb, warm = rgb;
        int i;

        w->input = hct_from_rgb(rgb);
        w->input_temp = raw_temperature(rgb);
        coldest = INFINITY;
        warmest = -INFINITY;
        for (i = 0; i <= 360; ++i) {
                w->colors[i] = hct_to_rgb(i, w->input.chroma, w->input.tone);
                w->temps[i] = raw_temperature(w->colors[i]);
                if (w->temps[i] < coldest) {
                        coldest = w->temps[i];
                        cold = w->colors[i];
                }
                if (w->temps[i] >= warmest) {
                        warmest = w->temps[i];
                        warm = w->colors[i];
                }
        }
        if (w->input_temp < coldest) {
                coldest = w->input_temp;
                cold = rgb;
        }
        if (w->input_temp >= warmest) {
                warmest = w->input_temp;
                warm = rgb;
        }
        w->coldest_hue = hct_from_rgb(cold).hue;
        w->warmest_hue = hct_from_rgb(warm).hue;

        range = warmest - coldest;
        for (i = 0; i <= 360; ++i)
                w->temps[i] = range == 0 ? 0.5 :
                                           (w->temps[i] - coldest) / range;
        w->input_temp = range == 0 ? 0.5 : (w->input_temp - coldest) / range;
}

static bool is_between(double angle, double a, double b)
{
        return a < b ? a <= angle && angle <= b : a <= angle || angle <= b;
}

struct hct temperature_complement(uint32_t rgb)
{
        struct wheel w;
        double start, end, smallest = 1000;
        int i, answer;
        bool warming;

        wheel_init(&w, rgb);
        warming = is_between(w.input.hue, w.coldest_hue, w.warmest_hue);
        start = warming ? w.warmest_hue : w.coldest_hue;
        end = warming ? w.coldest_hue : w.warmest_hue;
        answer = (int)floor(w.input.hue + 0.5);
        for (i = 0; i <= 360; ++i) {
                double hue = degrees_wrap(start + i), error;
                int index = (int)floor(hue + 0.5);

                if (!is_between(hue, start, end))
                        continue;
                error = fabs(1 - w.input_temp - w.temps[index]);
                if (error < smallest) {
                        smallest = error;
                        answer = index;
                }
        }
        return hct_from_rgb(w.colors[answer]);
}

struct hct temperature_analogous(uint32_t rgb)
{
        struct wheel w;
        double total = 0, walked = 0, last;
        int start, i;

        wheel_init(&w, rgb);
        start = (int)floor(w.input.hue + 0.5);

        /* splits the wheel where the temperature changes by equal amounts */
        last = w.temps[start];
        for (i = 0; i < 360; ++i) {
                double temp = w.temps[(start + i) % 360];

                total += fabs(temp - last);
                last = temp;
        }
        last = w.temps[start];
        for (i = 1; i <= 360; ++i) {
                int hue = (start + i) % 360;

                walked += fabs(w.temps[hue] - last);
                last = w.temps[hue];
                if (walked >= total / DIVISIONS)
                        return hct_from_rgb(w.colors[hue]);
        }
        return hct_from_rgb(w.colors[start % 360]);
}
