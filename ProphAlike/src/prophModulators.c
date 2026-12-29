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

#include <math.h>
#include "prophModulators.h"

#include "../../Shared/pzParts.h"

#define COUNT(a)    ((int)(sizeof(a) / sizeof((a)[0])))
#define LFO_TICK_MS      (195.0 / 48.0)      // notes §3: the control rate

#define LFO_HERTZ_MS     (4.0)               // notes §3: the tick its hertz are counted against
#define LFO_LEAST        (1.0 / 65536.0)
#define EG_STEP_MS       (4.0)               // notes §2a: the steps a segment is counted in
#define EG_FIRST_MS      (7.5)               // from a key down to the first step
#define EG_RELEASE_MS    (1.6)               // and from a key up

// notes §2a: `held` is the step a segment spends where the last one ended
static void eg_segment(tProphModEg * eg, tProphModEgStage stage, double to, int32_t steps, bool held) {
    eg->stage = stage;
    eg->from  = eg->level;
    eg->to    = to;
    eg->tick  = held ? -1 : 0;
    eg->ticks = steps;
}

static double eg_ms(uint32_t time) {   // notes §1: Attack, Decay, Slope and Release 0..99
    static const double kMs[][2] = {{0, 4}, {20, 100}, {40, 500}, {70, 5000}, {99, 30000}};

    return pz_along(kMs, COUNT(kMs), time);
}

// notes §8, §8a: a time setting in steps, shortened by its velocity control and moved by the key
static int32_t eg_steps(uint32_t time, double control, double velocity, double keyControl, double note) {
    double w    = (control >= 0.0) ? (1.0 - (velocity * velocity)) : (1.0 - ((1.0 - velocity) * (1.0 - velocity)));
    double x    = fmin(1.0, fmax(-1.0, pz_share(keyControl) * (note - 60.0) / 12.0));
    double key  = (x >= 0.0) ? (1.0 + (4.0 * x)) : (1.0 + x);
    double full = ceil((eg_ms(time) / EG_STEP_MS) - 1e-9);

    return (int32_t)fmax(1.0, floor((full * (1.0 - (fabs(pz_share(control)) * w)) * key) + 1e-9));
}

// notes §1: a key starts the EG from its Start level; letting go releases it from wherever it is
void proph_mod_eg_gate(tProphModEg * eg, const tProphModEgSound * sound, bool on, double velocity, double note) {
    if (on) {
        double c = fmin(1.0, fabs(sound->velocityLevel) / 99.0);

        eg->gain     = (sound->velocityLevel >= 0.0) ? (1.0 - (c * (1.0 - velocity))) : (1.0 - (c * velocity));  // notes §7
        eg->steps[0] = eg_steps(sound->attack, sound->velocityTime[0], velocity, sound->keyTime[0], note);
        eg->steps[1] = eg_steps(sound->decay, sound->velocityTime[1], velocity, sound->keyTime[1], note);
        eg->steps[2] = eg_steps(sound->slope, sound->velocityTime[2], velocity, sound->keyTime[2], note);
        eg->steps[3] = eg_steps(sound->release, sound->velocityTime[3], velocity, sound->keyTime[3], note);
        eg->level    = sound->start;
        eg->wait     = EG_FIRST_MS + LFO_TICK_MS;
        eg->unheard  = true;

        if ((sound->start == 0.0) && (sound->attack == 0)) {   // notes §2a: no attack at all
            eg->level = sound->attackLevel;
            eg_segment(eg, eProphModEgDecay, sound->breakPoint, eg->steps[1], false);
        } else {
            eg_segment(eg, eProphModEgAttack, sound->attackLevel, eg->steps[0], false);
        }
        eg->value    = eg->level * eg->gain;
    } else if ((eg->stage != eProphModEgIdle) && (eg->stage != eProphModEgDone)) {
        eg->wait    = EG_RELEASE_MS;
        eg->unheard = false;
        eg_segment(eg, eProphModEgRelease, sound->releaseLevel, eg->steps[3], false);
    }
}

// voices notes §47: the attack just started goes on from `value` (level x gain) - never below where a fresh note
// starts - and takes only the share of its time still to go, as a rate-based envelope would
void proph_mod_eg_start_at(tProphModEg * eg, const tProphModEgSound * sound, double value) {
    if ((eg->stage != eProphModEgAttack) || (eg->gain <= 0.0)) {
        return;
    }
    double now  = value / eg->gain;
    double span = eg->to - sound->start;

    now       = (span >= 0.0) ? fmax(now, sound->start) : fmin(now, sound->start);

    if (fabs(span) > 1e-9) {
        eg->ticks = (int32_t)fmax(1.0, ceil(eg->ticks * fmin(1.0, fmax(0.0, (eg->to - now) / span))));
    }
    eg->level = eg->from = now;
    eg->value = now * eg->gain;
}

// notes §2: every segment eases out, (1 - (1 - u)^2) of the way from where it began
static void eg_step(tProphModEg * eg, const tProphModEgSound * sound) {
    eg->tick++;

    double u = 1.0 - ((double)eg->tick / eg->ticks);

    eg->level = eg->from + ((eg->to - eg->from) * (1.0 - (u * u)));

    if (eg->tick < eg->ticks) {
        return;
    }

    switch (eg->stage) {
        case eProphModEgAttack:
            eg_segment(eg, eProphModEgDecay, sound->breakPoint, eg->steps[1], true);
            break;

        case eProphModEgDecay:
            eg_segment(eg, eProphModEgSlope, sound->sustain, eg->steps[2], true);
            break;

        case eProphModEgSlope:
            eg->stage = eProphModEgSustain;
            break;

        default:
            eg->stage = eProphModEgDone;
            break;
    }
}

// notes §2a: in the instrument's steps
double proph_mod_eg_advance(tProphModEg * eg, const tProphModEgSound * sound, double ms) {
    for (eg->wait -= ms; (eg->wait <= 0.0) && (eg->stage != eProphModEgIdle) && (eg->stage != eProphModEgSustain) && (eg->stage != eProphModEgDone); eg->wait += LFO_TICK_MS) {
        eg_step(eg, sound);

        if (eg->unheard) {   // notes §2a: the first step after a key is not passed on, so the second arrives with it
            eg->unheard = false;
            eg_step(eg, sound);
        }
    }

    if (eg->stage == eProphModEgSustain) {
        eg->level = sound->sustain;   // a sustain changed while it is held
    }
    eg->value = eg->level * eg->gain;
    return eg->value;
}

// ---- LFO 1-4 ----------------------------------------------------------------------------------------------------------

static double lfo_step(uint32_t frequency) {   // notes §3: cycles a tick at Frequency 0..199
    static const double kHertz[][2] = {{0, 0}, {1, 0.05}, {39, 1}, {59, 2}, {99, 5}, {149, 10}, {199, 60}};

    return pz_along(kHertz, COUNT(kHertz), frequency) * LFO_HERTZ_MS / 1000.0;
}

static tPzLfoSet lfo_set(const tProphModLfoSound * sound) {
    return (tPzLfoSet){
        .wave = sound->wave, .stopped = (sound->mode == 1), .delay = sound->delay, .fade = sound->fade, .offset = sound->offset
    };
}

void proph_mod_lfo_start(tProphModLfo * lfo, const tProphModLfoSound * sound, uint32_t seed) {
    tPzLfoSet s = lfo_set(sound);

    pz_lfo_start(lfo, &s, sound->keySync, seed);
}

double proph_mod_lfo_key_track(int32_t keyTrack, double note) {   // notes §3a: an octave at 99 is the whole of it
    return pz_clip((keyTrack / 99.0) * (note - 60.0) / 12.0);
}

double proph_mod_lfo_advance(tProphModLfo * lfo, const tProphModLfoSound * sound, double ms, double frequencyMod) {
    tPzLfoSet s = lfo_set(sound);

    return pz_lfo_advance(lfo, &s, ms / LFO_TICK_MS, pz_lfo_moved(lfo_step(sound->frequency), LFO_LEAST, lfo_step(199), frequencyMod));
}
