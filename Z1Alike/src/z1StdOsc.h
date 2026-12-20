/*
 * Z1Alike - the Standard oscillator (saw and pulse), in the instrument's fixed point and in floating point.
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
// Notes: Docs/code-notes/z1StdOsc.md - "// notes §k" refers there.

#ifndef __Z1_STD_OSC_H__
#define __Z1_STD_OSC_H__

#include <stdbool.h>
#include <stdint.h>

// The Standard oscillator's controls, in the panel's units
typedef struct {
    bool   pulse;       // Wave: false SAW, true PULSE
    double edge;        // 0..99
    double waveLevel;   // 0..99
    double rampLevel;   // 0..99, the Triangle Level
    double sineLevel;   // 0..99, notes §6: the sine at every pitch
    double phaseShift;  // -99..99, notes §7: the Triangle Phase Shift
    double waveForm;    // -99..99
} tZ1StdOscSound;

// notes §2: the words the controls and the pitch set; 1.0 is 2^31
typedef struct {
    int32_t inc;        // a sample's step of the phase, a cycle being 2^32
    int32_t edge;
    int32_t half;       // +1/2 for SAW, -1/2 for PULSE
    int32_t sine;       // the weights of the sine, the ramp and the two saws
    int32_t ramp;
    int32_t wave;
    int32_t doubled;   // a pulse: the wave products doubled, notes §8
    int32_t form;      // Wave Form, which the second saw's phase glides to
    int32_t sineLevel; // notes §6: the Sine Level, at four times the ramp's sine
    int32_t shift;     // notes §7: the sine's phase against the saw's, a cycle being 2^32
} tZ1StdOscWords;

// One oscillator's running state, for both arithmetics
typedef struct {
    int32_t phase, form;
    double  fphase, fform;
} tZ1StdOsc;

// notes §2: increment is the phase's step a sample with a cycle running -1..1
tZ1StdOscWords z1_std_osc_words(const tZ1StdOscSound * sound, double increment);

// notes §1, §2: the Edge word for a pitch, and a -1..1 phase (a 32-bit word in the fixed point, 1.0 = 2^31 for the
// edge in the float) shaped by it near the wrap; z1ModOsc's Ring carrier uses the same
int32_t z1_std_osc_edge_word(double edge, double increment);
int32_t z1_std_osc_shaped(int32_t phase, int32_t edge);
double z1_std_osc_shaped_float(double phase, double edge);

// notes §1: Wave Form's glide, once an instrument sample, for both arithmetics
void z1_std_osc_glide(tZ1StdOsc * o, const tZ1StdOscWords * w);

// notes §1: one sample, -1..1, in the instrument's arithmetic or in floating point
double z1_std_osc_fixed(tZ1StdOsc * o, const tZ1StdOscWords * w);
double z1_std_osc_float(tZ1StdOsc * o, const tZ1StdOscWords * w);

// the phase both arithmetics start a note from
void z1_std_osc_reset(tZ1StdOsc * o);
void z1_std_osc_restart(tZ1StdOsc * o);   // voices notes §70: Osc Reset - the phase alone; the form glides on

#endif // __Z1_STD_OSC_H__
