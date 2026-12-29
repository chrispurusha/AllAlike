/*
 * AllAlike - a plucked string, the part ProphAlike and Z1Alike share.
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

#include "pzParts.h"

#define PZ_PLUCK_LINE     (8192)   // notes §1: each side of the string, a power of two
#define PZ_PLUCK_STIFF    (4)      // notes §3: the all-passes that make it stiff

typedef enum {
    ePzPluckLowPass,
    ePzPluckHighPass,
    ePzPluckBandPass
} tPzPluckNoiseType;

typedef struct {
    double            near, far;                  // notes §1: the two sides, in samples
    double            loop;                       // what is left after once round, 0..1
    double            stiffness;                  // notes §3
    double            brightness;                 // the string's low-pass: 1 loses nothing
    double            noiseLevel, level;          // notes §2: the attack's noise and its plain push
    tPzPluckNoiseType noiseType;
    double            noiseTuning, noiseDamping;
    double            edge;                       // the share the push is rounded by
    double            noiseShare;                 // the noise's own low-pass, before the attack's
} tPzPluckSet;

typedef struct {
    tPzNoise   noise;
    double     hiss;
    tPzTwoPole attack;
    double     edge;
    double     near, far, loop, stiffness;        // following the settings
    double     fromNear, fromFar;                 // notes §1: what each side has brought back
    double     read, dulled;
    double     stiff[PZ_PLUCK_STIFF + 1];
    double     struck, blocked, body;             // notes §4
    float      line[2][PZ_PLUCK_LINE];
    uint32_t   at;
    bool       started;
} tPzPluck;

void pz_pluck_reset(tPzPluck * p, uint32_t seed);

// A sample is these in order, with the product's own push between the noise and the string
void pz_pluck_follow(tPzPluck * p, const tPzPluckSet * s);
double pz_pluck_white(tPzPluck * p, const tPzPluckSet * s);
double pz_pluck_attack(tPzPluck * p, const tPzPluckSet * s, double noise);              // notes §2: the noise through its filter
double pz_pluck_rounded(tPzPluck * p, const tPzPluckSet * s, double push);              // notes §2: the push with its edge taken off
void pz_pluck_strike(tPzPluck * p, double push);
double pz_pluck_read(tPzPluck * p, double length);                                      // notes §3: the near side, between two samples
double pz_pluck_round(tPzPluck * p, const tPzPluckSet * s, double near, double length); // notes §3, §4: the rest of the way round

// notes §5: what the string's own filters add to its length, in samples
double pz_pluck_dull_delay(double brightness);
double pz_pluck_stiff_delay(double stiffness);   // one all-pass

#endif // __PZ_PLUCK_H__
