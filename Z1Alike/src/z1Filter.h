/*
 * Z1Alike - the filter: one state-variable filter, as the instrument's, in its fixed point and in floating point.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/z1Filter.md - "// notes §k" refers there.

#ifndef __Z1_FILTER_H__
#define __Z1_FILTER_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_ENGINE_HZ       (48000.0) // notes §1: the rate the instrument's voice runs at
#define Z1_FILTER_TYPES    (5)       // notes §3: THRU, LPF, HPF, BPF, BRF
#define Z1_FILTER_BPF      (3)
#define Z1_FILTER_2BPF     (5)       // voices notes §50: two band passes side by side

// notes §2: what the panel asks for, as the instrument hands it over - cutoff target and step, gain and damping targets
typedef struct {
    uint32_t type;
    int32_t  target;        // the cutoff word's target, in its top 16 bits
    int32_t  gainTarget;    // the input gain's
    int32_t  dampTarget;    // the damping's (negative)
} tZ1FilterSet;

typedef struct {
    // fixed point: 32-bit words with 1.0 at 2^31, as the instrument holds them
    int32_t f, notch, high, band, low, thru, gain, damp;
    int32_t step, lastTarget;
    // floating point
    double  ff, fband, flow, fgain, fdamp;
    bool    primed;
} tZ1Filter;

// cutoff and resonance in the panel's 0..99 (cutoff fractions allowed, for modulation)
// steps: the modulation, in Cutoff steps on top of Cutoff (notes §11)
void z1_filter_set(tZ1Filter * f, tZ1FilterSet * s, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim);
// notes §13: the same for the noise generator's own filter, which has its own resonance law
#define Z1_BAND_LEVEL    (1.2) // notes §14: a 2 Band Pass's two bands' sum, times this

// notes §14: one band of a 2 Band Pass, which plays as a band-pass on its own law
void z1_filter_set_band(tZ1Filter * f, tZ1FilterSet * s, double cutoff, double steps, double keys, double resonance, double trim);

void z1_filter_set_noise(tZ1Filter * f, tZ1FilterSet * s, uint32_t type, double cutoff, double steps, double resonance, double trim);
void z1_filter_reset(tZ1Filter * f);
// one sample; x and the result in -1..1 of the instrument's full scale
double z1_filter_process(tZ1Filter * f, const tZ1FilterSet * s, double x, bool fixedPoint);

#endif // __Z1_FILTER_H__
