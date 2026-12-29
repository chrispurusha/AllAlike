/*
 * TempestAlike - the voices together: who plays a note, and the way down to the host's rate.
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
// Notes: Docs/code-notes/tpVoices.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "tpVoices.h"

void tpvs_init(tTpVoices * v, double rate, int oversample) {
    memset(v, 0, sizeof(*v));

    for (int i = 0; i < TP_VOICES_MAX; i++) {
        tpv_init(&v->voice[i], rate * oversample, (uint32_t)i);
        v->note[i] = -1;
    }

    v->limit = 6;
    v->tempo = 120.0;
    tpb_init(&v->bus, rate * oversample);
    tpvs_set_rate(v, rate, oversample);
}

void tpvs_set_rate(tTpVoices * v, double rate, int oversample) {
    v->rate       = rate;
    v->oversample = oversample;
    tpb_set_rate(&v->bus, rate * oversample);

    for (int i = 0; i < TP_VOICES_MAX; i++) {
        tpv_set_rate(&v->voice[i], rate * oversample);
    }

    for (int i = 0; i < 3; i++) {
        hb_reset(&v->half[0][i]);
        hb_reset(&v->half[1][i]);
    }
}

void tpvs_set(tTpVoices * v, int id, int value) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        tpc_set(&v->voice[i].control, id, value);
    }
}

void tpvs_set_sample(tTpVoices * v, int which, int number) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        v->voice[i].sample[which] = number;
    }
}

void tpvs_set_clean(tTpVoices * v, bool clean) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        v->voice[i].clean = clean;
    }
}

void tpvs_play(tTpVoices * v, int which, int value) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        tpc_play(&v->voice[i].control, which, value);
    }
}

void tpvs_set_tempo(tTpVoices * v, double tempo) {
    v->tempo = tempo;

    for (int i = 0; i < TP_VOICES_MAX; i++) {
        v->voice[i].control.tempo = tempo;
    }
}

void tpvs_set_tune(tTpVoices * v, double cents) {
    double ratio = exp2(cents / 1200.0);

    for (int i = 0; i < TP_VOICES_MAX; i++) {
        v->voice[i].tune = ratio;
    }
}

void tpvs_set_pan(tTpVoices * v, int pan) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        v->voice[i].control.pan = pan;
    }
}

void tpvs_set_fx(tTpVoices * v, int which, int to, int amount) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        v->voice[i].control.fxTo[which]     = (uint8_t)to;
        v->voice[i].control.fxAmount[which] = (uint8_t)amount;
    }
}

void tpvs_set_delay(tTpVoices * v, const tTpDelay * delay) {
    v->delay = *delay;
}

void tpvs_set_main(tTpVoices * v, bool main) {
    v->main = main;
}

void tpvs_set_bus(tTpVoices * v, int distort, int compress) {
    tpb_set(&v->bus, distort, compress);
}

void tpvs_set_bus_envelope(tTpVoices * v, int attack, int hold, int decay, int amount) {
    tpb_set_envelope(&v->bus, attack, hold, decay, amount);
}

void tpvs_restart_lfos(tTpVoices * v, int when) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        for (int k = 0; k < 2; k++) {
            if (v->voice[i].control.value[eTpRestart1 + k] == when) {
                tpc_restart_lfo(&v->voice[i].control, k);
            }
        }
    }
}

// ---- Who plays - notes §1 ------------------------------------------------------------------------------------------

// notes §3: a delay is the note struck again, softer each time, on the voice it had
#define ECHO_GATE    (11.0 / 24.0)                          // in quarters

static double quarters(const tTpVoices * v, double count) { // in samples
    return fmax(1.0, count * 60.0 / v->tempo * v->rate);
}

static void begin_echo(tTpVoices * v, int i, int velocity) {
    const tTpDelay * d  = &v->delay;
    int              to = (d->on && (d->repeats > 0)) ? (velocity * d->send) / 127 : 0;

    v->echo[i] = (tTpEcho){
        (to < 2) ? 0 : to, quarters(v, d->ticks / 96.0), 0.0
    };
}

static int next_echo(const tTpVoices * v, int count) {   // to the next thing one of them does
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        const tTpEcho * e = &v->echo[i];

        count = (e->velocity > 0) ? (int)fmin(count, ceil(e->left)) : count;
        count = (e->close > 0.0) ? (int)fmin(count, ceil(e->close)) : count;
    }

    return (count < 1) ? 1 : count;
}

static void run_echoes(tTpVoices * v, int passed) {
    for (int i = 0; i < TP_VOICES_MAX; i++) {
        tTpEcho * e  = &v->echo[i];

        if ((e->close > 0.0) && ((e->close -= passed) <= 0.0)) {
            e->close = 0.0;

            if (v->note[i] < 0) {
                tpv_off(&v->voice[i]);
            }
        }

        if ((e->velocity == 0) || ((e->left -= passed) > 0.0)) {
            continue;
        }
        int       to = (e->velocity * v->delay.repeats) / 127;

        tpv_on(&v->voice[i], v->voice[i].control.note, e->velocity, false, NULL);
        e->velocity = ((to < 2) || !v->delay.on) ? 0 : to;
        e->left    += quarters(v, v->delay.ticks / 96.0);
        e->close    = quarters(v, ECHO_GATE);
    }
}

static void let_go(tTpVoices * v, int i) {
    v->note[i]     = -1;
    v->pedalled[i] = false;
    tpv_off(&v->voice[i]);
}

void tpvs_set_limit(tTpVoices * v, int limit) {
    if (limit != v->limit) {
        v->limit     = limit;
        v->heldCount = 0;

        for (int i = 0; i < TP_VOICES_MAX; i++) {
            if (v->note[i] >= 0) {
                let_go(v, i);
            }
        }
    }
}

static void take_held(tTpVoices * v, int note) {
    int to = 0;

    for (int i = 0; i < v->heldCount; i++) {
        if (v->held[i] != note) {
            v->held[to++] = v->held[i];
        }
    }

    v->heldCount = to;
}

static void on_mono(tTpVoices * v, int note, int velocity, const tTpTouch * touch) {
    bool legato = v->heldCount > 0;

    take_held(v, note);

    if (v->heldCount == TP_HELD) {
        memmove(v->held, v->held + 1, sizeof(v->held[0]) * (TP_HELD - 1));
        v->heldCount--;
    }
    v->held[v->heldCount++] = note;
    v->note[0]              = note;
    v->pedalled[0]          = false;
    tpv_on(&v->voice[0], note, (legato && (v->voice[0].control.value[eTpKeyAssign] == 1)) ? 0 : velocity, legato, touch);
    begin_echo(v, 0, velocity);
}

void tpvs_on(tTpVoices * v, int note, int velocity, const tTpTouch * touch) {
    int  best = -1;

    tpb_strike(&v->bus);

    if (v->limit == 1) {
        on_mono(v, note, velocity, touch);
        return;
    }

    for (int i = 0; (i < v->limit) && (best < 0); i++) {        // the same note plays where it did
        best = (v->note[i] == note) ? i : best;
    }

    bool same = best >= 0;

    for (int i = 0; (i < v->limit) && (best < 0); i++) {
        best = !v->voice[i].awake ? i : best;
    }

    if (best < 0) {   // the longest let go, or the oldest
        best = 0;

        for (int i = 1; i < v->limit; i++) {
            bool free = v->note[i] < 0, bestFree = v->note[best] < 0;

            if ((free && !bestFree) || ((free == bestFree) && ((int32_t)(v->age[i] - v->age[best]) < 0))) {
                best = i;
            }
        }
    }
    v->age[best]      = v->clock++;
    v->note[best]     = note;
    v->pedalled[best] = false;

    if (same || !v->voice[best].awake) {
        tpv_on(&v->voice[best], note, velocity, false, touch);
    } else {
        tpv_steal(&v->voice[best], note, velocity, touch);
    }
    begin_echo(v, best, velocity);
}

void tpvs_off(tTpVoices * v, int note) {
    if (v->limit == 1) {
        take_held(v, note);

        if (v->note[0] != note) {
            return;
        }

        if (v->heldCount > 0) {   // back to the one still down
            v->note[0] = v->held[v->heldCount - 1];
            tpv_on(&v->voice[0], v->note[0], (v->voice[0].control.value[eTpKeyAssign] == 1) ? 0 : v->voice[0].control.velocity, true, NULL);
            return;
        }
    }

    for (int i = 0; i < v->limit; i++) {
        if (v->note[i] == note) {
            if (v->pedal) {
                v->pedalled[i] = true;
            } else {
                let_go(v, i);
            }
        }
    }
}

void tpvs_pedal(tTpVoices * v, bool down) {
    v->pedal = down;

    for (int i = 0; !down && (i < TP_VOICES_MAX); i++) {
        if (v->pedalled[i]) {
            let_go(v, i);
        }
    }
}

void tpvs_all_off(tTpVoices * v) {
    v->heldCount = 0;
    memset(v->echo, 0, sizeof(v->echo));

    for (int i = 0; i < TP_VOICES_MAX; i++) {
        let_go(v, i);
        tpc_steal(&v->voice[i].control);
    }
}

// ---- The sound -------------------------------------------------------------------------------------------------------

int tpvs_latency(int oversample) {
    double all = 0.0;

    for (int f = 2; f <= oversample; f *= 2) {
        all += (HALFBAND_TAPS - 1) / 2.0 / f;
    }

    return (int)(all + 0.5);
}

static void down(tHalfband half[3], double * x, int count, int oversample, float * out) {
    float y[TP_CHUNK * 8];
    int   stage = 0;

    for (int i = 0; i < count * oversample; i++) {
        y[i] = (float)x[i];
    }

    for (int n = count * oversample; n > count; n /= 2) {
        for (int i = 0; i < n / 2; i++) {
            y[i] = hb_decimate(&half[stage], y[2 * i], y[(2 * i) + 1]);
        }

        stage++;
    }

    memcpy(out, y, sizeof(float) * (size_t)count);
}

void tpvs_render(tTpVoices * v, float * left, float * right, int frames) {
    double l[TP_CHUNK * 8], r[TP_CHUNK * 8];

    for (int done = 0; done < frames;) {
        int count = next_echo(v, (frames - done > TP_CHUNK) ? TP_CHUNK : frames - done);

        memset(l, 0, sizeof(l));
        memset(r, 0, sizeof(r));

        for (int i = 0; i < TP_VOICES_MAX; i++) {
            tpv_render(&v->voice[i], l, r, count * v->oversample);
        }

        if (v->main) {
            tpb_render(&v->bus, l, r, count * v->oversample);
        }
        down(v->half[0], l, count, v->oversample, left + done);
        down(v->half[1], r, count, v->oversample, right + done);
        done += count;
        run_echoes(v, count);
    }
}
