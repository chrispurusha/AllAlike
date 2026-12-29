/*
 * Z1Alike - the filter: Cutoff, Resonance and modulation into the shared filter.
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

#include "../../Shared/pzFilter.h"

#define Z1_ENGINE_HZ       (48000.0) // notes §1: the rate the voices run at
#define Z1_FILTER_TYPES    (5)       // notes §3: THRU, LPF, HPF, BPF, BRF
#define Z1_FILTER_BPF      (3)
#define Z1_FILTER_2BPF     (5)       // voices notes §50: two band passes side by side
#define Z1_BAND_LEVEL      (1.2)     // notes §14: a 2 Band Pass's two bands' sum, times this

// cutoff and resonance in the panel's 0..99; steps: the modulation, in Cutoff steps on top of it, and keys the key
// tracking, in semitones (notes §11)
void z1_filter_set(tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim);
// notes §14: one band of a 2 Band Pass
void z1_filter_set_band(tPzFilter * f, tPzFilterSet * s, double cutoff, double steps, double keys, double resonance, double trim);
// notes §13: the noise generator's own filter
void z1_filter_set_noise(tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double resonance, double trim);

#endif // __Z1_FILTER_H__
