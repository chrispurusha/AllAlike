/*
 * PpgAlike - the control program: envelopes, LFO, modulation and pitch, in its own integers.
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
// Notes: Docs/code-notes/wvControl.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "wvControl.h"

#define WAIT_TABLE      (0xA6FA)    // the ROM's own tables, by envelope time / 4 or by step
#define STEP_TABLE      (0xA71A)
#define SLOPE_TABLE     (0xA73A)
#define START_SLOPES    (0x8F80)
#define SEMITONES       (0x9A8A)
#define FRACTIONS       (0x9A96)
#define DETUNES         (0x9AB6)
#define KEY_WAVES       (0xD57D)
#define BEND_CENTRE     (384)

static uint8_t hi(unsigned a, unsigned b) {   // the 6809's MUL, its high byte
    return (uint8_t)((a * b) >> 8);
}

static uint8_t sat(unsigned a) {
    return (uint8_t)((a > 255) ? 255 : a);
}

static uint8_t clamp(int a) {
    return (uint8_t)((a < 0) ? 0 : (a > 255) ? 255 : a);
}

static int bend_value(const tWvControl * c) {   // BI's interval, 1/32 semitone, BEND_CENTRE at rest
    int b = c->bend >> 6;

    switch (c->set[eWvBi] & 3) {
        case 0:  return (b >> 1) + 320;

        case 1:  return b + 256;

        case 2:  return b + (b >> 1) + (b >> 2) + 160;

        default: return b * 3;
    }
}

static int key_above(int note, int from) {   // never below 1
    return (note < from) ? 1 : note - from;
}

// ---- Envelopes - notes §2 --------------------------------------------------------------------------------------

static uint8_t step_of(const tWvControl * c, unsigned distance, int index) {
    uint8_t s = hi(distance, c->rom->m[STEP_TABLE + (index & 31)]);

    return s ? s : 1;
}

static uint8_t slope_of(const tWvControl * c, int index) {
    return c->rom->m[SLOPE_TABLE + (index & 15)];
}

static void release(const tWvControl * c, tWvEnv * e, unsigned sustain, unsigned time) {
    int     i = c->pedal ? 25 : (int)(time >> 2);
    uint8_t s;

    e->slope = slope_of(c, i);

    if (e->slope == 3) {
        e->slope = 1;
    }
    s        = step_of(c, (sustain > e->level) ? sustain : e->level, i);
    e->count = c->rom->m[WAIT_TABLE + (i & 31)];
    e->level = ((e->level < s) || (((e->level - s) >> 2) == 0)) ? 0 : (uint8_t)(e->level - s);
}

static void envelope(const tWvControl * c, tWvEnv * e, bool held, const uint8_t * adsr) {
    unsigned attack = adsr[0], sustain = adsr[2] * 2u;

    if ((attack <= 96) && !held && !(e->state & 4)) {   // above 96 it is an attack and release only
        e->state = 4;
        e->count = 0;
    }
    e->was    = e->level;
    e->before = e->slope;

    if (e->state == 1) {
        if (attack >= 8) {
            int     i = (int)(attack >> 3);
            uint8_t s = step_of(c, 255u - e->level, i);

            e->slope = slope_of(c, i);
            e->count = c->rom->m[WAIT_TABLE + i];

            if (e->level + s <= 255) {
                e->level = (uint8_t)(e->level + s);
                return;
            }

            if (attack <= 96) {
                e->state = 2;
                e->level = 255;
                return;
            }
            e->state = 4;
            release(c, e, sustain, adsr[3]);
            return;
        }
        e->state = 2;
    }

    if (e->state == 2) {
        int     i = adsr[1] >> 2;
        uint8_t s = step_of(c, hi((uint8_t)(e->level - sustain), 255u - sustain), i);

        e->slope = slope_of(c, i);
        e->count = c->rom->m[WAIT_TABLE + i];

        if ((e->level >= s) && (e->level - s >= (int)sustain)) {
            e->level = (uint8_t)(e->level - s);
            return;
        }
        e->state = 3;
    }

    if (e->state == 3) {
        e->level = (uint8_t)sustain;
        return;
    }
    release(c, e, sustain, adsr[3]);
}

static void wave_envelope(const tWvControl * c, tWvVoiceCtl * v, const uint8_t * adsr) {
    unsigned sustain = adsr[2] * 2u, s;

    switch (v->env[0].state) {   // after envelope 1's own step
        case 1:
            v->waveEnv = sat(v->waveEnv + (unsigned)step_of(c, 255, adsr[0] >> 3));
            break;

        case 2:
            s          = step_of(c, 255u - sustain, adsr[1] >> 3);
            v->waveEnv = ((v->waveEnv >= s) && (v->waveEnv - s >= sustain)) ? (uint8_t)(v->waveEnv - s) : (uint8_t)sustain;
            break;

        case 3:
            v->waveEnv = (uint8_t)sustain;
            break;

        default:

            if (!c->pedal) {
                s          = step_of(c, 255, adsr[3] >> 3);
                v->waveEnv = (uint8_t)((v->waveEnv > s) ? v->waveEnv - s : 0);
            }
            break;
    }
}

static void envelope3(const tWvControl * c, tWvVoiceCtl * v) {
    unsigned rate = (c->set[v->env3Decay ? eWvEnv3Decay : eWvEnv3Attack] >> 1) & ~3u;

    if (!v->env3Decay) {
        unsigned to = v->env3 + (unsigned)step_of(c, 255, (int)(rate >> 2));

        v->env3Decay = (rate == 0) || (to > 255);
        v->env3      = v->env3Decay ? 255 : (uint8_t)to;
    } else if (rate == 0) {
        v->env3 = 0;
    } else if (rate != 60) {   // the slowest holds for ever
        unsigned s = step_of(c, 255, (int)(rate >> 2));

        v->env3 = (uint8_t)((v->env3 > s) ? v->env3 - s : 0);
    }
}

// ---- LFO - notes §4 --------------------------------------------------------------------------------------------

static void lfo(tWvControl * c) {
    unsigned phase, shape, depth;

    c->lfoPhase = (uint16_t)(c->lfoPhase + c->set[eWvLfoRate] + 1);
    phase       = c->lfoPhase & 255;

    switch ((c->set[eWvLfoShape] >> 5) & 3) {
        case 0:
            shape = ((phase >= 128) ? 255 - phase : phase) * 2;
            break;

        case 1:
            shape = phase;
            break;

        case 2:
            shape = 255 - phase;
            break;

        default:
            shape = (phase < 127) ? 253 : 128;
            break;
    }
    c->lfoRaw   = (uint8_t)((shape >> 1) + 96);

    if (c->set[eWvTm]) {
        c->lfoFade = sat((unsigned)((c->pressure < 7) ? 0 : c->pressure - 7) << 4);
    } else {
        c->lfoFade = sat(c->lfoFade + ((128u - c->set[eWvLfoDelay]) >> 3) + 1);
    }
    shape       = (uint8_t)(hi(shape, c->lfoFade) - (c->lfoFade >> 1) + 128);
    depth       = (c->set[eWvModWheel] < 3) ? 0 : c->set[eWvModWheel] - 3u;
    c->lfo      = (uint8_t)(hi(shape, depth * 2) - depth + 128);
}

// ---- What a voice is given - notes §3 --------------------------------------------------------------------------

static uint8_t key_loudness(uint8_t level, int code, int note) {   // KL, 4 leaves it
    unsigned a;

    if (code == 4) {
        return level;
    }
    level >>= 2;
    a       = (code > 4) ? (uint8_t)(key_above(69 - note, 0) * (code - 4)) : (uint8_t)(key_above(note, 8) * (4 - code));
    a       = 255u - hi(a, (code > 4) ? 0xB7 : 0x87);
    return (uint8_t)(hi(level, a) << 2);
}

static void loudness(const tWvControl * c, tWvVoiceCtl * v) {
    uint8_t a = v->env[1].level;

    if ((a == 0) || (c->set[eWvEnv2Loud] == 0)) {
        v->loudness = 0;
        return;
    }
    a           = hi(a, c->set[eWvEnv2Loud] * 2u);
    a           = hi(a, (uint8_t)(v->accent << 1));

    if (c->set[eWvMl]) {
        a = hi(a, c->lfoRaw);
    }

    if (c->set[eWvTl]) {
        a = hi(a, sat((c->pressure + 8u) * 4));
    }
    a           = key_loudness(a, c->set[eWvKl], v->note);

    if (c->set[eWvVl]) {
        a = hi(a, sat(v->captured * 8u + 48));
    }
    v->loudness = hi(a, 255);
}

static void cutoff(const tWvControl * c, tWvVoiceCtl * v) {
    int     bender = c->set[eWvBd];
    uint8_t a      = sat(c->set[eWvCutoff] * 2u + hi(v->env[0].level, c->set[eWvEnv1Vcf] * 2u));

    if (c->set[eWvKf] > 0) {
        a = sat(a + ((36u * c->set[eWvKf] * (unsigned)key_above(v->note, 8)) >> 6));
    }

    if (c->set[eWvMf]) {
        a = clamp(a + c->lfo - 128);
    }

    if (c->set[eWvTf]) {
        a = sat(a + c->pressure * 2u);
    }

    if (c->set[eWvVf]) {
        a = sat(a + v->captured * 2u);
    }

    if ((bender == 2) || (bender == 5) || (bender == 7)) {
        a = clamp(a + (bend_value(c) >> 2) - 96);
    }
    v->cutoff = 255 - a;
}

static void waves(const tWvControl * c, tWvVoiceCtl * v) {   // eight bits that wrap, as the instrument's do
    int     bender = c->set[eWvBd];
    uint8_t a      = (uint8_t)(hi(v->waveEnv >> 1, c->set[eWvEnv1Waves] * 2u) + c->set[eWvWavesOsc]);
    uint8_t s;

    a = (uint8_t)(a - hi((uint8_t)(key_above(v->note, 8) * 4), c->rom->m[KEY_WAVES + c->set[eWvKw]]));
    a = a >> 1;

    if (c->set[eWvMw]) {
        a = (uint8_t)(a + c->lfo);
    }

    if (c->set[eWvTw] && (c->pressure > 7)) {
        a = (uint8_t)(a + (c->pressure - 7) * 2);
    }

    if (c->set[eWvUw]) {
        a = (uint8_t)(a + 64);
    }

    if ((bender == 3) || (bender == 6) || (bender == 7)) {
        a = (uint8_t)(a + (bend_value(c) >> 3) - 48);
    }

    switch (c->set[eWvSw]) {
        case 0:
            s = (uint8_t)(a + (c->set[eWvWavesSub] >> 1));
            break;

        case 1:
            s = c->set[eWvWavesSub] >> 1;
            break;

        default:   // 3 is the sub off, by its pitch
            s = (uint8_t)((hi(c->set[eWvEnv3Amount], v->env3) + c->set[eWvWavesSub]) >> 1);
            break;
    }
    v->wave    = a & 127;
    v->subWave = s & 127;
}

static uint16_t increment(const tWvControl * c, const tWvVoiceCtl * v, int pitch, bool bent) {   // notes §3: pitch in 1/32 semitone
    const uint8_t * m = c->rom->m;
    int             note, octave;
    uint32_t        inc;
    unsigned        f;

    pitch += c->tune + (c->tune >> 2) + (bent ? bend_value(c) : BEND_CENTRE);
    note   = (pitch >> 5) + v->note + v->semitones;
    note   = (note < 1) ? 1 : (note > 192) ? 192 : note;
    octave = ((note + (note >= 73)) * 21) >> 8;
    inc    = 256u + m[SEMITONES + note - 12 * octave - 1];
    inc    = (octave >= 2) ? inc << (octave - 2) : inc >> (2 - octave);
    f      = m[FRACTIONS + (pitch & 31)];
    inc    = (uint16_t)inc;
    return (uint16_t)((inc + ((((inc & 255) * f >> 8) + (inc >> 8) * f) >> 4)) & 0x7FFF);   // fifteen bits: past the top it comes back low. notes §3
}

static void pitch(const tWvControl * c, tWvVoiceCtl * v) {
    const uint8_t * m    = c->rom->m;
    int             osc = -484, sub = -484, bender = c->set[eWvBd], amount = c->set[eWvEnv3Amount] - 64;
    int             bent = (bender == 1) || (bender == 5) || (bender == 6);
    int             env  = hi((unsigned)((amount < 0) ? -amount : amount), v->env3);

    env       = (amount < 0) ? -env : env;
    osc      += (c->set[eWvMo] ? (c->lfo >> 1) - 64 : 0) + (c->set[eWvEo] ? env : 0);
    sub      += (c->set[eWvMs] ? (c->lfo >> 1) - 64 : 0) + (c->set[eWvEs] ? env : 0);

    v->inc    = increment(c, v, osc, bent);
    sub      += (m[DETUNES + 2 * c->set[eWvDetune]] << 8) + m[DETUNES + 2 * c->set[eWvDetune] + 1];
    v->subInc = (c->set[eWvSw] == 3) ? 0 : increment(c, v, sub, bent || (bender == 4));
}

// ---- The program's order - notes §1 ----------------------------------------------------------------------------

void wv_control_init(tWvControl * c, const tWvRom * rom) {
    memset(c, 0, sizeof(*c));
    c->rom  = rom;
    c->bend = 8192;
    c->tune = 40;
    wv_control_rest(c);
}

void wv_control_rest(tWvControl * c) {
    memset(c->v, 0, sizeof(c->v));

    for (int i = 0; i < WV_VOICES; i++) {
        c->v[i].env[0].state = c->v[i].env[1].state = 4;
        c->v[i].cutoff       = 255;
        c->v[i].semitones    = 24;
        c->v[i].used         = true;   // an instrument that has been played: its turns are the slower ones. notes §1
        c->v[i].age          = 63;
    }
}

void wv_control_tick(tWvControl * c) {
    for (int i = 0; i < WV_VOICES; i++) {
        for (int e = 0; e < 2; e++) {
            c->v[i].env[e].count = (uint8_t)(c->v[i].env[e].count ? c->v[i].env[e].count - 1 : 0);
        }
    }

    if ((++c->ticks & 7) == 0) {
        lfo(c);
    }
}

void wv_control_pass(tWvControl * c, int n) {
    tWvVoiceCtl * v = &c->v[n];

    if (v->env[0].count == 0) {
        envelope(c, &v->env[0], v->held, &c->set[eWvAttack1]);
        wave_envelope(c, v, &c->set[eWvAttack1]);
    }
    envelope3(c, v);

    if (v->env[1].count == 0) {
        envelope(c, &v->env[1], v->held, &c->set[eWvAttack2]);
    }

    if (v->fresh) {
        v->fresh   = false;
        c->lfoFade = 0;
    }
    pitch(c, v);

    if ((v->touch > 0) && (--v->touch == 0)) {
        v->captured = v->midi;
    }
    loudness(c, v);
    cutoff(c, v);
    waves(c, v);
    v->emphasis  = (uint8_t)(c->set[eWvEmphasis] * 2);
    v->smoothing = (uint8_t)((v->env[0].slope & 3) | ((v->env[1].slope & 3) << 2));
    v->taking    = (uint8_t)((v->env[0].before & 3) | ((v->env[1].before & 3) << 2));
}

// ---- Notes - notes §5 ------------------------------------------------------------------------------------------

int wv_control_pick(const tWvControl * c, uint32_t allowed) {   // of the released ones the first played, else the first played
    int best = -1, score = -1;

    for (int i = 0; i < WV_VOICES; i++) {
        int s = c->v[i].age + (c->v[i].held ? 0 : 64);

        if ((allowed & (1u << i)) && (s > score)) {
            best  = i;
            score = s;
        }
    }

    return best;
}

static void start(const tWvControl * c, tWvEnv * e, uint8_t attack) {
    e->state = 1;
    e->count = 0;
    e->slope = (attack <= 31) ? c->rom->m[START_SLOPES + (attack >> 3)] : 0;
    e->level = (attack <= 31) ? 255 : e->level >> 1;
}

void wv_control_note_on(tWvControl * c, int n, int midi, int velocity, int semitones) {
    tWvVoiceCtl * v = &c->v[n];

    for (int i = 0; i < WV_VOICES; i++) {
        c->v[i].age = (uint8_t)((c->v[i].age < 63) ? c->v[i].age + 1 : 63);
    }

    v->age       = 0;
    v->used      = true;
    v->held      = v->fresh = true;
    v->note      = (uint8_t)((midi < 27) ? 0 : midi - 27);
    v->semitones = semitones + ((midi < 27) ? midi - 27 : 0);
    v->accent    = (uint8_t)((velocity + 160 > 255) ? 253 : velocity + 160);
    v->midi      = (uint8_t)((velocity * 32) / 127);   // notes §6: ours
    v->touch     = 2;
    v->captured  = 0;
    v->env3Decay = false;

    if (c->set[eWvEnv3Attack] < 8) {
        v->env3 = 255;
    }
    start(c, &v->env[0], c->set[eWvAttack1]);
    start(c, &v->env[1], c->set[eWvAttack2]);
    v->waveEnv   = (c->set[eWvAttack1] < 16) ? 255 : 0;
}

void wv_control_note_off(tWvControl * c, int n) {
    c->v[n].held = false;
}

double wv_control_turn(const tWvControl * c, int n) {
    return !c->v[n].used ? 0.00363 : c->v[n].held ? 0.00411 : 0.00469;
}

double wv_control_seconds(const tWvRom * rom, int stage, int value) {
    int    i     = (stage == 0) ? value >> 3 : value >> 2;
    double wait = rom->m[WAIT_TABLE + (i & 31)] / WV_TICK_HZ, step = ceil(fmax(wait, 1e-9) / WV_PASS) * WV_PASS, t = 0.0;
    int    level = (stage == 0) ? 0 : 255;

    if (stage == 2) {
        int s = (255 * rom->m[STEP_TABLE + (value >> 3)]) >> 8;

        return (value < 8) ? 0.0 : ceil(255.0 / ((s < 1) ? 1 : s)) * WV_PASS;
    }

    if ((stage == 0) && (value < 32)) {
        return 0.0;
    }

    while ((stage == 0) ? (level < 255) : (level >= 4)) {
        int distance = (stage == 0) ? 255 - level : level;
        int s        = (distance * rom->m[STEP_TABLE + (i & 31)]) >> 8;

        s      = (s < 1) ? 1 : s;
        level += (stage == 0) ? s : -s;
        t     += step;
    }
    return t;
}
