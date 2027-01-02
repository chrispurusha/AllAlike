/*
 * WavAlike - the effects: one chorus and equaliser a sound, then amplifier, delay and reverb over both.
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
// Notes: Docs/code-notes/waEffects.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "waEffects.h"

#define DC_HERTZ         (5.0)
#define SWITCH_S         (0.004)        // on and off
#define EQ_LOW           (160.0)
#define EQ_HIGH          (4000.0)
#define EQ_RANGE         (15.0)         // dB
#define CHORUS_CENTRE    (0.0059)       // seconds
#define CHORUS_SWEEP     (0.00562)
#define DELAY_LEAST      (0.060)
#define DELAY_RANGE      (2.205)
#define DELAY_FADE       (0.040)
#define DELAY_DARK       (5000.0)       // hertz, in its loop
#define DELAY_THIN       (146.0)
#define TUBE_LOW         (14.0)
#define ROOM_BEFORE      (0.022)

// ---- Parts

static bool line_init(tWaLine * l, double frames) {
    uint32_t size = 16;

    while (size < frames + 8.0) {
        size *= 2;
    }
    free(l->data);
    l->data = calloc(size, sizeof(float));
    l->mask = size - 1;
    l->at   = 0;
    return l->data != NULL;
}

static void line_clear(tWaLine * l) {
    if (l->data != NULL) {
        memset(l->data, 0, (l->mask + 1) * sizeof(float));
    }
}

static inline void line_put(tWaLine * l, float x) {
    l->at          = (l->at + 1) & l->mask;
    l->data[l->at] = x;
}

static inline float line_at(const tWaLine * l, uint32_t back) {
    return l->data[(l->at - back) & l->mask];
}

static inline float line_between(const tWaLine * l, float back) {   // four points
    uint32_t n = (uint32_t)back;
    float    t = back - (float)n;
    float    a = line_at(l, n - 1), b = line_at(l, n), c = line_at(l, n + 1), d = line_at(l, n + 2);

    return b + (0.5f * t * (c - a + (t * ((2.0f * a) - (5.0f * b) + (4.0f * c) - d + (t * ((3.0f * (b - c)) + d - a))))));
}

static float share(double hertz, double rate) {                     // of the way a one-pole goes in a sample
    return (float)(1.0 - exp(-2.0 * M_PI * hertz / rate));
}

static inline float toward(float now, float to, float by) {         // in even steps
    return (now < to) ? fminf(to, now + by) : fmaxf(to, now - by);
}

// ---- One sound's - notes §1 ------------------------------------------------------------------------------------

bool wa_strip_init(tWaStrip * s, double rate) {
    s->rate     = rate;
    s->lowGain  = s->highGain = 1.0f;
    s->sweep[1] = 0.3;
    return line_init(&s->line[0], (CHORUS_CENTRE + CHORUS_SWEEP) * rate) && line_init(&s->line[1], (CHORUS_CENTRE + CHORUS_SWEEP) * rate);
}

void wa_strip_free(tWaStrip * s) {
    free(s->line[0].data);
    free(s->line[1].data);
    memset(s, 0, sizeof(*s));
}

void wa_strip_clear(tWaStrip * s) {
    memset(s->dcIn, 0, sizeof(s->dcIn));
    memset(s->dcOut, 0, sizeof(s->dcOut));
    memset(s->low, 0, sizeof(s->low));
    memset(s->high, 0, sizeof(s->high));
    line_clear(&s->line[0]);
    line_clear(&s->line[1]);
}

static float corner(double hertz, double rate) {
    double g = tan(M_PI * fmin(hertz / rate, 0.49));

    return (float)(g / (1.0 + g));
}

static inline float lowest(float * state, float x, float by) {     // what is under the corner
    float v = by * (x - *state), y = v + *state;

    *state = y + v;
    return y;
}

static float shelf_gain(int step) {
    return (float)pow(10.0, ((step - 64) / 64.0) * (EQ_RANGE / 20.0));
}

void wa_strip_run(tWaStrip * s, const tWaSound * v, float * l, float * r, int count) {
    static const double kHertz[4][2] = {{0.065, 0.045}, {0.065, 0.045}, {0.13, 0.097}, {0.26, 0.29}};
    float *             x[2]         = {l, r};
    int                 chorus       = v->value[eWaChorus] & 3;
    float               low = shelf_gain(v->value[eWaBass]), high = shelf_gain(v->value[eWaTreble]);
    float               lowBy = corner(EQ_LOW / fminf(1.0f, low), s->rate), highBy = corner(EQ_HIGH * fminf(1.0f, high), s->rate);
    float               keep = 1.0f - share(DC_HERTZ, s->rate), glide = share(50.0, s->rate), fade = (float)(1.0 / (SWITCH_S * s->rate));
    bool                flat         = (fabsf(s->lowGain - 1.0f) < 1e-4f) && (fabsf(s->highGain - 1.0f) < 1e-4f) && (low == 1.0f) && (high == 1.0f);

    s->kind = (chorus > 0) ? chorus : s->kind;

    for (int i = 0; i < count; i++) {
        s->lowGain  += glide * (low - s->lowGain);
        s->highGain += glide * (high - s->highGain);
        s->wet       = toward(s->wet, (chorus > 0) ? 1.0f : 0.0f, fade);

        for (int c = 0; c < 2; c++) {
            float y = x[c][i] - s->dcIn[c] + (keep * s->dcOut[c]);

            s->dcIn[c]  = x[c][i];
            s->dcOut[c] = y;

            if (!flat) {
                y += (s->lowGain - 1.0f) * lowest(&s->low[c], y, lowBy);
                y += (s->highGain - 1.0f) * (y - lowest(&s->high[c], y, highBy));
            }
            line_put(&s->line[c], y);

            if (s->wet > 0.0f) {
                double p    = s->sweep[c];
                float  swing = (float)(CHORUS_SWEEP * s->rate * ((4.0 * fabs(p - 0.5)) - 1.0)), middle = (float)(CHORUS_CENTRE * s->rate);
                float  both = line_between(&s->line[c], middle + swing) + line_between(&s->line[c], middle - swing);

                s->sweep[c] += kHertz[s->kind][c] / s->rate;
                s->sweep[c] -= floor(s->sweep[c]);
                y           += s->wet * (0.5f * (both + y) - y);
            }
            x[c][i]     = y;
        }
    }
}

// ---- Both sounds' ----------------------------------------------------------------------------------------------

double wa_delay_time(double tempo) {
    return DELAY_LEAST + (DELAY_RANGE * (1.0 - sqrt(sqrt(fmax(tempo, 0.0)))));
}

double wa_delay_tempo(double seconds) {
    double x = 1.0 - ((seconds - DELAY_LEAST) / DELAY_RANGE);

    x = fmin(1.0, fmax(0.0, x));
    return x * x * x * x;
}

static const double kRoomMs[WA_ROOM_LINES]    = {29.3, 34.1, 38.9, 44.3, 51.1, 58.7, 64.9, 73.3};
static const double kSpreadMs[WA_ROOM_SPREAD] = {5.3, 7.9, 12.1, 17.3};
static const struct {
    double size, seconds, bright, keep, level;   // to fall by 60 dB; hertz going in, and what each turn keeps of the top
}                   kRoom[5]                  = {
    {0.55, 0.74, 11000.0, 0.97, 0.29}, {1.0, 2.25, 4500.0, 0.86, 0.29}, {1.0, 2.25, 11000.0, 0.97, 0.35}, {1.25, 4.15, 4500.0, 0.86, 0.27}, {1.35, 5.5, 11000.0, 0.97, 0.33}
};

bool wa_desk_init(tWaDesk * d, double rate) {
    bool ok = line_init(&d->before, ROOM_BEFORE * rate);

    for (int c = 0; c < 2; c++) {
        ok = line_init(&d->echo[c], (DELAY_LEAST + DELAY_RANGE) * rate) && ok;
    }

    for (int i = 0; i < WA_ROOM_SPREAD; i++) {
        ok = line_init(&d->spread[i], kSpreadMs[i] * 0.001 * rate * 1.4) && ok;
    }

    for (int i = 0; i < WA_ROOM_LINES; i++) {
        ok = line_init(&d->room[i], (kRoomMs[i] * 0.001 * rate * 1.4) + 64.0) && ok;
    }

    d->rate     = rate;
    d->roomType = -1;
    d->dip      = 1.0f;
    return ok;
}

void wa_desk_free(tWaDesk * d) {
    free(d->before.data);

    for (int i = 0; i < WA_ROOM_LINES; i++) {
        free(d->room[i].data);
        free((i < WA_ROOM_SPREAD) ? d->spread[i].data : NULL);
        free((i < 2) ? d->echo[i].data : NULL);
    }

    memset(d, 0, sizeof(*d));
}

static void room_clear(tWaDesk * d) {
    line_clear(&d->before);

    for (int i = 0; i < WA_ROOM_LINES; i++) {
        line_clear(&d->room[i]);

        if (i < WA_ROOM_SPREAD) {
            line_clear(&d->spread[i]);
        }
        d->damp[i] = 0.0f;
    }

    d->roomIn = 0.0f;
}

void wa_desk_clear(tWaDesk * d) {
    memset(d->tube, 0, sizeof(d->tube));
    memset(d->dark, 0, sizeof(d->dark));
    memset(d->thin, 0, sizeof(d->thin));
    line_clear(&d->echo[0]);
    line_clear(&d->echo[1]);
    room_clear(d);
}

// The amplifier - notes §2

static inline float bend(float x) {     // one triode: it cuts one side early
    if (x > 0.0f) {
        return (0.3f * tanhf(5.2f * x)) + (0.0125f * fminf(x, 1.0f));
    }
    x = fmaxf(x, -1.0f);
    return tanhf(x * (1.6f - (0.95f * x)));
}

static inline float thin(float state[2], float x, float keep) {
    float y = (0.5f * (1.0f + keep) * (x - state[0])) + (keep * state[1]);

    state[0] = x;
    state[1] = y;
    return y;
}

static inline float sag(float * bias, float x, float fast, float slow) {
    float over = fmaxf(0.0f, (x - 0.15f) * 0.0625f);

    *bias += ((over > *bias) ? fast : slow) * (over - *bias);
    return x - (16.0f * *bias);
}

static void tube_run(tWaDesk * d, const tWaFxValues * v, float * x[2], int count) {
    float u = v->drive / 127.0f;
    float drive = expf(-1.784f + (u * (9.67f + (u * (-5.53f + (u * 1.817f)))))), push = expf(1.029f + (u * (-8.834f + (u * (6.643f - (u * 1.549f))))));
    float keep = 1.0f - share(TUBE_LOW, d->rate), fast = share(140.0, d->rate), slow = share(6.9, d->rate);
    float glide = share(30.0, d->rate), fade = (float)(1.0 / (SWITCH_S * d->rate));

    if (!v->ampOn && (d->tubeWet == 0.0f)) {
        d->drive = drive;
        d->push  = push;
        return;
    }

    for (int i = 0; i < count; i++) {
        d->drive  += glide * (drive - d->drive);
        d->push   += glide * (push - d->push);
        d->tubeWet = toward(d->tubeWet, v->ampOn ? 1.0f : 0.0f, fade);

        for (int c = 0; c < 2; c++) {
            tWaTube * t = &d->tube[c];
            float     y = bend(d->drive * fmaxf(-1.0f, fminf(1.0f, thin(t->hp[0], 4.0f * x[c][i], keep))));
            float     z = 1.12f * thin(t->hp[1], d->push * y, keep);

            y        = 0.25f * (bend(sag(&t->bias[0], z, fast, slow)) - bend(sag(&t->bias[1], -z, fast, slow)));
            y        = 0.56f * thin(t->hp[2], y, keep);
            x[c][i] += d->tubeWet * (y - x[c][i]);
        }
    }
}

// The delay - notes §3

static void echo_run(tWaDesk * d, const tWaFxValues * v, float wheel, float * x[2], int count) {
    static const float kFed[4] = {0.0f, 0.25f, 0.5625f, 0.875f};
    float              amount  = fmaxf(0.0f, fminf(1.0f, (v->delayAmount + (wheel * v->delayMorph)) / 127.0f));
    double             time    = wa_delay_time(v->delayTempo / 65536.0) * d->rate;
    float              dark = share(DELAY_DARK, d->rate), keep = 1.0f - share(DELAY_THIN, d->rate), fed = kFed[v->delayFeedback & 3];
    float              glide = share(100.0, d->rate), fade = (float)(1.0 / (SWITCH_S * d->rate)), cross = (float)(1.0 / (DELAY_FADE * d->rate));

    amount *= amount;

    if (fabs(time - d->echoTime[d->echoNow]) > 1.0) {
        if (d->echoTime[0] == 0.0) {
            d->echoTime[0] = d->echoTime[1] = time;
        } else if (d->echoFade >= 1.0f) {                 // the new time in the line that is not heard, and across to it
            d->echoNow              = 1 - d->echoNow;
            d->echoTime[d->echoNow] = time;
            d->echoFade             = 0.0f;
        }
    }

    if (!v->delayOn && (d->echoWet == 0.0f)) {
        return;
    }

    for (int i = 0; i < count; i++) {
        float heard[2];

        d->echoWet  = toward(d->echoWet, v->delayOn ? 1.0f : 0.0f, fade);
        d->echoIn  += glide * (amount - d->echoIn);
        d->echoFade = fminf(1.0f, d->echoFade + cross);

        for (int c = 0; c < 2; c++) {
            float y = (d->echoFade * line_at(&d->echo[c], (uint32_t)d->echoTime[d->echoNow])) + ((1.0f - d->echoFade) * line_at(&d->echo[c], (uint32_t)d->echoTime[1 - d->echoNow]));

            d->dark[c] += dark * (y - d->dark[c]);
            heard[c]    = thin(d->thin[c], d->dark[c], keep);
        }

        if (v->delayStereo) {                             // in at the left, and from side to side
            line_put(&d->echo[0], ((x[0][i] + x[1][i]) * d->echoIn) + (fed * heard[1]));
            line_put(&d->echo[1], heard[0]);
        } else {
            line_put(&d->echo[0], (x[0][i] * d->echoIn) + (fed * heard[0]));
            line_put(&d->echo[1], (x[1][i] * d->echoIn) + (fed * heard[1]));
        }

        for (int c = 0; c < 2; c++) {
            x[c][i] += d->echoWet * heard[c];
        }
    }

    if (!v->delayOn && (d->echoWet == 0.0f)) {
        line_clear(&d->echo[0]);
        line_clear(&d->echo[1]);
    }
}

// The reverb - notes §4: eight lines through a Hadamard matrix

static void room_set(tWaDesk * d, int type) {
    d->roomType = type;
    d->bright   = share(kRoom[type].bright, d->rate);
    d->loop     = (float)(1.0 - pow(1.0 - kRoom[type].keep, 43402.6 / d->rate));
    d->level    = (float)kRoom[type].level;

    for (int i = 0; i < WA_ROOM_LINES; i++) {
        double seconds = kRoomMs[i] * 0.001 * kRoom[type].size;

        d->roomLength[i] = (float)(seconds * d->rate);
        d->roomGain[i]   = (float)pow(10.0, -3.0 * seconds / kRoom[type].seconds);
    }

    for (int i = 0; i < WA_ROOM_SPREAD; i++) {
        d->spreadLength[i] = (float)floor(kSpreadMs[i] * 0.001 * kRoom[type].size * d->rate);
    }

    room_clear(d);
}

static void room_run(tWaDesk * d, const tWaFxValues * v, float * x[2], int count) {
    float mix = v->reverbMix / 127.0f, fade = (float)(1.0 / (SWITCH_S * d->rate)), glide = share(50.0, d->rate);
    int   type = (v->reverbType > 4) ? 4 : v->reverbType;

    mix *= mix;

    if (!v->reverbOn && (d->roomOpen == 0.0f)) {
        if (d->roomType >= 0) {
            room_clear(d);
            d->roomType = -1;
        }
        return;
    }

    for (int i = 0; i < count; i++) {
        float y[WA_ROOM_LINES], s, l = 0.0f, r = 0.0f;
        bool  changes = (d->roomType != type);

        d->roomOpen = toward(d->roomOpen, v->reverbOn ? 1.0f : 0.0f, fade);
        d->roomWet += glide * (mix - d->roomWet);
        d->dip      = toward(d->dip, changes ? 0.0f : 1.0f, fade);

        if (changes && ((d->roomType < 0) || (d->dip == 0.0f))) {
            room_set(d, type);
        }
        d->roomIn  += d->bright * ((0.5f * (x[0][i] + x[1][i])) - d->roomIn);
        line_put(&d->before, d->roomIn);
        s           = line_at(&d->before, (uint32_t)(ROOM_BEFORE * d->rate));

        for (int k = 0; k < WA_ROOM_SPREAD; k++) {
            float back = line_at(&d->spread[k], (uint32_t)d->spreadLength[k] - 1), in = s + (0.6f * back);

            line_put(&d->spread[k], in);
            s = back - (0.6f * in);
        }

        d->wander  += 0.4 / d->rate;
        d->wander  -= floor(d->wander);
        float swing = (float)(0.0004 * d->rate * fabs((4.0 * d->wander) - 2.0));

        for (int k = 0; k < WA_ROOM_LINES; k++) {
            y[k]        = ((k % 4) == 1) ? line_between(&d->room[k], d->roomLength[k] + ((k == 1) ? swing : -swing)) : line_at(&d->room[k], (uint32_t)d->roomLength[k]);
            d->damp[k] += d->loop * (y[k] - d->damp[k]);
            y[k]        = d->damp[k] * d->roomGain[k];
            l          += (k & 1) ? 0.0f : ((k & 2) ? -y[k] : y[k]);
            r          += (k & 1) ? ((k & 2) ? -y[k] : y[k]) : 0.0f;
        }

        for (int half = 4; half > 0; half >>= 1) {
            for (int k = 0; k < WA_ROOM_LINES; k++) {
                if ((k & half) == 0) {
                    float a = y[k], b = y[k + half];

                    y[k]        = a + b;
                    y[k + half] = a - b;
                }
            }
        }

        for (int k = 0; k < WA_ROOM_LINES; k++) {
            line_put(&d->room[k], (0.35355f * y[k]) + ((k & 4) ? -s : s));
        }

        float wet = d->level * d->roomOpen * d->dip * d->roomWet;

        x[0][i] += wet * l;
        x[1][i] += wet * r;
    }
}

void wa_desk_run(tWaDesk * d, const tWaFxValues * v, float wheel, float * l, float * r, int count) {
    float * x[2] = {l, r};

    tube_run(d, v, x, count);
    echo_run(d, v, wheel, x, count);
    room_run(d, v, x, count);
}
