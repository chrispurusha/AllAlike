/*
 * WavAlike - the engine: voices, their modulation, two sounds and the effects.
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
// Notes: Docs/code-notes/waEngine.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "halfband.h"
#include "waEffects.h"
#include "waEngine.h"
#include "waFilter.h"
#include "waOsc.h"

#define POOL           (WA_VOICES + 6)        // the rest fade out what was stolen
#define STEP           (16)                   // frames between two control steps
#define OVER_MOST      (2)
#define FAST_ENOUGH    (80000.0)              // hertz: no need to go over it
#define STEAL          (0.002)                // seconds
#define QUIET          (1.0e-5f)
#define ASLEEP         (3.0)                  // seconds of quiet, longer than the longest delay
#define MIDDLE         (69.0)                 // A, 440 Hz
#define MORPH_FROM     (36.0)                 // the keyboard's morphs grow from here
#define MORPH_KEYS     (48.0)
#define CUT_GLIDE      (0.020)
#define PAN_GLIDE      (0.016)
#define STEP_GLIDE     (0.0008)               // of a square or a saw: no click
#define CUT_RANGE      (128.0f)               // semitones of a full envelope or LFO
#define PITCH_RANGE    (24.0f)
#define REFERENCE      (43402.6)
#define FM_HERTZ       (4.0 * REFERENCE)
#define FM_THIN        (35.0)                 // hertz
#define PM_CYCLES      (32.0f)
#define LFO_FROM       (0.5)                  // of a cycle
#define HOLD           (127)                  // a decay that does not fall

typedef enum {
    eOff,
    eHeld,
    eReleased,
    eFading
} tState;

typedef enum {                                // what an LFO or the envelope moves
    eToMod,
    eToShape1,
    eToPitch1,
    eToMix,
    eToShape2,
    eToPitch2,
    eToCut,
    eToRes,
    eToPan,
    eTargets
} tTarget;

typedef struct {
    double phase;
    float  value, random;
} tLfo;

typedef struct {
    float attack, decay, sustain, release;    // one over seconds, but for sustain
} tRampSet;

typedef struct {
    float value;
    int   stage;                              // 0 up, 1 down, 2 released
} tRamp;

typedef struct {                              // a sound's dials with a voice's morphs in them
    tWaOscKind kind1, kind2;
    int        table;
    float      shape1, shape2, mod, mix, cut, resonance, envelope, level, pan;
    float      tune2;
    tRampSet   amp, filter, env;
    bool       stays;
    float      lfoHertz[2], depth[3];
    float      sampleDecay;
} tDials;

typedef struct {
    tState    state;
    int       slot, key, note, velocity;
    uint32_t  age;
    double    pitch, target, morphKey;
    double    seconds;
    tDials    dials;
    tWaOsc    osc1, osc2;
    bool      sampled;
    tWaKey    sample;
    float     sampleLevel;
    tWaFilter filter;
    tRamp     amp, cut, env;
    tLfo      lfo[2];
    float     cutNow, leak[2], before[2];
    float     gain[2], mix[2], depth;         // as they were at the end of the last step
    bool      fresh;
} tVoice;

typedef struct {
    double           pitch;                   // where the last note's glide is
    bool             started;
    const tWaTable * table;
    const tWaInst *  inst;
    tLfo             lfo[2];
    double           lastKey;
    int              lastVelocity;
    tWaStrip         strip;
    tHalfband        half[2];
    bool             halfRan;
} tSlot;

typedef struct {
    uint8_t note, velocity;
} tKey;

struct tWaEngine {
    tWaProgram program;
    double     rate;
    bool       clean;
    tSlot      slot[WA_ENGINE_SLOTS];
    tVoice     voice[POOL];
    tWaDesk    desk;
    tKey       keys[128];                     // held, in the order they came
    int        held;
    bool       letGo[128];                    // up, but the pedal holds it
    bool       pedal;
    int        most, wheel, pressure;
    double     bend, vibrato;
    uint32_t   ages, seed;
    uint32_t   quiet;
};

// ---- The dials' laws - notes §1 --------------------------------------------------------------------------------

double wa_attack_seconds(double step) {
    double x = step / 127.0;

    return exp(-7.4735 + (x * (21.9625 + (x * (-17.3522 + (x * 6.7934))))));
}

double wa_decay_seconds(double step) {
    double x = step / 127.0;

    return exp(-6.8402 + (x * (16.9705 + (x * (-11.4592 + (x * 4.0311))))));
}

double wa_lfo_hertz(double step) {
    return 523.25 * exp2((step - 127.0) / 9.0);
}

static double glide_rate(double step) {       // semitones a second
    double x = step / 127.0;

    return exp(6.734 + (x * (-6.4726 + (x * (-14.8087 + (x * (43.376 + (x * (-33.4745 + (x * 5.6605))))))))));
}

static double touch(int velocity) {           // 0 to 1
    double x = velocity / 127.0;

    return x * (0.2 + (0.43 * x) + (0.37 * pow(x, 15.0)));
}

static double morphed(const tWaEngine * e, const tVoice * v, tWaValue which) {
    const tWaSound * s    = &e->program.sound[v->slot];
    const int8_t *   m    = s->morph[which];
    double           at   = s->value[which];
    double           keys = v->morphKey + (12 * (s->value[eWaOctave] - 2)) - MORPH_FROM;

    at += m[eWaWheel] * (e->wheel / 127.0);
    at += m[eWaVelocity] * touch(v->velocity);
    at += m[eWaKeyboard] * (keys / MORPH_KEYS);
    return fmax(at, 0.0);
}

static double dial(const tWaEngine * e, const tVoice * v, tWaValue which) {
    return fmin(morphed(e, v, which), 127.0);
}

static float part(const tWaEngine * e, const tVoice * v, tWaValue which) {
    return (float)(dial(e, v, which) / 127.0);
}

static float cubed(float x) {
    return x * x * x;
}

static tRampSet ramp_dials(const tWaEngine * e, const tVoice * v, tWaValue attack) {
    return (tRampSet){
        (float)(1.0 / wa_attack_seconds(dial(e, v, attack))), (float)(1.0 / wa_decay_seconds(dial(e, v, attack + 1))),
        cubed(part(e, v, attack + 2)), (float)(1.0 / wa_decay_seconds(dial(e, v, attack + 3)))
    };
}

static tWaOscKind kind_of(const tWaSound * s, int osc) {
    static const tWaOscKind kOther[] = {eWaNoiseLow, eWaNoiseBand, eWaNoiseMetal, eWaSineOdd, eWaSineAll, eWaSineSync, eWaPulseFixed};
    bool                    sync     = (osc == 0) && (s->value[eWaOsc1Sync] != 0);
    int                     fm = s->value[(osc == 0) ? eWaOsc1Fm : eWaOsc2Fm], other = s->value[eWaOsc1Misc];

    switch (s->value[(osc == 0) ? eWaOsc1Wave : eWaOsc2Wave]) {
        case eWaOscPulse:     return sync ? eWaPulseSync : eWaPulse;

        case eWaOscSaw:       return sync ? eWaSawSync : eWaSaw;

        case eWaOscTriangle:  return sync ? eWaTriangleSync : eWaTriangle;

        case eWaOscFm:        return (fm == 0) ? eWaFm1 : ((fm <= 18) ? eWaFm2 : eWaFm3);

        case eWaOscRead:      return (osc == 0) ? eWaTable : eWaRead;

        default:              return (osc == 0) ? kOther[(other > 6) ? 6 : other] : eWaRead;
    }
}

static void voice_dials(tWaEngine * e, tVoice * v) {
    const tWaSound * s = &e->program.sound[v->slot];
    tDials *         d = &v->dials;
    double           level, sample = dial(e, v, eWaOsc2Decay);

    d->kind1       = kind_of(s, 0);
    d->kind2       = kind_of(s, 1);
    d->shape1      = (float)(dial(e, v, eWaOsc1Shape) / 128.0);
    d->shape2      = (float)(dial(e, v, eWaOsc2Shape) / 128.0);
    d->mod         = (s->value[eWaOscModType] != 0) ? part(e, v, eWaOscModAmount) : 0.0f;
    d->mix         = part(e, v, eWaOscMix);
    d->cut         = (float)dial(e, v, eWaFreq);
    d->resonance   = (float)(dial(e, v, eWaRes) / 128.0);
    d->envelope    = part(e, v, eWaEnvAmount);
    d->tune2       = (float)(dial(e, v, eWaOsc2Semi) - 24.0 + ((dial(e, v, eWaOsc2Fine) - 64.0) / 128.0));
    level          = morphed(e, v, eWaLevel);
    level          = ((level <= 128.0) ? level : (128.0 + (1.6 * (fmin(level, 175.0) - 128.0)))) / 256.0;   // notes §1: only a morph takes it so far
    d->level       = (float)(6.0 * level * level);
    d->amp         = ramp_dials(e, v, eWaAmpAttack);
    d->filter      = ramp_dials(e, v, eWaFilterAttack);
    d->env.attack  = (float)(1.0 / wa_attack_seconds(dial(e, v, eWaModAttack)));
    d->env.decay   = (s->value[eWaModDecay] == HOLD) ? 0.0f : (float)(1.0 / wa_decay_seconds(dial(e, v, eWaModDecay)));
    d->env.release = d->env.decay;
    d->stays       = s->value[eWaModStay] != 0;
    d->env.sustain = d->stays ? 1.0f : 0.0f;
    d->lfoHertz[0] = (float)wa_lfo_hertz(dial(e, v, eWaLfo1Rate));
    d->lfoHertz[1] = (float)wa_lfo_hertz(dial(e, v, eWaLfo2Rate));
    d->depth[0]    = part(e, v, eWaLfo1Amount);
    d->depth[1]    = part(e, v, eWaLfo2Amount);
    d->depth[2]    = (float)fmin(1.0, (dial(e, v, eWaModAmount) - 64.0) / 63.0);
    d->sampleDecay = (sample >= HOLD) ? 0.0f : (float)(0.5 / wa_decay_seconds(sample));
}

// ---- Modulation - notes §2 -------------------------------------------------------------------------------------

static void lfo_start(tLfo * l, double phase, uint32_t * seed) {
    *seed     = (*seed * 1664525u) + 1013904223u;
    l->random = (float)(int32_t)*seed / 2147483648.0f;
    l->phase  = phase;
}

static void lfo_step(tLfo * l, int wave, bool falls, bool single, bool pan, double hertz, double seconds, uint32_t * seed) {
    double p;
    float  y, by;

    l->phase += hertz * seconds;

    if (l->phase >= 1.0) {
        if (single) {
            l->phase = 1.0;
        } else {
            lfo_start(l, l->phase - floor(l->phase), seed);
        }
    }
    p         = l->phase;

    switch (wave) {
        case 0:   y = (float)(1.0 - (4.0 * fabs(p - 0.5)));
            break;

        case 1:   y = (float)(falls ? (1.0 - (2.0 * p)) : ((2.0 * p) - 1.0));
            break;

        case 2:   y = ((p < 0.5) ? 1.0f : -1.0f);
            break;

        default:  y = l->random;
            break;
    }
    by        = (float)((wave == 4) ? (6.4 * hertz) : ((pan && (wave > 0)) ? (1.0 / PAN_GLIDE) : ((wave > 0) ? (1.0 / STEP_GLIDE) : 1.0e9)));
    l->value += (1.0f - expf(-by * (float)seconds)) * (y - l->value);
}

static void ramp_step(tRamp * r, const tRampSet * s, float seconds) {
    if (r->stage == 0) {
        r->value += s->attack * seconds;

        if (r->value >= 1.0f) {
            r->value = 1.0f;
            r->stage = 1;
        }
    } else {
        float to = (r->stage == 1) ? s->sustain : 0.0f;

        r->value = to + ((r->value - to) * expf(-((r->stage == 1) ? s->decay : s->release) * seconds));
    }
}

static bool two_sided(tWaOscKind k) {          // a shape that may go below nothing
    return (k == eWaPulse) || (k == eWaSaw) || (k == eWaTriangle);
}

static float shape_least(tWaOscKind k) {       // an envelope may turn an operator's depth over
    return (two_sided(k) || (k == eWaFm1) || (k == eWaFm2) || (k == eWaFm3)) ? -1.0f : 0.0f;
}

static void lfo_to(const tVoice * v, float to[eTargets], tTarget t, float y, float depth, bool rises, bool single, bool comb) {
    bool  pitch = (t == eToPitch1) || (t == eToPitch2);
    bool  round = pitch ? !rises : ((t == eToPan) || (!single && (((t == eToShape1) && two_sided(v->dials.kind1)) || ((t == eToShape2) && two_sided(v->dials.kind2)))));
    float x     = round ? y : (0.5f * (1.0f + y));

    to[t] += x * (pitch ? (PITCH_RANGE * cubed(depth)) : ((comb && (t == eToCut)) ? (0.5f * depth) : depth));
}

static void modulate(const tWaEngine * e, const tVoice * v, float to[eTargets]) {
    static const int8_t kLfo1[7][2] = {{eToMod, -1}, {eToShape1, -1}, {eToShape1, eToShape2}, {eToShape2, -1}, {eToPitch2, -1}, {eToCut, -1}, {eToPan, -1}};
    static const int8_t kLfo2[7][2] = {{eToMod, -1}, {eToShape1, -1}, {eToPitch1, -1}, {eToPitch1, eToPitch2}, {eToPitch2, -1}, {eToCut, -1}, {eToRes, -1}};
    static const int8_t kEnv[7][2]  = {{eToMod, -1}, {eToShape2, -1}, {eToPitch1, -1}, {eToPitch1, eToPitch2}, {eToPitch2, -1}, {eToCut, -1}, {eToMix, -1}};
    const tWaSound *    s           = &e->program.sound[v->slot];
    const tSlot *       slot        = &e->slot[v->slot];
    int                 to1 = s->value[eWaLfo1Dest], to2 = s->value[eWaLfo2Dest], to3 = s->value[eWaModDest];
    int                 wave1 = s->value[eWaLfo1Wave], wave2 = s->value[eWaLfo2Wave];
    bool                single = s->value[eWaLfo2Single] != 0, comb = (s->value[eWaFilterType] == eWaComb);
    float               y1 = s->value[eWaLfo1Poly] ? v->lfo[0].value : slot->lfo[0].value, y2 = single ? v->lfo[1].value : slot->lfo[1].value;

    memset(to, 0, eTargets * sizeof(float));

    for (int i = 0; i < 2; i++) {
        if ((to1 < 7) && (kLfo1[to1][i] >= 0)) {
            lfo_to(v, to, (tTarget)kLfo1[to1][i], y1, v->dials.depth[0], (wave1 == 1) || (wave1 == 2), false, comb);
        }

        if ((to2 < 7) && (kLfo2[to2][i] >= 0)) {
            lfo_to(v, to, (tTarget)kLfo2[to2][i], y2, v->dials.depth[1], (wave2 == 2) || single, single, comb);
        }

        if ((to3 < 7) && (kEnv[to3][i] >= 0)) {
            tTarget t     = (tTarget)kEnv[to3][i];
            bool    pitch = (t == eToPitch1) || (t == eToPitch2);
            float   y     = (pitch && v->dials.stays) ? (v->env.value - 1.0f) : v->env.value;

            to[t] += y * (pitch ? (PITCH_RANGE * cubed(v->dials.depth[2])) : ((comb && (t == eToCut)) ? 0.5f : 1.0f) * v->dials.depth[2]);
        }
    }
}

static double vibrato_now(const tWaEngine * e, const tVoice * v) {   // semitones
    static const double kWait[3][2] = {{0.1, 0.1}, {0.5, 0.2}, {1.0, 0.6}};
    int                 kind        = e->program.sound[v->slot].value[eWaVibrato];
    double              depth       = 0.0;

    if ((kind >= eWaVibratoDelay1) && (kind <= eWaVibratoDelay3)) {
        depth = 0.3 * fmin(1.0, fmax(0.0, (v->seconds - kWait[kind - 1][0]) / kWait[kind - 1][1]));
    } else if (kind == eWaVibratoWheel) {
        depth = 0.5 * e->wheel / 127.0;
    } else if (kind == eWaVibratoPressure) {
        depth = 0.5 * e->pressure / 127.0;
    }
    return (depth > 0.0) ? (depth * sin(2.0 * M_PI * e->vibrato)) : 0.0;
}

// ---- A voice sounds - notes §3 ---------------------------------------------------------------------------------

static float between(float x, float low, float high) {
    return (x < low) ? low : ((x > high) ? high : x);
}

static void detune(const tWaSound * s, int slot, double first[2], double second[2]) {   // the chorus turns the sides apart, in cents
    double cents = 2.3 * (s->value[eWaChorus] & 3);

    first[0]  = (slot == 1) ? (cents / 100.0) : 0.0;
    second[0] = ((slot == 1) ? 0.75 : 1.0) * cents / 100.0;
    first[1]  = -first[0];
    second[1] = -second[0];
}

static void voice_render(tWaEngine * e, tVoice * v, int frames, float bus[2][WA_SPAN]) {
    const tWaSound *   s          = &e->program.sound[v->slot];
    const tDials *     d          = &v->dials;
    const int          over = (e->clean && (e->rate < FAST_ENOUGH)) ? OVER_MOST : 1, count = frames * over;
    const int          back       = (int)fmax(1.0, fmin(4.0, lround(e->rate * over / 48000.0)));
    const double       rate = e->rate * over, seconds = frames / e->rate;
    const int          chorus     = s->value[eWaChorus] & 3;
    static const float kAcross[4] = {1.0f, 0.575f, 0.48f, 0.0f};
    float              to[eTargets], one[2][WA_SPAN], two[2][WA_SPAN], bend[2][WA_SPAN];
    double             first[2], second[2], pitch;
    tWaOscSet          a          = {.kind = d->kind1, .rate = rate, .over = back, .fm = wa_fm(s->value[eWaOsc1Fm]), .table = e->slot[v->slot].table};
    tWaOscSet          b          = {.kind = d->kind2, .rate = rate, .over = back, .fm = wa_fm(s->value[eWaOsc2Fm])};
    int                sides;

    // where everything is at the end of this step
    v->seconds += seconds;
    lfo_step(&v->lfo[0], s->value[eWaLfo1Wave], false, false, s->value[eWaLfo1Dest] == 6, d->lfoHertz[0], seconds, &e->seed);
    lfo_step(&v->lfo[1], s->value[eWaLfo2Wave], true, s->value[eWaLfo2Single] != 0, false, d->lfoHertz[1], seconds, &e->seed);
    ramp_step(&v->env, &d->env, (float)seconds);
    ramp_step(&v->cut, &d->filter, (float)seconds);
    ramp_step(&v->amp, &d->amp, (float)seconds);
    modulate(e, v, to);

    if (v->pitch != v->target) {
        double by = glide_rate(s->value[eWaGlide]) * seconds;

        v->pitch = (v->pitch < v->target) ? fmin(v->target, v->pitch + by) : fmax(v->target, v->pitch - by);
    }

    if (v->key == v->note) {
        e->slot[v->slot].pitch = v->pitch;
    }
    pitch       = v->pitch + (12 * (s->value[eWaOctave] - 2)) + e->bend + vibrato_now(e, v);
    detune(s, v->slot, first, second);

    for (int i = 0; i < 2; i++) {
        a.step[i] = (float)(440.0 * exp2((pitch + to[eToPitch1] + first[i] - MIDDLE) / 12.0) / rate);
        b.step[i] = (float)(440.0 * exp2((pitch + to[eToPitch2] + d->tune2 + second[i] - MIDDLE) / 12.0) / rate);
    }

    sides       = (chorus > 0) ? 2 : 1;                     // without the chorus the left is all there is
    a.sides     = sides;
    b.sides     = sides;
    a.shape     = between(d->shape1 + to[eToShape1], shape_least(d->kind1), 1.0f);
    b.shape     = between(d->shape2 + to[eToShape2], shape_least(d->kind2), 1.0f);

    if ((a.kind == eWaTable) && (a.table == NULL)) {
        a.kind = eWaSilent;
    }

    // oscillator 2, then 1, which it may bend
    if (b.kind == eWaRead) {
        float fall = expf(-d->sampleDecay * (float)seconds), from = v->sampleLevel, next = from * fall;

        if (v->sampled) {
            double at = v->sample.fixed ? 0.0 : (pitch + to[eToPitch2] + d->tune2 + v->sample.tune);

            b.recording = v->sample.recording;
            b.reading   = fmin(v->sample.recording->rate * exp2((at + second[0]) / 12.0) / rate, 64.0);
            wa_osc_render(&v->osc2, &b, NULL, two, count);

            for (int i = 0; i < count; i++) {
                float level = v->sample.gain * (from + ((next - from) * (float)(i + 1) / (float)count));

                two[0][i] = between(two[0][i] * level, -1.0f, 1.0f);
                two[1][i] = between(two[1][i] * level, -1.0f, 1.0f);
            }
        } else {
            memset(two, 0, sizeof(two));
        }
        v->sampleLevel = next;
    } else {
        wa_osc_render(&v->osc2, &b, NULL, two, count);
    }
    float depth = cubed(between(d->mod + to[eToMod], 0.0f, 1.0f));

    if (s->value[eWaOscModType] == 0) {
        depth = 0.0f;
    }

    if ((depth > 0.0f) || (v->depth > 0.0f)) {              // notes §4
        bool  phase = (s->value[eWaOscModType] == 2);
        float keep = (float)exp(-2.0 * M_PI * FM_THIN / rate), by = phase ? PM_CYCLES : (float)(FM_HERTZ / rate);

        for (int c = 0; c < 2; c++) {
            for (int i = 0; i < count; i++) {
                float now = two[c][i], change = now - v->before[c], deep = v->depth + ((depth - v->depth) * (float)(i + 1) / (float)count);

                v->before[c] = now;
                v->leak[c]   = (keep * v->leak[c]) + change;
                bend[c][i]   = by * deep * (phase ? change : v->leak[c]);
            }
        }

        wa_osc_render(&v->osc1, &a, bend, one, count);
    } else {
        wa_osc_render(&v->osc1, &a, NULL, one, count);
        v->before[0] = two[0][count - 1];
        v->before[1] = two[1][count - 1];
    }
    v->depth   = depth;

    // the mix, and the chorus's share of each side in the other
    float m = between(d->mix + to[eToMix], 0.0f, 1.0f), across = kAcross[chorus];
    float mix[2] = {1.0f - (m * m), m * (2.0f - m)};

    v->mix[0]  = v->fresh ? mix[0] : v->mix[0];
    v->mix[1]  = v->fresh ? mix[1] : v->mix[1];

    for (int i = 0; i < count; i++) {
        float f = (float)(i + 1) / (float)count, g = v->mix[0] + (f * (mix[0] - v->mix[0])), h = v->mix[1] + (f * (mix[1] - v->mix[1]));
        float l = (g * one[0][i]) + (h * two[0][i]), r = (g * one[1][i]) + (h * two[1][i]);

        if (chorus > 0) {
            two[0][i] = l + (across * r);
            two[1][i] = r + (across * l);
        } else {
            two[0][i] = l;
            two[1][i] = r;
        }
    }

    v->mix[0]  = mix[0];
    v->mix[1]  = mix[1];

    // the filter
    static const float kTrack[4] = {0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f};
    bool               comb      = (s->value[eWaFilterType] == eWaComb);
    float              hit = (float)touch(v->velocity), open = d->envelope * v->cut.value * (s->value[eWaFilterVelocity] ? (hit * (2.0f - hit)) : 1.0f);
    float              cut       = comb ? (0.5f * d->cut) : d->cut;

    v->cutNow += v->fresh ? (cut - v->cutNow) : ((1.0f - expf(-(float)(seconds / CUT_GLIDE))) * (cut - v->cutNow));

    tWaFilterSet       f         = {
        .type      = (tWaFilterType)((s->value[eWaFilterType] > eWaVocal) ? eWaVocal : s->value[eWaFilterType]), .slope = s->value[eWaSlope] != 0,
        .resonance = d->resonance + to[eToRes],                                                                  .rate  = rate,                   .sides= sides
    };
    float              semis     = (kTrack[s->value[eWaTrack] & 3] * (float)(pitch - MORPH_FROM)) + (CUT_RANGE * (to[eToCut] + open));

    f.hertz    = 440.0f * exp2f(between((v->cutNow - 60.0f + semis) / 12.0f, -12.0f, 8.0f));
    wa_filter_render(&v->filter, &f, two, count);

    // the amplifier
    float              pan = between(0.5f + to[eToPan], 0.0f, 1.0f), level = v->amp.value * d->level;
    float              gain[2]   = {level * (1.0f - (pan * pan)), level * pan * (2.0f - pan)};

    if (sides == 1) {
        memcpy(two[1], two[0], (size_t)count * sizeof(float));
    }

    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < count; i++) {
            bus[c][i] += two[c][i] * (v->gain[c] + ((gain[c] - v->gain[c]) * (float)(i + 1) / (float)count));
        }

        v->gain[c] = gain[c];
    }

    v->fresh   = false;

    if ((v->amp.stage == 2) && (v->amp.value < QUIET)) {
        v->state = eOff;
    }
}

// ---- Notes - notes §5 ------------------------------------------------------------------------------------------

static void voice_release(tVoice * v) {
    v->state     = eReleased;
    v->amp.stage = v->cut.stage = v->env.stage = 2;
}

static void voice_steal(tVoice * v) {
    voice_release(v);
    v->state             = eFading;
    v->dials.amp.release = (float)(1.0 / STEAL);
}

static tVoice * voice_find(tWaEngine * e) {
    tVoice * oldest = NULL, * faintest = NULL, * spare = NULL;
    int      used = 0;

    for (int i = 0; i < POOL; i++) {
        tVoice * v = &e->voice[i];

        if (v->state == eOff) {
            spare = (spare == NULL) ? v : spare;
        } else if (v->state == eFading) {
            faintest = ((faintest == NULL) || (v->amp.value < faintest->amp.value)) ? v : faintest;
        } else {
            used++;

            if ((oldest == NULL) || (v->state > oldest->state) || ((v->state == oldest->state) && (v->age < oldest->age))) {
                oldest = v;
            }
        }
    }

    if ((used >= e->most) && (oldest != NULL)) {
        voice_steal(oldest);
        faintest = (faintest == NULL) ? oldest : faintest;
    }
    return (spare != NULL) ? spare : faintest;
}

static void voice_sample(tWaEngine * e, tVoice * v) {
    const tWaSound * s    = &e->program.sound[v->slot];
    const tWaInst *  inst = e->slot[v->slot].inst;

    v->sampled = (v->dials.kind2 == eWaRead) && (inst != NULL) && wa_inst_key(inst, v->key + (12 * (s->value[eWaOctave] - 2)), &v->sample);

    if (v->sampled) {
        bool skip = (s->value[eWaOsc2Wave] == eWaOscRead) && (s->value[eWaOsc2Skip] != 0);

        v->osc2.at[0]  = v->osc2.at[1] = skip ? v->sample.recording->skip : 0.0;
        v->sampleLevel = 1.0f;
    }
}

static void voice_start(tWaEngine * e, int slot, int key, const tKey * k, bool slides) {
    tVoice * v = voice_find(e);
    tSlot *  s = &e->slot[slot];

    if (v == NULL) {
        return;
    }
    memset(v, 0, sizeof(*v));
    v->state    = eHeld;
    v->slot     = slot;
    v->key      = key;
    v->note     = k->note;
    v->velocity = k->velocity;
    v->age      = ++e->ages;
    v->target   = key;
    v->pitch    = (slides && s->started) ? (s->pitch + key - k->note) : key;
    s->pitch    = v->pitch - (key - k->note);
    s->started  = true;
    v->morphKey = v->pitch + e->bend;
    v->fresh    = true;
    e->seed     = (e->seed * 1664525u) + 1013904223u;
    wa_osc_start(&v->osc1, e->seed);
    wa_osc_start(&v->osc2, e->seed ^ 0x9e3779b9u);
    wa_filter_start(&v->filter);
    lfo_start(&v->lfo[0], LFO_FROM, &e->seed);
    lfo_start(&v->lfo[1], 0.0, &e->seed);                // it is heard only as a single cycle
    voice_dials(e, v);
    voice_sample(e, v);

    if (key == k->note) {
        s->lastKey      = v->morphKey;
        s->lastVelocity = v->velocity;
    }
}

static void slot_starts(tWaEngine * e, int slot, const tKey * k, bool slides) {   // the key, and its chord
    uint64_t chord = e->program.chordOn ? e->program.chord : 0;

    voice_start(e, slot, k->note, k, slides);

    for (int i = 1; (chord != 0) && (k->note + i < 128); i++, chord >>= 1) {
        if (chord & 1) {
            voice_start(e, slot, k->note + i, k, slides);
        }
    }
}

static bool slot_moves(tWaEngine * e, int slot, const tKey * k) {                 // legato: what sounds takes the new key
    bool any = false;

    for (int i = 0; i < POOL; i++) {
        tVoice * v = &e->voice[i];

        if ((v->state == eHeld) && (v->slot == slot)) {
            v->key     += k->note - v->note;
            v->note     = k->note;
            v->target   = v->key;
            v->velocity = k->velocity;
            v->morphKey = v->pitch + e->bend;
            voice_dials(e, v);
            any         = true;
        }
    }

    return any;
}

static void slot_note(tWaEngine * e, int slot, const tKey * k) {
    int mono = e->program.sound[slot].value[eWaMono];

    if ((mono == 1) && slot_moves(e, slot, k)) {
        return;
    }

    for (int i = 0; (mono != 0) && (i < POOL); i++) {
        if (((e->voice[i].state == eHeld) || (e->voice[i].state == eReleased)) && (e->voice[i].slot == slot)) {
            voice_steal(&e->voice[i]);
        }
    }

    slot_starts(e, slot, k, mono == 2);
}

static bool slot_plays(const tWaEngine * e, int slot) {
    const tWaProgram * p = &e->program;

    return p->plays[slot] || (!p->plays[0] && !p->plays[1] && (p->focus == slot));
}

static void key_forget(tWaEngine * e, int note) {
    int to = 0;

    for (int i = 0; i < e->held; i++) {
        if (e->keys[i].note != note) {
            e->keys[to++] = e->keys[i];
        }
    }

    e->held        = to;
    e->letGo[note] = false;
}

static void key_up(tWaEngine * e, int note) {
    bool last = (e->held > 0) && (e->keys[e->held - 1].note == note);

    key_forget(e, note);

    for (int slot = 0; slot < WA_ENGINE_SLOTS; slot++) {
        if ((e->program.sound[slot].value[eWaMono] != 0) && (e->held > 0)) {      // back to the key before
            if (last && slot_plays(e, slot)) {
                slot_note(e, slot, &e->keys[e->held - 1]);
            }
            continue;
        }

        for (int i = 0; i < POOL; i++) {
            tVoice * v = &e->voice[i];

            if ((v->state == eHeld) && (v->slot == slot) && ((v->note == note) || (e->held == 0))) {
                voice_release(v);
            }
        }
    }
}

void wa_engine_note_on(tWaEngine * e, int note, int velocity) {
    if ((note < 0) || (note > 127)) {
        return;
    }
    tKey k = {(uint8_t)note, (uint8_t)((velocity < 1) ? 1 : ((velocity > 127) ? 127 : velocity))};

    for (int i = 0; i < POOL; i++) {                                              // the pedal held this key's last note
        if (e->letGo[note] && (e->voice[i].state == eHeld) && (e->voice[i].note == note) && (e->program.sound[e->voice[i].slot].value[eWaMono] == 0)) {
            voice_release(&e->voice[i]);
        }
    }

    key_forget(e, note);
    e->keys[e->held++] = k;
    e->quiet           = 0;

    for (int slot = 0; slot < WA_ENGINE_SLOTS; slot++) {
        if (slot_plays(e, slot)) {
            slot_note(e, slot, &k);
        }
    }
}

void wa_engine_note_off(tWaEngine * e, int note) {
    bool down = false;

    for (int i = 0; (note >= 0) && (note < 128) && (i < e->held); i++) {
        down = down || (e->keys[i].note == note);
    }

    if (down && e->pedal) {
        e->letGo[note] = true;
    } else if (down) {
        key_up(e, note);
    }
}

void wa_engine_pedal(tWaEngine * e, bool down) {
    bool was = e->pedal;

    e->pedal = down;

    for (int note = 0; was && !down && (note < 128); note++) {
        if (e->letGo[note]) {
            key_up(e, note);
        }
    }
}

// ---- Settings --------------------------------------------------------------------------------------------------

static void dials_follow(tWaEngine * e) {
    for (int i = 0; i < POOL; i++) {
        if ((e->voice[i].state == eHeld) || (e->voice[i].state == eReleased)) {
            voice_dials(e, &e->voice[i]);
        }
    }
}

void wa_engine_program(tWaEngine * e, const tWaProgram * p) {
    if (memcmp(&e->program, p, sizeof(*p)) != 0) {
        e->program = *p;
        e->quiet   = 0;
        dials_follow(e);
    }
}

void wa_engine_wave(tWaEngine * e, int slot, const tWaTable * table) {
    e->slot[slot].table = table;
}

bool wa_engine_sample(tWaEngine * e, int slot, const tWaInst * inst) {
    if (e->slot[slot].inst == inst) {
        return false;
    }
    e->slot[slot].inst = inst;

    for (int i = 0; i < POOL; i++) {                       // the last one may go at any time
        if (e->voice[i].slot == slot) {
            e->voice[i].sampled = false;
        }
    }

    return true;
}

void wa_engine_voices(tWaEngine * e, int most) {
    e->most = (most < 1) ? 1 : ((most > WA_VOICES) ? WA_VOICES : most);
}

void wa_engine_clean(tWaEngine * e, bool clean) {
    e->clean = clean;
}

void wa_engine_wheel(tWaEngine * e, int value) {
    if (e->wheel != value) {
        e->wheel = value;
        dials_follow(e);
    }
}

void wa_engine_pressure(tWaEngine * e, int value) {
    e->pressure = value;
}

void wa_engine_bend(tWaEngine * e, double semitones) {
    e->bend = semitones;
}

void wa_engine_silence(tWaEngine * e) {
    for (int i = 0; i < POOL; i++) {
        e->voice[i].state = eOff;
    }

    for (int s = 0; s < WA_ENGINE_SLOTS; s++) {
        wa_strip_clear(&e->slot[s].strip);
        hb_reset(&e->slot[s].half[0]);
        hb_reset(&e->slot[s].half[1]);
    }

    wa_desk_clear(&e->desk);
    memset(e->letGo, 0, sizeof(e->letGo));
    e->held = 0;
}

uint32_t wa_engine_latency(const tWaEngine * e) {
    return (e->clean && (e->rate < FAST_ENOUGH)) ? HALFBAND_LATENCY : 0;
}

// ---- Sound -----------------------------------------------------------------------------------------------------

static void slot_lfos(tWaEngine * e, int slot, double seconds) {
    const tWaSound * s    = &e->program.sound[slot];
    tVoice           like = {.slot = slot, .morphKey = e->slot[slot].lastKey, .velocity = e->slot[slot].lastVelocity};

    for (int i = 0; i < 2; i++) {
        double hertz = wa_lfo_hertz(dial(e, &like, (i == 0) ? eWaLfo1Rate : eWaLfo2Rate));

        lfo_step(&e->slot[slot].lfo[i], s->value[(i == 0) ? eWaLfo1Wave : eWaLfo2Wave], i == 1, false, (i == 0) && (s->value[eWaLfo1Dest] == 6), hertz, seconds, &e->seed);
    }
}

static void run_step(tWaEngine * e, float * left, float * right, int frames) {
    const int over  = (e->clean && (e->rate < FAST_ENOUGH)) ? OVER_MOST : 1;
    bool      awake = e->quiet < (uint32_t)(ASLEEP * e->rate);
    float     peak  = 0.0f;

    memset(left, 0, (size_t)frames * sizeof(float));
    memset(right, 0, (size_t)frames * sizeof(float));
    e->vibrato += (4.0 + (0.04 * e->program.vibratoRate)) * frames / e->rate;
    e->vibrato -= floor(e->vibrato);

    for (int slot = 0; slot < WA_ENGINE_SLOTS; slot++) {
        float bus[2][WA_SPAN] = {{0.0f}}, l[STEP], r[STEP];

        slot_lfos(e, slot, frames / e->rate);

        if (!awake) {
            continue;
        }

        for (int i = 0; i < POOL; i++) {
            if ((e->voice[i].state != eOff) && (e->voice[i].slot == slot)) {
                voice_render(e, &e->voice[i], frames, bus);
            }
        }

        if ((over == 2) && !e->slot[slot].halfRan) {       // it starts as if the sound had always been there
            for (int i = 0; i < HALFBAND_TAPS; i++) {
                hb_decimate(&e->slot[slot].half[0], bus[0][0], bus[0][0]);
                hb_decimate(&e->slot[slot].half[1], bus[1][0], bus[1][0]);
            }
        }
        e->slot[slot].halfRan = over == 2;

        for (int i = 0; i < frames; i++) {
            l[i] = (over == 2) ? hb_decimate(&e->slot[slot].half[0], bus[0][2 * i], bus[0][(2 * i) + 1]) : bus[0][i];
            r[i] = (over == 2) ? hb_decimate(&e->slot[slot].half[1], bus[1][2 * i], bus[1][(2 * i) + 1]) : bus[1][i];
        }

        wa_strip_run(&e->slot[slot].strip, &e->program.sound[slot], l, r, frames);

        for (int i = 0; i < frames; i++) {
            left[i]  += l[i];
            right[i] += r[i];
        }
    }

    if (awake) {
        wa_desk_run(&e->desk, &e->program.fx, (float)e->wheel / 127.0f, left, right, frames);

        for (int i = 0; i < frames; i++) {
            peak = fmaxf(peak, fmaxf(fabsf(left[i]), fabsf(right[i])));
        }
    }
    e->quiet = ((peak > 1.0e-6f) || (wa_engine_sounding(e) > 0)) ? 0 : (e->quiet + ((e->quiet < 0x40000000u) ? (uint32_t)frames : 0u));
}

void wa_engine_run(tWaEngine * e, float * left, float * right, uint32_t frames) {
    while (frames > 0) {
        int n = (frames < STEP) ? (int)frames : STEP;

        run_step(e, left, right, n);
        left   += n;
        right  += n;
        frames -= (uint32_t)n;
    }
}

int wa_engine_sounding(const tWaEngine * e) {
    int n = 0;

    for (int i = 0; i < POOL; i++) {
        n += (e->voice[i].state != eOff);
    }

    return n;
}

float wa_engine_lfo(const tWaEngine * e, int slot, int lfo) {
    return e->slot[slot].lfo[lfo].value;
}

// ---- The engine ------------------------------------------------------------------------------------------------

bool wa_engine_rate(tWaEngine * e, double rate) {
    bool ok = true;

    e->rate = rate;

    for (int s = 0; s < WA_ENGINE_SLOTS; s++) {
        ok = wa_strip_init(&e->slot[s].strip, rate) && ok;
        lfo_start(&e->slot[s].lfo[0], LFO_FROM, &e->seed);
        lfo_start(&e->slot[s].lfo[1], LFO_FROM, &e->seed);
    }

    ok      = wa_desk_init(&e->desk, rate) && ok;
    wa_engine_silence(e);
    return ok;
}

tWaEngine * wa_engine_create(void) {
    tWaEngine * e = calloc(1, sizeof(tWaEngine));

    if (e == NULL) {
        return NULL;
    }
    wa_osc_tables();
    e->most  = WA_VOICES;
    e->clean = true;
    e->seed  = 0x1234567u;

    if (!wa_engine_rate(e, 48000.0)) {
        wa_engine_free(e);
        return NULL;
    }
    return e;
}

void wa_engine_free(tWaEngine * e) {
    if (e == NULL) {
        return;
    }
    wa_strip_free(&e->slot[0].strip);
    wa_strip_free(&e->slot[1].strip);
    wa_desk_free(&e->desk);
    free(e);
}
