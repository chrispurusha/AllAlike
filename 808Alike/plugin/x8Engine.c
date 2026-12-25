/*
 * 808Alike - the engine: the circuit voices, their mixer and outputs, and their sample sets.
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
// Notes: Docs/code-notes/x8Engine.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "x8Engine.h"

#define CIN_KNOBS          (1u)
#define CIN_ACCENT         (2u)
#define CIN_TUNE           (4u)             // notes §6
#define CIN_DECAY          (8u)
#define CIN_PARTS          (16u)
#define ROW_TUNE           (4)
#define ROW_DECAY          (5)
#define ROW_PARTS          (6)
#define SET_SECONDS        (10)             // the longest hit a set holds
#ifndef ALIKE_SETS_ONLY                         // the MPC build: too slow for the circuits, so every hit is a render. notes §9
#define ALIKE_SETS_ONLY    (0)
#endif
#define SET_BUDGET         ((size_t)(ALIKE_SETS_ONLY ? 64 : 256) << 20) // bytes of sets held at most
#define SET_VARIANTS       (ALIKE_SETS_ONLY ? 4 : 8)
#define ASK_FIRST          (100)                                        // the velocity made ready at the start, for the MPC
#define NORMAL_V           (4.0)                                        // notes §2: a normal step's trigger
#define ACCENT_V           (10.0)                                       // what full Accent adds at velocity 127
#define OPEN_HAT           (8)
#define CLOSED_HAT         (7)
#define CEILING            (2.0)            // notes §7: voice units; full scale at the main output by default

typedef struct tX8Shadow {                  // notes §3: the worker's circuit, given what the live one was
    tTr808Circuit c;
    uint32_t      sig[X8_VOICES];
    tX8Vari       vari[X8_VOICES];
} tX8Shadow;

static const int8_t kFirstPart[X8_VOICES] = {eTcBdC41, -1, eTcLtC76, eTcMtC90, eTcHtC103, eTcRsC116, -1, -1, -1, -1, eTcCbC6};

int x8_part_count(int voice) {   // notes §6
    static const int8_t kCount[X8_VOICES] = {4, eTcSdParts, 3, 3, 3, 4, 0, 0, 0, 0, 4};

    return ((voice >= 0) && (voice < X8_VOICES)) ? kCount[voice] : 0;
}

static void apply_parts(tTr808Circuit * c, int v, const double * x) {
    if (v == 1) {
        tr808c_snare(c, x);
        return;
    }

    for (int i = 0; i < x8_part_count(v); i++) {
        tr808c_part(c, (eTcPart)(kFirstPart[v] + i), x[i]);
    }
}

static float vari_sample(tTr808Circuit * c, tX8Vari * s, int v) {   // notes §6: the circuit's own samples, read at its ratio
    if (s->ratio == 1.0) {
        s->prev = s->cur = tr808c_sample(c, v);
        return s->cur;
    }
    s->phase += s->ratio;

    while (s->phase >= 1.0) {
        s->prev   = s->cur;
        s->cur    = tr808c_sample(c, v);
        s->phase -= 1.0;
    }
    return s->prev + (s->cur - s->prev) * (float)s->phase;
}

static const int8_t kKeys[128][2] = {       // notes §2: General MIDI's drum map, voice + 1 and alternate
    [35] = { 1, 0}, [36] = { 1, 0}, [37] = { 6, 0}, [38] = { 2, 0}, [39] = { 7, 0}, [40] = { 2, 0},
    [41] = { 3, 0}, [43] = { 3, 0}, [45] = { 4, 0}, [47] = { 4, 0}, [48] = { 5, 0}, [50] = { 5, 0},
    [42] = { 8, 0}, [44] = { 8, 0}, [46] = { 9, 0}, [49] = {10, 0}, [51] = {10, 0}, [52] = {10, 0},
    [55] = {10, 0}, [57] = {10, 0}, [56] = {11, 0},
    [62] = { 5, 1}, [63] = { 4, 1}, [64] = { 3, 1}, [75] = { 6, 1}, [70] = { 7, 1},
};

int x8_key_voice(uint8_t key, bool * alternate) {
    int voice = (key < 128) ? kKeys[key][0] - 1 : -1;

    *alternate = (voice >= 0) && (kKeys[key][1] != 0);
    return voice;
}

static double gate_volts(int velocity, double accent) {   // notes §2
    double v = (double)((velocity < 1) ? 1 : ((velocity > 127) ? 127 : velocity));

    return (v <= 100.0) ? NORMAL_V * v / 100.0 : NORMAL_V + ACCENT_V * accent * (v - 100.0) / 27.0;
}

// ---- Sample sets - notes §3 -------------------------------------------------------------------------------------

static uint32_t worker_sig(void * ctx, int v) {
    return sset_row_sig(&((tX8Engine *)ctx)->cin[v]);
}

static int worker_render(void * ctx, int v, int alt, int velocity, float * out, int max, uint32_t * sigOut) {
    tX8Engine * e  = ctx;
    tX8Shadow * sh = e->shadow;
    uint32_t    set, sig;
    double      row[SSET_ROW];

    if (!sset_row_read(&e->cin[v], &set, &sig, row)) {
        *sigOut = 0u;
        return 0;
    }

    if (sh->sig[v] != sig) {
        if (set & CIN_KNOBS) {
            tr808c_knobs(&sh->c, v, row[0], row[1], row[2]);
        }

        if (set & CIN_DECAY) {   // notes §6
            tr808c_decay(&sh->c, v, row[ROW_DECAY]);
        }

        if (set & CIN_PARTS) {
            apply_parts(&sh->c, v, &row[ROW_PARTS]);
        }
        sh->sig[v] = sig;
    }
    bool a = (alt != 0) && (v >= 2) && (v <= 6);
    int  n = 0;

    sh->vari[v] = (tX8Vari){
        (set & CIN_TUNE) ? row[ROW_TUNE] : 1.0, 0.0, 0.0f, 0.0f
    };
    tr808c_hit(&sh->c, v, gate_volts(velocity, (set & CIN_ACCENT) ? row[3] : 0.5), a);

    while ((n < max) && tr808c_awake(&sh->c, v, a)) {
        tr808c_frame(&sh->c);
        out[n++] = vari_sample(&sh->c, &sh->vari[v], v);
    }
    *sigOut     = sig;
    return n;
}

static void sets_free(tX8Engine * e) {
    sset_free(e->sets);   // its worker first
    e->sets   = NULL;
    free(e->shadow);
    e->shadow = NULL;
}

static bool sets_make(tX8Engine * e) {
    e->shadow = calloc(1, sizeof(tX8Shadow));

    if (e->shadow == NULL) {
        return false;
    }
    tr808c_init(&e->shadow->c, e->rate);
    e->sets   = sset_create(X8_VOICES, SET_VARIANTS, SET_SECONDS * (int)e->rate, SET_BUDGET, worker_sig, worker_render, e);

    if (ALIKE_SETS_ONLY && (e->sets != NULL)) {
        sset_nearest(e->sets, true);
        sset_enable(e->sets, true);

        for (int v = 0; v < X8_VOICES; v++) {
            sset_ask(e->sets, v, 0, ASK_FIRST);
        }
    }
    return e->sets != NULL;
}

static int sound_of(int voice, bool alternate) {   // the claves and maracas sound beside the rim shot and clap
    return (alternate && ((voice == 5) || (voice == 6))) ? 1 : 0;
}

static bool sampled_hit(tX8Engine * e, int voice, bool alternate, uint8_t velocity) {
    if ((e->sets == NULL) || !sset_enabled(e->sets)) {
        return false;
    }

    if (!ALIKE_SETS_ONLY && (voice == CLOSED_HAT) && tr808c_awake(e->circuit, OPEN_HAT, false)) {
        return false;   // the circuit's open hat rings: its own closed hat chokes it
    }

    if (!sset_sound_start(e->sets, &e->sound[voice][sound_of(voice, alternate)], voice, alternate ? 1 : 0, velocity,
                          e->cin[voice].sig, e->retrigFade)) {
        return false;
    }
    e->playing |= (uint16_t)(1u << voice);
    return true;
}

static float plays(tX8Engine * e, int v) {
    bool  more = false;
    float out  = sset_sound_step(e->sets, &e->sound[v][0], &more) + sset_sound_step(e->sets, &e->sound[v][1], &more);

    if (!more) {
        e->playing &= (uint16_t) ~(1u << v);
    }
    return out;
}

// ---- Set-up -----------------------------------------------------------------------------------------------------

static void apply_knobs(tX8Engine * e, int v) {
    sset_row_put(&e->cin[v], 0, e->knob[v], 3, CIN_KNOBS);
    tr808c_knobs(e->circuit, v, e->knob[v][0], e->knob[v][1], e->knob[v][2]);
}

static bool start(tX8Engine * e, double hostRate) {           // notes §1
    e->hostRate   = hostRate;
    e->glide      = (int)(FX_VOICE_DRIVE_GLIDE_S * hostRate); // notes §4
    e->over       = (hostRate < 80000.0) ? 2 : 1;
    e->rate       = hostRate * e->over;
    e->retrigFade = (float)pow(1e-3, 1.0 / (0.005 * e->rate)); // a cut hit: -60 dB in 5 ms
    e->chokeFade  = (float)pow(1e-3, 1.0 / (0.150 * e->rate)); // the closed hat on the open: -60 dB in 150 ms
    tr808c_init(e->circuit, e->rate);
    memcpy(e->rest, e->circuit, sizeof(tTr808Circuit));        // notes §8
    tr808c_settle(e->rest);

    for (int v = 0; v < X8_VOICES; v++) {
        hb_reset(&e->hb[v]);
        fx_voice_drive_init(&e->drive[v], e->rate);   // notes §7
        fx_voice_drive_set_ceiling(&e->drive[v], CEILING);
        fx_voice_drive_set_antialias(&e->drive[v], !e->plain);
        fx_voice_drive_set(&e->drive[v], e->gain[v]);
        fx_voice_drive_reset(&e->drive[v]);
        apply_knobs(e, v);
        tr808c_decay(e->circuit, v, e->decay[v]);
        e->vari[v] = (tX8Vari){
            e->vari[v].ratio, 0.0, 0.0f, 0.0f
        };

        if (x8_part_count(v) > 0) {
            apply_parts(e->circuit, v, e->part[v]);
        }
    }

    memset(e->sound, 0, sizeof(e->sound));
    e->playing    = 0;
    e->eventCount = 0;
    return sets_make(e);
}

bool x8_init(tX8Engine * e, double hostRate) {
    memset(e, 0, sizeof(*e));
    e->circuit = calloc(1, sizeof(tTr808Circuit));
    e->spare   = calloc(1, sizeof(tTr808Circuit));
    e->rest    = calloc(1, sizeof(tTr808Circuit));

    if ((e->circuit == NULL) || (e->spare == NULL) || (e->rest == NULL)) {
        x8_free(e);
        return false;
    }
    tTr808Circuit * board = malloc(sizeof(tTr808Circuit));   // the board's parts, as the circuit starts

    if (board == NULL) {
        return false;
    }
    tr808c_init(board, 96000.0);

    for (int v = 0; v < X8_VOICES; v++) {
        e->knob[v][0] = e->knob[v][1] = e->knob[v][2] = 0.5;
        fx_ramp_at(&e->gainL[v], 1.0f);
        fx_ramp_at(&e->gainR[v], 1.0f);
        e->gain[v]    = 128;
        e->vari[v]    = (tX8Vari){
            1.0, 0.0, 0.0f, 0.0f
        };
        e->decay[v]   = 1.0;

        for (int i = 0; i < x8_part_count(v); i++) {
            e->part[v][i] = (v == 1) ? board->sdPart[i] : 1.0;
        }
    }

    free(board);

    e->accent = 0.5;
    x8_accent(e, 0.5);
    return start(e, hostRate);
}

bool x8_set_rate(tX8Engine * e, double hostRate) {   // not on the audio thread
    bool on = (e->sets != NULL) && sset_enabled(e->sets);

    if (hostRate == e->hostRate) {
        return true;
    }
    sets_free(e);

    if (!start(e, hostRate)) {
        return false;
    }
    sset_enable(e->sets, on);
    return true;
}

void x8_free(tX8Engine * e) {
    sets_free(e);
    free(e->circuit);
    free(e->spare);
    free(e->rest);
    e->circuit = e->spare = e->rest = NULL;
}

uint32_t x8_latency(const tX8Engine * e) {
    return (e->over == 2) ? HALFBAND_LATENCY : 0u;
}

void x8_knobs(tX8Engine * e, int voice, double a, double b, double c) {
    if ((voice < 0) || (voice >= X8_VOICES) || ((e->knob[voice][0] == a) && (e->knob[voice][1] == b) && (e->knob[voice][2] == c))) {
        return;
    }
    e->knob[voice][0] = a;
    e->knob[voice][1] = b;
    e->knob[voice][2] = c;
    apply_knobs(e, voice);
}

void x8_mix(tX8Engine * e, int voice, double gain, double pan, bool own) {   // notes §4
    fx_ramp_to(&e->gainL[voice], (float)(gain * fmin(1.0, 2.0 * (1.0 - pan))), e->glide);
    fx_ramp_to(&e->gainR[voice], (float)(gain * fmin(1.0, 2.0 * pan)), e->glide);
    e->own = own ? (uint16_t)(e->own | (1u << voice)) : (uint16_t)(e->own & ~(1u << voice));
}

void x8_accent(tX8Engine * e, double accent) {
    if ((accent == e->accent) && (e->cin[0].sig != 0)) {
        return;
    }
    e->accent = accent;

    for (int v = 0; v < X8_VOICES; v++) {
        sset_row_put(&e->cin[v], 3, &accent, 1, CIN_ACCENT);
    }
}

void x8_gain(tX8Engine * e, int voice, int gain) {   // notes §7: after the sets, so not in the settings row
    if ((voice < 0) || (voice >= X8_VOICES) || (gain == e->gain[voice])) {
        return;
    }
    e->gain[voice] = gain;
    fx_voice_drive_set(&e->drive[voice], gain);
}

void x8_antialias(tX8Engine * e, bool on) {   // notes §7
    if (on == !e->plain) {
        return;
    }
    e->plain = !on;

    for (int v = 0; v < X8_VOICES; v++) {
        fx_voice_drive_set_antialias(&e->drive[v], on);
    }
}

void x8_sample_sets(tX8Engine * e, bool on) {
    sset_enable(e->sets, on || ALIKE_SETS_ONLY);
}

void x8_tune(tX8Engine * e, int voice, double ratio) {   // notes §6
    if ((voice < 0) || (voice >= X8_VOICES) || (ratio == e->vari[voice].ratio)) {
        return;
    }
    e->vari[voice].ratio = ratio;
    sset_row_put(&e->cin[voice], ROW_TUNE, &ratio, 1, CIN_TUNE);
}

void x8_decay(tX8Engine * e, int voice, double factor) {
    if ((voice < 0) || (voice >= X8_VOICES) || (factor == e->decay[voice])) {
        return;
    }
    e->decay[voice] = factor;
    tr808c_decay(e->circuit, voice, factor);
    sset_row_put(&e->cin[voice], ROW_DECAY, &factor, 1, CIN_DECAY);
}

void x8_parts(tX8Engine * e, int voice, const double * values) {
    int n = x8_part_count(voice);

    if ((n == 0) || (memcmp(values, e->part[voice], (size_t)n * sizeof(double)) == 0)) {
        return;
    }
    memcpy(e->part[voice], values, (size_t)n * sizeof(double));
    apply_parts(e->circuit, voice, values);
    sset_row_put(&e->cin[voice], ROW_PARTS, values, n, CIN_PARTS);
}

void x8_note(tX8Engine * e, uint8_t key, uint8_t velocity, uint32_t offset) {   // kept in time order: the host's and the sequencer's meet here
    if ((velocity != 0) && (e->eventCount < X8_EVENTS)) {   // a note off does nothing: every voice runs its own course
        int at = e->eventCount++;

        while ((at > 0) && (e->event[at - 1].offset > offset)) {
            e->event[at] = e->event[at - 1];
            at--;
        }
        e->event[at].offset   = offset;
        e->event[at].key      = key;
        e->event[at].velocity = velocity;
    }
}

static bool rings(tX8Engine * e, int v) {
    return (e->playing & (1u << v)) || (!ALIKE_SETS_ONLY && tr808c_sounding(e->circuit, v));
}

// ---- Rendering --------------------------------------------------------------------------------------------------

static void play(tX8Engine * e, uint8_t key, uint8_t velocity) {
    bool alternate;
    int  voice = x8_key_voice(key, &alternate);

    if (voice < 0) {
        return;
    }

    if (voice == CLOSED_HAT) {   // it chokes an open hat played from a set
        sset_sound_fade(&e->sound[OPEN_HAT][0], e->chokeFade);
    }

    if (!sampled_hit(e, voice, alternate, velocity) && !ALIKE_SETS_ONLY) {
        tr808c_hit(e->circuit, voice, gate_volts(velocity, e->accent), alternate);
    }
}

static void one_sample(tX8Engine * e, float out[X8_VOICES]) {
    if (!ALIKE_SETS_ONLY) {
        tr808c_frame(e->circuit);
    }

    for (int v = 0; v < X8_VOICES; v++) {
        if (e->done & (1u << v)) {
            out[v] = 0.0f;
            continue;
        }
        out[v] = (ALIKE_SETS_ONLY ? 0.0f : vari_sample(e->circuit, &e->vari[v], v)) + ((e->playing & (1u << v)) ? plays(e, v) : 0.0f);
        fx_voice_drive_process(&e->drive[v], &out[v], 1);   // notes §7: live and set alike, at the circuits' rate
    }
}

void x8_render(tX8Engine * e, float * left, float * right, float *const * own, float *const * meter, uint32_t frames) {
    int next = 0;

    sset_block(e->sets, true);   // a hit taken from a set lies inside a block

    for (uint32_t i = 0; i < frames; i++) {
        float a[X8_VOICES], b[X8_VOICES], l = 0.0f, r = 0.0f;

        while ((next < e->eventCount) && (e->event[next].offset <= i)) {
            play(e, e->event[next].key, e->event[next].velocity);
            next++;
        }
        one_sample(e, a);

        if (e->over == 2) {
            one_sample(e, b);
        }

        for (int v = 0; v < X8_VOICES; v++) {
            float x = (e->done & (1u << v)) ? 0.0f : ((e->over == 2) ? hb_decimate(&e->hb[v], a[v], b[v]) : a[v]);
            float xl, xr;

            if (e->tail && !rings(e, v)) {   // notes §8
                e->done |= (uint16_t)(1u << v);
            }

            if (x == 0.0f) {   // notes §4: a silent voice takes its level at once
                fx_ramp_at(&e->gainL[v], e->gainL[v].target);
                fx_ramp_at(&e->gainR[v], e->gainR[v].target);
            }
            xl = x * fx_ramp(&e->gainL[v]);
            xr = x * fx_ramp(&e->gainR[v]);

            if (meter != NULL) {   // notes §5
                meter[2 * v][i]     = xl;
                meter[2 * v + 1][i] = xr;
            }

            if ((e->own & (1u << v)) && (own[2 * v] != NULL) && (own[2 * v + 1] != NULL)) {
                own[2 * v][i]     = xl;
                own[2 * v + 1][i] = xr;
            } else {
                l += xl;
                r += xr;

                if ((own[2 * v] != NULL) && (own[2 * v + 1] != NULL)) {
                    own[2 * v][i] = own[2 * v + 1][i] = 0.0f;
                }
            }
        }

        left[i]  = l;
        right[i] = r;
    }

    while (next < e->eventCount) {   // an offset past the block
        play(e, e->event[next].key, e->event[next].velocity);
        next++;
    }
    e->eventCount = 0;
    sset_block(e->sets, false);
}

// ---- A change of kit - notes §8 ---------------------------------------------------------------------------------

bool x8_ringing(tX8Engine * e) {
    for (int v = 0; v < X8_VOICES; v++) {
        if (!(e->done & (1u << v)) && rings(e, v)) {
            return true;
        }
    }

    return false;
}

void x8_hand_over(tX8Engine * e, tX8Engine * tail) {   // the audio thread; the last tail over
    *tail            = *e;
    tail->eventCount = 0;
    tail->tail       = true;

    for (int v = 0; v < X8_VOICES; v++) {   // a silent voice is let go of at once
        tail->done |= rings(e, v) ? 0u : (uint16_t)(1u << v);
    }

    e->circuit       = e->spare;
    e->spare         = tail->circuit;
    memcpy(e->circuit, e->rest, sizeof(tTr808Circuit));

    for (int v = 0; v < X8_VOICES; v++) {   // its settings, already in the sets' rows
        tr808c_knobs(e->circuit, v, e->knob[v][0], e->knob[v][1], e->knob[v][2]);
        tr808c_decay(e->circuit, v, e->decay[v]);
        e->vari[v] = (tX8Vari){
            e->vari[v].ratio, 0.0, 0.0f, 0.0f
        };

        if (x8_part_count(v) > 0) {
            apply_parts(e->circuit, v, e->part[v]);
        }
        hb_reset(&e->hb[v]);
        fx_voice_drive_reset(&e->drive[v]);

        for (int k = 0; k < 2; k++) {   // the tail has the hits; the render played last stays, so the next differs
            memset(e->sound[v][k].play, 0, sizeof(e->sound[v][k].play));
        }
    }

    e->playing = 0;
}

void x8_tail_end(tX8Engine * tail) {
    for (int v = 0; v < X8_VOICES; v++) {
        sset_sound_cut(tail->sets, &tail->sound[v][0]);
        sset_sound_cut(tail->sets, &tail->sound[v][1]);
    }

    tail->playing = 0;
}
