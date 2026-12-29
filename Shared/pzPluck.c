/*
 * AllAlike - a plucked string, the part ProphAlike and Z1Alike share.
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

#define LINE_MASK      (PZ_PLUCK_LINE - 1)
#define LOOP_GLIDE     (1.0 / 160.0)
#define BLOCK_KEEP     (0.9766)      // notes §4: the high-pass, 180 Hz
#define BODY_KEEP      (0.9974)      // and the body's lift below 300 Hz
#define BODY_ZERO      (0.9597)
#define BODY_GAIN      (0.7945)
#define OUT_GAIN       (1.8)
#define DULL_HEARD     (0.030)       // notes §5: where each filter's delay is taken, in radians a sample
#define STIFF_HEARD    (0.022)

void pz_pluck_reset(tPzPluck * p, uint32_t seed) {
    memset(p, 0, sizeof(*p));
    pz_noise_start(&p->noise, seed);
}

void pz_pluck_follow(tPzPluck * p, const tPzPluckSet * s) {
    if (!p->started) {
        p->started = true;
        p->near    = s->near;
        p->far     = s->far;
    }
    pz_glide(&p->near, s->near, PZ_GLIDE);
    pz_glide(&p->far, s->far, PZ_GLIDE);
    pz_glide(&p->loop, s->loop, LOOP_GLIDE);
    pz_glide(&p->stiffness, s->stiffness, PZ_GLIDE);
}

double pz_pluck_white(tPzPluck * p, const tPzPluckSet * s) {
    pz_glide(&p->hiss, pz_noise_next(&p->noise), s->noiseShare);
    return p->hiss;
}

double pz_pluck_attack(tPzPluck * p, const tPzPluckSet * s, double noise) {
    double high = pz_two_pole(&p->attack, noise, s->noiseTuning, s->noiseDamping);

    return s->noiseLevel * ((s->noiseType == ePzPluckHighPass) ? high : ((s->noiseType == ePzPluckBandPass) ? p->attack.band : p->attack.low));
}

double pz_pluck_rounded(tPzPluck * p, const tPzPluckSet * s, double push) {
    p->edge = pz_clip(p->edge + (s->edge * ((2.0 * push) - p->edge)));
    return p->edge;
}

void pz_pluck_strike(tPzPluck * p, double push) {
    p->fromFar  = pz_clip(p->fromFar + push);
    p->fromNear = pz_clip(p->fromNear + push);
}

double pz_pluck_read(tPzPluck * p, double length) {
    uint32_t whole = (uint32_t)length;
    double   part  = length - whole;
    double   share = (1.0 - part) / (1.0 + part);
    double   newer = p->line[0][(p->at + whole) & LINE_MASK];
    double   older = p->line[0][(p->at + whole + 1) & LINE_MASK];

    p->read = pz_clip(older + (share * (newer - p->read)));
    return p->read;
}

static double output(tPzPluck * p, double struck) {   // notes §4
    double blocked = pz_clip(struck - p->struck + (BLOCK_KEEP * p->blocked));

    p->body    = pz_clip((BODY_GAIN * (blocked - (BODY_ZERO * p->blocked))) + (BODY_KEEP * p->body));
    p->struck  = struck;
    p->blocked = blocked;
    return pz_clip(OUT_GAIN * p->body);
}

double pz_pluck_round(tPzPluck * p, const tPzPluckSet * s, double near, double length) {
    double struck = 0.5 * (p->fromNear + p->fromFar);
    double x      = p->fromNear;

    pz_glide(&p->dulled, near, s->brightness);

    for (int i = 0; i <= PZ_PLUCK_STIFF; i++) {   // each stage's last value is the next one's last input
        double last = p->stiff[i];
        double y    = (i == PZ_PLUCK_STIFF) ? x : pz_clip(last + (p->stiffness * (p->stiff[i + 1] - x)));

        p->stiff[i] = x;
        x           = y;
    }

    p->line[0][p->at] = (float)p->fromFar;
    p->fromNear       = pz_clip(-p->loop * p->dulled);
    p->fromFar        = pz_line_read(p->line[1], LINE_MASK, p->at, length + 1.0);
    p->line[1][p->at] = (float)-x;
    p->at             = (p->at - 1) & LINE_MASK;
    return output(p, struck);
}

// notes §5: a filter's phase delay at one frequency
double pz_pluck_dull_delay(double brightness) {
    double keep = 1.0 - pz_limit(brightness, 0.0, 1.0);

    return atan2(keep * sin(DULL_HEARD), 1.0 - (keep * cos(DULL_HEARD))) / DULL_HEARD;
}

double pz_pluck_stiff_delay(double stiffness) {
    return 1.0 + (2.0 * atan2(stiffness * sin(STIFF_HEARD), 1.0 - (stiffness * cos(STIFF_HEARD))) / STIFF_HEARD);
}
