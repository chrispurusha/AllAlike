/*
 * WavAlike - the oscillators, rendered a few samples at a time.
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
// Notes: Docs/code-notes/waOsc.md
#ifndef WA_OSC_H
#define WA_OSC_H

#include <stdbool.h>
#include <stdint.h>

#include "waSample.h"
#include "waWaves.h"

#define WA_SPAN    (32)                 // the most samples rendered at once, twice the host's rate included

typedef enum {
    eWaPulse,
    eWaSaw,
    eWaTriangle,
    eWaPulseSync,
    eWaSawSync,
    eWaTriangleSync,
    eWaSineSync,
    eWaFm1,                             // one operator with feedback
    eWaFm2,
    eWaFm3,
    eWaTable,
    eWaNoiseLow,
    eWaNoiseBand,
    eWaNoiseMetal,
    eWaSineOdd,
    eWaSineAll,
    eWaPulseFixed,
    eWaRead,                            // a sample
    eWaSilent
} tWaOscKind;

typedef struct {                        // of one FM algorithm: ratios to the note, and depths
    float ratio[3], feedback, depth[2];
} tWaFm;

typedef struct {                        // what stays the same while a few samples are rendered
    tWaOscKind           kind;
    double               rate;          // rendered samples a second
    int                  over;          // how many back an operator hears itself: 1 to 4
    int                  sides;         // 1, or 2 when left and right differ
    float                step[2];       // cycles a rendered sample, each side
    float                shape;         // where it is going: -1 to 1
    const tWaFm *        fm;
    const tWaTable *     table;
    const tWaRecording * recording;
    double               reading;       // frames a rendered sample
} tWaOscSet;

typedef struct {
    uint32_t phase[2][3];
    float    last[2][3][4];             // operators, by the reading: notes §2
    int      turn;
    float    shape;
    bool     started;
    uint32_t slave, seed;
    float    low[2][3], band[2][3];
    float    metal[8], past[8];
    double   at[2];                     // in the recording
} tWaOsc;

void wa_osc_tables(void);               // once
void wa_osc_start(tWaOsc * o, uint32_t seed);
// bend: a change to each step, in cycles, or NULL
void wa_osc_render(tWaOsc * o, const tWaOscSet * set, float(*bend)[WA_SPAN], float out[2][WA_SPAN], int count);
float wa_sine(float cycles);            // of any whole number of turns
const tWaFm * wa_fm(int algorithm);     // 0 to 36; 0 is the one operator

#endif // WA_OSC_H
