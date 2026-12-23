/*
 * PpgAlike - eight voices: oscillators, converter, filter, amplifier and output.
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
// Notes: Docs/code-notes/wvEngine.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "wvEngine.h"

#define CONTROL_STEP    (16)                       // samples between filter and amplifier settings
#define DAC_VOLTS       (7.6f)                     // 256 steps of the converter
#define OUTPUT_GAIN     (0.06f)                    // volts to full scale. notes §5

#define WINDOW          ((int)(0.00044 * WV_RATE)) // notes §8
#define SETTLE          ((int)(0.25 * WV_RATE))
#define SCAN_LEAST      (0.037f * (float)WV_RATE)  // samples: a voice's turn comes round this often
#define SCAN_MOST       (0.250f * (float)WV_RATE)
#define JUMP            (4.0f)                     // waves

static float smooth_rate(int nibble) {             // 33 nF behind 2.2K and the resistors not shorted
    double r = 2200.0 + ((nibble & 1) ? 0.0 : 330e3) + ((nibble & 2) ? 0.0 : 100e3);

    return (float)(1.0 - exp(-CONTROL_STEP / (WV_RATE * r * 33e-9)));
}

static void design(tWvEngine * e) {   // notes §3: a windowed sinc between the two rates
    double cut = fmin(0.45 * e->rate, 22000.0) / WV_RATE;

    for (int p = 0; p <= WV_PHASES; p++) {
        double sum = 0.0;

        for (int i = 0; i < WV_TAPS; i++) {
            double x = i - (WV_TAPS / 2 - 1) - (double)p / WV_PHASES, w = x / (WV_TAPS / 2);
            double s = (fabs(x) < 1e-9) ? 1.0 : sin(2.0 * M_PI * cut * x) / (2.0 * M_PI * cut * x);

            s           *= (fabs(w) >= 1.0) ? 0.0 : 0.42 + 0.5 * cos(M_PI * w) + 0.08 * cos(2.0 * M_PI * w);
            e->fir[p][i] = (float)s;
            sum         += s;
        }

        for (int i = 0; i < WV_TAPS; i++) {
            e->fir[p][i] = (float)(e->fir[p][i] / sum);
        }
    }
}

static void voices_rest(tWvEngine * e) {   // as before their first note, but for the oscillators' places
    for (int i = 0; i < WV_VOICES; i++) {
        tWvVoice * v = &e->voice[i];

        memset(&v->filter, 0, sizeof(v->filter));
        e->key[i]    = -1;
        v->dc        = 128.0f;
        v->cutoff    = 255.0f;
        v->smoothing = -1;
        v->loudness  = v->block = v->gain = v->from = v->slide = 0.0f;
        v->at        = v->window = v->running = 0;
    }
}

void wv_engine_init(tWvEngine * e, double rate) {
    memset(e, 0, sizeof(*e));
    e->rate    = rate;
    e->table   = -1;
    e->openHz  = 20000.0f;
    e->resTrim = 4700.0f;
    memset(e->waves, 128, sizeof(e->waves));

    for (int i = 0; i < WV_VOICES; i++) {
        e->semitones[i] = 24;
    }

    voices_rest(e);
    design(e);
}

void wv_engine_rom(tWvEngine * e, const tWvRom * rom) {
    uint8_t set[eWvSettings];

    memcpy(set, e->control.set, sizeof(set));
    wv_control_init(&e->control, rom);
    memcpy(e->control.set, set, sizeof(set));
    memset(e->key, -1, sizeof(e->key));
    e->table = -1;
    wv_rom_table(rom, WV_UPPER, &e->waves[WV_WAVES]);
}

void wv_engine_table(tWvEngine * e, int table) {
    if ((e->control.rom != NULL) && (table != e->table)) {
        e->table = table;
        wv_rom_table(e->control.rom, table, e->waves);
    }
}

uint32_t wv_engine_latency(const tWvEngine * e) {
    return (uint32_t)lround((WV_TAPS / 2) * e->rate / WV_RATE);
}

// ---- Notes - notes §2 ------------------------------------------------------------------------------------------

void wv_engine_note(tWvEngine * e, int note, int velocity) {
    static const int kStack[eWvKeybModes] = {1, 2, 4, 8};
    int              stack = kStack[e->keyb], groups = WV_VOICES / stack;
    uint32_t         allowed              = 0;

    if (e->control.rom == NULL) {
        return;
    }

    for (int i = 0; i < WV_VOICES; i++) {
        if (e->key[i] == note) {   // let go, or struck again
            wv_control_note_off(&e->control, i);
            e->key[i] = -1;
        }
    }

    if (velocity <= 0) {
        return;
    }

    for (int i = 0; i < groups; i++) {   // the first voice of each stack stands for it
        allowed |= 1u << i;
    }

    int first = wv_control_pick(&e->control, allowed);

    for (int i = first; i < WV_VOICES; i += groups) {
        e->key[i] = (int8_t)note;
        wv_control_note_on(&e->control, i, note, velocity, e->semitones[i]);
    }
}

void wv_engine_all_off(tWvEngine * e) {
    for (int i = 0; i < WV_VOICES; i++) {
        e->key[i] = -1;
        wv_control_note_off(&e->control, i);
    }
}

void wv_engine_hand_over(tWvEngine * next, tWvEngine * old) {
    *next = *old;
    wv_control_rest(&next->control);
    voices_rest(next);
    memset(next->ring, 0, sizeof(next->ring));

    for (int i = 0; i < WV_VOICES; i++) {   // the oscillators never stop
        next->control.v[i].note      = old->control.v[i].note;
        next->control.v[i].semitones = old->control.v[i].semitones;
        next->control.v[i].inc       = old->control.v[i].inc;
        next->control.v[i].subInc    = old->control.v[i].subInc;
    }

    for (int i = 0; i < WV_VOICES; i++) {   // the ones let go already keep their place in the queue
        if (old->key[i] >= 0) {
            old->key[i] = -1;
            wv_control_note_off(&old->control, i);
        }
    }
}

bool wv_engine_done(const tWvEngine * e) {
    for (int i = 0; i < WV_VOICES; i++) {
        if (e->control.v[i].held || (e->control.v[i].env[1].level > 0) || (e->voice[i].loudness >= 0.02f)) {
            return false;
        }
    }

    return true;
}

// ---- Audio -----------------------------------------------------------------------------------------------------

static float wave_step(const tWvEngine * e, const tWvOsc * o, uint32_t step) {
    if (!e->smoothScan) {
        return e->waves[o->wave][step];
    }
    int   i = (int)o->at;
    float a = e->waves[i & 127][step];

    return a + (o->at - (float)i) * (e->waves[(i + 1) & 127][step] - a);
}

static void osc_target(tWvEngine * e, tWvOsc * o, uint8_t wave, bool silent) {   // every control step
    if (silent) {   // nothing sounding: no cycle to wait for
        o->wave  = o->target = wave;
        o->at    = wave;
        o->slope = 0.0f;
        o->asked = e->samples;
        o->level = wave_step(e, o, (o->phase >> 13) & 127);
        return;
    }

    if (wave != o->target) {   // notes §7: there by the time the next move is due
        float away = (float)wave - o->at;
        float most = (fabsf(away) > JUMP) ? SCAN_LEAST : SCAN_MOST;
        float time = fminf(fmaxf((float)(e->samples - o->asked), SCAN_LEAST), most);

        o->target = wave;
        o->asked  = e->samples;
        o->slope  = away * CONTROL_STEP / time;
    }

    if (o->slope != 0.0f) {
        o->at += o->slope;

        if ((o->slope > 0.0f) ? (o->at >= o->target) : (o->at <= o->target)) {
            o->at    = o->target;
            o->slope = 0.0f;
        }
    }
}

static float osc_run(const tWvEngine * e, tWvOsc * o, uint32_t inc, uint8_t wave) {
    if (inc == 0) {
        o->late = 128.0f;
        return 128.0f;
    }
    uint32_t to  = o->phase + inc;
    float    now = 0.0f;

    for (uint32_t edge = (o->phase >> 13) + 1; edge <= (to >> 13); edge++) {
        if ((edge & 127) == 0) {   // a new wave waits for the cycle's end. notes §1
            o->wave = wave;
        }
        float next = wave_step(e, o, edge & 127), rise = next - o->level;
        float since = (float)(to - (edge << 13)) / (float)inc;

        o->late += rise * 0.5f * since * since;
        now     -= rise * 0.5f * (1.0f - since) * (1.0f - since);
        o->level = next;
    }

    float    out = o->late;

    o->phase = to & 0xFFFFF;
    o->late  = o->level + now;
    return e->antiAlias ? out : o->level;
}

static void settings(tWvEngine * e, int n) {   // the smoothed control voltages
    const tWvVoiceCtl * c      = &e->control.v[n];
    tWvVoice *          v      = &e->voice[n];

    int                 nibble = (v->window > 0) ? c->taking : c->smoothing;

    v->window   -= CONTROL_STEP;

    if (v->smoothing != nibble) {
        v->smoothing    = nibble;
        v->cutoffRate   = smooth_rate(nibble);
        v->loudnessRate = smooth_rate(nibble >> 2);
    }

    if ((v->loudness >= 0.02f) || (c->loudness > 0) || (fabsf(c->cutoff - v->cutoff) > 0.5f)) {
        v->running = SETTLE;
    } else if (v->running > 0) {
        v->running -= CONTROL_STEP;
    }
    osc_target(e, &v->osc[0], c->wave, v->loudness < 0.02f);
    osc_target(e, &v->osc[1], c->subWave, v->loudness < 0.02f);
    v->cutoff   += (c->cutoff - v->cutoff) * v->cutoffRate;
    v->loudness += (c->loudness - v->loudness) * v->loudnessRate;
    v->from     += v->slide * CONTROL_STEP;
    v->gain      = wv_gain(v->loudness);

    if (!e->bleed) {   // notes §4: the foot of the range faded out
        v->gain *= fminf(v->loudness * 0.125f, 1.0f);
    }
    v->slide     = (v->gain - v->from) / CONTROL_STEP;
    v->at        = 0;
    wv_filter_set(&v->filter, wv_cutoff_hz(v->cutoff, e->openHz), wv_resonance(c->emphasis, e->resTrim), (float)WV_RATE);
}

static float voice_run(tWvEngine * e, int n) {
    const tWvVoiceCtl * c    = &e->control.v[n];
    tWvVoice *          v    = &e->voice[n];

    float               osc = osc_run(e, &v->osc[0], c->inc, c->wave), sub = osc_run(e, &v->osc[1], c->subInc, c->subWave);

    if (!e->bleed && (v->running <= 0)) {
        return 0.0f;
    }
    float               x    = (osc * 8.0f + sub * 9.0f) / 17.0f;  // notes §1: one converter, held 8 and 9 slots of 17

    v->dc    += (x - v->dc) * 3.0e-5f;                             // 2.2 uF into 82K, and the start of a voice settled sooner
    float               amps = 400e-6f * wv_tanh(0.94f * wv_filter_run(&v->filter, (v->dc - x) * (DAC_VOLTS / 256.0f * 220.0f / 82220.0f)));

    v->block += (amps - v->block) * 2.4e-4f;                       // 1 uF into the amplifier, 7 Hz
    return (amps - v->block) * (v->from + v->slide * (float)++v->at) * 100e3f;
}

static void run_one(tWvEngine * e, uint32_t count) {   // one sample at WV_RATE, into the ring
    float sum = 0.0f;

    if ((e->tickAt -= 1.0) < 0.0) {
        e->tickAt += WV_RATE / WV_TICK_HZ;
        wv_control_tick(&e->control);
    }

    if ((e->passAt -= 1.0) < 0.0) {
        e->passAt               += WV_RATE * wv_control_turn(&e->control, e->turn);
        wv_control_pass(&e->control, e->turn);
        e->voice[e->turn].window = WINDOW;
        e->turn                  = (e->turn + 1) % WV_VOICES;
    }

    for (int n = 0; n < WV_VOICES; n++) {
        if ((count & (CONTROL_STEP - 1)) == 0) {
            settings(e, n);
        }
        sum += voice_run(e, n);
    }

    e->ring[e->ringAt] = e->ring[e->ringAt + WV_TAPS] = sum;
    e->ringAt          = (e->ringAt + 1) % WV_TAPS;
}

void wv_engine_render(tWvEngine * e, float * out, uint32_t frames) {
    if (e->control.rom == NULL) {
        memset(out, 0, frames * sizeof(float));
        return;
    }

    for (uint32_t i = 0; i < frames; i++) {
        e->position += WV_RATE / e->rate;

        while (e->position >= 1.0) {
            run_one(e, e->samples++);
            e->position -= 1.0;
        }
        double        at = e->position * WV_PHASES;
        int           p  = (int)at;
        float         f = (float)(at - p), y = 0.0f;
        const float * a = e->fir[p], * b = e->fir[p + 1], * x = &e->ring[e->ringAt];

        for (int k = 0; k < WV_TAPS; k++) {
            y += x[k] * (a[k] + f * (b[k] - a[k]));
        }

        out[i]       = y * OUTPUT_GAIN;
    }
}
