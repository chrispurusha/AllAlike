/*
 * TiAlike - the envelopes.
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
// Notes: Docs/code-notes/tiEnvelope.md - "// notes §k" refers there.

#ifndef __TI_ENVELOPE_H__
#define __TI_ENVELOPE_H__

#include <stdbool.h>
#include <stdint.h>

#define TI_ENV_TICKS    (46875.0 / 4.0)   // notes §1: a second

typedef enum {
    eTiEnvIdle = 0,
    eTiEnvAttack,
    eTiEnvDecay,
    eTiEnvSustain,
    eTiEnvGlide,      // notes §6: to a sustain level changed while it is held
    eTiEnvRelease
} tTiEnvStage;

// notes §1: the five controls as per-sample steps at one sample rate
typedef struct {
    double  attackStep;    // added
    double  decayMul;      // multiplied, down to sustain
    double  sustain;       // level
    double  slopeStep;     // notes §4: rising, added up to the top; 0 when falling or held
    double  slopeMul;      // falling, multiplied down to the floor; 1 when rising or held
    double  releaseMul;
    double  glideStep;
    bool    sustainHeld;   // notes §6: something moves Sustain - the level is the sustain at every update, no slope
    double  start, top;    // notes §7: where a note from silence starts; where Attack stops
    // notes §7: Fixed - the instrument's own arithmetic, every 16 samples
    bool    fixed;
    int64_t attackRate, decayRate, slopeRate, releaseRate;  // per update, in the level's high word
    int64_t sustainWord;
    int64_t startWord, topWord;                             // where a note from silence starts; where Attack stops
} tTiEnvShape;

typedef struct {
    tTiEnvStage stage;
    double      level;     // 0..1, the amplifier's gain
    double      held;      // the sustain level the sustain stage started from
    double      raw;       // notes §7a: Float - the level its closed forms reach, sample by sample, before the update line
    int64_t     acc;       // notes §7: Fixed - the level as a 48-bit word
    uint32_t    count;     // samples since the last update
    double      from, to;  // notes §7: the levels of the last two updates, a line between them sample by sample
    bool        started;
} tTiEnv;

// notes §8: the input follower's part of an envelope - it shares the envelope's level word
typedef struct {
    int64_t  smooth;  // the level after Attack, a word
    int64_t  peak;    // the loudest group of eight since the last update
    double   sum;     // the group being counted
    uint32_t count;
} tTiFollower;

// The panel's 0..127 for Attack, Decay, Sustain, Sustain Time (64 holds) and Release
void ti_env_shape(double attack, double decay, double sustain, double sustainTime, double release, double sampleRate, bool amplifier, tTiEnvShape * shape);
bool ti_env_update_due(const tTiEnv * env, const tTiEnvShape * shape, uint32_t frame);
void ti_env_shape_fixed(double attack, double decay, double sustain, double sustainTime, double release, double sampleRate, bool amplifier, tTiEnvShape * shape); // notes §7: amplifier false for the filter's and envelopes 3 and 4
int64_t ti_env_fall_curve(int64_t position);                                                                                                                      // tiLfo notes §1
double ti_env_sustain_level(double dial);                                                                                                                         // notes §4, the curve Osc Volume and the mix levels also use
double ti_env_mix_level(double dial);                                                                                                                             // notes §4a
void ti_env_gate(tTiEnv * env, bool on);                                                                                                                          // on: attack from where it is; off: release
double ti_env_next(tTiEnv * env, const tTiEnvShape * shape);                                                                                                      // one sample on

// notes §8: frames of input in, the level a filter envelope would have at their end; shape must be a fixed one, and
// exact keeps the instrument's own noise while the envelope decays
double ti_env_follow(tTiEnv * env, tTiFollower * f, const tTiEnvShape * shape, const float * in, uint32_t frames, bool exact);

static inline bool ti_env_idle(const tTiEnv * env) {
    return env->stage == eTiEnvIdle;
}

#endif // __TI_ENVELOPE_H__
