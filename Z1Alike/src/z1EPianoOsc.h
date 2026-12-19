/*
 * Z1Alike - the E.Piano model: a struck tine and its overtone, heard through a magnetic pickup.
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

// Notes: Docs/code-notes/z1EPianoOsc.md - "// notes §k" refers there.

#ifndef __Z1_EPIANO_OSC_H__
#define __Z1_EPIANO_OSC_H__

#include <stdbool.h>
#include <stdint.h>

// The E.Piano's controls, in the panel's units
typedef struct {
    double force;            // 0..99
    int    velocityCurve;    // -1 "--", the Force alone; 0..99 a curve
    double width;            // 0..99
    double click;            // 0..99 (notes §9)
    double decay, release;   // 0..99
    double overtoneLevel, overtoneFreq, overtoneDecay;
    double pickup;           // 0..99
    int    pickupSource;     // an engine mod source number
    double pickupAmount;     // -99..99
    double lowFreq, lowGain; // 0..49; dB
} tZ1EPianoOscSound;

// notes §1: the per-block values
typedef struct {
    double   inc, overtoneInc;                         // the tine's and the overtone's steps a sample, a cycle being 1
    double   swing, overtone;                          // the tine's amplitude at the strike in the pickup's widths; the overtone's against it
    double   offset;                                   // the pickup's place beside the tine
    double   tineFall, overtoneFall;                   // each amplitude's factor a sample
    double   gain;                                     // the flux's change a sample to the oscillator's word
    double   s0, s1, sa;                               // notes §6: the Low EQ
    bool     shelfOn;
    double   clickAmp, clickLen, clickRise, clickPole; // notes §9: in pickup widths; samples; samples; a pole a sample
    uint32_t clickSeed;
} tZ1EPianoOscWords;

typedef struct {
    double   phase, overtonePhase;
    double   tine, overtone;      // each amplitude, 1 at the strike
    double   flux;                // the pickup's flux a sample ago
    double   shelfX, shelfY;
    bool     struck;
    double   clickAt, clickLp[3];   // notes §9: samples since the strike; the noise's three poles
    uint32_t clickSeed;
} tZ1EPianoOsc;

// notes §1: increment is the note's step a sample with a cycle running -1..1; pickupMod 15-bit signed (32767 full)
tZ1EPianoOscWords z1_epiano_osc_words(const tZ1EPianoOscSound * sound, double increment, double rate, double velocity, bool held, int32_t pickupMod);

double z1_epiano_osc_next(tZ1EPianoOsc * o, const tZ1EPianoOscWords * w);

void z1_epiano_osc_strike(tZ1EPianoOsc * o);   // notes §2: the hammer strikes the tine again
void z1_epiano_osc_reset(tZ1EPianoOsc * o);

#endif // __Z1_EPIANO_OSC_H__
