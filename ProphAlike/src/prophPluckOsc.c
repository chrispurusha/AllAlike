/*
 * ProphAlike - the Pluck oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/prophPluckOsc.md - "// notes §k" refers there.

#include <math.h>

#include "prophPluckOsc.h"

#define Q31              (2147483648.0)
#define PERIOD_TOP       (5869.757) // notes §10: the longest period
#define PERIOD_KEY       (60.0)
#define PERIOD_AT_KEY    (733.877)  // the period at that note
#define SPREAD_TOP       (0.95)
#define POSITION_TOP     (255.0 / 256.0)
#define LOSS_KEY         (88)   // notes §10: where the Loss and Inharmonicity Keyboard Tracks cross
#define GAIN_KEY         (64)   // and the Decay's and Release's
#define UP_FLOOR         (1.0 / 2048.0)
#define DOWN_FLOOR       (1.0 / 4096.0)
#define DOWN_RANGE       (0.125237)
#define EDGE_FLOOR       (1.0 / 128.0)

// notes §10a: what the filters' own delays do to the string's length, in 65536ths of a sample
#include "prophPluckTables.inc"

// ---- the words - notes §10 ---------------------------------------------------------------------------------------

static double clampd(double x, double lo, double hi) {
    return fmin(hi, fmax(lo, x));
}

static double level(double v) {   // a 0..99 dial as a fraction, its centre exactly a half
    return (fabs(v - 50.0) < 1e-9) ? 0.5 : (clampd(v, 0.0, 99.0) / 99.0);
}

static double signed_level(double v) {
    return copysign(level(fabs(v)), v);
}

static double by_velocity(double control, double curve) {   // notes §10: what a Velocity Control leaves of its dial
    return (control >= 0.0) ? (1.0 - (level(control) * (1.0 - curve))) : (1.0 - (level(-control) * curve));
}

static int word15(double x) {   // a fraction as the 15-bit number the lengths are worked out in
    return (int)clampd(floor(x * 32768.0), 0.0, 32767.0);
}

// notes §10a: 256 entries, straight between them on the low seven bits
static int64_t correction(const int32_t * t, int x) {
    int i = x >> 7;

    return t[i] + (((int64_t)(t[(i < 255) ? (i + 1) : 255] - t[i]) * (x & 127)) >> 7);
}

static int64_t at_least(int64_t lo, int64_t x) {
    return (x < lo) ? lo : x;
}

static int32_t word(double x) {
    return (int32_t)clampd(round(x * Q31), -2147483647.0, 2147483647.0);
}

tProphPluckOscWords proph_pluck_osc_words(const tProphPluckOscSound * s, double increment, int note, double velocity, bool held,
                                          int32_t positionMod, int32_t lossMod, int32_t noiseLpf) {
    tProphPluckOscWords w        = {0};
    double              period   = fmin((increment > 0.0) ? (2.0 / increment) : PERIOD_TOP, PERIOD_TOP);
    double              pitch    = (increment > 0.0) ? (PERIOD_KEY + (12.0 * log2(PERIOD_AT_KEY * increment / 2.0))) : note;    // notes §10: the tracks follow the sounding pitch
    double              h        = velocity * velocity * velocity;
    double              attack   = level(s->attackLevel) * level(s->attackLevel) * by_velocity(s->attackLevelVelocity, h);
    double              position = clampd((level(s->position) * by_velocity(s->positionVelocity, h * h)) + (signed_level(s->positionAmount) * positionMod / 32767.0), 0.0, POSITION_TOP);
    double              loss     = clampd(level(s->loss) + (signed_level(s->lossTrack) * (pitch - LOSS_KEY) / 128.0) + (signed_level(s->lossAmount) * lossMod / 32767.0), 0.0, 1.0);
    double              spread   = clampd(level(s->inharmonicity) + (signed_level(s->inharmonicityTrack) * (pitch - LOSS_KEY) / 128.0), 0.0, SPREAD_TOP);
    int64_t             length   = (int64_t)(period * 65536.0) + correction(kLossDelay, word15(1.0 - loss)) + correction(kAllpassDelay, word15(spread));
    int64_t             nearSide = (32767 - word15(position)) >> 1;    // notes §10a: line A's share, a half at Position 0
    double              up       = level(s->curveUp) * by_velocity(s->curveUpVelocity, h);
    double              down     = level(s->curveDown) * by_velocity(s->curveDownVelocity, h);
    double              decay    = 1.0 - ((1.0 - level(s->decay)) * (1.0 - level(s->decay)));
    double              release  = level(s->release) * level(s->release) * level(s->release);
    double              track    = (GAIN_KEY - note) * 2.0 / 127.0;    // notes §10: the key played, not the pitch

    length         = ((length > 0) ? length : 1) + 65536;
    w.lengthA      = (int32_t)at_least(65536, (length * nearSide * 2) >> 16);
    w.lengthB      = (int32_t)at_least(65536, (length * (32767 - nearSide) * 2) >> 16);
    w.gain         = word(-(held ? clampd(decay + (signed_level(s->decayTrack) * track), 0.0, 1.0) : clampd(release + (signed_level(s->releaseTrack) * track), 0.0, 1.0)));
    w.dispersion   = word(spread);
    w.loss         = word(1.0 - loss);
    w.noiseLevel   = word(attack * level(s->noiseLevel) * by_velocity(s->noiseLevelVelocity, h));
    w.level        = word(0.5 * attack * (1.0 - level(s->noiseLevel)));
    w.noiseType    = (tPzPluckNoiseType)((s->noiseFilterType < 0) ? 0 : ((s->noiseFilterType > 2) ? 2 : s->noiseFilterType));
    w.noiseFc      = word(level(s->noiseFc) * level(s->noiseFc) * by_velocity(s->noiseFcVelocity, h));
    w.noiseDamping = word((clampd(s->noiseResonance, 0.0, 99.0) / 99.0) - 1.0);
    w.up           = word(UP_FLOOR + ((0.25 - UP_FLOOR) * up));
    w.down         = word(-(DOWN_FLOOR + (DOWN_RANGE * down * down)));
    w.edge         = word(EDGE_FLOOR + ((0.75 - EDGE_FLOOR) * level(s->edge) * level(s->edge) * level(s->edge)));
    w.gate         = held ? PZ_ALMOST_ONE : 0;
    w.noiseFilter  = noiseLpf;
    return w;
}

// ---- a sample - notes §1 ------------------------------------------------------------------------------------------

double proph_pluck_osc_fixed(tProphPluckOsc * o, const tProphPluckOscWords * w) {
    tPzPluckState * s      = &o->fixed;

    if (!o->started) {
        pz_pluck_start(o, w);
    }
    pz_pluck_follow(o, w);

    int32_t         noise  = pz_pluck_attack_noise(o, w, pz_noise(&o->noise, w->noiseFilter));
    bool            struck = s->gate < w->gate;   // notes §6: up until the ramp tops out, then down
    int64_t         ramp   = (int64_t)(struck ? 0 : s->ramp) + w->up;

    s->gate = w->gate;
    s->ramp = (ramp > PZ_ALMOST_ONE) ? PZ_ALMOST_ONE : (int32_t)ramp;

    int64_t         push   = (int64_t)s->push + ((s->ramp == PZ_ALMOST_ONE) ? w->down : w->up);

    push    = ((push < 0) || (push > PZ_ALMOST_ONE)) ? 0 : push;   // a push past the top starts again from nothing
    s->push = pz_fine(pz_mul(w->gate, (int32_t)push >> 8));

    int32_t         edge   = pz_pluck_round_edge(o, w);

    pz_pluck_excite(o, pz_fine(pz_mul(noise, edge >> 8) + pz_mul(w->level, edge >> 8)));
    pz_pluck_read_a(o, s->lengthA);
    return pz_pluck_loop(o, w, s->lengthB) / 8388608.0;
}

double proph_pluck_osc_float(tProphPluckOsc * o, const tProphPluckOscWords * w) {   // notes §9
    tPzPluckFloat * s     = &o->floating;

    if (!o->started) {
        pz_pluck_start(o, w);
    }
    pz_pluck_follow_float(o, w);

    double          noise = pz_pluck_attack_noise_float(o, w, pz_noise_float(&o->noise, w->noiseFilter));
    double          gate = pz_unit(w->gate), up = pz_unit(w->up);
    double          ramp  = ((s->gate < gate) ? 0.0 : s->ramp) + up;

    s->gate = gate;
    s->ramp = (ramp >= 1.0) ? 1.0 : ramp;
    s->push = gate * fmax(0.0, fmin(1.0, s->push + ((s->ramp >= 1.0) ? pz_unit(w->down) : up)));

    pz_pluck_excite_float(o, (noise + pz_unit(w->level)) * pz_pluck_round_edge_float(o, w));
    pz_pluck_read_a_float(o, fmax(1.0, s->lengthA));
    return pz_pluck_loop_float(o, w, fmax(0.0, s->lengthB));
}

void proph_pluck_osc_strike(tProphPluckOsc * o) {
    pz_pluck_strike(o);
}

void proph_pluck_osc_reset(tProphPluckOsc * o) {
    pz_pluck_reset(o);
}
