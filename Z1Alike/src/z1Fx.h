/*
 * Z1Alike - the program's effects, as the instrument runs them.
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
// Notes: Docs/code-notes/z1Fx.md - "// notes §k" refers there.

#ifndef __Z1_FX_H__
#define __Z1_FX_H__

#include <stdbool.h>
#include <stdint.h>
#include "z1Dsp.h"

#define Z1_FX_DELAY_LINE       (65536u)  // notes §2: 1.2 s at 48 kHz, and a little
#define Z1_FX_CHORUS_LINE      (8192u)   // notes §3: 100 ms and the depth, at 48 kHz
#define Z1_FX_REVERB_MEMORY    (131072u) // notes §10: the delay memory the REVERB program addresses, in words

// A program's effect settings, in its own units
typedef struct {
    double wahLow, wahHigh, wahResonance, wahLevel;         // 0..99
    double wahBalance;                                      // 0..100
    bool   wahDown;                                         // Sweep Direction -
    double wahSweep;                                        // 0..1: the sweep source's size now (notes §5)
    bool   delayOn;                                         // Delay/Reverb Select is CHORUS&DELAY
    double delayTime, delayFeedback, delayDamp;             // 0..99
    double delayBalance;                                    // 0..100
    double chorusTime, chorusDepth;                         // 0..99
    double chorusFeedback;                                  // -99..99
    double chorusBalance;                                   // 0..100
    double chorusLfo;                                       // -1..1: the selected LFO now (notes §3)
    double eqHighFreq, eqLowFreq;                           // 0..49 (notes §6)
    double eqHighGain, eqLowGain;                           // -18..18 dB
    double pan;                                             // 0..127, 64 the centre
    double panMod;                                          // -1..1: Intensity times the source now (notes §7)
    double distGain, distTone, distLevel;                   // 0..99
    double distBalance;                                     // 0..100
    double reverbPreDelay, reverbTime, reverbDamp;          // 0..99
    double reverbBalance;                                   // 0..100
    double level;                                           // the program's Output Level, 0..127 (notes §11)
    double voiceGain;                                       // what the voices were rendered with, which the distortion takes out
} tZ1FxSound;

typedef struct {
    double   wahIn[2], wahRes[2], wahLp[2], wahS;
    float    delayLine[Z1_FX_DELAY_LINE];
    uint32_t delayWrite;
    double   delayDamped;
    float    chorusLine[Z1_FX_CHORUS_LINE];
    uint32_t chorusWrite;
    double   chorusLast, chorusM;
    double   eqX[2][2], eqY[2][2]; // notes §6: each band's last two inputs and outputs
    double   panAngle;
    tZ1Dsp   dist, reverb;         // notes §8: the instrument's program, run word for word
    bool     reverbOn;             // the REVERB program was running last block
    int32_t  reverbMemory[Z1_FX_REVERB_MEMORY];
} tZ1Fx;

// notes §14: the REVERB program alone, its delay memory, for the Z1's Reverb-Hall
typedef struct {
    tZ1Dsp  dsp;
    int32_t memory[Z1_FX_REVERB_MEMORY];
} tZ1FxHall;

void z1_fx_reset(tZ1Fx * fx);
void z1_fx_hall_reset(tZ1FxHall * h);
// notes §14: time in tenths of a second (1..100), pre-delay in ms, damp 0..99; the wet sound only, each side
void z1_fx_hall_process(tZ1FxHall * h, double time, double preDelayMs, double damp, const float * inL, const float * inR, float * outL, float * outR, uint32_t frames);
// in: the voices, mono at 48 kHz; out: left and right
void z1_fx_process(tZ1Fx * fx, const tZ1FxSound * s, const float * in, float * outL, float * outR, uint32_t frames);

#endif
