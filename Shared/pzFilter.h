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

#ifndef __PZ_FILTER_H__
#define __PZ_FILTER_H__

#include <stdbool.h>
#include <stdint.h>

#define PZ_FILTER_STEPS    (32768.0)   // notes §3: of the cutoff

typedef enum {
    ePzFilterThru,
    ePzFilterLow,
    ePzFilterHigh,
    ePzFilterBand,
    ePzFilterNotch,
    kPzFilterTypes
} tPzFilterType;

// What a product's own laws ask of the filter
typedef struct {
    tPzFilterType type;
    double        cutoff;     // half the core's step a sample: hertz x pi / rate (notes §1)
    double        gain;       // of the input
    double        damping;    // 1 none of the resonance, 0 all of it
} tPzFilterSet;

typedef struct {
    double cutoff, pace;      // notes §2: on its way to the target, and how far a sample
    double target;
    double gain, damping;     // as they glide
    double band, low;
    bool   primed;            // false until it has been set once
} tPzFilter;

// notes §3: down to a whole step
double pz_filter_stepped(double cutoff);
// notes §3: a Cutoff dial, 0..99 and beyond, as `cutoff` above
double pz_filter_dial(double dial);
void pz_filter_aim(tPzFilter * f, const tPzFilterSet * s);
void pz_filter_reset(tPzFilter * f);   // silent, but where its controls had got to
// one sample, -1..1
double pz_filter_next(tPzFilter * f, const tPzFilterSet * s, double x);

#endif // __PZ_FILTER_H__
