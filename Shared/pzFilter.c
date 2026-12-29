/*
 * ProphAlike and Z1Alike - the state-variable filter behind both products' filters.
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
// Notes: Docs/code-notes/pzFilter.md - "// notes §k" refers there.

#include "pzFilter.h"
#include "pzParts.h"

#define DIAL_50       (522.1)           // notes §3: in steps
#define DIAL_FLOOR    (36.1)            // the lowest dials lie on a line instead
#define DIAL_STEP     (1.7)
#define SWEEP         (128.0)           // notes §2: samples from one cutoff to the next
#define GAIN_GLIDE    (1.0 / 227.0)

double pz_filter_stepped(double cutoff) {
    return floor(cutoff * PZ_FILTER_STEPS) / PZ_FILTER_STEPS;
}

double pz_filter_dial(double dial) {
    if (dial <= 0.0) {
        return 0.0;
    }
    return pz_filter_stepped(fmax(DIAL_50 * exp2((dial - 50.0) / 12.0), fmin(dial, 1.0) * (DIAL_FLOOR + (DIAL_STEP * dial))) / PZ_FILTER_STEPS);
}

void pz_filter_aim(tPzFilter * f, const tPzFilterSet * s) {
    if (!f->primed) {
        f->primed  = true;
        f->cutoff  = s->cutoff;
        f->gain    = s->gain;
        f->damping = s->damping;
    }

    if (s->cutoff != f->target) {
        f->target = s->cutoff;
        f->pace   = (s->cutoff - f->cutoff) / SWEEP;
    }
}

void pz_filter_reset(tPzFilter * f) {
    f->band = 0.0;
    f->low  = 0.0;
}

double pz_filter_next(tPzFilter * f, const tPzFilterSet * s, double x) {
    if (f->cutoff != f->target) {
        double next = f->cutoff + f->pace;

        f->cutoff = ((f->pace == 0.0) || ((f->target - next) * f->pace <= 0.0)) ? f->target : next;
    }
    double step  = 2.0 * f->cutoff;
    double notch = (f->gain * x) - (2.0 * f->damping * f->band);   // notes §1: every node stops at full scale
    double high  = pz_clip(notch - f->low);

    f->band = pz_clip(f->band + (step * high));
    f->low  = pz_clip(f->low + (step * f->band));
    pz_glide(&f->gain, s->gain, GAIN_GLIDE);
    pz_glide(&f->damping, s->damping, PZ_GLIDE);

    switch (s->type) {
        case ePzFilterThru:
            return x;

        case ePzFilterLow:
            return f->low;

        case ePzFilterHigh:
            return high;

        case ePzFilterBand:
            return f->band;

        default:
            return pz_clip(notch);
    }
}
