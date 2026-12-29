/*
 * TempestAlike - drums of our own, in place of samples the user does not have.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpStandIn.md - "// notes §k" refers there.

#include "tpStandIn.h"
#include "tpStandInDrums.h"

#include "../../808Alike/src/tr808Circuit.h"
#include "../../909Alike/src/tr909Circuit.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SHORT_LOW      (130.0)    // notes §6
#define SHORT_STEP     (0.95)
#define SHORT_Q        (1.1)
#define SHORT_GAIN     (8.0)
#define KNEE           (0.6f)
#define STOP           (32)
#define HIT_QUIET      (0.05)     // seconds under the floor that end a strike
#define LAYERS         (5)
#define LONGEST        (2.6)      // seconds
#define BAND_LOW       (90.0)     // notes §5
#define BAND_STEP      (0.7)      // octaves
#define BAND_GAIN      (20.0)
#define BAND_Q         (2.0)
#define HIT_RATE       (88200.0)
#define HIT_SECONDS    (2.5)
#define HIT_VOLTS      (9.0)      // notes §2: a firm strike
#define HIT_GATE       (24.0)
#define TAPS           (16)       // a side, of the filter that reads a strike at another pitch
#define FADE           (220)
#define FLOOR          (3e-4)     // of the peak: where a drum ends

typedef struct {
    uint8_t kit;                  // 0 the 808, 1 the 909
    uint8_t voice, other;         // other: the 808's alternate instrument
    uint8_t knob[3];              // tenths
} tHit;

/* *INDENT-OFF* */
static const tHit kHits[] = {     // notes §2
    {0, 0, 0, {5, 2, 3}}, {0, 0, 0, {5, 5, 3}}, {0, 0, 0, {5, 9, 3}}, {0, 0, 0, {5, 2, 9}}, {0, 0, 0, {5, 5, 9}}, {0, 0, 0, {5, 9, 9}},
    {0, 1, 0, {2, 2, 0}}, {0, 1, 0, {2, 6, 0}}, {0, 1, 0, {2, 10, 0}}, {0, 1, 0, {8, 2, 0}}, {0, 1, 0, {8, 6, 0}}, {0, 1, 0, {8, 10, 0}},
    {0, 2, 0, {5, 0, 0}}, {0, 3, 0, {5, 0, 0}}, {0, 4, 0, {5, 0, 0}}, {0, 2, 1, {5, 0, 0}}, {0, 3, 1, {5, 0, 0}}, {0, 4, 1, {5, 0, 0}},
    {0, 5, 0, {0, 0, 0}}, {0, 5, 1, {0, 0, 0}}, {0, 6, 0, {0, 0, 0}}, {0, 6, 1, {0, 0, 0}}, {0, 7, 0, {0, 0, 0}},
    {0, 8, 0, {0, 1, 0}}, {0, 8, 0, {0, 5, 0}}, {0, 8, 0, {0, 9, 0}},
    {0, 9, 0, {2, 2, 0}}, {0, 9, 0, {2, 8, 0}}, {0, 9, 0, {8, 2, 0}}, {0, 9, 0, {8, 8, 0}}, {0, 10, 0, {0, 0, 0}},
    {1, 0, 0, {3, 2, 3}}, {1, 0, 0, {3, 2, 8}}, {1, 0, 0, {3, 8, 3}}, {1, 0, 0, {3, 8, 8}}, {1, 0, 0, {8, 5, 3}}, {1, 0, 0, {8, 5, 8}},
    {1, 1, 0, {3, 3, 3}}, {1, 1, 0, {3, 3, 8}}, {1, 1, 0, {3, 8, 3}}, {1, 1, 0, {3, 8, 8}}, {1, 1, 0, {8, 3, 5}}, {1, 1, 0, {8, 8, 8}},
    {1, 2, 0, {5, 3, 0}}, {1, 2, 0, {5, 8, 0}}, {1, 3, 0, {5, 3, 0}}, {1, 3, 0, {5, 8, 0}}, {1, 4, 0, {5, 3, 0}}, {1, 4, 0, {5, 8, 0}},
    {1, 5, 0, {0, 0, 0}}, {1, 6, 0, {0, 0, 0}},
};
/* *INDENT-ON* */

#define HITS    ((int)(sizeof(kHits) / sizeof(kHits[0])))

static tTr808Circuit * gFresh808;  // notes §2: set up once and copied, as setting up is most of a strike; until tpd_done()
static tTr909Circuit * gFresh909;
static float *         gStrike[HITS];
static int64_t         gStruck[HITS];

static double time_ms(uint16_t v) {
    return 2.0 * exp2(v / 8.0);
}

static double note_hz(double tenths) {
    return 440.0 * exp2((tenths - 690.0) / 120.0);
}

static double level(uint16_t v) {
    return pow(10.0, -v / 40.0);
}

static float peak_of(const float * x, int64_t n) {
    float peak = 0.0f;

    for (int64_t i = 0; i < n; i++) {
        peak = fmaxf(peak, fabsf(x[i]));
    }

    return peak;
}

static void drive(float * x, int64_t n, uint16_t tenths) {   // leaves a peak of 1
    float peak = peak_of(x, n), amount = (float)tenths * 0.1f;

    for (int64_t i = 0; (peak > 0.0f) && (i < n); i++) {
        float v = x[i] / peak;

        x[i] = (tenths == 0) ? v : tanhf(v * amount) / tanhf(amount);
    }
}

int tpd_hits(void) {
    return HITS;
}

typedef struct {
    float   peak;
    int64_t quiet;
} tEnd;

static bool ended(tEnd * e, float x) {
    e->peak  = fmaxf(e->peak, fabsf(x));
    e->quiet = (fabsf(x) < (e->peak * FLOOR)) ? e->quiet + 1 : 0;
    return (e->peak > 0.0f) && (e->quiet > (int64_t)(HIT_QUIET * HIT_RATE));
}

static int64_t strike(const tHit * hit, float * raw, int64_t room) {   // notes §2: at HIT_RATE
    int64_t n   = 0;
    tEnd    end = {0};

    if (hit->kit == 0) {
        if ((gFresh808 == NULL) && ((gFresh808 = (tTr808Circuit *)calloc(1, sizeof(tTr808Circuit))) != NULL)) {
            tr808c_init(gFresh808, HIT_RATE);
            tr808c_settle(gFresh808);
        }
        tTr808Circuit * c = (tTr808Circuit *)malloc(sizeof(tTr808Circuit));

        if ((c == NULL) || (gFresh808 == NULL)) {
            free(c);
            return 0;
        }
        *c = *gFresh808;
        tr808c_knobs(c, hit->voice, hit->knob[0] * 0.1, hit->knob[1] * 0.1, hit->knob[2] * 0.1);
        tr808c_hit(c, hit->voice, HIT_VOLTS, hit->other != 0);

        while ((n < room) && tr808c_awake(c, hit->voice, hit->other != 0) && ((n == 0) || !ended(&end, raw[n - 1]))) {
            tr808c_frame(c);
            raw[n++] = tr808c_sample(c, hit->voice);
        }
        free(c);
    } else {
        if ((gFresh909 == NULL) && ((gFresh909 = (tTr909Circuit *)calloc(1, sizeof(tTr909Circuit))) != NULL)) {
            tr909c_init(gFresh909, HIT_RATE);
            tr909c_settle(gFresh909);
        }
        tTr909Circuit * c = (tTr909Circuit *)malloc(sizeof(tTr909Circuit));

        if ((c == NULL) || (gFresh909 == NULL)) {
            free(c);
            return 0;
        }
        *c = *gFresh909;   // the hats and cymbals point into the first one, and are not struck
        tr909c_knobs(c, hit->voice, hit->knob[0] * 0.1, hit->knob[1] * 0.1, hit->knob[2] * 0.1);
        tr909c_hit(c, hit->voice, HIT_GATE);

        while ((n < room) && tr909c_awake(c, hit->voice) && ((n == 0) || !ended(&end, raw[n - 1]))) {
            tr909c_frame(c);
            raw[n++] = tr909c_sample(c, hit->voice);
        }
        free(c);
    }
    return n;
}

static const float * struck(int hit, int64_t * frames) {
    if ((hit < HITS) && (gStrike[hit] == NULL)) {
        int64_t most = (int64_t)(HIT_RATE * HIT_SECONDS);

        gStrike[hit] = (float *)malloc(sizeof(float) * (size_t)most);
        gStruck[hit] = (gStrike[hit] != NULL) ? strike(&kHits[hit], gStrike[hit], most) : 0;
    }
    *frames = (hit < HITS) ? gStruck[hit] : 0;
    return (hit < HITS) ? gStrike[hit] : NULL;
}

void tpd_done(void) {
    for (int i = 0; i < HITS; i++) {
        free(gStrike[i]);
        gStrike[i] = NULL;
    }

    free(gFresh808);
    free(gFresh909);
    gFresh808 = NULL;
    gFresh909 = NULL;
}

static int64_t render_hit(const uint16_t * d, float * out, int64_t room) {
    int64_t       from  = 0;
    const float * raw   = struck(d[eTpdHit], &from);
    double        step  = (HIT_RATE / TPD_RATE) * exp2((d[eTpdHitPitch] - 480.0) / 120.0);
    double        reach = TAPS * step;

    if (raw == NULL) {
        return 0;
    }
    int64_t       n     = (int64_t)(from / step);
    double        fall = (d[eTpdHitFade] == TPD_NONE) ? 1.0 : exp(-6.907755 / (time_ms(d[eTpdHitFade]) * 0.001 * TPD_RATE)), gain = 1.0;

    n = (n < room) ? n : room;
    int64_t       made  = 0;
    double        w = 0.9 * M_PI / step, c1 = cos(w), s1 = sin(w), c2 = cos(M_PI / reach), s2 = sin(M_PI / reach);

    for (int64_t i = 0; (i < n) && (gain > (FLOOR * 0.1)); i++) {   // a windowed sinc, cutting at 0.45 of the rate read at
        double  at = (double)i * step, sum = 0.0;
        int64_t first = (int64_t)ceil(at - reach), last = (int64_t)floor(at + reach);

        first  = (first > 0) ? first : 0;
        last   = (last < from) ? last : from - 1;
        double  u = (double)first - at, sx = sin(u * w), cx = cos(u * w), sy = sin(u * M_PI / reach), cy = cos(u * M_PI / reach);

        for (int64_t k = first; k <= last; k++, u += 1.0) {   // both turned on by a step at a time
            sum += raw[k] * ((fabs(u) < 1e-6) ? 1.0 : sx / (u * w)) * (0.5 + (0.5 * cy));
            double t = (sx * c1) + (cx * s1);

            cx   = (cx * c1) - (sx * s1);
            sx   = t;
            t    = (sy * c2) + (cy * s2);
            cy   = (cy * c2) - (sy * s2);
            sy   = t;
        }

        out[i] = (float)(sum * 0.9 / step * gain);
        gain  *= fall;
        made   = i + 1;
    }

    return made;
}

static double fall_of(double ms) {   // a sample's, to -60 dB in ms
    return exp(-6907.755 / (fmax(ms, 0.5) * TPD_RATE));
}

static int64_t frames_of(double ms, int64_t room) {
    double n = fmin(ms * 0.0013, LONGEST) * TPD_RATE;

    return (n < (double)room) ? (int64_t)n : room;
}

static double rise(int64_t i, uint16_t quarters) {
    double n = quarters * 0.00025 * TPD_RATE;

    return ((double)i < n) ? (double)i / n : 1.0;
}

static int64_t render_body(const uint16_t * d, float * out, int64_t room) {   // notes §3
    double  tail = d[eTpdTail] * 0.01, ms = time_ms(d[eTpdTime]), tailMs = time_ms(d[eTpdTailTime]);
    int64_t n = frames_of(fmax(ms, (tail > 0.0) ? tailMs : 0.0), room);
    double  one = 1.0 - tail, fall = fall_of(ms), tailFall = fall_of(tailMs), phase = d[eTpdPhase] / 16.0;
    double  up = d[eTpdSweep] / 24.0, up2 = d[eTpdSweep2] / 24.0, hz = note_hz(d[eTpdBody]);
    double  ease = fall_of(time_ms(d[eTpdSweepTime]) * 0.8635), ease2 = fall_of(time_ms(d[eTpdSweep2Time]) * 0.8635);

    for (int64_t i = 0; i < n; i++) {
        out[i] = (float)(sin(2.0 * M_PI * phase) * (one + tail) * rise(i, d[eTpdAttack]));
        phase += hz * exp2(up + up2) / TPD_RATE;
        phase -= floor(phase);
        up    *= ease;
        up2   *= ease2;
        one   *= fall;
        tail  *= tailFall;
    }

    return n;
}

static int64_t render_modes(const uint16_t * d, float * out, int64_t room) {   // notes §4
    double  phase[TPD_MODES] = {0}, hz[TPD_MODES], amp[TPD_MODES], fall[TPD_MODES], longest = 0.0;
    double  up = d[eTpdDrop] / 24.0, ease = fall_of(time_ms(d[eTpdDropTime]) * 0.8635);
    int     count = 0;

    for (int m = 0; m < TPD_MODES; m++) {
        const uint16_t * p = d + eTpdMode + (3 * m);

        if ((p[1] < TPD_NONE) && (note_hz(p[0]) < 20000.0)) {
            hz[count]     = note_hz(p[0]) / TPD_RATE;
            amp[count]    = level(p[1]);
            fall[count++] = fall_of(time_ms(p[2]));
            longest       = fmax(longest, time_ms(p[2]));
        }
    }

    int64_t n     = frames_of(longest, room);

    for (int64_t i = 0; i < n; i++) {
        double bend = (up > 1e-4) ? exp2(up) : 1.0, sum = 0.0;

        for (int m = 0; m < count; m++) {
            sum      += amp[m] * sin(2.0 * M_PI * phase[m]);
            phase[m] += hz[m] * bend;
            phase[m] -= (phase[m] >= 1.0) ? 1.0 : 0.0;
            amp[m]   *= fall[m];
        }

        out[i] = (float)(sum * rise(i, d[eTpdModeAttack]));
        up    *= ease;
    }

    return n;
}

typedef struct {   // notes §5: one band, two band-passes in a row
    double   g, a, s[4];
    double   amp, fall, tailFall;
    uint32_t noise;   // its own, so that the bands add up as energies
} tBand;

static double white(uint32_t * state) {
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return (*state / 2147483648.0) - 1.0;
}

static double band_run(tBand * b, double x) {
    for (int k = 0; k < 4; k += 2) {
        double hp = (x - (((1.0 / BAND_Q) + b->g) * b->s[k]) - b->s[k + 1]) * b->a;
        double bp = (b->g * hp) + b->s[k];
        double lp = (b->g * bp) + b->s[k + 1];

        b->s[k]     = (b->g * hp) + bp;
        b->s[k + 1] = (b->g * bp) + lp;
        x           = bp / BAND_Q;
    }

    return x;
}

static int64_t render_noise(const uint16_t * d, uint32_t seed, float * out, int64_t room) {   // notes §5
    tBand   band[TPD_BANDS];
    int     count = 0, bursts = (d[eTpdBursts] < 1) ? 1 : d[eTpdBursts];
    double  longest = 0.0, tail = (d[eTpdNoiseTail] < TPD_NONE) ? level(d[eTpdNoiseTail]) : 0.0, stretch = d[eTpdNoiseStretch] * 0.1;
    int64_t every = (int64_t)(d[eTpdBurstTime] * 0.0005 * TPD_RATE);

    for (int k = 0; k < TPD_BANDS; k++) {
        const uint16_t * p = d + eTpdBand + (2 * k);

        if (p[0] < TPD_NONE) {
            tBand * b  = &band[count++];
            double  ms = time_ms(p[1]);

            *b          = (tBand){
                .g = tan(M_PI * BAND_LOW * exp2(BAND_STEP * k) / TPD_RATE)
            };
            b->a        = 1.0 / (1.0 + (b->g * (b->g + (1.0 / BAND_Q))));
            b->noise    = ((seed + (1000u * (uint32_t)k)) * 2654435761u) | 1u;
            b->amp      = level(p[0]) * BAND_GAIN * exp2(-0.5 * BAND_STEP * k);   // even noise to even bands
            b->fall     = fall_of(ms);
            b->tailFall = fall_of(ms * stretch);
            longest     = fmax(longest, (tail > 0.0) ? fmax(ms, ms * stretch) : ms);
        }
    }

    int64_t last = every * (bursts - 1), n = frames_of(longest + (last * 1000.0 / TPD_RATE), room), since = 0;
    double  env[TPD_BANDS], slow[TPD_BANDS];

    for (int64_t i = 0; i < n; i++, since++) {
        if ((i == 0) || ((i <= last) && ((i % every) == 0))) {
            since = 0;

            for (int k = 0; k < count; k++) {
                env[k]  = 1.0 - tail;
                slow[k] = tail;
            }
        }
        double sum = 0.0;

        for (int k = 0; k < count; k++) {
            sum     += band_run(&band[k], white(&band[k].noise)) * band[k].amp * (env[k] + slow[k]);
            env[k]  *= band[k].fall;
            slow[k] *= band[k].tailFall;
        }

        out[i] = (float)(sum * rise(since, d[eTpdNoiseAttack]));
    }

    return n;
}

static int64_t render_attack(const uint16_t * d, float * out, int64_t room) {   // notes §6
    int64_t burst = (int64_t)(d[eTpdBurstAt] * 0.0001 * TPD_RATE), click = (int64_t)(d[eTpdClickAt] * 0.0001 * TPD_RATE), n = 0;
    double  wide = fmax(2.0, d[eTpdClickWidth] * 0.00002 * TPD_RATE);
    bool    has  = d[eTpdBurstLevel] < TPD_NONE;

    if (has) {
        n = (int64_t)(0.05 * TPD_RATE);
    }

    if (d[eTpdClickLevel] < TPD_NONE) {
        int64_t end = click + (int64_t)wide + 1;

        n = (n > end) ? n : end;
    }
    n = (n < room) ? n : room;
    memset(out, 0, sizeof(float) * (size_t)n);

    for (int k = 0; has && (k < TPD_SHORT); k++) {
        const uint16_t * p     = d + eTpdShort + (2 * k);
        uint32_t         state = ((d[eTpdBurstSeed] + (100u * (uint32_t)k)) * 2654435761u) | 1u;
        double           g = tan(M_PI * SHORT_LOW * exp2(SHORT_STEP * k) / TPD_RATE), a = 1.0 / (1.0 + (g * (g + (1.0 / SHORT_Q)))), s1 = 0.0, s2 = 0.0;
        double           env = level(d[eTpdBurstLevel]) * level(p[0]) * SHORT_GAIN * exp2(-0.5 * SHORT_STEP * k), fall = fall_of(p[1] * 0.25);

        for (int64_t i = burst; (p[0] < TPD_NONE) && (i < n); i++) {
            double hp = ((white(&state) * env) - (((1.0 / SHORT_Q) + g) * s1) - s2) * a, bp = (g * hp) + s1;

            s2     += 2.0 * g * bp;
            s1      = (g * hp) + bp;
            out[i] += (float)bp;
            env    *= fall;
        }
    }

    for (int64_t i = 0; (d[eTpdClickLevel] < TPD_NONE) && (i <= (int64_t)wide) && ((click + i) < n); i++) {
        out[click + i] += (float)((d[eTpdClickDown] ? -1.0 : 1.0) * level(d[eTpdClickLevel]) * 0.5 * (1.0 - cos(2.0 * M_PI * i / wide)));
    }

    for (int64_t i = 0; has && (i < 200) && (i < n); i++) {   // no step at its end
        out[n - 1 - i] *= (float)i / 200.0f;
    }

    return n;
}

int64_t tpd_layer(const uint16_t d[eTpdDials], int layer, uint32_t seed, float * out, int64_t room) {
    static const uint8_t kLevel[LAYERS] = {eTpdHitLevel, eTpdBodyLevel, eTpdModeLevel, eTpdNoiseLevel, TPD_NONE};
    double               gain           = (layer < 4) ? level(d[kLevel[layer]]) : 1.0;
    int64_t              n              = 0;

    if (layer == 4) {
        return render_attack(d, out, room);
    }

    if (d[kLevel[layer]] >= TPD_NONE) {
        return 0;
    }

    if (layer == 0) {
        n = render_hit(d, out, room);
        drive(out, n, d[eTpdHitDrive]);
    } else if (layer == 1) {
        n = render_body(d, out, room);

        if (d[eTpdDrive] > 0) {
            drive(out, n, d[eTpdDrive]);
        }
    } else {
        n = (layer == 2) ? render_modes(d, out, room) : render_noise(d, seed, out, room);
    }

    for (int64_t i = 0; i < n; i++) {
        out[i] *= (float)gain;
    }

    return n;
}

static void hold_under(float * out, int64_t n, float top) {   // notes §7: straight to KNEE of the top, then bent
    for (int64_t i = 0; i < n; i++) {
        float a = fabsf(out[i]) / top;

        if (a > KNEE) {
            out[i] = copysignf(top * (KNEE + ((1.0f - KNEE) * tanhf((a - KNEE) / (1.0f - KNEE)))), out[i]);
        }
    }
}

static void turn_round(float * out, int64_t n) {
    for (int64_t i = 0; i < (n / 2); i++) {
        float was = out[i];

        out[i]         = out[n - 1 - i];
        out[n - 1 - i] = was;
    }

    for (int64_t i = 0; (i < STOP) && (i < n); i++) {   // its attack is the end now
        out[n - 1 - i] *= (float)i / STOP;
    }
}

int64_t tpd_render(const uint16_t d[eTpdDials], uint32_t seed, float * out, int64_t room) {
    int64_t most = (int64_t)(TPD_RATE * (LONGEST + 0.1)), n = 0;

    if (out == NULL) {
        return most;
    }
    most = (room < most) ? room : most;
    float * layer = (float *)malloc(sizeof(float) * (size_t)most);

    if (layer == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(float) * (size_t)most);

    for (int k = 0; k < LAYERS; k++) {
        int64_t made = tpd_layer(d, k, seed, layer, most);

        for (int64_t i = 0; i < made; i++) {
            out[i] += layer[i];
        }

        n = (made > n) ? made : n;
    }

    free(layer);
    float   peak  = peak_of(out, n);

    while ((n > FADE) && (fabsf(out[n - 1]) < (peak * FLOOR))) {
        n--;
    }

    for (int64_t i = 0; i < n; i++) {
        float end = (float)(n - 1 - i) / FADE;

        out[i] *= ((peak > 0.0f) ? (float)(level(d[eTpdLevel]) * 3.981072) / peak : 0.0f) * fminf(end, 1.0f);
    }

    if (d[eTpdCeiling] < TPD_NONE) {
        hold_under(out, n, (float)(level(d[eTpdCeiling]) * 3.981072));
    }

    if (d[eTpdBackwards] != 0) {
        turn_round(out, n);
    }
    return n;
}

const uint16_t * tpd_drum(int number) {
    for (size_t i = 0; i < (sizeof(kDrums) / sizeof(kDrums[0])); i++) {
        if (kDrums[i].number == number) {
            return kDrums[i].dial;
        }
    }

    return NULL;
}
