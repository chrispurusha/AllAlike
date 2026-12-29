/*
 * Z1Alike - the Standard oscillator (saw and pulse).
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

// notes §2: what the controls and the pitch ask
typedef struct {
    double step;       // of the phase a sample, a cycle being 2
    double slope;      // notes §13: how steeply a saw's corner falls
    double second;     // the second saw's weight: 1/2 for SAW, -1/2 for PULSE
    double saws, ramp, sine;
    double form;       // Wave Form, which the second saw's phase glides to
    double shift;      // notes §7: the triangle's and the sine's phase against the saws'
} tZ1StdOscSet;

typedef struct {
    double phase, form;
} tZ1StdOsc;

// notes §2: increment is the phase's step a sample with a cycle running -1..1
tZ1StdOscSet z1_std_osc_set(const tZ1StdOscSound * sound, double increment);
void z1_std_osc_glide(tZ1StdOsc * o, const tZ1StdOscSet * s);   // Wave Form's, once an engine sample
double z1_std_osc_next(tZ1StdOsc * o, const tZ1StdOscSet * s);  // notes §1: one sample, -1..1
void z1_std_osc_reset(tZ1StdOsc * o);
void z1_std_osc_restart(tZ1StdOsc * o);                         // voices notes §70: Osc Reset - the phase alone

#endif // __Z1_STD_OSC_H__
