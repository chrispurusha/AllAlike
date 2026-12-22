/*
 * TiAlike - the effects.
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
// Notes: Docs/code-notes/tiEffects.md - "// notes §k" refers there.

#ifndef __TI_EFFECTS_H__
#define __TI_EFFECTS_H__

#include <stdbool.h>
#include <stdint.h>

#include "tiChorus.h"
#include "tiLfo.h"

#define TI_CHORUS_LINE      (16384)

#define TI_DIST_DELAY       (26)
#define TI_DELAY_LINE       (262144)
#define TI_REVERB_LINE      (16382)
#define TI_REVERB_PRE       (65536)
#define TI_BANK_LINE        (16384)
#define TI_EFFECTS_BLOCK    (256)

typedef struct {
    double b0, b1, b2, a1, a2;
    double x1[2], x2[2], y1[2], y2[2];
} tTiBiquad;

typedef struct {
    double    rate;
    tTiBiquad low, mid, high;
    uint8_t   lowKey[2], midKey[3], highKey[2];   // what the coefficients were made from
    uint8_t   ready;
    bool      wasOn[6];
    // notes §9: the reverb
    float     verbX[TI_REVERB_LINE];
    int32_t   verbR[4], verbIn;
    int       verbN[4], verbIndex, verbTable[38];
    uint8_t   verbRoom;
    float     verbPre[TI_REVERB_PRE];
    uint32_t  verbPreAt, verbHalf;
    double    verbTone[4], verbSum, verbLast[2], verbMid[2];
    bool      delayAllowed, reverbAllowed;   // notes §8: the plug-in's global switches
    double    bpm;
    float     delayLine[2][TI_DELAY_LINE];
    uint32_t  delayAt;
    double    distState[2];
    double    distLast[2];
    double    distHigh[2];
    double    distHeld[2];
    double    distFrom[2], distRamp[2];   // tiEffects notes §2a: Quality's glide between held values
    double    treble[2];
    double    highCut[2][2];
    double    odState[2][6][4];   // tiEffects notes §2b: each Overdrive stage's memory
    float     distLine[2][TI_DIST_DELAY];
    uint32_t  distAt[2];
    // notes §3: the phaser
    double    phaseLfo;
    double    apState[2][6][4];   // each section's last two inputs and last two outputs
    double    phaserLast[2];      // each side's output a sample ago, fed back into its input
    double    apA1[2], apA2[2];   // notes §14: each side's coefficients, the same for all its sections
    uint32_t  phaserLeft;
    // notes §5: the character curves
    tTiBiquad character[8];
    double    boost[2];
    double    cabinet[2][4];
    double    widener[6];
    // notes §6: the filter bank
    double    bankPhase;
    double    hilbert[2][8][4];
    double    hilbertDelay[2];
    double    bankState[2][8][2];
    float     bankLine[2][TI_BANK_LINE];
    uint32_t  bankAt[2];
    uint8_t   characterType;
    // notes §4: the chorus
    double    chorusLfo;
    float     chorusLine[2][TI_CHORUS_LINE];
    uint32_t  chorusAt;
    double    chorusDelay, chorusSwing; // notes §13: glided toward the bytes' values, so a modulated step does not zipper
    bool      chorusGliding;
    tTiChorus chorusType;               // notes §26: the types after Classic
    uint8_t   chorusWas;
    // notes §25: the other modulated effects' settings, glided per sample from their per-block bytes
    double    phaserNow[5];    // mix, depth, frequency, feedback, spread - as bytes
    double    delayNow[6];     // wet, dry, feedback, left and right taps in samples, Colour's q
    double    delayTone[2][2]; // notes §25a: Colour's last input and output, each line
    double    delayColour;     // notes §25a: Colour as the matrix moves it, unrounded; below 0, the byte
    double    delayColourNow;  // the value this block uses
    double    delaySendDial;   // notes §8: Send as the dial has it, which sets the dry level; below 0, the byte
    double    delayTime;       // tiVoices notes §22c: Delay Time as the matrix moves it, unrounded; below 0, the byte
    tTiLfo    delayLfo;        // notes §8a
    double    tapeBand[4][4];  // notes §8b: Bandwidth's two high-pass and two low-pass poles - each line's loop, then each line's input
    double    tapeAt[2];       // its two read points, in samples, gliding
    bool      tapeSet;
    double    verbNow[12];     // wet, dry, pre-delay, low pass, high pass, then the tank's seven coefficients
    bool      phaserGliding, delayGliding, verbGliding;
    double    volume;          // notes §2: Patch Volume at the end of the last block
    bool      volumeSet;
    bool      past;            // voices notes §45: what comes in is heard beside the effects, which only ring out
    float     aside[2][TI_EFFECTS_BLOCK];
    bool      fromVolume;      // voices notes §45: the chain is joined at the volume, past the filter bank and distortion
} tTiEffects;

#define TI_DIST_CURVES    (25)


// notes §2: laws the saturation curves of the same names share
double ti_dist_corner(bool low, double intensity);
double ti_dist_high_pass_pole(double amount, double rate);
double ti_dist_step(double intensity);
double ti_dist_hold(double intensity);
// The dials' laws, as the panel's units read them
double ti_eq_db(uint8_t byte);                  // notes §1 ...
double ti_eq_low_hz(double dial);
double ti_eq_mid_hz(double dial);
double ti_eq_high_hz(double dial);
double ti_chorus_rate(double dial);             // notes §13: Hz, the Phaser's too
double ti_delay_seconds(double time, bool tape);
double ti_reverb_predelay_seconds(double dial);
void ti_effects_init(tTiEffects * e, double rate);
void ti_effects_reset(tTiEffects * e);   // notes §15
// The Single's pages A, B and C
void ti_effects_render(tTiEffects * e, const uint8_t * pageA, const uint8_t * pageB, const uint8_t * pageC, double volume, float * left, float * right, uint32_t frames);

#endif // __TI_EFFECTS_H__
