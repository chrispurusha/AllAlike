/*
 * Z1Alike - the Organ model: three drawbars on the harmonics of a base an octave below the note, with percussion.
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

// Notes: Docs/code-notes/z1OrganOsc.md - "// notes §k" refers there.

#ifndef __Z1_ORGAN_OSC_H__
#define __Z1_ORGAN_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_ORGAN_BARS    (3)

typedef struct {
    int    wave;            // 0 Sine1, 1 Sine2, 2 Sine3, 3 Triangle
    double harmonics;       // 0..15: harmonic 1..16 of the base
    double fine;            // -99..99
    double level;           // 0..99
    int    levelSource;     // an engine mod source number
    double levelAmount;     // -99..99
    double percussion;      // 0..99
} tZ1OrganBar;

typedef struct {
    tZ1OrganBar bar[Z1_ORGAN_BARS];
    bool        multi;      // Trigger Mode
    double      decay;      // 0..99
    int         percussionSource;
    double      percussionAmount;
} tZ1OrganOscSound;

// notes §1: the per-block values
typedef struct {
    double inc[Z1_ORGAN_BARS];      // each bar's step a sample, a cycle being 1
    double level[Z1_ORGAN_BARS];    // its steady amplitude
    double strike[Z1_ORGAN_BARS];   // its percussion's amplitude at the strike
    int    wave[Z1_ORGAN_BARS];
    double fall;                    // notes §3: the percussion's step towards its target a sample
} tZ1OrganOscWords;

typedef struct {
    double phase[Z1_ORGAN_BARS];
    double percussion;              // notes §3: 1 at the strike, falling past 0 to -PERC_UNDER
} tZ1OrganOsc;

// notes §1: increment is the note's step a sample with a cycle running -1..1; the modulators are 15-bit signed (32767 full)
tZ1OrganOscWords z1_organ_osc_words(const tZ1OrganOscSound * sound, double increment, double rate, const int32_t levelMods[Z1_ORGAN_BARS], int32_t percussionMod);

double z1_organ_osc_next(tZ1OrganOsc * o, const tZ1OrganOscWords * w);

double z1_organ_osc_phase(const tZ1OrganOsc * o);   // the first bar's phase, -1..1

void z1_organ_osc_strike(tZ1OrganOsc * o);          // notes §3: a note starts the percussion again
void z1_organ_osc_reset(tZ1OrganOsc * o);

// notes §1: a new note's start, the bars past the first at a random phase drawn from seed
void z1_organ_osc_start(tZ1OrganOsc * o, uint32_t * seed);
void z1_organ_osc_restart(tZ1OrganOsc * o, uint32_t * seed);   // voices notes §70: Osc Reset - the bars' phases as a start sets them

#endif // __Z1_ORGAN_OSC_H__
