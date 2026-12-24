/*
 * ProphAlike and Z1Alike - the program's Reverb.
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
// Notes: Docs/code-notes/pzReverb.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "pzReverb.h"

#define BLOCKER_KEEP    PZ_GAIN(0.9995117192)   // notes §4
#define INPUT_LEVEL     (PZ_GAIN(0.375) - 1)
#define OUTPUT_LEVEL    (4)                     // notes §8

typedef struct {
    uint32_t delay;
    int32_t  gain;
    int64_t  direct;            // the delayed sound's own gain
} tAllpassShape;

// notes §5, §7
static const tAllpassShape kInput[2]              = {
    {1463u, PZ_GAIN(0.6999999876), PZ_UNITY     },
    { 939u, PZ_GAIN(0.6399999852), PZ_ALMOST_ONE},
};
static const tAllpassShape kOutput[2]             = {
    {1080u, PZ_GAIN(0.6899999972), PZ_UNITY},
    {1269u, PZ_GAIN(0.6999999876), PZ_UNITY},
};

// notes §6: each comb's line, the tap inside it, and what each side takes
typedef struct {
    uint32_t delay, tap;
    uint32_t dampScale;         // its length over the longest's, in 32768ths
    int32_t  tapGain, endGain;
    int      tapSide;           // the side that hears the tap; the other hears the end
} tCombShape;

static const tCombShape    kComb[PZ_REVERB_COMBS] = {
    {5451u, 2399u, 32768u, PZ_GAIN(0.7042253609), PZ_GAIN(0.4507042165), 0},
    {5279u, 2639u, 31735u, PZ_GAIN(0.6197183128), PZ_GAIN(0.4084506924), 1},
    {4847u, 2447u, 29138u, PZ_GAIN(0.6338028307), PZ_GAIN(0.4366197283), 0},
    {4799u, 2399u, 28850u, PZ_GAIN(0.6338028307), PZ_GAIN(0.4929577406), 1},
};

void pz_reverb_reset(tPzReverb * r) {
    memset(r, 0, sizeof(*r));
}

// notes §8
static int32_t pan_gain(double gain) {
    return (int32_t)(0u - (uint32_t)pz_spread((int)floor(gain * 32768.0)));
}

void pz_reverb_set(tPzReverb * r, const tPzReverbSound * s) {
    int    time  = (int)fmin(99.0, fmax(0.0, floor(s->time)));
    int    damp  = pz_step16(s->damp);
    double level = fmin(127.0, fmax(0.0, s->level)) / 254.0;

    r->preDelay       = (uint32_t)fmin(PZ_REVERB_PRE_DELAY_MAX, fmax(1.0, s->preDelay));

    for (int k = 0; k < PZ_REVERB_COMBS; k++) {
        double length = kComb[k].delay + 2.0;   // notes §6
        int    d      = (int)(((uint32_t)damp * kComb[k].dampScale) >> 15);

        r->comb[k].feedback = pz_spread((int)floor(32768.0 * pow(10.0, (-3.0 * length) / (4800.0 * (time + 1)))));
        r->comb[k].dampKeep = pz_spread_full(d);
        r->comb[k].dampIn   = pz_spread_full(32767 - d);
    }

    r->balance.target = pz_balance_gain(s->balance);
    r->pan[0].target  = pan_gain(level * sin(s->pan));
    r->pan[1].target  = pan_gain(level * cos(s->pan));
}

static int32_t tap(const int32_t * line, uint32_t size, uint32_t now, uint32_t delay) {
    return line[(now - delay) & (size - 1)];
}

// notes §2: the lines hold 16 bits
static void store(int32_t * line, uint32_t size, uint32_t now, int32_t v) {
    line[now & (size - 1)] = v & ~0xFF;
}

// notes §2: the same, what is cut off carried into the next sample
static void store_shaped(int32_t * line, uint32_t size, uint32_t now, int32_t v, int32_t * residue) {
    int32_t shaped = pz_wrap(v + *residue);

    store(line, size, now, shaped);
    *residue = shaped & 0xFF;
}

// pzFixed notes §1: minus a sample, rounded down
static int32_t negate(int32_t v) {
    return (v < 0) ? ~v : -v;
}

// notes §4
static int32_t dc_block(tPzReverb * r, int32_t in) {
    r->blocked   = pz_sample(pz_mul(PZ_ALMOST_ONE, pz_wrap(in - r->inputLast)) + pz_mul(-BLOCKER_KEEP, negate(r->blocked)));
    r->inputLast = in;
    return r->blocked;
}

// notes §5: sums in and out, so nothing is rounded between one section and the next
static int64_t allpass(tPzReverbAllpass * a, const tAllpassShape * shape, uint32_t now, int64_t in) {
    int32_t delayed = tap(a->line, PZ_REVERB_ALLPASS_LINE, now, shape->delay);
    int32_t v       = pz_sample(in + pz_mul(-shape->gain, delayed));

    store(a->line, PZ_REVERB_ALLPASS_LINE, now, v);
    return pz_mul(shape->direct, delayed) + pz_mul(shape->gain, v);
}

// notes §6: the line takes the input and its own end, damped and turned over
static void comb_feed(tPzReverbComb * c, uint32_t now, int64_t in, int32_t end) {
    int32_t sum = pz_sample(in + pz_mul(c->feedback, end));

    c->damped = pz_sample(pz_mul(-c->dampIn, sum) + pz_mul(-c->dampKeep, negate(c->damped)));
    store_shaped(c->line, PZ_REVERB_COMB_LINE, now, c->damped, &c->residue);
}

void pz_reverb_frame(tPzReverb * r, int32_t in, int32_t * left, int32_t * right) {
    uint32_t  now     = r->now++;
    int32_t   balance = pz_glide(&r->balance);
    int32_t   early   = tap(r->preLine, PZ_REVERB_PRE_LINE, now, r->preDelay);
    int32_t   dry     = dc_block(r, in);
    int64_t   side[2] = {0, 0};
    int32_t * out[2]  = {left, right};

    store_shaped(r->preLine, PZ_REVERB_PRE_LINE, now, pz_sample(pz_mul(INPUT_LEVEL, dry)), &r->preResidue);

    int64_t   feed    = pz_mul(PZ_UNITY, early);

    for (int k = 0; k < 2; k++) {
        feed = allpass(&r->input[k], &kInput[k], now, feed);
    }

    for (int k = 0; k < PZ_REVERB_COMBS; k++) {
        tPzReverbComb * c   = &r->comb[k];
        int32_t         end = tap(c->line, PZ_REVERB_COMB_LINE, now, kComb[k].delay);

        side[kComb[k].tapSide]     += pz_mul(kComb[k].tapGain, tap(c->line, PZ_REVERB_COMB_LINE, now, kComb[k].tap));
        side[1 - kComb[k].tapSide] += pz_mul(kComb[k].endGain, end);
        // notes §6: the first takes the feed's extra bits, the others the rounded sample
        comb_feed(c, now, (k == 0) ? feed : pz_mul(PZ_UNITY, pz_sample(feed)), end);
    }

    for (int k = 0; k < 2; k++) {
        int32_t wet = (int32_t)(allpass(&r->output[k], &kOutput[k], now, side[k]) >> 16);   // notes §7: this one wraps
        int32_t mix = pz_sample(pz_mul(PZ_ALMOST_ONE - balance, dry) + pz_mul(wet, balance >> 8));

        *out[k] = pz_sample(OUTPUT_LEVEL * pz_mul(pz_glide(&r->pan[k]), mix));
    }
}
