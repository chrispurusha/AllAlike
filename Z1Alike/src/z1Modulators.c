/*
 * Z1Alike - the modulators: EG 1-4 and LFO 1-4.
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
// Notes: Docs/code-notes/z1Modulators.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "z1Modulators.h"

#define COUNT(a)    ((int)(sizeof(a) / sizeof((a)[0])))
#define LFO_TICK_MS      (4.096)   // notes §3
#define LFO_LEAST        (1.0 / 65536.0)
#define Z1_EG_TICK_MS    (4.096)   // notes §2a: the instrument's EG tick

static double eg_ms(double time) { // notes §1: Attack, Decay, Slope and Release 0..99
    static const double kMs[][2] = {{0, 0}, {1, 8}, {19, 95}, {20, 120}, {64, 1021}, {82, 10237}, {99, 27645}};

    return pz_along(kMs, COUNT(kMs), time);
}

static void eg_segment(tZ1ModEg * eg, tZ1ModEgStage stage, double to, double ms) {
    eg->stage  = stage;
    eg->from   = eg->level;
    eg->to     = to;
    eg->ms     = 0.0;
    eg->dwell  = (ms <= 0.0);   // notes §2a
    eg->length = eg->dwell ? Z1_EG_TICK_MS : ms;
    eg->share  = 1.0;
}

// notes §8, §8a: a time setting, shortened by its velocity control and moved by the key
// notes §9: `steps` the time modulation's, along the table
static double eg_time_ms(uint32_t time, double steps, double control, double velocity, double keyControl, double note) {
    int    at  = (int)time + (int)floor(steps * 0.99);   // notes §9: floored
    double w   = (control >= 0.0) ? (1.0 - (velocity * velocity)) : (1.0 - ((1.0 - velocity) * (1.0 - velocity)));
    double x   = keyControl * (note - 60.0);
    double key = (x >= 0.0) ? (1.0 + (x / 297.0)) : fmax(0.0, 1.0 + (x / 1100.0));

    return eg_ms(pz_limit(at, 0.0, 99.0)) * (1.0 - (fmin(1.0, fabs(control) / 99.0) * w)) * key;
}

// a segment as it begins: Attack, Decay, Slope, Release
static double segment_ms(const tZ1ModEg * eg, const tZ1ModEgSound * sound, int k) {
    const uint32_t time[4] = {sound->attack, sound->decay, sound->slope, sound->release};

    return eg_time_ms(time[k], eg->timeSteps[k], sound->velocityTime[k], eg->velocity, sound->keyTime[k], eg->note);
}

// notes §9
void z1_mod_eg_modulate(tZ1ModEg * eg, const tZ1ModEgSound * sound, double level, double time, double node) {
    double i  = sound->levelMod.intensity / 99.0;

    eg->levelDrop = (sound->levelMod.source == 0) ? 0.0 : fmax(-1.0, (i * level) - fmax(0.0, i));

    for (int k = 0; k < 4; k++) {
        eg->timeSteps[k] = ((sound->timeMod.source == 0) ? 0.0 : (sound->timeMod.intensity * time))
                           + ((sound->nodeSource == 0) ? 0.0 : (sound->nodeIntensity[k] * node));
    }

    if ((sound->timeMod.source == 0) && (sound->nodeSource == 0)) {
        return;
    }
    int    at = (eg->stage == eZ1ModEgAttack) ? 0 : ((eg->stage == eZ1ModEgDecay) ? 1 : ((eg->stage == eZ1ModEgSlope) ? 2 : ((eg->stage == eZ1ModEgRelease) ? 3 : -1)));

    if ((at >= 0) && (eg->length > 0.0) && !eg->dwell) {   // a segment under way keeps its place and goes on at the new rate
        double length = fmax(1e-3, segment_ms(eg, sound, at) * eg->share);

        eg->ms    *= length / eg->length;
        eg->length = length;
    }
}

// notes §1: a key starts the EG from its Start level; letting go releases it from wherever it is
void z1_mod_eg_gate(tZ1ModEg * eg, const tZ1ModEgSound * sound, bool on, double velocity, double note) {
    if (on) {
        double c = fmin(1.0, fabs(sound->velocityLevel) / 99.0);

        eg->gain     = (sound->velocityLevel >= 0.0) ? (1.0 - (c * (1.0 - velocity))) : (1.0 - (c * velocity));  // notes §7
        eg->velocity = velocity;
        eg->note     = note;
        eg->level    = sound->start;
        eg->value    = eg->level * eg->gain * (1.0 + eg->levelDrop);    // notes §9: what another time modulation reads as the note begins
        eg_segment(eg, eZ1ModEgAttack, sound->attackLevel, segment_ms(eg, sound, 0));
    } else if ((eg->stage != eZ1ModEgIdle) && (eg->stage != eZ1ModEgDone)) {
        eg_segment(eg, eZ1ModEgRelease, sound->releaseLevel, segment_ms(eg, sound, 3));
    }
}

// voices notes §48: the attack just started goes on from `value` (level x gain) - never below where a fresh note
// starts - and takes only the share of its time still to go, as a rate-based envelope would
void z1_mod_eg_start_at(tZ1ModEg * eg, const tZ1ModEgSound * sound, double value) {
    if ((eg->stage != eZ1ModEgAttack) || (eg->gain <= 0.0)) {
        return;
    }
    double now  = value / (eg->gain * fmax(1e-3, 1.0 + eg->levelDrop));
    double span = eg->to - sound->start;

    now       = (span >= 0.0) ? fmax(now, sound->start) : fmin(now, sound->start);

    if (fabs(span) > 1e-9) {
        eg->share   = fmin(1.0, fmax(0.0, (eg->to - now) / span));
        eg->length *= eg->share;
    }
    eg->level = eg->from = now;
    eg->value = now * eg->gain;
}

// notes §2: every segment eases out, (1 - (1 - u)^2) of the way from where it began
double z1_mod_eg_advance(tZ1ModEg * eg, const tZ1ModEgSound * sound, double ms) {
    while ((ms > 0.0) && (eg->stage != eZ1ModEgIdle) && (eg->stage != eZ1ModEgSustain) && (eg->stage != eZ1ModEgDone)) {
        double step = fmin(ms, eg->length - eg->ms);
        double u;

        eg->ms   += step;
        ms       -= step;
        u         = (eg->length > 0.0) ? fmin(1.0, eg->ms / eg->length) : 1.0;
        eg->level = eg->dwell ? eg->to : (eg->from + ((eg->to - eg->from) * (1.0 - ((1.0 - u) * (1.0 - u)))));

        if (u >= 1.0) {
            switch (eg->stage) {
                case eZ1ModEgAttack:
                    eg_segment(eg, eZ1ModEgDecay, sound->breakPoint, segment_ms(eg, sound, 1));
                    break;

                case eZ1ModEgDecay:
                    eg_segment(eg, eZ1ModEgSlope, sound->sustain, segment_ms(eg, sound, 2));
                    break;

                case eZ1ModEgSlope:
                    eg->stage = eZ1ModEgSustain;
                    break;

                default:
                    eg->stage = eZ1ModEgDone;
                    break;
            }
        }
    }

    if (eg->stage == eZ1ModEgSustain) {
        eg->level = sound->sustain;   // a sustain changed while it is held
    }
    eg->value = eg->level * eg->gain * (1.0 + eg->levelDrop);
    return eg->value;
}

// ---- LFO 1-4 ----------------------------------------------------------------------------------------------------------

static double lfo_step(uint32_t frequency) {   // notes §3: cycles a tick at Frequency 0..199
    static const double kHertz[][2] = {{0, 0}, {1, 0.034}, {49, 1}, {69, 2}, {99, 5}, {149, 10}, {199, 60}};

    return pz_along(kHertz, COUNT(kHertz), frequency) * 4.0 / 1000.0;
}

static tPzLfoSet lfo_set(const tZ1ModLfoSound * sound) {
    return (tPzLfoSet){
        .wave = sound->wave, .stopped = (sound->mode == 1), .delay = sound->delay, .fade = sound->fade, .offset = sound->offset
    };
}

void z1_mod_lfo_start(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound, uint32_t seed) {
    tPzLfoSet s = lfo_set(sound);

    pz_lfo_start(lfo, &s, (sound->keySync == 2), seed);   // notes §12: by Voice
}

double z1_mod_lfo_key_track(int32_t keyTrack, double note) {   // notes §3a: an octave at 99 is the whole of it
    return pz_clip((keyTrack / 99.0) * (note - 60.0) / 12.0);
}

double z1_mod_lfo_advance(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound, double ms, double frequencyMod) {
    tPzLfoSet s    = lfo_set(sound);
    double    step = (sound->syncHz > 0.0) ? (sound->syncHz * LFO_TICK_MS / 1000.0)   // notes §11
                                           : pz_lfo_moved(lfo_step(sound->frequency), LFO_LEAST, lfo_step(199), frequencyMod);

    return pz_lfo_advance(lfo, &s, ms / LFO_TICK_MS, step);
}
