/*
 * WavAlike - the filter of one voice.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waFilter.md
#ifndef WA_FILTER_H
#define WA_FILTER_H

#include <stdbool.h>
#include <stdint.h>

#include "waOsc.h"

#define WA_COMB    (2048)               // frames, more than the longest delay at four times 48 kHz

typedef enum {
    eWaLow,
    eWaHigh,
    eWaBand,
    eWaComb,
    eWaMulti,
    eWaVocal
} tWaFilterType;

typedef struct {
    float band[2][3], low[2][3], fed[2];
    float line[2][WA_COMB];
    int   at;
    float g, d, in, delay;              // as they were at the end of the last few samples
    int   law;
} tWaFilter;

typedef struct {
    tWaFilterType type;
    bool          slope;                // 12 dB an octave; the comb's phase; another voicing of the peaks
    float         hertz;
    float         resonance;            // 0 to 1
    double        rate;
    int           sides;
} tWaFilterSet;

void wa_filter_start(tWaFilter * f);
void wa_filter_render(tWaFilter * f, const tWaFilterSet * s, float x[2][WA_SPAN], int count);

#endif // WA_FILTER_H
