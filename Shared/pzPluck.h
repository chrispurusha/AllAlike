/*
 * Shared by ProphAlike and Z1Alike - the plucked string: its noise, edge, two lines and output, in fixed and floating point.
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

// Notes: Docs/code-notes/pzPluck.md - "// notes §k" refers there.

#ifndef __PZ_PLUCK_H__
#define __PZ_PLUCK_H__

#include <stdbool.h>
#include <stdint.h>

#include "pzFixed.h"

#define PZ_PLUCK_LINE      (8192)  // notes §2: each of the string's two lines, a power of two
#define PZ_PLUCK_SPREAD    (4)     // notes §4: the inharmonicity's allpasses

// notes §3: which of the attack noise filter's outputs is heard
typedef enum {
    ePzPluckLowPass,
    ePzPluckHighPass,
    ePzPluckBandPass
} tPzPluckNoiseType;

// notes §2: what the controls and the pitch set; 1.0 is 2^31, the lengths in samples x 65536
typedef struct {
    int32_t           lengthA, lengthB;
    int32_t           gain;               // the loop's, negative; Decay while held, Release after
    int32_t           dispersion;         // the inharmonicity allpasses' coefficient
    int32_t           loss;               // the loss low-pass
    int32_t           noiseLevel, level;  // the attack's noise and its plain push
    tPzPluckNoiseType noiseType;
    int32_t           noiseFc, noiseDamping;
    int32_t           up, down, edge;     // the attack push
    int32_t           gate;               // a rise starts the push
    int32_t           noiseFilter;        // the mixer noise's one-pole, which the attack noise is taken from
} tPzPluckWords;

typedef struct {
    int32_t lengthA, lengthB;             // samples x 65536, following the words'
    int32_t gain, dispersion;             // 24 bits, following the words'
    int32_t gainFine, dispersionFine;     // the same at 32
    int32_t noiseLow, noiseBand;
    int32_t gate, ramp, push;             // the attack push; edge, 24 bits, is it rounded off
    int32_t edge;
    int32_t intoA, intoSpread;            // notes §2: the two places the string is struck
    int32_t spreadWas, spread[PZ_PLUCK_SPREAD];
    int32_t tuned, dulled;                // line A as read, and past the loss
    int32_t looped, returned;             // what goes on to the dispersion, and what line B gives back
    int32_t struck, blocked, shelved;     // notes §5: the output's filters
} tPzPluckState;

typedef struct {
    double lengthA, lengthB;              // samples
    double gain, dispersion;
    double noiseLow, noiseBand;
    double gate, ramp, push;
    double edge;
    double intoA, intoSpread;
    double spreadWas, spread[PZ_PLUCK_SPREAD];
    double tuned, dulled;
    double looped, returned;
    double struck, blocked, shelved;
} tPzPluckFloat;

typedef struct {
    tPzNoise      noise;
    tPzPluckState fixed;
    tPzPluckFloat floating;
    int32_t       line[2][PZ_PLUCK_LINE];
    float         lineFloat[2][PZ_PLUCK_LINE];
    uint32_t      at;                     // where this sample goes in both lines
    bool          started;
} tPzPluck;

void pz_pluck_init(tPzPluck * p);                             // of zeroed memory
void pz_pluck_reset(tPzPluck * p);
void pz_pluck_strike(tPzPluck * p);                           // the next gate is a rise
void pz_pluck_start(tPzPluck * p, const tPzPluckWords * w);   // notes §2: a voice's first note starts on its lengths

// A sample is these in order, the product's own push between the noise and the edge
void pz_pluck_follow(tPzPluck * p, const tPzPluckWords * w);
int32_t pz_pluck_attack_noise(tPzPluck * p, const tPzPluckWords * w, int32_t noise);
int32_t pz_pluck_round_edge(tPzPluck * p, const tPzPluckWords * w);
void pz_pluck_excite(tPzPluck * p, int32_t excitation);
void pz_pluck_read_a(tPzPluck * p, int32_t length);           // leaves the wave in tuned
int32_t pz_pluck_loop(tPzPluck * p, const tPzPluckWords * w, int32_t length);

void pz_pluck_follow_float(tPzPluck * p, const tPzPluckWords * w);
double pz_pluck_attack_noise_float(tPzPluck * p, const tPzPluckWords * w, double noise);
double pz_pluck_round_edge_float(tPzPluck * p, const tPzPluckWords * w);
void pz_pluck_excite_float(tPzPluck * p, double excitation);
void pz_pluck_read_a_float(tPzPluck * p, double length);
double pz_pluck_loop_float(tPzPluck * p, const tPzPluckWords * w, double length);

#endif // __PZ_PLUCK_H__
