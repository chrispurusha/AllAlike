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

#include "osDrum.h"
#include "fxVoiceDrive.h"
#include "tr808Circuit.h"
#include "tr909Circuit.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define INNER_RATE         (88200.0)            // notes §3: the circuit runs at least this fast
#define TAPS_PER_SIDE      (24)                 // of the decimating filter, in output samples
#define KICK_HZ            (49.4)               // notes §4: the pitch the circuit settles at
#define KICK_CEILING       (2.0)                // notes §8: as 808Alike's
#define KICK_GAIN          (0.9)                // notes §2: level with the kick it replaced
#define FULL_VELOCITY      (100.0)              // notes §10: a normal step; what is above it is accent
#define VARIATION_SECS     (0.0371)             // notes §11
#define NORMAL_VOLTS       (4.0)                // notes §2: the trigger with no accent
#define ACCENT_VOLTS       (10.0)
#define NORMAL_GATE        (36.5 * 21.0 / 63.0) // notes §9: the 909's, by its accent DAC's codes
#define ACCENT_GATE        (36.5 * 42.0 / 63.0)
#define MOST_SECS          (6.0)
#define SWEEP_STEP_SECS    (0.0005)  // notes §6
#define SWEEP_POINTS       (400)
#define TAIL_FLOOR         (1e-4)    // -80 dB of the peak ends the sample
#define TAIL_FADE_SECS     (0.01)

_Static_assert(eTcBdR166 - eTcBdC41 == eOsKickR166 - eOsKickC41, "the kick's parts in the circuit's order");

// notes §10: 808Alike's and 909Alike's law
static double strike(const tOsDrum * drum, double normal, double accent) {
    double v = fmin(127.0, fmax(1.0, drum->velocity));

    return (v <= FULL_VELOCITY) ? normal * v / FULL_VELOCITY : normal + (accent * drum->accent * (v - FULL_VELOCITY) / (127.0 - FULL_VELOCITY));
}

static double seconds(const tOsDrum * drum) {   // notes §5
    double longer = 1.0;

    for (int i = 0; i < eOsKickParts; i++) {
        longer *= fmax(1.0, drum->part[i]);
    }

    return fmin(MOST_SECS, (0.5 + (3.5 * drum->decay)) * longer);
}

double os_drum_force(tOsDrumModel model, double accent, double velocity) {
    tOsDrum drum  = {.model = model, .accent = accent, .velocity = velocity};
    tOsDrum full  = {.model = model, .accent = accent, .velocity = 127.0};
    bool    is909 = (model == eOsDrum909Kick);
    double  normal = is909 ? NORMAL_GATE : NORMAL_VOLTS, most = is909 ? ACCENT_GATE : ACCENT_VOLTS;

    return strike(&drum, normal, most) / strike(&full, normal, most);
}

uint32_t os_drum_frames(const tOsDrum * drum, double rate) {
    return (uint32_t)ceil(seconds(drum) * rate);
}

// notes §3: a windowed sinc, cutting at 0.45 of the output rate
static void decimate(const float * in, uint64_t inCount, int k, float * out, uint32_t frames) {
    int      half = TAPS_PER_SIDE * k;
    double * h    = (double *)malloc(sizeof(double) * (size_t)((2 * half) + 1));
    double   sum  = 0.0;

    if (h == NULL) {
        return;
    }

    for (int i = -half; i <= half; i++) {
        double x = 0.9 * (double)i / (double)k;
        double w = 0.42 + (0.5 * cos(M_PI * i / half)) + (0.08 * cos(2.0 * M_PI * i / half));

        h[i + half] = ((i == 0) ? 1.0 : (sin(M_PI * x) / (M_PI * x))) * w;
        sum        += h[i + half];
    }

    for (uint32_t n = 0; n < frames; n++) {
        int64_t centre = (int64_t)n * k;
        double  acc    = 0.0;

        for (int i = -half; i <= half; i++) {
            int64_t at = centre + i;

            if ((at >= 0) && ((uint64_t)at < inCount)) {
                acc += h[i + half] * in[at];
            }
        }

        out[n] = (float)(acc / sum);
    }

    free(h);
}

// notes §6: the drum's own pitch above where it settles, a point each half turn
typedef struct {
    int    count;
    double at[SWEEP_POINTS];    // seconds
    double ratio[SWEEP_POINTS]; // the pitch there over the settled one
} tDrop;

static double drop_at(const tDrop * d, double t) {
    int i = 0;

    if ((d->count == 0) || (t <= d->at[0])) {
        return (d->count > 0) ? d->ratio[0] : 1.0;
    }

    while ((i < d->count - 1) && (d->at[i + 1] < t)) {
        i++;
    }

    if (i >= d->count - 1) {
        return d->ratio[d->count - 1];
    }
    return d->ratio[i] + ((d->ratio[i + 1] - d->ratio[i]) * (t - d->at[i]) / (d->at[i + 1] - d->at[i]));
}

// notes §4: the pitch it settles at, Tune and the circuit's own parts (§8) counted
static double settled_hz(const tOsDrum * drum) {
    const double * p    = drum->part;
    double         side = 1.0 / ((1.0 / (47e3 + (6.8e3 * p[eOsKickR166]))) + (1.0 / 1e6) + (1.0 / 470e3));
    double         own  = 1.0 / (2.0 * M_PI * 0.015e-6 * sqrt(1e6 * p[eOsKickR167] * p[eOsKickC41] * p[eOsKickC42] * side));

    return (drum->tuneHz > 0.0) ? own * drum->tuneHz / KICK_HZ : own;
}

static void drop_read(tDrop * d, const float * x, uint64_t count, double step, double hz) {
    double last = -1.0, peak = 0.0;

    d->count = 0;

    for (uint64_t i = 0; i < count; i++) {
        peak = fmax(peak, fabs((double)x[i]));
    }

    double held = 0.0;   // the swing since the last crossing: a crossing in the silence after the ring is not one

    for (uint64_t i = 1; (i < count) && (d->count < SWEEP_POINTS); i++) {
        held = fmax(held, fabs((double)x[i]));

        if ((x[i - 1] < 0.0f) != (x[i] < 0.0f)) {
            double t = ((double)i - (x[i] / ((double)x[i] - x[i - 1]))) * step;

            if (held < (peak * 0.003)) {
                if (last >= 0.0) {
                    break;
                }
            } else if (last >= 0.0) {
                double ratio = 0.5 / ((t - last) * hz);

                if ((ratio > 0.9) && (ratio < 2.0)) {
                    d->at[d->count]      = 0.5 * (t + last);
                    d->ratio[d->count++] = fmax(ratio, 1.0);
                }
            }
            last = t;
            held = 0.0;
        }
    }
}

// notes §2: one strike of 808Alike's bass drum; with a drop, notes §6's sweep in place of its own
static void kick_808(tTr808Circuit * c, const tOsDrum * drum, double step, const tDrop * drop, float * out, uint64_t count) {
    double   tune  = (drum->tuneHz > 0.0) ? drum->tuneHz / KICK_HZ : 1.0;
    uint64_t every = (uint64_t)fmax(1.0, llround(SWEEP_STEP_SECS / step));
    double   depth = drum->sweep, slower = fmax(0.01, drum->sweepTime);

    tr808c_init_bass(c, 1.0 / step);

    for (int i = 0; i < eOsKickParts; i++) {
        tr808c_part(c, (eTcPart)(eTcBdC41 + i), drum->part[i]);
    }

    tr808c_knobs(c, 0, (1.5 * tune) - 1.0, drum->decay, drum->tone);   // notes §4
    tr808c_hit(c, 0, strike(drum, NORMAL_VOLTS, ACCENT_VOLTS), false);

    for (uint64_t i = 0; i < count; i++) {
        if ((drop != NULL) && ((i % every) == 0)) {
            double t    = (double)i * step;
            double want = 1.0 + (depth * (drop_at(drop, t / slower) - 1.0));

            tr808c_knobs(c, 0, (1.5 * tune * want / drop_at(drop, t)) - 1.0, drum->decay, drum->tone);
        }
        out[i] = tr808c_sample(c, 0);
    }
}

static bool render_808(const tOsDrum * drum, double step, float * out, uint64_t count) {
    tTr808Circuit * c = (tTr808Circuit *)malloc(sizeof(tTr808Circuit));

    if (c == NULL) {
        return false;
    }
    kick_808(c, drum, step, NULL, out, count);

    if ((fabs(drum->sweep - 1.0) > 0.01) || (fabs(drum->sweepTime - 1.0) > 0.01)) {   // notes §6
        tDrop drop;

        drop_read(&drop, out, count, step, settled_hz(drum));
        kick_808(c, drum, step, &drop, out, count);
    }
    free(c);
    return true;
}

static bool render_909(const tOsDrum * drum, double step, float * out, uint64_t count) {   // notes §9
    tTr909Circuit * c = (tTr909Circuit *)malloc(sizeof(tTr909Circuit));
    const double *  p = drum->part;

    if (c == NULL) {
        return false;
    }
    tr909c_init_bass(c, 1.0 / step);
    tr909c_bd_parts(c, p[eOsKickC14], p[eOsKickR59], p[eOsKickC9], p[eOsKickC8]);
    tr909c_knobs(c, 0, drum->tune, drum->attack, drum->decay);

    for (uint64_t i = (uint64_t)((double)drum->variation * VARIATION_SECS / step); i > 0; i--) {   // notes §11
        tr909c_frame(c);
    }

    tr909c_hit(c, 0, strike(drum, NORMAL_GATE, ACCENT_GATE));

    for (uint64_t i = 0; i < count; i++) {
        out[i] = tr909c_bass_sample(c);
    }

    free(c);
    return true;
}

static void drive(const tOsDrum * drum, double step, float * io, uint64_t count) {   // notes §8: Gain, into the Alikes' own ceiling
    tFxVoiceDrive v;

    fx_voice_drive_init(&v, 1.0 / step);
    fx_voice_drive_set_ceiling(&v, KICK_CEILING);
    fx_voice_drive_set_antialias(&v, true);
    fx_voice_drive_set(&v, drum->gain);
    fx_voice_drive_reset(&v);
    fx_voice_drive_process(&v, io, (int)count);

    for (uint64_t i = 0; i < count; i++) {
        io[i] *= (float)KICK_GAIN;
    }
}

uint32_t os_drum_render(const tOsDrum * drum, double rate, float * out, uint32_t frames) {
    int      k     = (int)fmax(1.0, ceil(INNER_RATE / rate));
    double   step  = 1.0 / (rate * k);
    uint64_t count = (uint64_t)frames * k;
    float *  inner = (float *)malloc(sizeof(float) * count);

    if ((inner == NULL) || !((drum->model == eOsDrum909Kick) ? render_909(drum, step, inner, count) : render_808(drum, step, inner, count))) {
        free(inner);
        return 0;
    }
    drive(drum, step, inner, count);
    decimate(inner, count, k, out, frames);
    free(inner);

    // notes §5: ends once it has died away
    double   peak  = 0.0;

    for (uint32_t n = 0; n < frames; n++) {
        peak = fmax(peak, fabs((double)out[n]));
    }

    uint32_t used  = frames;

    while ((used > 1) && (fabs((double)out[used - 1]) < (peak * TAIL_FLOOR))) {
        used--;
    }
    uint32_t fade  = (uint32_t)fmin(used, TAIL_FADE_SECS * rate);

    for (uint32_t n = 0; n < fade; n++) {
        out[used - fade + n] *= (float)(1.0 - ((double)(n + 1) / fade));
    }

    return used;
}
