/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osDrum.md - "// notes §k" refers there.
// Notes: Docs/code-notes/osPerc.md - "// notes §k" refers there.

#include <math.h>
#include <stdbool.h>
#include <stddef.h>

#include "osPerc.h"

#define PEAK           (0.707)
#define LONGEST        (4.0)      // seconds
#define FADE           (0.005)
#define SIXTY_DB       (6.907755) // ln 1000
#define FILTER_STEP    (16)       // frames between two settings of the noise's band

typedef struct {
    double g, k, a;
    double s1, s2;
} tFilter;

static void filter_set(tFilter * f, double hz, double q, double rate) {
    double top = 0.49 * rate;

    f->g = tan(M_PI * (hz < top ? hz : top) / rate);
    f->k = 1.0 / q;
    f->a = 1.0 / (1.0 + (f->g * (f->g + f->k)));
}

static double filter_run(tFilter * f, double x, bool high) {
    double hp = (x - ((f->g + f->k) * f->s1) - f->s2) * f->a;
    double bp = (f->g * hp) + f->s1;
    double lp = (f->g * bp) + f->s2;

    f->s1 = (f->g * hp) + bp;
    f->s2 = (f->g * bp) + lp;
    return high ? hp : lp;
}

static double noise_next(uint32_t * state) {
    uint32_t x = *state;

    x     ^= x << 13;
    x     ^= x >> 17;
    x     ^= x << 5;
    *state = x;
    return ((double)x / 2147483648.0) - 1.0;
}

static double partial_decay(const tOsPerc * p, uint32_t k) {
    return p->toneDecayMs * pow((double)(k + 1), -2.0 * p->damping);
}

static double burst_start(const tOsPerc * p, uint32_t burst) {
    return (double)burst * p->burstMs * 0.001;
}

static uint32_t burst_count(const tOsPerc * p) {
    return p->bursts < 1 ? 1 : (p->bursts > OS_PERC_BURSTS ? OS_PERC_BURSTS : p->bursts);
}

uint32_t os_perc_frames(const tOsPerc * p, double rate) {
    double noise = burst_start(p, burst_count(p) - 1) + (0.001 * (p->attackMs + ((p->tail > 0.0) && (p->tailMs > p->decayMs) ? p->tailMs : p->decayMs)));
    double tone  = 0.001 * p->toneDecayMs;
    double secs  = p->mix <= 0.0 ? tone : (p->mix >= 1.0 ? noise : fmax(tone, noise));

    return (uint32_t)(fmin(secs + FADE, LONGEST) * rate);
}

// notes §2, §3
static void render_tone(const tOsPerc * p, double rate, float * out, uint32_t frames) {
    double   phase[OS_PERC_PARTIALS] = {0}, ratio[OS_PERC_PARTIALS], level[OS_PERC_PARTIALS], fall[OS_PERC_PARTIALS];
    uint32_t count     = p->partials < 1 ? 1 : (p->partials > OS_PERC_PARTIALS ? OS_PERC_PARTIALS : p->partials);
    double   sweep     = p->sweep;
    double   sweepFall = exp(-1000.0 / (fmax(p->sweepMs, 0.1) * rate));

    for (uint32_t k = 0; k < count; k++) {
        ratio[k] = pow((double)(k + 1), p->stretch);
        level[k] = pow(10.0, p->brightness * (double)k / 20.0);
        fall[k]  = exp(-SIXTY_DB * 1000.0 / (fmax(partial_decay(p, k), 1.0) * rate));
    }

    for (uint32_t i = 0; i < frames; i++) {
        double hz  = p->toneHz * exp2(sweep / 12.0);
        double sum = 0.0;

        for (uint32_t k = 0; k < count; k++) {
            double at = hz * ratio[k];

            if (at < (0.5 * rate)) {
                sum += level[k] * sin(2.0 * M_PI * phase[k]);
            }
            phase[k] += at / rate;
            phase[k] -= floor(phase[k]);
            level[k] *= fall[k];
        }

        sweep *= sweepFall;
        out[i] = (float)sum;
    }
}

// notes §5, §6
static double noise_level(const tOsPerc * p, double t) {
    double   attack = 0.001 * p->attackMs;
    uint32_t burst  = burst_count(p) - 1;

    while ((burst > 0) && (t < burst_start(p, burst))) {
        burst--;
    }
    t -= burst_start(p, burst);

    if (t < attack) {
        return t / attack;
    }
    t -= attack;
    return ((1.0 - p->tail) * exp(-SIXTY_DB * t / (0.001 * fmax(p->decayMs, 0.5)))) + (p->tail * exp(-SIXTY_DB * t / (0.001 * fmax(p->tailMs, 0.5))));
}

// notes §4: adds the noise to out, at the tone's own peak
static void render_noise(const tOsPerc * p, double rate, float * out, uint32_t frames, double toneGain) {
    tFilter  low[2] = {0}, high[2] = {0};
    double   ringQ = 0.707 * pow(16.0, p->ring);
    uint32_t state = (p->seed * 2654435761u) | 1u;
    double   peak  = 0.0;

    for (int pass = 0; pass < 2; pass++) {   // the first finds the noise's peak
        double gain = pass == 0 ? 0.0 : (peak > 0.0 ? p->mix / peak : 0.0);

        state  = (p->seed * 2654435761u) | 1u;
        low[0] = low[1] = high[0] = high[1] = (tFilter){
            0
        };

        for (uint32_t i = 0; i < frames; i++) {
            double t = (double)i / rate;

            if ((i % FILTER_STEP) == 0) {
                double top = p->highHz * exp2(-p->darken * fmin(t / (0.001 * fmax(p->decayMs, 0.5)), 2.0));

                filter_set(&low[0], p->lowHz, ringQ, rate);
                filter_set(&low[1], p->lowHz, 0.707, rate);
                filter_set(&high[0], fmax(top, 100.0), 0.707, rate);
                filter_set(&high[1], fmax(top, 100.0), 0.707, rate);
            }
            double x = noise_next(&state);

            x = filter_run(&low[1], filter_run(&low[0], x, true), true);
            x = filter_run(&high[1], filter_run(&high[0], x, false), false) * noise_level(p, t);

            if (pass == 0) {
                peak = fmax(peak, fabs(x));
            } else {
                out[i] = (float)((out[i] * toneGain) + (x * gain));
            }
        }
    }
}

static double peak_of(const float * x, uint32_t frames) {
    double peak = 0.0;

    for (uint32_t i = 0; i < frames; i++) {
        peak = fmax(peak, fabs((double)x[i]));
    }

    return peak;
}

void os_perc_render(const tOsPerc * p, double rate, float * out, uint32_t frames) {
    uint32_t fade = (uint32_t)(FADE * rate);
    double   peak = 0.0;

    for (uint32_t i = 0; i < frames; i++) {
        out[i] = 0.0f;
    }

    if (p->mix < 1.0) {
        render_tone(p, rate, out, frames);
        peak = peak_of(out, frames);
    }
    render_noise(p, rate, out, frames, peak > 0.0 ? (1.0 - p->mix) / peak : 0.0);
    peak = peak_of(out, frames);

    for (uint32_t i = 0; i < frames; i++) {
        double gain = peak > 0.0 ? PEAK / peak : 0.0;

        if ((frames - i) <= fade) {
            gain *= (double)(frames - 1 - i) / (double)fade;
        }
        out[i] = (float)(out[i] * gain);
    }
}
