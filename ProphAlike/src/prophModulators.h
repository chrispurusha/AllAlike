/*
 * ProphAlike - the modulators: EG 1-4 and LFO 1-4.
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
// Notes: Docs/code-notes/prophModulators.md - "// notes §k" refers there.

#ifndef __PROPH_MODULATORS_H__
#define __PROPH_MODULATORS_H__

#include <stdbool.h>
#include <stdint.h>

#define PROPH_MOD_EGS     (4)
#define PROPH_MOD_LFOS    (4)

// notes §1: one of EG 1-4, levels -1..1, times the panel's 0..99
typedef struct {
    double   start, attackLevel, breakPoint, sustain, releaseLevel;
    uint32_t attack, decay, slope, release;
    double   velocityLevel;   // -99..99, notes §7
    double   velocityTime[4]; // -99..99 for Attack, Decay, Slope, Release, notes §8
} tProphModEgSound;

typedef enum {
    eProphModEgIdle = 0,
    eProphModEgAttack,
    eProphModEgDecay,
    eProphModEgSlope,
    eProphModEgSustain,
    eProphModEgRelease,
    eProphModEgDone
} tProphModEgStage;

typedef struct {
    tProphModEgStage stage;
    double           level, from, to, ms, length;   // ms: into the segment; length: the segment's
    double           gain;                          // notes §7: from the note's velocity
    double           timeMs[4];                     // notes §8: Attack, Decay, Slope, Release for this note
    double           value;                         // level x gain: what it modulates by
} tProphModEg;

// notes §3: one of LFO 1-4
typedef struct {
    uint32_t wave;      // 0..29
    bool     keySync;
    uint32_t mode;      // ON, OFF, BOTH
    uint32_t frequency; // 0..199
    double   offset;    // -1..1
    uint32_t delay;     // 0..99
    int32_t  fade;      // -99..99
} tProphModLfoSound;

typedef struct {
    uint16_t phase;
    double   ticks;     // fractions of a tick to come
    double   held;      // the random waves' value
    double   age;       // ms since the note began
    double   value;
    uint32_t seed;
} tProphModLfo;

// velocity 0..1, used only as the key goes down
void proph_mod_eg_gate(tProphModEg * eg, const tProphModEgSound * sound, bool on, double velocity);
double proph_mod_eg_advance(tProphModEg * eg, const tProphModEgSound * sound, double ms);

void proph_mod_lfo_start(tProphModLfo * lfo, const tProphModLfoSound * sound, uint32_t seed);
double proph_mod_lfo_advance(tProphModLfo * lfo, const tProphModLfoSound * sound, double ms);

// notes §5: semitones at a pitch modulation intensity, -99..99
double proph_pitch_intensity(double intensity);

#endif // __PROPH_MODULATORS_H__
