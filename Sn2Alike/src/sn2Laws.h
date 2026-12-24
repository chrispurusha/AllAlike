/*
 * Sn2Alike - the laws from the dials to the voice.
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
// Notes: Docs/code-notes/sn2Laws.md - "// notes §k" refers there.

#ifndef __SN2_LAWS_H__
#define __SN2_LAWS_H__

#include <stdbool.h>
#include <stdint.h>

#define SN2_LFO_SYNCS    (34)

// notes §3: what one step (four samples) of an envelope does at a dial's setting, as a fraction of full scale
typedef enum {
    eSn2EnvDelay = 0,
    eSn2EnvAttack,
    eSn2EnvDecay,
    eSn2EnvRelease,
    eSn2EnvTime,
    eSn2EnvRate
} tSn2EnvLaw;

// moved: the dial steps the key takes off
double sn2_env_step(tSn2EnvLaw law, double dial, int moved);
int sn2_env_key_moves(int note, int track, bool attack);
// notes §5: a glide every SN2_ENV_TICK samples - semitones, and the part of what is left
void sn2_glide_law(double time, bool curved, double interval, double * step, double * share);
// notes §6: an LFO's smoothing, against its own step; 0 none
double sn2_lfo_soften(double dial);
// notes §7: an envelope's level at a velocity (0..1) and its velocity depth
double sn2_velocity_law(double velocity, double depth);
// notes §8: what one step of an LFO's delay does
double sn2_lfo_delay_step(double dial, bool fadeOut);
// notes §9: an LFO's speed locked to 120 beats a minute, by its setting
double sn2_lfo_sync_hz(int sync);
// notes §10: a unison voice's cents off
int sn2_unison_cents(int voices, int which, int detune);

#endif // __SN2_LAWS_H__
