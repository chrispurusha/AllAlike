/*
 * Z1Alike - the sub oscillator's saw and square, with their edges softened.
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

// Notes: Docs/code-notes/z1SubOsc.md - "// notes §k" refers there.

#include <math.h>

#include "../../Shared/pzOsc.h"
#include "z1SubOsc.h"

#define SOFTEST         (127.0)
#define SQUARE_WIDTH    (0.00446)       // notes §2: cycles for each root of a hertz
#define SQUARE_MOST     (0.16)
#define SQUARE_ZERO     (0.29289)       // where the parabola crosses 0, in widths before its corner
#define EDGE_FULL       (1007)          // notes §1: the table's last, the ramp's own height

tZ1SubOscSet z1_sub_osc_set(const tPzSubOscSound * sound, double increment, double rate) {
    tPzSubOscSet plain = pz_sub_osc_set(sound, increment);

    return (tZ1SubOscSet){
        plain, pz_osc_stretch(fmax(plain.step, 1e-9), SOFTEST), fmin(SQUARE_MOST, SQUARE_WIDTH * sqrt(plain.step * rate / 2.0))
    };
}

static double square(double phase, double width) {   // notes §2
    double cycle = (phase + 1.0) / 2.0;
    double high  = (fabs(phase) >= 0.5) ? 1.0 : -1.0;

    for (int edge = 0; edge < 2; edge++) {   // down at a quarter, up at three quarters
        double before = (0.25 + (0.5 * edge) + (SQUARE_ZERO * width)) - cycle;

        before -= floor(before);

        if (before < width) {
            double left  = 1.0 - (before / width);
            double curve = (2.0 * left * left) - 1.0;

            return edge ? curve : -curve;
        }
    }

    return high;
}

double z1_sub_osc_next(tPzSubOsc * o, const tZ1SubOscSet * s, const double * edge) {
    double plain = pz_sub_osc_next(o, &s->plain);

    if (s->plain.wave == 1) {
        return pz_osc_sample(edge, ePzOscSaw, o->phase, s->stretch, 0.0) / edge[EDGE_FULL];
    }
    return (s->plain.wave == 2) ? (0.5 * square(o->phase, s->width)) : plain;
}
