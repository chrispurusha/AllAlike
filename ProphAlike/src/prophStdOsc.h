/*
 * ProphAlike - the Standard oscillator (saw and pulse).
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
// Notes: Docs/code-notes/prophStdOsc.md - "// notes §k" refers there.

#ifndef __PROPH_STD_OSC_H__
#define __PROPH_STD_OSC_H__

#include <stdbool.h>

// The Standard oscillator's controls, in the panel's units
typedef struct {
    bool   pulse;       // Wave: false SAW, true PULSE
    double edge;        // 0..99
    double waveLevel;   // 0..99
    double rampLevel;   // 0..99
    double waveForm;    // -99..99
} tProphStdOscSound;

// notes §2: what the controls and the pitch ask of the wave
typedef struct {
    double step;               // of the phase, a cycle being 2
    double slope;              // of the saws' corners
    double second;             // the second saw: 1/2 added, or -1/2 for a pulse
    double saws, ramp, sine;   // levels
    double form;               // the second saw's phase against the first
} tProphStdOscSet;

typedef struct {
    double phase, form;
} tProphStdOsc;

// increment: the phase's step a sample, a cycle running -1..1
tProphStdOscSet proph_std_osc_set(const tProphStdOscSound * sound, double increment);

// notes §3: Wave Form's glide, once a sample of the engine's rate
void proph_std_osc_glide(tProphStdOsc * o, const tProphStdOscSet * s);

// one sample, -1..1
double proph_std_osc_next(tProphStdOsc * o, const tProphStdOscSet * s);

void proph_std_osc_reset(tProphStdOsc * o);

// voices notes §49: Osc Reset - the phase alone; Wave Form's glide runs on
void proph_std_osc_restart(tProphStdOsc * o);

#endif // __PROPH_STD_OSC_H__
