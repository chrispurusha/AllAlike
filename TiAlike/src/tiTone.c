/*
 * TiAlike - the one-pole low and high pass the instrument uses throughout.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */

// Notes: Docs/code-notes/tiTone.md; § refers there

#include <math.h>

#include "tiTone.h"

#define GRID_RATE      (44100.0)
#define DESIGN_RATE    (46875.0)
#define POINTS         (31)

double ti_tone_point(int point) {
    return fmin(18.52 * exp2(point / 3.0), 21609.0) / GRID_RATE;
}

double ti_tone_rate_shift(double rate) {
    return -(3.0 / 32.0) * log2(rate / DESIGN_RATE);
}

static double point_b0(int point) {
    double t = tan(M_PI * ti_tone_point(point));

    return t / (1.0 + t);
}

double ti_tone_b0(double place, double rate) {
    double at = POINTS * fmin(fmax(place + ti_tone_rate_shift(rate), 0.0), 1.0);
    int    i  = (int)fmin(at, POINTS - 1.0);
    double b0 = point_b0(i);

    return b0 + ((at - i) * (point_b0(i + 1) - b0));
}
