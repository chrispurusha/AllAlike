/*
 * AllAlike - a digitally controlled oscillator's period and pulse width.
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
// Notes: Docs/code-notes/pvDco.md - "// notes §k" refers there.

#include <math.h>

#include "pvDco.h"

// notes §1
static uint32_t base_period(int32_t semitoneInOctave) {
    double hz = 440.0 * pow(2.0, ((double)semitoneInOctave - 105.0) / 12.0);

    return (uint32_t)floor((2.0 * PV_DCO_CLOCK_HZ) / hz);
}

// notes §2
uint32_t pv_dco_period_ticks(int32_t pitch) {
    if (pitch < 0) {
        pitch = 0;
    } else if (pitch > PV_PITCH_MAX) {
        pitch = PV_PITCH_MAX;
    }
    int32_t  semitone = pitch / PV_PITCH_PER_SEMITONE;
    int32_t  fraction = pitch % PV_PITCH_PER_SEMITONE;
    int32_t  note     = semitone % 12;
    int32_t  octave   = semitone / 12;
    uint32_t base     = base_period(note);
    uint32_t slope    = base - base_period(note + 1);

    return (base - ((slope * (uint32_t)fraction) >> 8)) >> (octave + 1);
}

// notes §3
// notes §3
double pv_dco_pulse_fraction(int32_t width) {
    if (width <= 0) {
        return 0.0;
    }

    if (width >= PV_WIDTH_SQUARE) {
        return 0.5;
    }

    if (width > PV_WIDTH_MAX) {
        width = PV_WIDTH_MAX;
    }
    return (double)(((uint32_t)(width + 0x200) * (uint32_t)width) >> 15) / 65536.0;
}
