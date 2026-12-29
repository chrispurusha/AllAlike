/*
 * AllAlike - lips on a brass bore, the part ProphAlike and Z1Alike share.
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

// Notes: Docs/code-notes/pzBrass.md - "// notes §k" refers there.

#include <string.h>

#include "pzBrass.h"

#define PER_MS(ms)    (1.0 / ((ms) * 48.0))
#define CONTROL_GLIDE     PER_MS(5.0)    // notes §1
#define PRESSURE_GLIDE    PER_MS(43.0)
#define LINE_GLIDE        PER_MS(0.9)    // notes §4
#define LIP_REST          (0.5)          // notes §2: half open, and how far it moves either way
#define LIP_SWING         (0.477)
#define LIP_STEEP         (8.0)
#define BELL_GAIN         (1.01)

void pz_brass_reset(tPzBrass * b, uint32_t seed) {
    memset(b, 0, sizeof(*b));
    pz_noise_start(&b->noise, seed);
}

void pz_brass_other_line(tPzBrass * b) {
    b->playing = 1 - b->playing;
}

static double blow(tPzBrass * b, const tPzBrassSet * s) {   // notes §1
    pz_glide(&b->hiss, pz_noise_next(&b->noise), s->noiseShare);
    pz_glide(&b->pressure, s->pressure, PRESSURE_GLIDE);
    pz_glide(&b->breath, s->breath, CONTROL_GLIDE);
    return pz_clip(b->breath + (s->noise * b->hiss * b->pressure));
}

static double lips(tPzBrass * b, const tPzBrassSet * s, double air) {   // notes §2: what gets past them
    pz_glide(&b->lip, s->lip, CONTROL_GLIDE);
    pz_glide(&b->lipGain, s->lipGain, CONTROL_GLIDE);

    double moved = b->lipGain * pz_two_pole(&b->lips, s->lipPush * air, s->lipTuning, s->lipDamping);
    double bent  = moved * (1.0 - (0.5 * fabs(moved)));

    return air * (LIP_REST + (LIP_SWING * pz_clip(LIP_STEEP * b->lip * bent)));
}

static double joints(tPzBrass * b, const tPzBrassSet * s, double flow) {   // notes §3
    double on = flow, crossed = 0.0;

    for (int i = 0; i < PZ_BRASS_JOINTS; i++) {
        crossed    = s->joint[i] * pz_clip(on - b->back[i + 1]);
        b->back[i] = pz_clip(b->back[i + 1] + crossed);
        on         = pz_clip(on + crossed);
    }

    return pz_clip(flow + crossed);
}

static double bore(tPzBrass * b, const tPzBrassSet * s, double in) {   // notes §4
    pz_glide(&b->length, s->length, s->lengthGlide);
    pz_glide(&b->change, (double)b->playing, LINE_GLIDE);

    double first  = pz_line_read(b->line[0], PZ_BRASS_LINE - 1, b->at, b->length);
    double second = pz_line_read(b->line[1], PZ_BRASS_LINE - 1, b->at, b->length);

    b->line[0][b->at] = (float)((1.0 - b->change) * in);
    b->line[1][b->at] = (float)(b->change * in);
    b->at             = (b->at - 1) & (PZ_BRASS_LINE - 1);
    return first + (b->change * (second - first));
}

double pz_brass_next(tPzBrass * b, const tPzBrassSet * s) {
    double air  = pz_clip(b->back[0] + blow(b, s));
    double end  = bore(b, s, joints(b, s, lips(b, s, air)));

    pz_two_pole(&b->bore, end, s->boreTuning, s->boreDamping);
    b->back[PZ_BRASS_JOINTS] = s->boreReturn * b->bore.low;

    double high = pz_two_pole(&b->bell, end, s->bellTuning, s->bellDamping);

    return pz_clip(BELL_GAIN * (s->mute ? b->bell.band : high));   // notes §5
}
