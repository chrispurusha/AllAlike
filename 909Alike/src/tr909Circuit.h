/*
 * 909Alike - the circuit voices: each instrument from the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909Circuit.md - "// notes §k" refers there.
#ifndef TR909_CIRCUIT_H
#define TR909_CIRCUIT_H
#include <stdbool.h>
#include <stdint.h>
#include "circuitSolver.h"
#include "tr909Metal.h"
#include "tr909RimClap.h"
#include "tr909Snare.h"
#include "tr909Tom.h"

typedef struct {                    // notes §2: the bass drum, in four parts solved in signal order
    tPcCircuit env, vco, click, vca;
    int        tune, decay, attack; // their pots' elements, in env and vca
    int        c14, r59, c9, c8;    // notes §2: the parts CIRCUIT's dials reach, in vco and env
    double     trigLeft;            // seconds of the trigger still to run
    double     acc;                 // notes §3: the accent DAC's volts, held between hits
    double     gain;                // notes §3: a soft hit's level
    double     quiet;               // seconds below the floor
    bool       awake;
} tTcBd;

typedef struct {
    tTcBd       bd;
    tTcSnare    sd;          // tr909Snare.md
    tTcTom      tom[3];      // tr909Tom.md: low, mid, high
    tTcRim      rs;          // tr909RimClap.md
    tTcClap     cp;
    tTr909Metal hats;        // tr909Metal.md: closed and open, one circuit
    tTr909Metal crash, ride;
    double      hatsOut;     // notes §5: the hats' jack this sample, closed or open by its CLOSED line
    double      hatClock[2]; // notes §5: the closed and open hats' clock trims, 1 the board's
    uint32_t    lfsr;        // notes §1: the noise generator's 31 stages
    double      clock;       // and its clock's phase, in clocks
    double      noiseNow;    // notes §1: this sample's noise, the same for every voice
    double      rate;
    double      knob[3];     // the bass drum's Tune, Attack, Decay, 0..1
} tTr909Circuit;

void tr909c_init(tTr909Circuit * c, double rate);
void tr909c_init_bass(tTr909Circuit * c, double rate);                                                                   // the bass drum alone, for OneShot: then only tr909c_bass_sample()
float tr909c_bass_sample(tTr909Circuit * c);                                                                             // a frame and its sample
bool tr909c_has(int voice);
void tr909c_hit(tTr909Circuit * c, int voice, double gate);                                                              // notes §3: the hit's gate, 0 to 36.5
void tr909c_knobs(tTr909Circuit * c, int voice, double a, double b, double third);                                       // 0..1: BD Tune, Attack, Decay; SD Tune, Tone, Snappy; a tom's Tune, Decay
void tr909c_frame(tTr909Circuit * c);                                                                                    // notes §1: once a sample, before any voice
void tr909c_stop(tTr909Circuit * c, int voice);                                                                          // notes §6: the hats silent at once
bool tr909c_awake(const tTr909Circuit * c, int voice);                                                                   // notes §6: still sounding
bool tr909c_sounding(const tTr909Circuit * c, int voice);                                                                // notes §7: over its floor in the last few milliseconds
void tr909c_settle(tTr909Circuit * c);                                                                                   // notes §7: asleep until hit
float tr909c_sample(tTr909Circuit * c, int voice);
void tr909c_sd_parts(tTr909Circuit * c, double c69, double c71);                                                         // tr909Snare.md: ratios to the board's
void tr909c_tom_parts(tTr909Circuit * c, int which, double vco1, double vco2, double vco3);                              // tr909Tom.md: 0 low, 1 mid, 2 high
void tr909c_rs_parts(tTr909Circuit * c, double c112, double c115, double c117);                                          // tr909RimClap.md §2: ratios to the board's
void tr909c_metal_rom(tTr909Circuit * c, const uint8_t * hats, const uint8_t * crash, const uint8_t * ride, int length); // tr909Metal.md §3: 6-bit codes, NULL silent
void tr909c_clock(tTr909Circuit * c, int voice, double ratio);                                                           // notes §5: voices 7-10, the sample clock's trim
bool tr909c_clocked(int voice);                                                                                          // notes §5: tuned by its clock, not resampled
void tr909c_decay(tTr909Circuit * c, int voice, double factor);                                                          // tr909Metal.md §11: voices 9 and 10
void tr909c_bd_parts(tTr909Circuit * c, double c14, double r59, double c9, double c8);                                   // notes §2: ratios to the board's

#endif
