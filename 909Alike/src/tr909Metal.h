/*
 * 909Alike - the hi-hats, crash and ride: the sample memories' clocks, counters, D/As and the analogue stages after
 * them, from the TR-909's service notes.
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
// Notes: Docs/code-notes/tr909Metal.md - "// notes §k" refers there.
#ifndef TR909_METAL_H
#define TR909_METAL_H
#include <stdbool.h>
#include <stdint.h>

enum {                          // notes §1: the board's three circuits
    TR909METAL_HATS  = 0,       // closed and open hat: one circuit (1 is taken as 0)
    TR909METAL_CRASH = 2,
    TR909METAL_RIDE  = 3,
};

typedef struct {                // first order: y = b0 x + b1 x1 - a1 y1
    double b0, b1, a1, x1, y1;
} tTcMetalPole;

typedef struct {                // second order, direct form II transposed
    double b0, b1, b2, a1, a2, s1, s2;
} tTcMetalBiquad;

typedef struct tTr909Metal {
    int                  which;         // TR909METAL_*
    double               rate, dt;
    const uint8_t *      rom;           // notes §3: the caller's 6-bit codes, in the counter's order
    int                  romLength;
    struct tTr909Metal * partner;       // notes §6: the other cymbal, sharing the accent latch, or NULL
    // the clock and counter (notes §2, §3)
    double               knob[2];       // hats: CH DECAY, OH DECAY; cymbals: TUNE
    double               clockRatio;    // notes §2: off the board, 1 the board's
    double               clockHz;       // the sample clock, half the oscillator
    double               phase;         // in clock periods; a latch where it passes a whole number
    bool                 running;       // RUN: the counter counting, the VCA open
    bool                 closed;        // the hats' CLOSED/OPEN line, latched with the trigger
    int                  count, end;    // the counter, and where it stops
    int                  code;          // the latch, the D/A's code
    // the D/A and the VCA (notes §4)
    double               daV[64];       // the D/A's open-circuit volts per code
    double               daR;           // and its source resistance
    double               couple;        // the coupling capacitor's volts
    double               vn;            // the 22 ohm node, the last solution
    double               iB;            // the VCA's base current, this sample
    double               carry;         // notes §4: the VCA's current owed to the next sample
    // the envelope and the accent (notes §5, §6)
    double               acc;           // the accent DAC's open-circuit volts, held between hits
    double               vC135;         // the hats' envelope capacitor
    double               envK;          // its step toward +5 V per sample, from the DECAY pots
    double               trigLeft;      // seconds of the trigger still to run
    double               envR;          // the cymbals' R432 / R439
    // the filter and the jack (notes §7)
    tTcMetalBiquad       sk[2];
    tTcMetalPole         hp, jack;
    double               out;           // notes §8: the jack's volts to the mixer's
    double               quiet;         // seconds below the floor
    bool                 awake;
    double               decay;         // notes §11: the cymbals' Decay extra, 1 the board's
} tTr909Metal;

void tr909metal_init(tTr909Metal * m, int which, double rate);
void tr909metal_rom(tTr909Metal * m, const uint8_t * codes, int length);     // notes §3: 6-bit codes, NULL silent
void tr909metal_knobs(tTr909Metal * m, double first, double second);         // 0..1: hats CH DECAY, OH DECAY; cymbals TUNE, -
void tr909metal_clock(tTr909Metal * m, double ratio);                        // notes §2: the sample clock times this, 1 the board's
void tr909metal_decay(tTr909Metal * m, double factor);                       // notes §11: a cymbal's envelope, stretched
void tr909metal_pair(tTr909Metal * crash, tTr909Metal * ride);               // notes §6: one accent latch for both cymbals
void tr909metal_hit(tTr909Metal * m, double gate, bool closed);              // notes §6: gate 0 to 36.5; closed for a closed hat
double tr909metal_step(tTr909Metal * m);                                     // one sample at the output's scale (notes §8)
void tr909metal_stop(tTr909Metal * m);                                       // notes §10: silent at once, as a new hit's restart leaves it
bool tr909metal_awake(const tTr909Metal * m);
bool tr909metal_closed(const tTr909Metal * m);                               // the hats' CLOSED line, as the last hit left it

#endif
