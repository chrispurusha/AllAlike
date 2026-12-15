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
// Notes: Docs/code-notes/osBody.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "osBody.h"

#define TWO_PI              (6.283185307179586)
#define BODY_GAIN           (0.707)
#define DEEP_MIN_MS         (360.0)      // notes §4
#define BLEND_FROM_MS       (360.0)      // notes §5: Hold + Decay where the decay starts turning exponential
#define BLEND_SPAN_MS       (100.0)
#define DECAY_RATIO         (11.0)       // notes §5: (11^(1-u) - 1) / 10
#define HARD_START          (2.0 / 13.0) // notes §3
#define HARD_SWEEP_SCALE    (4.0)
#define CHIRP_MS            (150.0)
#define CHIRP_DEPTH         (5.5)
#define CHIRP_RATE          (40.0)
#define HARD_PUSH_MS        (5.0)
#define CRUSH_LEVELS        (3.5)     // notes §6
#define SAW_HARMONICS       (40)
#define HUM_HARMONICS       (6)
#define LOW_CUT_ORDER       (8)       // notes §7: 48 dB an octave
#define WAVE_POINTS         (4096)

uint32_t os_body_frames(const tOsBody * b, double rate) {
    double ms = fmax(0.0, b->attackMs) + fmax(0.0, b->holdMs) + fmax(0.0, b->decayMs);

    return (uint32_t)ceil(rate * ms / 1000.0) + 1;
}

void os_body_round(tOsBody * b) {
    double * v[] = {
        &b->startHz, &b->endHz, &b->sweepMs, &b->curve,    &b->chirp,  &b->deepHz,      &b->attackMs, &b->holdMs,
        &b->decayMs, &b->phase, &b->drive,   &b->lowCutHz, &b->fadeMs, &b->fadeWidthMs, &b->fadeCut,
    };

    for (size_t i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
        *v[i] = (float)*v[i];
    }
}

// notes §6: a sum of sines k = 1..n, 1/k each - a saw with n harmonics
static double saw(double x, int n) {
    double sum = 0.0;

    for (int k = 1; k <= n; k++) {
        sum += sin(k * x) / k;
    }

    return sum;
}

// notes §6: one cycle of what the drive mixes in, WAVE_POINTS + 1 points, scaled to peak 1
// notes §12: Wave - the file's cycle at WAVE_POINTS points, read straight when it has exactly that many; as it is, not normalised
static void wave_table(const tOsBody * b, double * table) {
    for (int i = 0; i < WAVE_POINTS; i++) {
        if ((b->wave == NULL) || (b->waveFrames == 0)) {
            table[i] = sin(TWO_PI * i / WAVE_POINTS);
            continue;
        }
        double   at   = (double)i * b->waveFrames / WAVE_POINTS;
        uint32_t k    = (uint32_t)at;
        double   frac = at - k;

        table[i] = b->wave[k] + ((b->wave[(k + 1) % b->waveFrames] - b->wave[k]) * frac);
    }

    table[WAVE_POINTS] = table[0];
}

static void drive_table(tOsBodyDrive mode, double * table) {
    double peak = 0.0;

    for (int i = 0; i <= WAVE_POINTS; i++) {
        double x = TWO_PI * i / WAVE_POINTS;

        switch (mode) {
            case eOsBodyDriveCrush:
                table[i] = trunc(CRUSH_LEVELS * sin(x)) / 3.0;
                break;

            case eOsBodyDriveSaw:
                table[i] = saw(x, SAW_HARMONICS);
                break;

            default:
                table[i] = saw(x, HUM_HARMONICS);
                break;
        }
        peak = fmax(peak, fabs(table[i]));
    }

    if ((mode != eOsBodyDriveCrush) && (peak > 0.0)) {
        for (int i = 0; i <= WAVE_POINTS; i++) {
            table[i] /= peak;
        }
    }
}

// notes §6: read at the phase as a 32-bit fraction of a cycle - a phase past the cycle's end holds its last point
static double read_table(const double * table, double x) {
    double   u     = x * (4294967296.0 / TWO_PI);
    uint32_t fixed = (u <= 0.0) ? 0u : ((u >= 4294967295.0) ? 0xFFFFFFFFu : (uint32_t)u);
    uint32_t i     = fixed >> 20;
    double   frac  = (double)(fixed & 0xFFFFF) / 1048576.0;

    return table[i] + ((table[i + 1] - table[i]) * frac);
}

// notes §5: the two decays, linear and exponential, blended by how long the body is
static double decay_blend(const tOsBody * b) {
    double length = b->holdMs + b->decayMs;

    if (length < BLEND_FROM_MS) {
        return 0.0;
    }
    return fmin(1.0, (length - BLEND_FROM_MS) / BLEND_SPAN_MS);
}

// notes §11: rate is the base rate; with sub > 1 the oscillator runs sub steps a frame, everything else once a frame,
// so the phase at each base frame is the base-rate render's; frames counts the output, at rate x sub
static void render(const tOsBody * b, double rate, int sub, float * out, uint32_t frames) {
    double   msPerFrame   = 1000.0 / rate;
    double   deepOver     = fmax(DEEP_MIN_MS, b->holdMs + b->decayMs);
    double   blend        = decay_blend(b);
    bool     tabled       = (b->drive > 0.0) && (((b->driveMode >= eOsBodyDriveCrush) && (b->driveMode <= eOsBodyDriveHum)) || (b->driveMode == eOsBodyDriveWave));
    double   mix          = (b->drive > 0.0) && (b->driveMode != eOsBodyDriveSoft) ? b->drive / 6.0 : 0.0;
    double * table        = tabled ? (double *)malloc((WAVE_POINTS + 1) * sizeof(double)) : NULL;
    double   phase0       = TWO_PI * b->phase;
    double   theta        = 0.0;

    // notes §3: Hard's sweep, end + (start' - end) e^(k u) normalised to land on the end
    double   k            = (16.0 * b->curve) - 20.0;
    double   hardFrames   = fmax(1.0, floor(rate * (HARD_SWEEP_SCALE / 1000.0) * b->sweepMs));
    double   hardStart    = b->startHz * HARD_START;
    double   hardA        = (b->endHz - hardStart) / (1.0 - exp(k));
    double   hardStep     = exp(k / hardFrames);
    double   hardM        = 1.0;
    double   chirpFrames  = floor(rate * (CHIRP_MS / 1000.0) * b->chirp);
    double   chirpStep    = (chirpFrames > 0.0) ? exp(-CHIRP_RATE / chirpFrames) : 0.0;
    double   chirpM       = CHIRP_DEPTH;
    int      pushFrames   = (int)(rate * HARD_PUSH_MS / 1000.0);
    int      push         = pushFrames;

    // notes §5: attack, hold, decay - counted in frames
    uint32_t attackFrames = (uint32_t)(rate * b->attackMs / 1000.0);
    uint32_t holdFrames   = (uint32_t)(rate * b->holdMs / 1000.0);
    uint32_t decayFrames  = (uint32_t)(rate * b->decayMs / 1000.0);
    double   expStep      = (decayFrames > 0) ? exp(-log(DECAY_RATIO) / decayFrames) : 0.0;
    double   expM         = 1.0 + (1.0 / (DECAY_RATIO - 1.0));
    double   fadeWidth    = b->fadeWidthMs / (b->hard ? 2.0 : 1.0);


    if ((table != NULL) && (b->driveMode == eOsBodyDriveWave)) {
        wave_table(b, table);
    } else if (table != NULL) {
        drive_table(b->driveMode, table);
    }
    double   tSum         = 0.0; // notes §13: time as a running sum

    uint32_t baseFrames   = (frames + sub - 1) / sub;

    for (uint32_t n = 0; n < baseFrames; n++) {
        double t = n * msPerFrame;
        double f;

        // notes §2, §3: the pitch now
        if (b->hard) {
            if (n < hardFrames) {
                hardM *= hardStep;
                f      = hardStart + hardA - (hardA * hardM);
            } else {
                f = b->endHz;
            }

            if (n < chirpFrames) {
                chirpM *= chirpStep;
                f      *= 1.0 + chirpM;
            }
        } else if (b->floatMath) {   // notes §13: the sweep in 32-bit float, its time a float of the running sum
            float tf = (float)tSum, sweep = (float)b->sweepMs, start = (float)b->startHz, end = (float)b->endHz;

            f = (tf <= sweep) ? (double)(start + ((end - start) * powf(tf / sweep, (float)b->curve))) : (double)end;
        } else {
            f = (t <= b->sweepMs) ? b->startHz + ((b->endHz - b->startHz) * pow(t / b->sweepMs, b->curve)) : b->endHz;
        }

        if (b->floatMath && !b->hard) {   // notes §13
            float tf = (float)tSum, over = (float)deepOver, deep = (float)b->deepHz;

            f -= (tf <= over) ? (double)(deep * tf / over) : (double)deep;
        } else {
            f -= (t <= deepOver) ? b->deepHz * t / deepOver : b->deepHz; // notes §4
        }
        tSum += msPerFrame;

        // notes §5: the envelope, linear and exponential decays blended
        double lin, ex;

        if (n < attackFrames) {
            lin = ex = (double)(n + 1) / attackFrames;
        } else if (n < attackFrames + holdFrames + 1) {
            lin = ex = 1.0;
        } else {
            uint32_t into = n - attackFrames - holdFrames;

            lin   = (decayFrames > 0) ? fmax(0.0, 1.0 - (double)into / decayFrames) : 0.0;
            expM *= expStep;
            ex    = fmax(0.0, expM - (1.0 / (DECAY_RATIO - 1.0)));
        }
        double gain = lin + (blend * (ex - lin));

        if (b->hard && (push > -1)) {   // notes §3
            push--;
        }

        for (int j = 0; (j < sub) && ((n * sub) + j < frames); j++) {
            double x = (float)(theta + phase0);                          // notes §6: the phase as the oscillator reads it
            double s = cos(x);

            if (table != NULL) {
                s = ((1.0 - mix) * s) + (mix * read_table(table, x));
            } else if (mix > 0.0) {   // eOsBodyDriveThird
                s += mix * cos(3.0 * x);
            }

            if (b->lowCutHz > 0.0) {   // notes §7: by the oscillator's own frequency
                double r = pow(fabs(f) / b->lowCutHz, LOW_CUT_ORDER);

                s -= s / (r + 1.0);
            }

            if (b->hard && (push > -1)) {   // notes §3
                s = fmax(-1.0, fmin(1.0, s + (s * (double)push / pushFrames)));
            }
            s                 *= BODY_GAIN;

            if (b->fadeCut > 0.0) {   // notes §8
                double d = (t - b->fadeMs) / fadeWidth;

                s *= 1.0 - (b->fadeCut / ((d * d) + 1.0));
            }

            if ((b->drive > 0.0) && (b->driveMode == eOsBodyDriveSoft)) {   // notes §6
                double y = s + (s * b->drive);

                s = copysign(1.0 - exp(-fabs(y)), y);
            }
            out[(n * sub) + j] = (float)(s * gain);
            theta             += f * TWO_PI / (rate * sub);

            if (theta > TWO_PI) {
                theta -= TWO_PI;
            }

            if (theta <= 0.0) {
                theta += TWO_PI;
            }
        }
    }

    free(table);
}

void os_body_render(const tOsBody * b, double rate, float * out, uint32_t frames) {
    render(b, rate, 1, out, frames);
}

#define OVERSAMPLE    (4)
#define TAPS_EACH     (32)     // notes §11: taps either side, at the 4x rate
#define PASS          (0.45)   // of the output rate

bool os_body_render_clean(const tOsBody * b, double rate, float * out, uint32_t frames) {
    uint32_t wide = os_body_frames(b, rate) * OVERSAMPLE;
    float *  fast = (float *)calloc(wide, sizeof(float));
    double   kernel[(2 * TAPS_EACH) + 1];
    double   sum  = 0.0;

    if (fast == NULL) {
        return false;
    }
    render(b, rate, OVERSAMPLE, fast, wide);

    // notes §11: a windowed sinc, its centre on the output frame, so the body is not delayed
    for (int k = -TAPS_EACH; k <= TAPS_EACH; k++) {
        double x = (double)k / OVERSAMPLE;
        double w = 0.42 + (0.5 * cos(M_PI * k / (TAPS_EACH + 1))) + (0.08 * cos(2.0 * M_PI * k / (TAPS_EACH + 1)));
        double h = (k == 0) ? 2.0 * PASS : sin(2.0 * M_PI * PASS * x) / (M_PI * x);

        kernel[k + TAPS_EACH] = h * w;
        sum                  += h * w;
    }

    for (uint32_t n = 0; n < frames; n++) {
        int64_t centre = (int64_t)n * OVERSAMPLE;
        double  acc    = 0.0;

        for (int k = -TAPS_EACH; k <= TAPS_EACH; k++) {
            int64_t i = centre + k;

            if ((i >= 0) && (i < (int64_t)wide)) {
                acc += kernel[k + TAPS_EACH] * fast[i];
            }
        }

        out[n] = (float)(acc / sum);
    }

    free(fast);
    return true;
}
