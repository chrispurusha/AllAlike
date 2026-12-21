/*
 * 909Alike - the rim shot and the hand clap as circuits: the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909RimClap.md - "// notes §k" refers there.
#ifndef TR909_RIM_CLAP_H
#define TR909_RIM_CLAP_H
#include <stdbool.h>
#include "circuitSolver.h"

typedef struct {                 // notes §2: the rim shot, one circuit
    tPcCircuit c;
    int        c112, c115, c117; // notes §2: the parts CIRCUIT's dials reach
    double     trigLeft;         // seconds of the trigger still to run
    double     acc;              // notes §4: the accent DAC's volts, held between hits
    double     gain;             // notes §4: a soft hit's level
    double     quiet;            // seconds below the floor
    bool       awake;
} tTcRim;

typedef struct {                // notes §3: the hand clap, in three parts solved in signal order
    tPcCircuit gate, env, sound;
    int        cmp[4];          // notes §3: IC29's four open collectors, in env
    int        tmLow, tmHigh;   // TM's two halves, in gate
    int        cmpOn;           // which are sinking
    int        cmpRestart;      // notes §5: env's samples still to solve by backward Euler
    double     trigLeft;
    int        restart;
    double     acc;
    double     gain;
    double     quiet;
    bool       awake;
} tTcClap;

void tr909rs_init(tTcRim * r, double rate);
void tr909rs_hit(tTcRim * r, double gate);                                 // notes §4: the hit's gate, 0 to 36.5
double tr909rs_step(tTcRim * r);                                           // one sample, in the engine's units
bool tr909rs_awake(const tTcRim * r);
void tr909rs_parts(tTcRim * r, double c112, double c115, double c117);     // notes §2: ratios to the board's

void tr909cp_init(tTcClap * p, double rate);
void tr909cp_hit(tTcClap * p, double gate);                                 // notes §4
double tr909cp_step(tTcClap * p, double noiseV);                            // the noise generator's volts, 0 to 15
bool tr909cp_awake(const tTcClap * p);

#endif
