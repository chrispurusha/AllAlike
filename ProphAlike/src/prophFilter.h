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

#ifndef __PROPH_FILTER_H__
#define __PROPH_FILTER_H__

#include "../../Shared/pzFilter.h"

#define PROPH_ENGINE_HZ       (48000.0) // notes §1: the rate the voices run at
#define PROPH_FILTER_TYPES    (5)       // notes §3: THRU, LPF, HPF, BPF, BRF

// cutoff and resonance in the panel's 0..99 (cutoff fractions allowed, for modulation)
// steps: the modulation, in Cutoff steps on top of Cutoff (notes §4)
void proph_filter_set(tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double resonance, double trim);

#endif // __PROPH_FILTER_H__
