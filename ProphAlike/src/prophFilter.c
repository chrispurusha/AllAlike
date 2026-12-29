/*
 * ProphAlike - the filters' controls.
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
// Notes: Docs/code-notes/prophFilter.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "prophFilter.h"

#define MODULATED_ZERO     (0.001117)   // notes §4: Cutoff 0 as modulation sees it
#define MODULATED_LEAST    (0.001141)   // and where a modulated cutoff closes
#define CUTOFF_MOST        (0.2767)
#define LIFT               (1.4133)     // notes §2: the cutoff's rise at full Resonance
#define LIFT_BEND          (1.576)      // and its bow against a straight one
#define LIFT_DIP           (0.082)
#define DAMPING_LEAST      (0.00046)    // notes §2
#define GAIN_FROM          (0.2039)     // the share of the dial left where the input begins to drop
#define GAIN_BEND          (1.519)
#define GAIN_LEAST         (0.0612)

void proph_filter_set(tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double resonance, double trim) {
    double base = pz_filter_dial(cutoff);

    if (steps != 0.0) {
        base = fmax(base, MODULATED_ZERO) * exp2(steps / 12.0);
        base = (base < MODULATED_LEAST) ? 0.0 : pz_filter_stepped(base);
    }
    double r    = pz_limit(resonance, 0.0, 99.0) / 99.0;
    double left = 1.0 - r;

    s->type    = (type < PROPH_FILTER_TYPES) ? (tPzFilterType)type : ePzFilterLow;
    s->cutoff  = fmin(CUTOFF_MOST, base) * (1.0 + (LIFT * r) + (r * left * ((LIFT_BEND * r) - LIFT_DIP)));
    s->damping = fmax(DAMPING_LEAST, left * left);
    s->gain    = fmax(GAIN_LEAST, sin(0.5 * M_PI * pow(fmin(1.0, left / GAIN_FROM), GAIN_BEND))) * pz_share_up(trim);
    pz_filter_aim(f, s);
}
