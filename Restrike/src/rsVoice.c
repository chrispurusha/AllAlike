/*
 * Restrike - hits, and the voices they sound in.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/rsVoice.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "rsVoice.h"

#define DAMP         (0.42f)      // of each band-pass: notes §2
#define TAU          (6.2831853f)
#define HIGHEST      (0.45f)      // of the rate
#define STEAL_MS     (4.0f)
#define CHOKE_MS     (12.0f)
#define ATTACK_MS    (10.0f)                // what Snap acts on
#define LEAST        (1e-6f)
#define LEAN         (5.0f)                 // of a cycle: notes §2
#define SILENT_DB    (-96.0f)
#define SOFTER       (1.5f)                 // velocity to this power
#define DULLER       (2.5f)                 // dB an octave, at no velocity

static float random_next(uint32_t * seed) { // -1..1
    uint32_t x = *seed;

    x    ^= x << 13;
    x    ^= x >> 17;
    x    ^= x << 5;
    *seed = x;
    return ((float)x / 2147483648.0f) - 1.0f;
}

static float gain_of(float db) {
    return powf(10.0f, db * 0.05f);
}

void rs_band_settings(double rate, float tune, float g[RS_BANDS], float a[RS_BANDS]) {
    for (int b = 0; b < RS_BANDS; b++) {
        g[b] = tanf(0.5f * TAU * fminf(rs_band_hz(b) * tune / (float)rate, HIGHEST));
        a[b] = 1.0f / (1.0f + (g[b] * (g[b] + DAMP)));
    }
}

void rs_band_step(float even, float odd, const float * g, const float * a, float(*s1)[RS_BANDS], float(*s2)[RS_BANDS], float * out) {
    for (int b = 0; b < RS_BANDS; b++) {
        out[b] = ((b & 1) != 0) ? odd : even;
    }

    for (int k = 0; k < RS_STAGES; k++) {
        float * p = s1[k], * q = s2[k];

        for (int b = 0; b < RS_BANDS; b++) {
            float band = ((g[b] * (out[b] - q[b])) + p[b]) * a[b];
            float low  = q[b] + (g[b] * band);

            p[b]   = (2.0f * band) - p[b];
            q[b]   = low + (g[b] * band);
            out[b] = band * DAMP;
        }
    }
}

// What unit noise comes to in each band, from the sum of its answer to one sample, squared
static void measure_bands(tRsEngine * e) {
    float  g[RS_BANDS], a[RS_BANDS], s1[RS_STAGES][RS_BANDS], s2[RS_STAGES][RS_BANDS], out[RS_BANDS];
    double sum[RS_BANDS] = {0.0};
    int    frames        = (int)(0.3 * e->rate);

    memset(s1, 0, sizeof(s1));
    memset(s2, 0, sizeof(s2));
    rs_band_settings(e->rate, 1.0f, g, a);

    for (int i = 0; i < frames; i++) {
        rs_band_step((i == 0) ? 1.0f : 0.0f, (i == 0) ? 1.0f : 0.0f, g, a, s1, s2, out);

        for (int b = 0; b < RS_BANDS; b++) {
            sum[b] += (double)out[b] * out[b];
        }
    }

    for (int b = 0; b < RS_BANDS; b++) {
        e->even[b] = (float)(1.0 / sqrt(sum[b] + 1e-30));
    }

    memset(s1, 0, sizeof(s1));                       // notes §2: and where the bands stand at a few moments of a long noise
    memset(s2, 0, sizeof(s2));

    int      apart = (int)(0.025 * e->rate);
    uint32_t seed  = 0x1F123BB5u;

    for (int i = -4 * apart; i < (RS_RUNNING * apart); i++) {
        float even = random_next(&seed), odd = random_next(&seed);

        rs_band_step(even, odd, g, a, s1, s2, out);

        if ((i >= 0) && ((i % apart) == 0)) {
            memcpy(e->s1[i / apart], s1, sizeof(s1));
            memcpy(e->s2[i / apart], s2, sizeof(s2));
        }
    }
}

void rs_engine_init(tRsEngine * e, double rate) {
    memset(e, 0, sizeof(*e));
    e->rate = rate;
    e->seed = 0x2545F491u;
    measure_bands(e);
}

void rs_engine_silence(tRsEngine * e) {
    for (int i = 0; i < RS_VOICES; i++) {
        e->voice[i].active = false;
    }
}

static void fade_out(tRsVoice * v, float ms, uint32_t wait, double rate) {
    float step = 1.0f / fmaxf(ms * 0.001f * (float)rate, 1.0f);

    if (v->active && (step > v->fadeStep)) {
        v->fadeStep = step;
        v->fadeWait = wait;
    }
}

void rs_engine_stop_pad(tRsEngine * e, uint8_t pad, float ms, uint32_t wait) {
    for (int i = 0; i < RS_VOICES; i++) {
        if (e->voice[i].pad == pad) {
            fade_out(&e->voice[i], ms, wait, e->rate);
        }
    }
}

float rs_attack(uint32_t at, uint32_t frames) {
    return (at >= frames) ? 1.0f : (0.5f - (0.5f * cosf(0.5f * TAU * ((float)at + 0.5f) / (float)frames)));
}

static tRsVoice * free_voice(tRsEngine * e) {       // or the oldest; the one before the last is already going
    tRsVoice * oldest = &e->voice[0];
    int        busy   = 0;

    for (int i = 0; i < RS_VOICES; i++) {
        busy += e->voice[i].active ? 1 : 0;
    }

    if (busy >= (RS_VOICES - 2)) {
        tRsVoice * most = NULL;

        for (int i = 0; i < RS_VOICES; i++) {
            if (e->voice[i].active && (e->voice[i].fadeStep == 0.0f) && ((most == NULL) || (e->voice[i].age > most->age))) {
                most = &e->voice[i];
            }
        }

        if (most != NULL) {
            fade_out(most, STEAL_MS, 0, e->rate);
        }
    }

    for (int i = 0; i < RS_VOICES; i++) {
        if (!e->voice[i].active) {
            return &e->voice[i];
        }

        if (e->voice[i].age > oldest->age) {
            oldest = &e->voice[i];
        }
    }

    return oldest;
}

static void next_point(tRsVoice * v) {
    const float * from = v->db[v->point], * to = v->db[v->point + 1];
    uint32_t      steps = v->until[v->point + 1] - v->until[v->point];

    steps        = (steps < 1u) ? 1u : steps;
    v->hiss      = false;

    for (int b = 0; b < RS_BANDS; b++) {
        float a = fmaxf(from[b], RS_SILENT), z = fmaxf(to[b], RS_SILENT);

        v->gain[b]  = gain_of(a);
        v->ratio[b] = exp2f((z - a) * 0.16609640f / (float)steps);
        v->hiss     = v->hiss || (fmaxf(a, z) > SILENT_DB);
    }

    v->pointLeft = steps;
    v->point++;
}

static void start_modes(tRsEngine * e, tRsVoice * v, const tRsHit * h, const tRsModel * m, float level, float tilt) {
    float rate = (float)e->rate, tune = exp2f(h->tune / 12.0f), lowest = 1e9f;
    float l = sqrtf(0.5f * (1.0f - h->pan)) * 1.4142136f, r = sqrtf(0.5f * (1.0f + h->pan)) * 1.4142136f;

    v->modes = 0;
    v->late  = false;

    for (int k = 0; k < m->modes; k++) {
        lowest = fminf(lowest, m->mode[k].hz);
    }

    bool  kept = false;                                                        // the first mode is among those that sound

    for (int k = 0; k < m->modes; k++) {
        const tRsMode * q    = &m->mode[k];
        int             i    = v->modes;
        float           hz   = lowest * powf(q->hz / lowest, h->spread) * tune;
        float           db   = (tilt * log2f(hz / 1000.0f)) + ((k == 0) ? 0.0f : (1.5f * h->human * random_next(&v->seed)));
        float           turn = TAU * hz * (1.0f + (0.0015f * h->human * random_next(&v->seed))) / rate;
        float           gain = q->level * h->body * level * gain_of(fminf(db, 24.0f));
        float           even = 1.0f / sqrtf((q->side * q->side) + ((1.0f - q->side) * (1.0f - q->side)));

        if (((hz * exp2f(fmaxf(m->bend[0] + h->bend, 0.0f) / 12.0f)) > (HIGHEST * rate)) || (gain < LEAST)) {
            continue;                                                          // notes §1: nothing is folded back
        }
        v->turn[i]    = turn;
        v->turnRe[i]  = cosf(turn);
        v->turnIm[i]  = sinf(turn);
        v->fall[i]    = expf(-6907.755f / (fmaxf(q->ms * h->decay, 1.0f) * rate));
        v->firstRe[i] = gain * cosf(q->phase);
        v->firstIm[i] = gain * sinf(q->phase);
        v->start[i]   = (uint32_t)(q->start * 0.001f * rate);
        v->re[i]      = (v->start[i] == 0u) ? v->firstRe[i] : 0.0f;
        v->im[i]      = (v->start[i] == 0u) ? v->firstIm[i] : 0.0f;
        v->late       = v->late || (v->start[i] != 0u);
        v->left[i]    = (1.0f - q->side) * even * l * 1.4142136f;
        v->right[i]   = q->side * even * r * 1.4142136f;
        v->modes++;
        kept          = kept || (k == 0);
    }

    v->attack     = (uint32_t)(m->attack * 0.001f * rate);
    v->glideFall  = expf(-(float)RS_CHUNK * 1000.0f / (fmaxf(h->bendMs, 0.5f) * rate));
    v->glide      = h->bend * sqrtf(v->glideFall);                             // notes §4: as it is in the middle of its stretch
    v->bendPoint  = RS_POINTS;
    v->swellPoint = RS_POINTS;
    v->plain      = v->fall[0];

    for (int p = 0; p < RS_POINTS; p++) {
        float ms = rs_point_ms(m, p);

        v->bend[p]    = m->bend[p];
        v->swell[p]   = m->swell[p];
        v->bendAt[p]  = (uint32_t)(ms * 0.001f * rate);
        v->swellAt[p] = (uint32_t)(ms * 0.001f * rate * h->decay);
        v->bendPoint  = (m->bend[p] != 0.0f) ? 0 : v->bendPoint;
        v->swellPoint = ((m->swell[p] != 0.0f) && (v->modes > 0) && kept) ? 0 : v->swellPoint;
    }

    if (v->swellPoint == 0) {
        float by = gain_of(m->swell[0]);

        v->re[0] *= by;
        v->im[0] *= by;
    }
    v->noiseLeft  = l * m->left;
    v->noiseRight = r * m->right;
}

static void start_noise(tRsEngine * e, tRsVoice * v, const tRsHit * h, const tRsModel * m, float level, float tilt) {
    float tune = exp2f(h->tune / 12.0f), rate = (float)e->rate;
    float whole = 20.0f * log10f(fmaxf(h->noise * level, 1e-7f)), own[RS_BANDS];

    for (int b = 0; b < RS_BANDS; b++) {
        float hz = rs_band_hz(b) * tune;

        own[b] = whole + fminf(tilt * log2f(hz / 1000.0f), 24.0f) + (h->human * random_next(&v->seed)) + (20.0f * log10f(e->even[b]))
                 - ((hz > (HIGHEST * rate)) ? 200.0f : (10.0f * log10f(tune)));        // notes §3: wider as it is tuned up
    }

    for (int p = 0; p < RS_POINTS; p++) {
        float ms   = rs_point_ms(m, p);
        float snap = h->snap * fminf(fmaxf(2.0f - (ms / ATTACK_MS), 0.0f), 1.0f);

        ms          = (ms <= ATTACK_MS) ? ms : (ATTACK_MS + ((ms - ATTACK_MS) * h->decay * h->noiseDecay));
        v->until[p] = (uint32_t)(ms * 0.001f * rate);

        for (int b = 0; b < RS_BANDS; b++) {
            v->db[p][b] = m->noise[p][b] + own[b] + snap;
        }
    }

    rs_band_settings(e->rate, tune, v->g, v->a);

    for (int b = 0; b < RS_BANDS; b++) {
        v->lean[b]    = 0.0f;
        v->leaning[b] = fminf(LEAN * rs_band_hz(b) * tune / rate, 1.0f);
    }

    v->same  = sqrtf(0.5f * (1.0f + m->alike)) * 1.7320508f;                  // a flat draw's level is 1 / sqrt 3
    v->apart = sqrtf(0.5f * (1.0f - m->alike)) * 1.7320508f;
    v->wide  = m->alike < 0.995f;

    for (int side = 0; side < 2; side++) {                                     // already running, so the first sample is as loud as it should be
        int   from = (int)(fabsf(random_next(&v->seed)) * (RS_RUNNING - 0.01f));
        float by   = ((side == 0) ? v->same : v->apart) * sqrtf(tune);

        for (int k = 0; k < RS_STAGES; k++) {
            for (int b = 0; b < RS_BANDS; b++) {
                v->s1[side][k][b] = e->s1[from][k][b] * by;
                v->s2[side][k][b] = e->s2[from][k][b] * by;
            }
        }
    }

    v->point = 0;
    next_point(v);
}

void rs_engine_hit(tRsEngine * e, const tRsHit * h) {
    tRsModel         mixed;
    float            velocity = fminf(fmaxf(h->velocity, 0.0f), 1.0f);

    if (h->choke != 0u) {
        for (int i = 0; i < RS_VOICES; i++) {
            if (e->voice[i].choke == h->choke) {
                fade_out(&e->voice[i], CHOKE_MS, h->wait, e->rate);
            }
        }
    }
    tRsVoice *       v        = free_voice(e);

    if (h->other != NULL) {
        rs_model_morph(&mixed, h->model, h->other, h->morph);
    }
    const tRsModel * m        = (h->other != NULL) ? &mixed : h->model;

    (void)random_next(&e->seed);
    v->active   = true;
    v->pad      = h->pad;
    v->choke    = h->choke;
    v->wait     = h->wait;
    v->age      = 0;
    v->seed     = e->seed;
    v->fade     = 1.0f;
    v->fadeStep = 0.0f;
    v->fadeWait = 0;

    float            level    = h->level * powf(velocity, SOFTER * h->touch) * gain_of(0.45f * h->human * random_next(&v->seed));
    float            tilt     = h->tone - (DULLER * h->touch * (1.0f - velocity));

    start_modes(e, v, h, m, level, tilt);
    start_noise(e, v, h, m, level, tilt);
}

// notes §4: a curve's place, its point kept from one call to the next
static float curve_step(const float * curve, const uint32_t * at, int * point, uint32_t now) {
    while ((*point < (RS_POINTS - 1)) && (at[*point + 1] <= now)) {
        (*point)++;
    }

    if (*point >= (RS_POINTS - 1)) {
        *point = RS_POINTS;
        return 0.0f;
    }
    float over = (float)(at[*point + 1] - at[*point]);

    return curve[*point] + ((curve[*point + 1] - curve[*point]) * (float)(now - at[*point]) / fmaxf(over, 1.0f));
}

static void pitch_step(tRsVoice * v) {
    float semitones = v->glide;

    if (v->bendPoint < RS_POINTS) {
        semitones += curve_step(v->bend, v->bendAt, &v->bendPoint, v->age + (RS_CHUNK / 2));
    }
    v->glide = (fabsf(v->glide) < 0.002f) ? 0.0f : (v->glide * v->glideFall);

    float ratio     = exp2f(semitones / 12.0f);

    for (int k = 0; k < v->modes; k++) {
        float turn = v->turn[k] * ratio;

        v->turnRe[k] = cosf(turn);
        v->turnIm[k] = sinf(turn);
    }
}

static void swell_step(tRsVoice * v) {                 // the first mode falls so much faster or slower for a chunk
    float from = curve_step(v->swell, v->swellAt, &v->swellPoint, v->age), to = 0.0f;
    int   then = v->swellPoint;

    if (then < RS_POINTS) {
        to = curve_step(v->swell, v->swellAt, &then, v->age + RS_CHUNK);
    }
    v->fall[0] = v->plain * exp2f((to - from) * 0.16609640f / (float)RS_CHUNK);
}

static void add_modes(tRsVoice * v, float * left, float * right, uint32_t n) {
    int   modes = v->modes;
    float c[RS_MODES], s[RS_MODES];

    if (modes == 0) {
        return;
    }

    for (int k = 0; k < modes; k++) {
        c[k] = v->turnRe[k] * v->fall[k];
        s[k] = v->turnIm[k] * v->fall[k];
    }

    for (uint32_t i = 0; i < n; i++) {
        float l = 0.0f, r = 0.0f;

        if (v->late) {
            v->late = false;

            for (int k = 0; k < modes; k++) {
                if (v->start[k] == (v->age + i)) {
                    v->re[k] = v->firstRe[k];
                    v->im[k] = v->firstIm[k];
                }
                v->late = v->late || (v->start[k] > (v->age + i));
            }
        }
#pragma clang loop vectorize(enable)

        for (int k = 0; k < modes; k++) {
#pragma clang fp reassociate(on)
            float re = v->re[k], im = v->im[k];

            l       += re * v->left[k];
            r       += re * v->right[k];
            v->re[k] = (re * c[k]) - (im * s[k]);
            v->im[k] = (re * s[k]) + (im * c[k]);
        }

        if ((v->age + i) < v->attack) {
            float in = rs_attack(v->age + i, v->attack);

            l *= in;
            r *= in;
        }
        left[i]  += l;
        right[i] += r;
    }

    for (int k = 0; !v->late && (k < v->modes); k++) {                         // done: the last takes its place
        if ((fabsf(v->re[k]) + fabsf(v->im[k])) < LEAST) {
            int z = --v->modes;

            v->re[k]      = v->re[z];
            v->im[k]      = v->im[z];
            v->turn[k]    = v->turn[z];
            v->turnRe[k]  = v->turnRe[z];
            v->turnIm[k]  = v->turnIm[z];
            v->fall[k]    = v->fall[z];
            v->left[k]    = v->left[z];
            v->right[k]   = v->right[z];
            v->swellPoint = (k == 0) ? RS_POINTS : v->swellPoint;
            k--;
        }
    }
}

static bool noise_done(const tRsVoice * v) {
    return (v->point >= (RS_POINTS - 1)) && !v->hiss;
}

static void skip_noise(tRsVoice * v, uint32_t n) {                            // a stretch with nothing in it
    while ((n > 0u) && !noise_done(v)) {
        uint32_t k = (v->pointLeft < n) ? v->pointLeft : n;

        v->pointLeft -= k;
        n            -= k;

        if (v->pointLeft == 0u) {
            if (v->point >= (RS_POINTS - 1)) {
                v->hiss = false;
                return;
            }
            next_point(v);
        }
    }
}

static void add_noise(tRsVoice * v, float * left, float * right, uint32_t n) {
    float out[2][RS_BANDS];

    for (uint32_t i = 0; i < n; i++) {
        float mid = 0.0f, side = 0.0f;

        float even = random_next(&v->seed), odd = random_next(&v->seed);         // notes §2: two beside each other share none

        rs_band_step(even * v->same, odd * v->same, v->g, v->a, v->s1[0], v->s2[0], out[0]);

        if (v->wide) {
            even = random_next(&v->seed);
            odd  = random_next(&v->seed);
            rs_band_step(even * v->apart, odd * v->apart, v->g, v->a, v->s1[1], v->s2[1], out[1]);
        }
#pragma clang loop vectorize(enable)

        for (int b = 0; b < RS_BANDS; b++) {
#pragma clang fp reassociate(on)
            float gain = v->gain[b] * v->lean[b];

            mid        += out[0][b] * gain;
            side       += v->wide ? (out[1][b] * gain) : 0.0f;
            v->lean[b] += (1.0f - v->lean[b]) * v->leaning[b];
            v->gain[b] *= v->ratio[b];
        }

        left[i]  += (mid + side) * v->noiseLeft;
        right[i] += (mid - side) * v->noiseRight;

        if (--v->pointLeft == 0u) {
            if (v->point >= (RS_POINTS - 1)) {
                v->hiss = false;
                return;
            }
            next_point(v);

            if (!v->hiss) {                                                    // a silence, which may end again
                skip_noise(v, n - i - 1u);
                return;
            }
        }
    }
}

static void add_voice(tRsEngine * e, tRsVoice * v, float * left, float * right, uint32_t frames) {
    (void)e;

    if (v->wait >= frames) {
        v->wait -= frames;
        return;
    }
    left   += v->wait;
    right  += v->wait;
    frames -= v->wait;
    v->wait = 0;

    while ((frames > 0u) && v->active) {
        float    l[RS_CHUNK] = {0.0f}, r[RS_CHUNK] = {0.0f};
        uint32_t n = RS_CHUNK - (v->age % RS_CHUNK);

        n = (n < frames) ? n : frames;

        if ((v->age % RS_CHUNK) == 0u) {
            if ((v->glide != 0.0f) || (v->bendPoint < RS_POINTS)) {
                pitch_step(v);
            }

            if (v->swellPoint < RS_POINTS) {
                swell_step(v);
            }
        }
        add_modes(v, l, r, n);

        if (v->hiss) {
            add_noise(v, l, r, n);
        } else {
            skip_noise(v, n);
        }

        for (uint32_t i = 0; i < n; i++) {
            if (v->fadeWait > 0u) {
                v->fadeWait--;
            } else if (v->fadeStep > 0.0f) {
                v->fade = fmaxf(v->fade - v->fadeStep, 0.0f);
            }
            left[i]  += l[i] * v->fade;
            right[i] += r[i] * v->fade;
        }

        v->age   += n;
        left     += n;
        right    += n;
        frames   -= n;
        v->active = (v->fade > 0.0f) && ((v->modes > 0) || !noise_done(v));
    }
}

bool rs_engine_render(tRsEngine * e, float * left, float * right, uint32_t frames) {
    bool any = false;

    for (int i = 0; i < RS_VOICES; i++) {
        if (e->voice[i].active) {
            add_voice(e, &e->voice[i], left, right, frames);
            any = true;
        }
    }

    return any;
}
