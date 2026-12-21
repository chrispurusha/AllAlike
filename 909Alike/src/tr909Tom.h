/*
 * 909Alike - the low, mid and high toms: each from the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909Tom.md - "// notes §k" refers there.
#ifndef TR909_TOM_H
#define TR909_TOM_H
#include <stdbool.h>
#include "circuitSolver.h"

typedef struct {                   // notes §2: one tom in four parts, solved in signal order
    tPcCircuit trig, vco, shape, vca;
    int        which;              // 0 low, 1 mid, 2 high
    int        tuneHi, tuneLo;     // TUNE's two halves, in trig
    int        decay;              // DECAY, in trig
    int        cap[3];             // notes §3: the VCOs' capacitors, VCO1, VCO2, VCO3
    bool       rising[3];          // notes §3: the comparator high, the inverters at VSS, the triangle rising
    double     cmPrev[3];          // the comparator's (-) input the sample before
    double     flipAt[3];          // where in the last sample it crossed, or -1
    double     trigLeft;           // seconds of the trigger still to run
    double     acc;                // notes §5: the accent DAC's volts, held between hits
    double     gain;               // notes §5: a soft hit's level
    double     quiet;              // seconds below the floor
    bool       awake;
} tTcTom;

void tr909tom_init(tTcTom * t, int which, double rate);                    // builds and runs in
void tr909tom_knobs(tTcTom * t, double tune, double decay);                // the pots' travel, 0..1
void tr909tom_parts(tTcTom * t, double vco1, double vco2, double vco3);    // notes §3: ratios to the drawn capacitors
void tr909tom_hit(tTcTom * t, double gate);                                // notes §5: the hit's gate, 0 to 36.5
double tr909tom_step(tTcTom * t, double noiseV);                           // one sample; noiseV the noise generator, 0..15 V
bool tr909tom_awake(const tTcTom * t);

#endif
