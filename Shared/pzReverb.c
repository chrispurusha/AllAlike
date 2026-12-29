/*
 * AllAlike - the reverb ProphAlike and Z1Alike share.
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

#include <string.h>

#include "pzParts.h"
#include "pzReverb.h"

#define RATE          (48000.0)
#define BLOCK_KEEP    (0.9995)      // notes §1
#define IN_GAIN       (0.375)
#define OUT_GAIN      (-4.0)        // notes §6: turned over, the direct sound with it
#define LONGEST       (5441.0)      // the first comb's

typedef struct {
    uint32_t delay;                 // samples, a prime
    double   gain;
} tAllpassShape;

static const tAllpassShape kSpread[2]             = {{1459, 0.70}, {941, 0.64}};    // notes §2
static const tAllpassShape kSide[2]               = {{1087, 0.69}, {1277, 0.70}};   // notes §5

// notes §3: each comb is heard twice, part of the way along on one side and at its end on the other
static const struct {
    uint32_t end, part;
    double   endGain, partGain;
    int      partSide;
}                          kComb[PZ_REVERB_COMBS] = {
    {5441, 2393, 0.45, 0.70, 0},
    {5273, 2647, 0.41, 0.62, 1},
    {4861, 2459, 0.44, 0.63, 0},
    {4787, 2411, 0.49, 0.63, 1},
};

void pz_reverb_reset(tPzReverb * r) {
    memset(r, 0, sizeof(*r));
}

void pz_reverb_set(tPzReverb * r, const tPzReverbSound * s) {
    double seconds = (pz_limit(floor(s->time), 0.0, 99.0) + 1.0) / 10.0;
    double level   = pz_limit(s->level, 0.0, 127.0) / 254.0;

    for (int k = 0; k < PZ_REVERB_COMBS; k++) {
        r->comb[k].feedback = pow(10.0, -3.0 * kComb[k].end / (RATE * seconds));   // notes §4: 60 dB down after so long
        r->comb[k].damp     = pz_share_up(s->damp) * kComb[k].end / LONGEST;
    }

    r->preDelay  = (uint32_t)pz_limit(s->preDelay, 1.0, PZ_REVERB_PRE_DELAY_MAX);
    r->toBalance = pz_limit(s->balance, 0.0, 100.0) / 100.0;
    r->toGain[0] = OUT_GAIN * level * sin(s->pan);
    r->toGain[1] = OUT_GAIN * level * cos(s->pan);
}

static double allpass(tPzReverbAllpass * a, const tAllpassShape * shape, uint32_t now, double x) {
    double past = a->line[(now - shape->delay) & (PZ_REVERB_ALLPASS_LINE - 1)];
    double in   = pz_clip(x - (shape->gain * past));

    a->line[now & (PZ_REVERB_ALLPASS_LINE - 1)] = (float)in;
    return past + (shape->gain * in);
}

void pz_reverb_next(tPzReverb * r, double x, double * left, double * right) {
    uint32_t now      = r->now++;
    double   wet      = r->preLine[(now - r->preDelay) & (PZ_REVERB_PRE_LINE - 1)];
    double   heard[2] = {0.0, 0.0};

    r->blocked                                 = pz_clip(x - r->lastIn + (BLOCK_KEEP * r->blocked));
    r->lastIn                                  = x;
    r->preLine[now & (PZ_REVERB_PRE_LINE - 1)] = (float)(IN_GAIN * r->blocked);
    pz_glide(&r->balance, r->toBalance, PZ_GLIDE);

    for (int k = 0; k < 2; k++) {
        wet = allpass(&r->spread[k], &kSpread[k], now, wet);
    }

    for (int k = 0; k < PZ_REVERB_COMBS; k++) {
        tPzReverbComb * c    = &r->comb[k];
        double          end  = c->line[(now - kComb[k].end) & (PZ_REVERB_COMB_LINE - 1)];
        double          part = c->line[(now - kComb[k].part) & (PZ_REVERB_COMB_LINE - 1)];

        heard[kComb[k].partSide]                += kComb[k].partGain * part;
        heard[1 - kComb[k].partSide]            += kComb[k].endGain * end;
        c->damped                                = (c->damp * c->damped) - ((1.0 - c->damp) * pz_clip(wet + (c->feedback * end))); // notes §4
        c->line[now & (PZ_REVERB_COMB_LINE - 1)] = (float)c->damped;
    }

    for (int k = 0; k < 2; k++) {
        double mix = r->blocked + (r->balance * (pz_clip(allpass(&r->side[k], &kSide[k], now, heard[k])) - r->blocked));

        pz_glide(&r->gain[k], r->toGain[k], PZ_GLIDE);
        *(k ? right : left) = pz_clip(r->gain[k] * mix);
    }
}
