/*
 * Shared by ProphAlike and Z1Alike - the reed model: breath, a reed and the bell, in fixed and floating point.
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

// Notes: Docs/code-notes/pzReed.md - "// notes §k" refers there.

#include <string.h>

#include "pzReed.h"

#define ONE            (PZ_ALMOST_ONE)
#define HALF           (ONE >> 1)
#define ONE24          (ONE >> 8)
#define FOLLOW_NEW     ((int32_t)0x00FFFFFF)   // notes §3: the breath and the reed follow their words by 1/128 a sample
#define FOLLOW_KEEP    ((int32_t)0x7F000000)
#define TOP_GAIN       (16)                    // notes §3: the line above the knee is this much steeper than its slope

static inline int32_t follow(int32_t now, int32_t word) {
    return pz_fine(pz_mul(word, FOLLOW_NEW >> 8) + pz_mul(now, FOLLOW_KEEP >> 8));
}

void pz_reed_init(tPzReed * r) {
    r->noise.seed = 1;
}

void pz_reed_reset(tPzReed * r) {
    memset(r, 0, sizeof(*r));
    pz_reed_init(r);
}

int32_t pz_reed_crossing(const tPzReedWords * w, int32_t hole, int32_t bell) {
    int32_t apart = pz_fine(((int64_t)hole - bell) * 65536);

    return pz_fine(pz_mul(w->tone.junction, apart >> 8));
}

int32_t pz_reed_blow(tPzReed * r, const tPzReedWords * w, int32_t arriving) {
    const tPzReedTone * t      = &w->tone;
    tPzReedState *      s      = &r->fixed;
    int32_t             noise  = pz_noise(&r->noise, w->noiseFilter);

    s->breath   = follow(s->breath, w->pressure);
    s->strength = follow(s->strength, w->reed);

    int32_t             square = pz_fine(pz_mul(w->filter, w->filter >> 8));
    int32_t             tune   = pz_fine(pz_mul(square, t->filterBend >> 8) + pz_mul(w->filter, ONE24));
    int32_t             hiss   = pz_fine(pz_mul(s->breath, w->noise >> 8));
    int32_t             across = pz_fine(pz_from_fine(arriving) + pz_mul(s->breath, ONE24) + pz_mul(hiss, noise));    // the pressure over the reed

    s->low      = pz_fine(pz_from_fine(s->low) + pz_mul(tune, s->band >> 8));
    int32_t             push   = pz_fine(((int64_t)across - s->low) * 65536);
    int32_t             high   = pz_fine(pz_from_fine(push) + pz_mul(t->damping, s->band >> 8));

    s->band     = pz_fine(pz_from_fine(s->band) + pz_mul(tune, high >> 8));

    int32_t             x      = pz_fine(pz_from_fine(t->open) + pz_mul(high, s->strength >> 8));
    int32_t             opening;

    if ((x >= 0) && (x >= t->knee)) {   // notes §3: the reed's two regions
        opening = pz_fine((pz_from_fine(t->top) + pz_mul(t->slope, (x - t->knee) >> 8)) * TOP_GAIN) + ONE;
    } else {
        opening = pz_fine(pz_from_fine(x) + pz_mul(pz_fine(pz_from_fine(HALF) + pz_mul(x, HALF >> 8)), t->curve >> 8));
    }
    return pz_sample(pz_mul(opening, across >> 8));
}

int32_t pz_reed_bell(tPzReed * r, const tPzReedWords * w, int32_t end) {
    const tPzReedTone * t = &w->tone;

    r->fixed.bell = pz_fine(pz_mul(t->keep, r->fixed.bell >> 8) + pz_mul(t->lowPass, end >> 8));
    return pz_fine(pz_mul(t->reflection, r->fixed.bell >> 8));
}

int32_t pz_reed_between(int32_t newer, int32_t older, int32_t fraction) {
    return pz_fine(pz_from_sample(newer) + pz_mul(fraction, pz_wrap(older - newer)));   // notes §6: the difference wraps
}

// ---- floating point - notes §7 -------------------------------------------------------------------------------------

double pz_reed_blow_float(tPzReed * r, const tPzReedWords * w, double arriving) {
    const tPzReedTone * t       = &w->tone;
    tPzReedFloat *      s       = &r->floating;
    double              noise   = pz_noise_float(&r->noise, w->noiseFilter);
    double              pressure = pz_unit(w->pressure), reed = pz_unit(w->reed), freq = pz_unit(w->filter);

    s->breath   = (pressure * pz_unit(FOLLOW_NEW)) + (s->breath * pz_unit(FOLLOW_KEEP));
    s->strength = (reed * pz_unit(FOLLOW_NEW)) + (s->strength * pz_unit(FOLLOW_KEEP));

    double              tune    = freq + (freq * freq * pz_unit(t->filterBend));
    double              across  = pz_clip1(arriving + s->breath + ((s->breath * pz_unit(w->noise)) * noise));

    s->low      = pz_clip1(s->low + (tune * s->band));
    double              high    = pz_clip1(pz_clip1(across - s->low) + (pz_unit(t->damping) * s->band));

    s->band     = pz_clip1(s->band + (tune * high));

    double              x       = pz_clip1(pz_unit(t->open) + (high * s->strength));
    double              knee    = pz_unit(t->knee);
    double              opening = ((x >= 0.0) && (x >= knee)) ? (1.0 + pz_clip1(TOP_GAIN * (pz_unit(t->top) + (pz_unit(t->slope) * (x - knee))))) : (x + (pz_unit(t->curve) * (0.5 + (0.5 * x))));

    return pz_clip1(opening * across);
}

double pz_reed_bell_float(tPzReed * r, const tPzReedWords * w, double end) {
    const tPzReedTone * t = &w->tone;

    r->floating.bell = (pz_unit(t->keep) * r->floating.bell) + (pz_unit(t->lowPass) * end);
    return pz_unit(t->reflection) * r->floating.bell;
}
