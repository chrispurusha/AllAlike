/*
 * PpgAlike - the voice's four-pole low-pass, its converters and its amplifier.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/wvFilter.md - "// notes §k" refers there.

#include <math.h>

#include "wvFilter.h"

#define VT2      (0.0517298f)             // 2 kT/q at 27 C
#define POLE4    (820.0f / 620.0f)        // the last capacitor against its matched value
#define LSB      (0.017f)                 // a control converter's step, volts: notes §2
#define PI_F     (3.14159265f)

void wv_filter_set(tWvFilter * f, float cutoffHz, float k, float rate) {
    f->g  = tanf(PI_F * fminf(cutoffHz, 0.45f * rate) / rate);
    f->g4 = tanf(PI_F * fminf(cutoffHz * POLE4, 0.45f * rate) / rate);
    f->k  = k;
}

static inline float th(float x) {   // tanh, within 1.1e-4
    if (x > 4.9f) {
        return 1.0f;
    }

    if (x < -4.9f) {
        return -1.0f;
    }
    float s = x * x;

    return x * (135135.0f + s * (17325.0f + s * (378.0f + s))) / (135135.0f + s * (62370.0f + s * (3150.0f + s * 28.0f)));
}

float wv_tanh(float x) {
    return th(x);
}

static inline float slope(float v) {   // tanh v / v
    return (fabsf(v) < 1e-3f) ? 1.0f : th(v) / v;
}

float wv_filter_run(tWvFilter * f, float volts) {   // notes §1
    float * s     = f->v;
    float   x = volts / VT2, t[4], G[4], S[4];
    float   in[4] = {f->g, f->g, f->g, f->g4};

    for (int i = 0; i < 4; i++) {
        t[i] = slope(s[i]);
        float d = 1.0f / (1.0f + in[i] * t[i]);

        G[i] = in[i] * t[i] * d;
        S[i] = s[i] * t[i] * d;
    }

    float   tu    = slope(x - f->k * t[3] * s[3]);
    float   gg    = G[0] * G[1] * G[2] * G[3];
    float   ss    = ((S[0] * G[1] + S[1]) * G[2] + S[2]) * G[3] + S[3];
    float   y4    = (gg * tu * x + ss) / (1.0f + gg * tu * f->k);
    float   a = tu * (x - f->k * y4), v = 0.0f;

    for (int i = 0; i < 4; i++) {
        float y = G[i] * a + S[i];

        v    = s[i] + in[i] * (a - y);
        s[i] = 2.0f * v - s[i];
        a    = y;
    }

    return v;
}

float wv_cutoff_hz(float code, float openHz) {
    const float divide = (1.0f / 39.0f) / (1.0f / 39.0f + 1.0f / 2.2f + 1.0f / 470.0f + 1.0f / 100.0f);

    return openHz * expf(-code * LSB * divide / (0.5f * VT2));
}

float wv_resonance(float code, float trimOhms) {
    float amps = (code * LSB - 0.5f) / (2200.0f + trimOhms + 900.0f);

    return (amps <= 0.0f) ? 0.0f : 4.0f * amps / 500e-6f * (220.0f / 200.0f);
}

float wv_gain(float code) {   // notes §3: measured
    float a = fmaxf(code + 8.0f, 0.0f) / 257.0f;

    return powf(a, 4.12f);
}
