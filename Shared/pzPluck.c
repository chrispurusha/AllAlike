/*
 * Shared by ProphAlike and Z1Alike - the plucked string: its noise, edge, two lines and output, in fixed and floating point.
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

// Notes: Docs/code-notes/pzPluck.md - "// notes §k" refers there.

#include <string.h>

#include "pzPluck.h"

#define ONE                (PZ_ALMOST_ONE)
#define MINUS_ONE          (-ONE)
#define HALF               (ONE >> 1)
#define ONE24              (ONE >> 8)
#define LINE_MASK          (PZ_PLUCK_LINE - 1)
#define LENGTH_NEW         ((int32_t)0x01000000)   // notes §2: how fast each word is followed
#define LENGTH_KEEP        ((int32_t)0x7EFFFFFF)
#define GAIN_NEW           ((int32_t)0x00CC0000)
#define GAIN_KEEP          ((int32_t)0x7F33FFFF)
#define DISPERSION_NEW     ((int32_t)0x00FF0000)
#define DISPERSION_KEEP    ((int32_t)0x7F00FFFF)
#define BLOCK_KEEP         ((int32_t)0x7D000000)   // notes §5: the output's DC block
#define SHELF_NEW          ((int32_t)0x196C59BB)   // its shelf
#define SHELF_OLD          (-(int32_t)0x1866541C)
#define SHELF_KEEP         ((int32_t)0x1FEACE70)
#define OUT_LEVEL          ((int32_t)0x39999999)   // and its gain, 1.8 a quarter down
#define OUT_UP             (4)

void pz_pluck_init(tPzPluck * p) {
    p->noise.seed = 1;
}

void pz_pluck_reset(tPzPluck * p) {
    memset(p, 0, sizeof(*p));
    pz_pluck_init(p);
}

void pz_pluck_strike(tPzPluck * p) {
    p->fixed.gate    = 0;
    p->floating.gate = 0.0;
}

void pz_pluck_start(tPzPluck * p, const tPzPluckWords * w) {
    p->fixed.lengthA    = w->lengthA;
    p->fixed.lengthB    = w->lengthB;
    p->floating.lengthA = w->lengthA / 65536.0;
    p->floating.lengthB = w->lengthB / 65536.0;
    p->started          = true;
}

static inline int32_t follow_length(int32_t now, int32_t word) {
    return pz_fine(pz_mul(word, LENGTH_NEW >> 8) + pz_mul(now, LENGTH_KEEP >> 8));
}

void pz_pluck_follow(tPzPluck * p, const tPzPluckWords * w) {
    tPzPluckState * s          = &p->fixed;
    int64_t         gain       = pz_mul(GAIN_NEW, w->gain >> 8) + pz_mul(GAIN_KEEP, s->gain);
    int64_t         dispersion = pz_mul(DISPERSION_NEW, w->dispersion >> 8) + pz_mul(DISPERSION_KEEP, s->dispersion);

    s->lengthA        = follow_length(s->lengthA, w->lengthA);
    s->lengthB        = follow_length(s->lengthB, w->lengthB);
    s->gain           = pz_sample(gain);
    s->gainFine       = pz_fine(gain);
    s->dispersion     = pz_sample(dispersion);
    s->dispersionFine = pz_fine(dispersion);
}

int32_t pz_pluck_attack_noise(tPzPluck * p, const tPzPluckWords * w, int32_t noise) {   // notes §3
    tPzPluckState * s    = &p->fixed;
    int32_t         in   = pz_fine(pz_mul(ONE, noise));

    s->noiseLow  = pz_fine(pz_from_fine(s->noiseLow) + pz_mul(w->noiseFc, s->noiseBand >> 8));
    int32_t         high = pz_fine(pz_from_fine(in) + pz_mul(MINUS_ONE, s->noiseLow >> 8) + pz_mul(w->noiseDamping, s->noiseBand >> 8));

    s->noiseBand = pz_fine(pz_from_fine(s->noiseBand) + pz_mul(w->noiseFc, high >> 8));
    int32_t         out  = (w->noiseType == ePzPluckHighPass) ? high : ((w->noiseType == ePzPluckBandPass) ? s->noiseBand : s->noiseLow);

    return pz_fine(pz_mul(w->noiseLevel, out >> 8));
}

int32_t pz_pluck_round_edge(tPzPluck * p, const tPzPluckWords * w) {   // notes §3: a gain of two
    tPzPluckState * s   = &p->fixed;
    int64_t         sum = pz_from_sample(s->edge) + (((int64_t)w->edge * ((s->push >> 8) - ((s->edge + 1) >> 1))) >> 6);

    s->edge = pz_sample(sum);
    return pz_fine(sum);
}

void pz_pluck_excite(tPzPluck * p, int32_t excitation) {
    tPzPluckState * s    = &p->fixed;
    int64_t         push = pz_mul(excitation, ONE24);

    s->intoA      = pz_sample(pz_from_sample(s->returned) + push);
    s->intoSpread = pz_sample(pz_from_sample(s->looped) + push);
}

void pz_pluck_read_a(tPzPluck * p, int32_t length) {   // notes §4: an allpass between two samples
    tPzPluckState * s     = &p->fixed;
    uint32_t        near  = p->at + (uint32_t)(length >> 16);
    int32_t         f     = (int32_t)(((uint32_t)length & 0xFFFFu) << 15);
    int32_t         k     = pz_fine(pz_from_fine(MINUS_ONE) + pz_mul(HALF, f >> 8));
    int32_t         share = pz_fine(pz_mul(k, (f - ONE) >> 8));
    int32_t         newer = p->line[0][near & LINE_MASK];
    int32_t         older = p->line[0][(near + 1) & LINE_MASK];

    s->tuned = pz_sample(pz_from_sample(older) + pz_mul(share, newer) + pz_mul(-share, s->tuned));
}

static inline int32_t output(tPzPluckState * s, int32_t struck) {   // notes §5
    int32_t blocked = pz_sample(pz_mul(ONE, struck) + pz_mul(MINUS_ONE, s->struck) + pz_mul(BLOCK_KEEP, s->blocked));
    int32_t shelved = pz_sample((pz_mul(SHELF_NEW, blocked) + pz_mul(SHELF_OLD, s->blocked) + pz_mul(SHELF_KEEP, s->shelved)) * OUT_UP);

    s->struck  = struck;
    s->blocked = blocked;
    s->shelved = shelved;
    return pz_sample(pz_mul(OUT_LEVEL, shelved) * OUT_UP);
}

int32_t pz_pluck_loop(tPzPluck * p, const tPzPluckWords * w, int32_t length) {   // notes §4
    tPzPluckState * s     = &p->fixed;
    int32_t *       lineB = p->line[1];
    uint32_t        near  = p->at + (uint32_t)(length >> 16) + 1;
    int32_t         f     = (int32_t)(((uint32_t)length & 0xFFFFu) << 15);
    int32_t         x     = s->intoSpread;
    int32_t         was   = s->spreadWas;
    int32_t         keep  = (int32_t)((uint32_t)ONE - (uint32_t)w->loss);   // a loss below 0 wraps

    s->dulled         = pz_sample(pz_mul(w->loss, s->tuned) + pz_mul(keep, s->dulled));
    p->line[0][p->at] = s->intoA;
    s->looped         = pz_sample(pz_mul(s->gainFine, s->dulled));

    for (int i = 0; i < PZ_PLUCK_SPREAD; i++) {
        int32_t y = pz_sample(pz_mul(-s->dispersionFine, x) + pz_mul(ONE, was) + pz_mul(s->dispersionFine, s->spread[i]));

        was          = s->spread[i];
        s->spread[i] = y;
        x            = y;
    }

    s->spreadWas      = s->intoSpread;
    s->returned       = pz_sample(pz_mul(f, lineB[(near + 1) & LINE_MASK]) + pz_mul(ONE - f, lineB[near & LINE_MASK]));
    lineB[p->at]      = pz_sample(pz_mul(MINUS_ONE, x));
    p->at             = (p->at - 1) & LINE_MASK;
    return output(s, pz_sample(pz_mul(HALF, s->intoSpread) + pz_mul(HALF, s->intoA)));
}

// ---- floating point - notes §6 -------------------------------------------------------------------------------------

void pz_pluck_follow_float(tPzPluck * p, const tPzPluckWords * w) {
    tPzPluckFloat * s = &p->floating;

    s->lengthA    = (w->lengthA / 65536.0 * (1.0 / 128.0)) + (s->lengthA * (127.0 / 128.0));
    s->lengthB    = (w->lengthB / 65536.0 * (1.0 / 128.0)) + (s->lengthB * (127.0 / 128.0));
    s->gain       = (pz_unit(w->gain) * pz_unit(GAIN_NEW)) + (s->gain * pz_unit(GAIN_KEEP));
    s->dispersion = (pz_unit(w->dispersion) * pz_unit(DISPERSION_NEW)) + (s->dispersion * pz_unit(DISPERSION_KEEP));
}

double pz_pluck_attack_noise_float(tPzPluck * p, const tPzPluckWords * w, double noise) {
    tPzPluckFloat * s    = &p->floating;
    double          fc = pz_unit(w->noiseFc), damping = pz_unit(w->noiseDamping);

    s->noiseLow  = pz_clip1(s->noiseLow + (fc * s->noiseBand));
    double          high = pz_clip1((pz_unit(ONE) * noise) - s->noiseLow + (damping * s->noiseBand));

    s->noiseBand = pz_clip1(s->noiseBand + (fc * high));
    return pz_unit(w->noiseLevel) * ((w->noiseType == ePzPluckHighPass) ? high : ((w->noiseType == ePzPluckBandPass) ? s->noiseBand : s->noiseLow));
}

double pz_pluck_round_edge_float(tPzPluck * p, const tPzPluckWords * w) {
    tPzPluckFloat * s = &p->floating;

    s->edge = pz_clip1((s->edge * (1.0 - pz_unit(w->edge))) + (2.0 * pz_unit(w->edge) * s->push));
    return s->edge;
}

void pz_pluck_excite_float(tPzPluck * p, double excitation) {
    tPzPluckFloat * s = &p->floating;

    s->intoA      = pz_clip1(s->returned + excitation);
    s->intoSpread = pz_clip1(s->looped + excitation);
}

void pz_pluck_read_a_float(tPzPluck * p, double length) {
    tPzPluckFloat * s     = &p->floating;
    uint32_t        near  = p->at + (uint32_t)length;
    double          f     = length - (int)length;
    double          share = (1.0 - (f / 2.0)) * (1.0 - f);
    double          newer = p->lineFloat[0][near & LINE_MASK];
    double          older = p->lineFloat[0][(near + 1) & LINE_MASK];

    s->tuned = pz_clip1(older + (share * (newer - s->tuned)));
}

static inline double output_float(tPzPluckFloat * s, double struck) {
    double blocked = pz_clip1(struck - s->struck + (pz_unit(BLOCK_KEEP) * s->blocked));
    double shelved = pz_clip1(4.0 * ((pz_unit(SHELF_NEW) * blocked) + (pz_unit(SHELF_OLD) * s->blocked) + (pz_unit(SHELF_KEEP) * s->shelved)));

    s->struck  = struck;
    s->blocked = blocked;
    s->shelved = shelved;
    return pz_clip1(4.0 * pz_unit(OUT_LEVEL) * shelved);
}

double pz_pluck_loop_float(tPzPluck * p, const tPzPluckWords * w, double length) {
    tPzPluckFloat * s     = &p->floating;
    float *         lineB = p->lineFloat[1];
    uint32_t        near  = p->at + (uint32_t)length + 1;
    double          f     = length - (int)length;
    double          newer = lineB[near & LINE_MASK];
    double          older = lineB[(near + 1) & LINE_MASK];
    double          x     = s->intoSpread;
    double          was   = s->spreadWas;

    s->dulled              = (pz_unit(w->loss) * s->tuned) + ((1.0 - pz_unit(w->loss)) * s->dulled);
    p->lineFloat[0][p->at] = (float)s->intoA;
    s->looped              = pz_clip1(s->gain * s->dulled);

    for (int i = 0; i < PZ_PLUCK_SPREAD; i++) {
        double y = pz_clip1((-s->dispersion * x) + was + (s->dispersion * s->spread[i]));

        was          = s->spread[i];
        s->spread[i] = y;
        x            = y;
    }

    s->spreadWas           = s->intoSpread;
    s->returned            = (f * older) + ((1.0 - f) * newer);
    lineB[p->at]           = (float)-x;
    p->at                  = (p->at - 1) & LINE_MASK;
    return output_float(s, 0.5 * (s->intoSpread + s->intoA));
}
