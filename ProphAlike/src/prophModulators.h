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
    double   keyTime[4];      // -99..99, the same four, notes §8a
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
    double           level, from, to;
    int32_t          tick, ticks;                   // notes §2a: steps into the segment, and its whole count
    double           wait;                          // ms to the next step
    bool             unheard;                       // notes §2a: the first step after a key has yet to pass
    double           gain;                          // notes §7: from the note's velocity
    int32_t          steps[4];                      // notes §8: Attack, Decay, Slope, Release for this note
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
    int32_t  ampSource; // Amplitude Mod.Source, a mod source number (voices notes §26)
    double   ampIntensity;
    int32_t  keyTrack;  // notes §3a: Frequency KBD TRK, -99..99
    double   freqCc1;   // Frequency CC#1 Control, -99..99
    int32_t  freqSource;
    double   freqIntensity;
} tProphModLfoSound;

typedef struct {
    uint16_t phase;
    uint16_t previous;   // the phase a tick before: the random waves draw at its crossings
    uint16_t random;     // notes §4: the random register
    int16_t  raw;        // the wave this tick
    int32_t  delayCount; // notes §6: ticks of Delay to go; negative, a Delay before fading out
    int32_t  fadeLevel;  // 0..0x7FFF
    double   ticks;      // fractions of a tick to come
    double   value;
} tProphModLfo;

// velocity 0..1, used only as the key goes down
void proph_mod_eg_gate(tProphModEg * eg, const tProphModEgSound * sound, bool on, double velocity, double note);
void proph_mod_eg_start_at(tProphModEg * eg, const tProphModEgSound * sound, double value);   // voices notes §47
double proph_mod_eg_advance(tProphModEg * eg, const tProphModEgSound * sound, double ms);

void proph_mod_lfo_start(tProphModLfo * lfo, const tProphModLfoSound * sound, uint32_t seed);
// frequencyMod -0x7FFF..0x7FFF (notes §3a)
double proph_mod_lfo_advance(tProphModLfo * lfo, const tProphModLfoSound * sound, double ms, int32_t frequencyMod);
int32_t proph_mod_lfo_key_track(int32_t keyTrack, double note);
int32_t proph_mod_word(double v);
uint16_t proph_mod_random(uint16_t r);   // notes §4: the instrument's 16-bit random register, one step

// notes §5: semitones at a pitch modulation intensity, -99..99
double proph_pitch_intensity(double intensity);

#endif // __PROPH_MODULATORS_H__
