/*
 * AllAlike - the sub oscillator ProphAlike and Z1Alike share.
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

// Notes: Docs/code-notes/pzSubOsc.md - "// notes §k" refers there.

#include "pzParts.h"
#include "pzSubOsc.h"

#define SQUARE_STEEP    (256.0)

tPzSubOscSet pz_sub_osc_set(const tPzSubOscSound * s, double increment) {
    double       semitones = pz_limit(round(s->semitone), -24.0, 24.0) + (pz_limit(round(s->fine), -50.0, 50.0) / 100.0);
    tPzSubOscSet set       = {pz_limit(increment * exp2(semitones / 12.0), 0.0, 1.0), s->wave};

    return set;
}

double pz_sub_osc_next(tPzSubOsc * o, const tPzSubOscSet * s) {
    pz_step(&o->phase, s->step);

    double valley = (2.0 * fabs(o->phase)) - 1.0;   // down to the cycle's middle and up again

    switch (s->wave) {
        case 1:
            return 0.5 * o->phase;

        case 2:
            return 0.5 * pz_square(valley, SQUARE_STEEP);

        case 3:
            return 0.5 * valley;

        default:
            return 0.5 * pz_round_sine(o->phase);
    }
}
