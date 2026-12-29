/*
 * AllAlike - a reed on a bore, the part ProphAlike and Z1Alike share.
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

void pz_reed_reset(tPzReed * r, uint32_t seed) {
    memset(r, 0, sizeof(*r));
    pz_noise_start(&r->noise, seed);
}

// notes §3: shut at -1, widest at `widest`, then closing again against the mouthpiece
static double opening(double at, double widest) {
    return (at < widest) ? (1.0 - (2.0 * (widest - at) / (1.0 + widest))) : ((1.0 - at) / (1.0 - widest));
}

double pz_reed_blow(tPzReed * r, const tPzReedSet * s, double arriving) {
    pz_glide(&r->hiss, pz_noise_next(&r->noise), s->noiseShare);
    pz_glide(&r->breath, s->pressure, PZ_GLIDE);
    pz_glide(&r->strength, s->strength, PZ_GLIDE);

    double across = pz_clip(arriving + (r->breath * (1.0 + (s->noise * r->hiss))));
    double moved  = pz_two_pole(&r->reed, across, s->tuning, s->body.damping);

    return pz_clip(across * opening(pz_clip(s->body.open + (r->strength * moved)), s->body.widest));
}

double pz_reed_bell(tPzReed * r, const tPzReedSet * s, double end) {
    pz_glide(&r->bell, end, s->body.bellShare);
    return s->body.bellReturn * r->bell;
}
