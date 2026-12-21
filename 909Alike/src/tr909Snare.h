/*
 * 909Alike - the snare drum's circuit, from the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909Snare.md - "// notes §k" refers there.
#ifndef TR909_SNARE_H
#define TR909_SNARE_H
#include <stdbool.h>
#include "circuitSolver.h"

typedef struct {                             // notes §1: eight parts solved in signal order
    tPcCircuit line, vco[2], gate, hold, noise, snappy, out;
    int        inv[2], vr6a, vr6b, vr7, vr9; // notes §3: the inverters' swing, and the pots
    int        cap[2];                       // C69 and C71, the parts CIRCUIT's dials reach
    double     sh[2];                        // notes §5: the shapers' nodes
    double     trigLeft;                     // seconds of the trigger still to run
    double     accV;                         // notes §6: the accent DAC's volts, held between hits
    double     gain;                         // notes §6: a soft hit's level
    double     quiet;                        // seconds below the floor
    double     snappyQuiet;                  // notes §4: the snappy's, below its own
    bool       snappyOn;
    bool       awake;
} tTcSnare;

void tr909sd_init(tTcSnare * s, double rate);
void tr909sd_knobs(tTcSnare * s, double tune, double tone, double snappy);   // 0..1
void tr909sd_hit(tTcSnare * s, double gate);                                 // notes §6: 0 to 36.5
double tr909sd_step(tTcSnare * s, double noiseV);                            // notes §5: the noise generator, 0..15 V
bool tr909sd_awake(const tTcSnare * s);
void tr909sd_parts(tTcSnare * s, double c69, double c71);                    // ratios to the board's

#endif
