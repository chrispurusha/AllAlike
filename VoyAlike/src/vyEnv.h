/*
 * VoyAlike - the envelope generator (both envelopes).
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
// Notes: Docs/code-notes/vyEnv.md - "// notes §k" refers there.

#ifndef __P2_ENV_H__
#define __P2_ENV_H__

#include <stdbool.h>

typedef enum {
    eVyEnvIdle = 0,
    eVyEnvAttack,
    eVyEnvDecay,
    eVyEnvRelease
} tVyEnvStage;

typedef struct {
    tVyEnvStage stage;
    double      level;         // 0..1, the generator\'s own level (the VCA curve is applied after)
    double      phase;         // attack: 0..1 along the curve
    double      attackFrom;    // the level the attack started from (a retrigger mid-release)
    bool        rising;        // D-D loop: decaying back up towards full
    double      timeScale;     // notes §6: decay and release times x this (the filter envelope's are slower)
} tVyEnv;

typedef enum {
    eVyLoopOff = 0,
    eVyLoopAttackDecay,        // A-D: attack again from the sustain level, once decay has reached it
    eVyLoopDecayDecay          // D-D: between full and the sustain level, both ways at the decay rate
} tVyEnvLoop;

double vy_env_attack_seconds(double value);      // to −1 dB
double vy_env_decay_seconds(double value);       // to −40 dB; release uses the same law
double vy_env_decay_value(double seconds);       // the value whose decay takes these seconds to −40 dB
double vy_env_sustain_level(double value);       // the generator's level, 0..1
double vy_env_decay_seconds_for_tau(double tau); // to -40 dB, at sustain 0, for a decay's time constant
double vy_vca_gain(double x);                    // the VCA curve, of envelope × volume, 0..1

void vy_env_reset(tVyEnv * e);
void vy_env_gate_on(tVyEnv * e);
void vy_env_gate_off(tVyEnv * e);
// One step of dt seconds with the four dial values (0..127); returns the level.
double vy_env_step(tVyEnv * e, double dt, double attack, double decay, double sustain, double release, tVyEnvLoop loop);

#endif // __P2_ENV_H__
