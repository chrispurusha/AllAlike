/*
 * ProphAlike - the Comb Filter oscillator.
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
// Notes: Docs/code-notes/prophCombOsc.md - "// notes §k" refers there.

#include <string.h>

#include "prophCombOsc.h"

#define GAIN_LEAST        (0.05)        // notes §2: Input Gain 0 and 99
#define GAIN_MOST         (0.40)
#define FEEDBACK_GLIDE    (1.0 / 241.0) // notes §3
#define LENGTH_GLIDE      (1.0 / 410.0)
#define NOISE_OPEN        (0.00915)     // notes §4: the step from which the noise is not filtered
#define NOISE_OCTAVE      (0.1624)      // and what its corner loses an octave below it
#define SQUARE_STEEP      (16.0)
#define DRIVE             (16.0)        // notes §5
#define PRIME_QUIET       (0.001)       // notes §7
#define PRIME_LEAST       (512u)
#define PRIME_MOST        (4800u)

tProphCombOscSet proph_comb_osc_set(const tProphCombOscSound * sound, double increment, double eg, double source) {
    double           step     = pz_limit(increment, 1e-9, 1.0);
    double           dial     = pz_limit(pz_share_up(sound->feedback) + (pz_share(sound->feedbackEgAmount) * eg) + (pz_share(sound->feedbackAmount) * source), 0.0, 1.0);
    double           feedback = pz_ease(dial);
    double           centre   = pz_limit(round(sound->loopLpf), 0.0, 99.0) / 99.0;
    tProphCombOscSet s        = {
        .step        = step,
        .length      = pz_limit((2.0 / step) - 1.0,                                                              1.0, PROPH_COMB_LINE - 2),
        .feedback    = feedback,
        .gain        = fmin(GAIN_LEAST + ((GAIN_MOST - GAIN_LEAST) * pz_share_up(sound->inputGain)), 1.0 - feedback),
        .waveLevel   =                                      0.5 * pz_limit(round(sound->inputLevel),             0.0,         99.0) / 99.0,
        .noiseLevel  =                                      0.5 * pz_limit(round(sound->noiseLevel),             0.0,         99.0) / 99.0,
        .centre      = centre,
        .sides       =                                                         0.5 * (1.0 - centre),
        .noiseCorner = pz_limit(1.0 + (NOISE_OCTAVE * log2(step / NOISE_OPEN)),                                  0.0,                 1.0),
        .inputForm   = sound->inputForm
    };

    return s;
}

static double input_wave(int form, double phase) {
    double hill = 0.5 - fabs(phase);

    return (form == 1) ? pz_square(hill, SQUARE_STEEP) : ((form == 2) ? (2.0 * hill) : phase);
}

// notes §1: what comes round a comb's loop: the line read between two samples by an all-pass, then the loop low-pass
static double comb_read(tProphComb * c, uint32_t near, double allpass, const tProphCombOscSet * s) {
    const uint32_t mask = PROPH_COMB_LINE - 1;
    double         now  = pz_clip(c->line[(near + 1) & mask] + (allpass * (c->line[near & mask] - c->last)));
    double         low  = (s->centre * c->last) + (s->sides * (now + c->before));

    c->before = c->last;
    c->last   = now;
    return low;
}

double proph_comb_osc_next(tProphCombOsc * o, const tProphCombOscSet * s) {
    if (!o->started) {
        o->started  = true;
        o->feedback = s->feedback;
        o->length   = s->length;
    }
    pz_glide(&o->feedback, s->feedback, FEEDBACK_GLIDE);
    pz_glide(&o->length, s->length, LENGTH_GLIDE);
    pz_glide(&o->noiseLow, pz_noise_next(&o->noise), s->noiseCorner);
    pz_step(&o->phase, s->step);

    double   square  = o->feedback * o->feedback;
    double   extra   = 0.5 * square * square * square;   // notes §5
    double   whole   = floor(o->length);
    double   part    = o->length - whole;
    double   allpass = (1.0 - part) / (1.0 + part);
    uint32_t near    = o->at + (uint32_t)whole;
    double   in      = (s->waveLevel * (1.0 - extra) * input_wave(s->inputForm, o->phase)) + (s->noiseLevel * o->noiseLow);

    double   round1  = comb_read(&o->first, near, allpass, s);
    double   into1   = (s->gain * in) + (o->feedback * round1);
    double   round2  = comb_read(&o->second, near, allpass, s);
    double   into2   = (s->gain * pz_clip(into1 + (extra * round1))) + (o->feedback * round2);

    o->first.line[o->at]  = (float)pz_clip(into1);
    o->second.line[o->at] = (float)pz_clip(into2);
    o->at                 = (o->at - 1) & (PROPH_COMB_LINE - 1);
    return pz_clip(DRIVE * (into2 + (extra * round2))) * (0.5 + extra);
}

void proph_comb_osc_reset(tProphCombOsc * o) {
    memset(o, 0, sizeof(*o));
}

void proph_comb_osc_prime(tProphCombOsc * o, const tProphCombOscSound * sound, double increment, uint32_t * budget) {
    tProphCombOscSet s      = proph_comb_osc_set(sound, increment, 0.0, 0.0);
    double           rounds = 1.0 + (log(PRIME_QUIET) / log(pz_limit(s.feedback, 0.001, 0.9999)));   // of the loop, until it has settled
    uint32_t         want   = (uint32_t)fmin(PRIME_MOST, ceil(rounds * s.length));
    uint32_t         frames = want;

    if (want > *budget) {
        frames = (*budget > PRIME_LEAST) ? *budget : ((want < PRIME_LEAST) ? want : PRIME_LEAST);
    }
    *budget -= (frames < *budget) ? frames : *budget;
    o->phase = pz_wrap(s.step * (PRIME_MOST - frames));   // so that it ends where a whole run would

    for (uint32_t i = 0; i < frames; i++) {
        (void)proph_comb_osc_next(o, &s);
    }
}

void proph_comb_osc_restart(tProphCombOsc * o, const tProphCombOscSound * sound, double increment) {
    o->phase = pz_wrap(proph_comb_osc_set(sound, increment, 0.0, 0.0).step * PRIME_MOST);
}
