/*
 * Z1Alike - the envelopes.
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
// Notes: Docs/code-notes/z1Envelope.md - "// notes §k" refers there.

#ifndef __TI_ENVELOPE_H__
#define __TI_ENVELOPE_H__

#include <stdbool.h>

typedef enum {
    eTiEnvIdle = 0,
    eTiEnvAttack,
    eTiEnvDecay,
    eTiEnvSustain,
    eTiEnvGlide,      // notes §6: to a sustain level changed while it is held
    eTiEnvRelease
} tZ1EnvStage;

// notes §1: the four controls as per-sample steps at one sample rate
typedef struct {
    double attackStep;     // added
    double decayMul;       // multiplied, down to sustain
    double sustain;        // level
    double releaseMul;
    double glideStep;
    double gapMul;         // notes §8: the decay's own approach, which starts the hold
    double gapSustain;
    double holdSamples;    // INFINITY: held until the key is let go
    double fallMul;        // 1: a level sustain
    double riseStep;       // 0: no rise
} tZ1EnvShape;

typedef struct {
    tZ1EnvStage stage;
    double      level;     // 0..1, the amplifier's gain
    double      held;      // the sustain level the sustain stage started from
    double      gap;       // notes §8: decay distance still to close before the hold starts
    double      left;      // samples of hold to go, once it has started
    bool        holding;
} tZ1Env;

// The panel's 0..127 for Attack, Decay, Sustain, Release, Sustain Time and Rate; squared: the amplifier's Sustain (notes §3)
void z1_env_shape(double attack, double decay, double sustain, double release, double sustainTime, double sustainRate, bool squared, double sampleRate, tZ1EnvShape * shape);
void z1_env_gate(tZ1Env * env, bool on);                     // on: attack from where it is; off: release
double z1_env_next(tZ1Env * env, const tZ1EnvShape * shape); // one sample on

static inline bool z1_env_idle(const tZ1Env * env) {
    return env->stage == eTiEnvIdle;
}

// envelope notes §10: the instrument's amp EG - Start, Attack to its level, Decay to the Break Point, Slope to Sustain,
// Release - straight segments; levels 0..1, times in samples (an approximate law until measured)
typedef enum {
    eZ1EgIdle = 0,
    eZ1EgAttack,
    eZ1EgDecay,
    eZ1EgSlope,
    eZ1EgSustain,
    eZ1EgRelease
} tZ1EgStage;

typedef struct {
    double start, attackLevel, breakPoint, sustain;
    double attack, decay, slope, release;   // samples
} tZ1EgShape;

typedef struct {
    tZ1EgStage stage;
    double     level, from, at;      // at: samples into the segment
} tZ1Eg;

// the panel's 0..99 for each control
void z1_eg_shape(double start, double attack, double attackLevel, double decay, double breakPoint, double slope, double sustain, double release, double sampleRate, tZ1EgShape * shape);
void z1_eg_gate(tZ1Eg * eg, const tZ1EgShape * shape, bool on);
double z1_eg_next(tZ1Eg * eg, const tZ1EgShape * shape);

static inline bool z1_eg_idle(const tZ1Eg * eg) {
    return eg->stage == eZ1EgIdle;
}

#endif // __TI_ENVELOPE_H__
