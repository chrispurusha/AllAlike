/*
 * AllAlike - the Kaiser window and a half-band filter made with it.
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
// Notes: Docs/code-notes/kaiserHalf.md - "// notes §k" refers there.

#include <math.h>

#include "kaiserHalf.h"

#define ALL_TAPS    ((2 * KAISER_HALF_TAPS) - 1)    // 47, its centre at 23
#define BETA        (8.0)

double kaiser_bessel_i0(double x) {
    double sum = 1.0, term = 1.0;

    for (int k = 1; k < 50; k++) {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum  += term;
    }

    return sum;
}

void kaiser_half_band(double * taps) {
    double centre = (ALL_TAPS - 1) / 2.0, sum = 0.5;

    for (int j = 0; j < KAISER_HALF_TAPS; j++) {
        double u = (2.0 * j) - centre;   // odd: a half-band's taps at even distances from the centre are all 0
        double r = u / centre;

        taps[j] = 0.5 * (sin(M_PI * u / 2.0) / (M_PI * u / 2.0)) * kaiser_bessel_i0(BETA * sqrt(1.0 - (r * r))) / kaiser_bessel_i0(BETA);
        sum    += taps[j];
    }

    for (int j = 0; j < KAISER_HALF_TAPS; j++) {
        taps[j] /= sum;   // unity at DC, with the centre's 1/2
    }
}
