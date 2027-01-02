/*
 * WavAlike - the oscillators, rendered a few samples at a time.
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
// Notes: Docs/code-notes/waOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "waOsc.h"

#define SINES             (4096)
#define TURN              (4294967296.0f) // a cycle of a phase
#define QUARTER           (0x40000000u)
#define HALF              (0x80000000u)
#define SINGLE            (1.0f / 32.0f)  // the level of one oscillator
#define REFERENCE         (43402.6)       // the sample rate the times below were measured at
#define TAPS              (8)
#define PHASES            (512)
#define FEEDBACK          (0.1836f)       // of a cycle, one operator at full shape
#define FEEDBACK_FM       (0.15f)
#define PULSE_MOST        (0.99f)
#define SYNC_TOP          (64.0f / 12.0f) // octaves
#define SYNC_FADE         (6.5f)          // samples
#define FIXED_MOST        (0.0059f)       // seconds
#define FIXED_LEAST       (8.0f / 43402.6f)
#define HARMONICS         (0.9872f)
#define HARMONICS_LOSS    (0.703f)
#define METALS            (6)
#define TABLE_LEVEL       (2.91e-6f)
#define EDGE              (1.4)           // samples at the reference rate
#define EDGE_SYNC         (1.7)

static float       gSine[SINES + 1];
static float       gTap[PHASES + 1][TAPS];

static const float kMetal[METALS] = {174.0f, 235.0f, 262.0f, 313.0f, 406.0f, 431.0f};   // hertz

// notes §3: each further operator is turned less the faster it runs
#define TWO(r, d)            {{r, 1.0f, 0.0f}, 0.0f, {d, 0.0f}}
#define TWO_FED(r, d)        {{r, 1.0f, 0.0f}, 1.0f, {d, 0.0f}}
#define THREE(a, b, d, e)    {{a, b, 1.0f}, 0.0f, {d, e}}
#define FED(a, b, c, e)      {{a, b, c}, 1.0f, {0.95f, 0.95f * (e)}}
/* *INDENT-OFF* */
static const tWaFm kFm[] = {
    {{1.0f, 0.0f, 0.0f}, 1.0f, {0.0f, 0.0f}},
    TWO(1, 1.0f), TWO(2, 0.5f), TWO(3, 1.0f / 3), TWO(4, 0.25f), TWO(5, 0.14f), TWO(6, 0.14f), TWO(7, 0.14f), TWO(8, 0.14f), TWO(9, 1.0f / 18),
    TWO_FED(1, 0.5f), TWO_FED(2, 0.25f), TWO_FED(3, 1.0f / 6), TWO_FED(4, 0.125f), TWO_FED(5, 1.0f / 16), TWO_FED(6, 1.0f / 18), TWO_FED(7, 1.0f / 20),
    TWO_FED(8, 1.0f / 22), TWO_FED(9, 1.0f / 24),
    THREE(1, 1, 1.0f, 1.0f), THREE(2, 1, 1.0f, 0.5f), THREE(3, 1, 1.0f, 1.0f / 3), THREE(5, 1, 1.0f, 0.125f), THREE(9, 1, 0.8f, 1.0f / 18),
    THREE(2, 2, 1.0f, 0.5f), THREE(4, 2, 1.0f, 0.25f), THREE(8, 2, 1.0f, 1.0f / 12),
    FED(1, 1, 1, 1.0f), FED(1, 2, 1, 0.5f), FED(1, 3, 1, 1.0f / 3), FED(1, 5, 1, 0.2f), FED(1, 9, 1, 1.0f / 9),
    FED(1, 1, 2, 1.0f), FED(2, 1, 2, 0.5f), FED(3, 1, 2, 1.0f / 3), FED(5, 1, 2, 0.2f), FED(9, 1, 2, 1.0f / 12),
};
/* *INDENT-ON* */

const tWaFm * wa_fm(int algorithm) {
    int most = (int)(sizeof(kFm) / sizeof(kFm[0])) - 1;

    return &kFm[(algorithm < 0) ? 0 : ((algorithm > most) ? most : algorithm)];
}

void wa_osc_tables(void) {
    for (int i = 0; i <= SINES; i++) {
        gSine[i] = (float)sin(2.0 * M_PI * i / SINES);
    }

    for (int p = 0; p <= PHASES; p++) {             // a sinc under a cosine window
        double sum = 0.0;

        for (int k = 0; k < TAPS; k++) {
            double t = ((double)p / PHASES) + (TAPS / 2 - 1) - k;
            double w = 0.5 + (0.5 * cos(M_PI * t / (TAPS / 2)));
            double y = (fabs(t) < 1e-9) ? 1.0 : ((fabs(t) >= TAPS / 2) ? 0.0 : (w * sin(M_PI * t) / (M_PI * t)));

            gTap[p][k] = (float)y;
            sum       += y;
        }

        for (int k = 0; k < TAPS; k++) {
            gTap[p][k] /= (float)sum;
        }
    }
}

static inline float sine(uint32_t phase) {
    uint32_t i = phase >> 20;
    float    f = (float)(phase & 0xfffff) * (1.0f / 1048576.0f);

    return gSine[i] + (f * (gSine[i + 1] - gSine[i]));
}

static inline uint32_t turns(float cycles) {        // any number of them
    return (uint32_t)(int64_t)(cycles * TURN);
}

static inline float cycles_of(uint32_t phase) {     // 0 to 1
    return (float)phase * (1.0f / TURN);
}

static inline float limited(float x) {
    return (x > 1.0f) ? 1.0f : ((x < -1.0f) ? -1.0f : x);
}

float wa_sine(float cycles) {
    return sine(turns(cycles));
}

static inline float noise(uint32_t * seed) {
    *seed = (*seed * 1664525u) + 1013904223u;
    return (float)(int32_t)*seed * (1.0f / 2147483648.0f);
}

void wa_osc_start(tWaOsc * o, uint32_t seed) {
    memset(o, 0, sizeof(*o));

    for (int side = 0; side < 2; side++) {
        o->phase[side][0] = seed = (seed * 1664525u) + 1013904223u;
    }

    o->slave = seed;
    o->seed  = seed ^ 0x5bd1e995u;
}

// ---- Waves with corners - notes §1 -----------------------------------------------------------------------------

static inline float near_edge(float p, float width) {      // 1 at the edge, 0 a width from it
    float d = (p < 0.5f) ? p : (1.0f - p);

    return (d < width) ? (1.0f - (d / width)) : 0.0f;
}

static inline float saw(uint32_t phase, float width) {     // rises, and falls at 0
    float p = cycles_of(phase), e = near_edge(p, width);

    return (2.0f * p) - 1.0f + ((p < 0.5f) ? (e * e) : -(e * e));
}

static inline float triangle(uint32_t phase, float width) { // 1 at 0
    float p = cycles_of(phase), q = cycles_of(phase + HALF);
    float e = near_edge(p, width), f = near_edge(q, width);
    float d = (p < 0.5f) ? p : (1.0f - p);

    return 1.0f - (4.0f * d) + ((4.0f / 3.0f) * width * ((f * f * f) - (e * e * e)));
}

static inline float width_of(const tWaOscSet * set, float step) {   // of an edge: a time, and no less than a sample
    float w = fabsf(step) * fmaxf(1.0f, (float)(set->rate * (EDGE / REFERENCE)));

    return (w > 0.5f) ? 0.5f : ((w < 1e-7f) ? 1e-7f : w);
}

static inline float * before(tWaOsc * o, int side, int op, int i, int over) {   // its value a whole host sample ago
    return &o->last[side][op][(o->turn + i) % over];
}

static inline float fed(uint32_t phase, float * last, float amount) {
    *last = -sine(phase + QUARTER - turns(amount * *last));
    return *last;
}

static void corners(tWaOsc * o, const tWaOscSet * set, int side, const float * step, const float * shape, float * out, int count) {
    uint32_t p = o->phase[side][0];

    for (int i = 0; i < count; i++) {
        float w = width_of(set, step[i]);

        p += turns(step[i]);

        switch (set->kind) {
            case eWaSaw:
                out[i] = (0.5f * SINGLE) * (saw(p, w) + ((side == 0) ? saw(p + turns(0.5f * shape[i]), w) : saw(p, w)));
                break;

            case eWaPulse:
                out[i] = SINGLE * (saw(p, w) - saw(p + HALF + turns(0.5f * PULSE_MOST * shape[i]), w));
                break;

            case eWaTriangle:
            {
                float * last = before(o, side, 0, i, set->over);

                *last  = triangle(p + turns(0.25f * shape[i] * *last), w);
                out[i] = SINGLE * *last;
                break;
            }
            default:
                out[i] = SINGLE * fed(p, before(o, side, 0, i, set->over), FEEDBACK * shape[i]);
                break;
        }
    }

    o->phase[side][0] = p;
}

// ---- Sync - notes §2 -------------------------------------------------------------------------------------------

static inline float eased(float x) {                       // 0 to 1, flat at both ends
    x = (x > 1.0f) ? 1.0f : x;
    return x * x * (3.0f - (2.0f * x));
}

static void synced(tWaOsc * o, const tWaOscSet * set, const float * step, const float * shape, float * out, int count) {
    static const uint32_t kFrom[] = {[eWaPulseSync] = HALF, [eWaSawSync] = HALF, [eWaTriangleSync] = QUARTER, [eWaSineSync] = QUARTER + HALF};
    uint32_t              from    = kFrom[set->kind];
    uint32_t              p = o->phase[0][0], q = o->slave;

    for (int i = 0; i < count; i++) {
        float    ratio = exp2f(SYNC_TOP * fmaxf(shape[i], 0.0f));
        float    fast  = fminf(fabsf(step[i]) * ratio, 0.49f / (float)set->over);
        float    w     = fabsf(fast) * fmaxf(1.0f, (float)(set->rate * (EDGE_SYNC / REFERENCE)));
        uint32_t was   = p;
        float    d, fade;

        p += turns(step[i]);
        q += turns(fast);

        if ((step[i] >= 0.0f) ? (p < was) : (p > was)) {
            q = from + turns(ratio * cycles_of(p));
        }
        d  = cycles_of(p);
        d  = (d < 0.5f) ? d : (1.0f - d);

        switch (set->kind) {
            case eWaSawSync:
            case eWaPulseSync:
            case eWaTriangleSync:
                fade   = eased(d / (((set->kind == eWaTriangleSync) ? 2.0f : 1.0f) * SYNC_FADE * fmaxf(fabsf(step[i]) * (float)(set->rate / REFERENCE), 1e-6f)));

                if (set->kind == eWaSawSync) {
                    out[i] = SINGLE * fade * saw(q, w);
                } else if (set->kind == eWaTriangleSync) {
                    out[i] = SINGLE * fade * triangle(q, w);
                } else {                                   // a third wide, resting at its lower level
                    float pulse = 0.5f * (saw(q, w) - saw(q + turns(1.0f / 3.0f), w)) + (1.0f / 3.0f);

                    out[i] = 2.0f * SINGLE * ((fade * fmaxf(pulse, 0.0f)) - (1.0f / 3.0f));
                }
                break;

            default:
                fade   = 0.5f * (1.0f - cosf(2.0f * (float)M_PI * d));
                out[i] = SINGLE * fade * fed(q, before(o, 0, 0, i, set->over), FEEDBACK * fmaxf(shape[i], 0.0f));
                break;
        }
    }

    o->phase[0][0] = p;
    o->slave       = q;
}

// ---- Operators - notes §3 --------------------------------------------------------------------------------------

static float depth_at(const tWaOscSet * set, float step, int power) {   // less of it as the pitch rises
    float room = 1.0f - (8.0f * fabsf(step) * (float)(set->rate / REFERENCE));

    room = (room < 0.0f) ? 0.0f : room;
    return (power == 3) ? (room * room * room) : (room * room * room * room);
}

static void operators(tWaOsc * o, const tWaOscSet * set, int side, const float * step, const float * shape, float * out, int count) {
    const tWaFm * fm    = set->fm;
    uint32_t *    p     = o->phase[side];
    bool          three = (set->kind == eWaFm3);
    float         base  = set->step[side];
    float         by    = depth_at(set, base * (three ? fm->ratio[2] : 1.0f), three ? 4 : 3);

    for (int i = 0; i < count; i++) {
        float * a = before(o, side, 1, i, set->over), * b = before(o, side, 2, i, set->over);
        float   depth = by * shape[i], first = *a, second = *b;

        p[0]  += turns(base * fm->ratio[0]);
        *a     = -sine(p[0] + QUARTER - turns(FEEDBACK_FM * (three ? 1.0f : 0.5f) * fm->feedback * depth * first));

        if (!three) {
            p[1]  += turns(step[i] * fm->ratio[1]);
            out[i] = -SINGLE * sine(p[1] + QUARTER + turns(4.0f * fm->depth[0] * depth * first));
            continue;
        }
        p[1]  += turns(base * fm->ratio[1]);
        *b     = -sine(p[1] + QUARTER + turns(fm->depth[0] * depth * first));
        p[2]  += turns(step[i] * fm->ratio[2]);
        out[i] = -2.0f * SINGLE * sine(p[2] + QUARTER + turns(fm->depth[1] * depth * second));
    }
}

// ---- Wavetables and recordings - notes §4 ----------------------------------------------------------------------

static void table_wave(tWaOsc * o, const tWaOscSet * set, int side, const float * step, float * out, int count) {
    const tWaTable * t = set->table;
    uint32_t         p = o->phase[side][0];
    int              c = wa_table_cycle(t, 1.0 / fmax(1e-6, fabs((double)set->step[side]) * set->rate / REFERENCE));
    const int16_t *  x = t->data + t->start[c];
    float            n = (float)t->size[c] / TURN;

    for (int i = 0; i < count; i++) {
        p     += turns(step[i]);
        float           at = (float)p * n;
        int             k  = (int)at;
        float           f  = at - (float)k;
        const int16_t * y  = x + k;
        float           a = y[-1], b = y[0], m = y[1], d = y[2];

        out[i] = TABLE_LEVEL * (b + (0.5f * f * (m - a + (f * ((2.0f * a) - (5.0f * b) + (4.0f * m) - d + (f * ((3.0f * (b - m)) + d - a)))))));
    }

    o->phase[side][0] = p;
}

static inline const float * frame_of(const tWaRecording * r, int64_t n) {
    static const float kNone[2] = {0.0f, 0.0f};

    if (n < 0) {
        return kNone;
    }

    if (n >= r->frames) {
        if (!r->looped) {
            return kNone;
        }
        n = r->loop + ((n - r->loop) % (r->frames - r->loop));
    }
    return r->data + (n * r->channels);
}

static void recording(const tWaRecording * r, double * place, int channel, double step, float * out, int count) {
    double at = *place;

    for (int i = 0; i < count; i++) {
        int64_t       n      = (int64_t)at;
        float         f = (float)(at - (double)n) * PHASES, sum = 0.0f;
        int           row    = (f < PHASES) ? (int)f : (PHASES - 1);      // a float may round up to it
        const float * a = gTap[row], * b = gTap[row + 1];
        float         part   = f - (float)row;
        bool          inside = (n >= TAPS / 2) && (n + TAPS / 2 < (int64_t)r->frames);
        const float * x      = inside ? (r->data + ((n - (TAPS / 2 - 1)) * r->channels) + channel) : NULL;

        for (int k = 0; k < TAPS; k++) {
            float y = inside ? x[k * r->channels] : frame_of(r, n + k - (TAPS / 2 - 1))[channel];

            sum += (a[k] + (part * (b[k] - a[k]))) * y;
        }

        out[i] = sum;
        at    += step;

        if (r->looped && (at >= r->frames)) {
            at -= floor((at - r->loop) / (r->frames - r->loop)) * (r->frames - r->loop);
        }
    }

    *place = at;
}

// ---- Noise, and the sums of harmonics - notes §5 ---------------------------------------------------------------

static void noise_low(tWaOsc * o, const tWaOscSet * set, int side, const float * shape, float * out, int count) {
    float s = fminf(fabsf(shape[count - 1]), 0.9999f);
    float keep = (float)pow(1.0 - s, REFERENCE / set->rate), level = 4.0f * SINGLE * (float)sqrt(set->rate / REFERENCE);

    for (int i = 0; i < count; i++) {
        o->low[side][0] += (1.0f - keep) * (noise(&o->seed) - o->low[side][0]);
        out[i]           = o->low[side][0] * (0.65f - (0.4f * s)) * level;
    }
}

static void noise_band(tWaOsc * o, const tWaOscSet * set, const float * shape, float * out, int count) {
    float rest = 1.0f - (0.992f * fabsf(shape[count - 1]));
    float g = tanf((float)M_PI * fminf(fabsf(set->step[0]), 0.45f)), d = 2.0f * 0.7071f * rest;
    float h    = 1.0f / (1.0f + (d * g) + (g * g));
    float gain = 1.98f * rest * 2.0f * SINGLE * (float)sqrt(set->rate / REFERENCE);

    for (int i = 0; i < count; i++) {
        float x = noise(&o->seed) * gain;

        for (int k = 0; k < 2; k++) {
            float band = h * (o->band[0][k] + (g * (x - o->low[0][k])));
            float low  = o->low[0][k] + (g * band);

            o->band[0][k] = (2.0f * band) - o->band[0][k];
            o->low[0][k]  = (2.0f * low) - o->low[0][k];
            x             = band;
        }

        out[i] = x;
    }
}

static void noise_metal(tWaOsc * o, const tWaOscSet * set, const float * shape, float * out, int count) {
    float      k         = 0.75f - (0.5f * fabsf(shape[count - 1]));     // where a high pass's pole would be at the reference rate
    float      g         = tanf(atanf((1.0f - k) / (1.0f + k)) * (float)(REFERENCE / set->rate));
    float      pole = (1.0f - g) / (1.0f + g), in = 0.5f * (1.0f + pole);
    uint32_t * p[METALS] = {&o->phase[0][0], &o->phase[0][1], &o->phase[0][2], &o->phase[1][0], &o->phase[1][1], &o->phase[1][2]};

    for (int i = 0; i < count; i++) {
        float x = 0.0f;

        for (int m = 0; m < METALS; m++) {
            float step = kMetal[m] / (float)set->rate, w = step;

            *p[m] += turns(step);
            x     += 0.5f * SINGLE * (saw(*p[m], w) - saw(*p[m] + HALF, w));
        }

        for (int s = 0; s < 8; s++) {
            float y = (in * (x - o->past[s])) + (pole * o->metal[s]);

            o->past[s]  = x;
            o->metal[s] = y;
            x           = y;
        }

        out[i] = x;
    }
}

static void harmonics(tWaOsc * o, const tWaOscSet * set, const float * step, const float * shape, float * out, int count) {   // a geometric series
    uint32_t p    = o->phase[0][0];
    float    room = fmaxf(0.0f, HARMONICS - (8.0f * fabsf(set->step[0]) * (float)(set->rate / REFERENCE)));
    bool     odd  = (set->kind == eWaSineOdd);

    for (int i = 0; i < count; i++) {
        float s = fmaxf(shape[i], 0.0f), r = s * room;

        p     += turns(step[i]);
        out[i] = SINGLE * limited(sine(p) * (1.0f - (HARMONICS_LOSS * s)) / (1.0f - (2.0f * r * sine((odd ? (2u * p) : p) + QUARTER)) + (r * r)));
    }

    o->phase[0][0] = p;
}

static void pulse_fixed(tWaOsc * o, const tWaOscSet * set, int side, const float * step, const float * shape, float * out, int count) {
    uint32_t p = o->phase[side][0];

    for (int i = 0; i < count; i++) {
        float w     = width_of(set, step[i]);
        float cycle = fabsf(step[i]) * (float)set->rate;                // hertz
        float part  = fmaxf(fmaxf(FIXED_MOST * fmaxf(shape[i], 0.0f), FIXED_LEAST) * cycle, 2.0f * w);

        part   = fminf(part, 0.8f);
        p     += turns(step[i]);
        out[i] = SINGLE * (saw(p, w) - saw(p + turns(part), w));
    }

    o->phase[side][0] = p;
}

// ----------------------------------------------------------------------------------------------------------------

void wa_osc_render(tWaOsc * o, const tWaOscSet * set, float(*bend)[WA_SPAN], float out[2][WA_SPAN], int count) {
    float shape[WA_SPAN], step[2][WA_SPAN];
    bool  both = false;                                                 // the right is its own

    if (!o->started) {
        o->shape   = set->shape;
        o->started = true;

        if ((set->kind == eWaFm2) || (set->kind == eWaFm3)) {
            memset(o->phase, 0, sizeof(o->phase));          // in step with each other: it is part of their sound
        }
    }

    for (int i = 0; i < count; i++) {
        shape[i] = o->shape + ((set->shape - o->shape) * (float)(i + 1) / (float)count);
    }

    o->shape = set->shape;

    for (int side = 0; side < set->sides; side++) {
        for (int i = 0; i < count; i++) {
            float s = set->step[side] + ((bend != NULL) ? bend[side][i] : 0.0f);

            step[side][i] = (s > 0.5f) ? 0.5f : ((s < -0.5f) ? -0.5f : s);
        }
    }

    switch (set->kind) {
        case eWaPulse:
        case eWaSaw:
        case eWaTriangle:
        case eWaFm1:
            corners(o, set, 0, step[0], shape, out[0], count);

            if ((both = (set->sides == 2))) {
                corners(o, set, 1, step[1], shape, out[1], count);
            }
            break;

        case eWaPulseSync:
        case eWaSawSync:
        case eWaTriangleSync:
        case eWaSineSync:
            synced(o, set, step[0], shape, out[0], count);
            break;

        case eWaFm2:
            operators(o, set, 0, step[0], shape, out[0], count);

            if ((both = (set->sides == 2))) {
                operators(o, set, 1, step[1], shape, out[1], count);
            }
            break;

        case eWaFm3:
            operators(o, set, 0, step[0], shape, out[0], count);
            break;

        case eWaTable:
            table_wave(o, set, 0, step[0], out[0], count);

            if ((both = (set->sides == 2))) {
                table_wave(o, set, 1, step[1], out[1], count);
            }
            break;

        case eWaRead:
            recording(set->recording, &o->at[0], 0, set->reading, out[0], count);

            if ((both = ((set->sides == 2) && (set->recording->channels == 2)))) {
                recording(set->recording, &o->at[1], 1, set->reading, out[1], count);
            }
            break;

        case eWaNoiseLow:
            noise_low(o, set, 0, shape, out[0], count);

            if ((both = (set->sides == 2))) {
                noise_low(o, set, 1, shape, out[1], count);
            }
            break;

        case eWaNoiseBand:
            noise_band(o, set, shape, out[0], count);
            break;

        case eWaNoiseMetal:
            noise_metal(o, set, shape, out[0], count);
            break;

        case eWaSineOdd:
        case eWaSineAll:
            harmonics(o, set, step[0], shape, out[0], count);
            break;

        case eWaPulseFixed:
            pulse_fixed(o, set, 0, step[0], shape, out[0], count);

            if ((both = (set->sides == 2))) {
                pulse_fixed(o, set, 1, step[1], shape, out[1], count);
            }
            break;

        default:
            memset(out[0], 0, (size_t)count * sizeof(float));
            break;
    }

    if (!both) {
        memcpy(out[1], out[0], (size_t)count * sizeof(float));
    }
    o->turn = (o->turn + count) % set->over;
}
