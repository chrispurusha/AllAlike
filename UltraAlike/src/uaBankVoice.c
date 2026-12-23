/*
 * UltraAlike - a preset's voices: every zone a note reaches, from an E-mu bank.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/uaBankVoice.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uaBankVoice.h"
#include "uaEmuInterp.h"
#include "uaEosEnv.h"
#include "samplerResample.h"

#define OUTPUT_SMOOTH_S       (0.005)
#define OUTPUT_CHUNK          (64)
#define SILENT_GAIN           (1e-5)                             // notes §11: -100 dB, past the attack: the voice is let go
#define DEST_CUTOFF           (56)                               // notes §17: E-mu's cord numbers
#define DEST_Q                (57)
#define DEST_VOLUME           (64)
#define DEST_PAN              (65)
#define SOURCE_DC             (160)
#define VOLUME_BASE_WORD      (4096 + 64)                                // notes §18: 0 dB, 4 steps above full
#define VOLUME_DB_PER_STEP    (0.386)
#define CHORUS_VOLUME         (0x80)                                     // notes §31
#define CHIP_UNITY            (16384.0)                                  // notes §31: the pitch word of a sample at its own rate
#define INSTRUMENT_RATE       (44100.0)
#define KEY_FADE_POWER        (2.2)                                      // notes §34
#define CORD_FADE_POWER       (2.5)
#define GLIDE_OCTAVE          (13107.0)                                  // notes §35
#define STEAL_FADE_S          (0.003)
#define GATHER_HALF           ((int64_t)(SAMPLER_RESAMPLE_HALF * 4) + 2) // the widest kernel's reach, 1 / its narrowest cutoff
#define GATHER_SIZE           ((2 * GATHER_HALF) + 1)

void ua_bank_voices_init(tUaBankVoices * v, double hostRate) {
    memset(v, 0, sizeof(*v));
    v->hostRate = hostRate;
    v->lastNote = -1;
    sampler_resample_init();
    ua_emu_init();
}

void ua_bank_voices_stop(tUaBankVoices * v) {
    for (int i = 0; i < UA_BANK_VOICES; i++) {
        v->voice[i].active = false;
    }
}

static void fade_out(tUaBankVoices * v, tUaBankVoice * voice) {
    double step = 1.0 / fmax(1.0, STEAL_FADE_S * v->hostRate);

    if ((voice->fadeStep == 0.0) || (step > voice->fadeStep)) {
        voice->fadeStep = step;
    }
}

static void release_voice(tUaBankVoice * voice) {
    ua_eos_env_release(&voice->env);
    ua_mod_env_release(&voice->fenv, &voice->filterEnv);
    ua_mod_env_release(&voice->aenv, &voice->auxEnv);
}

void ua_bank_voices_release_all(tUaBankVoices * v) {
    for (int i = 0; i < UA_BANK_VOICES; i++) {
        if (v->voice[i].active) {
            v->voice[i].pedalHeld = false;
            release_voice(&v->voice[i]);
        }
    }
}

void ua_bank_voices_fade_all(tUaBankVoices * v) {
    for (int i = 0; i < UA_BANK_VOICES; i++) {
        if (v->voice[i].active) {
            fade_out(v, &v->voice[i]);
        }
    }
}

// notes §11: a voice for a new note - Same Note Piano fades the key's last voice first; at the limit the quietest
// voice whose key is up (else the oldest), or with Steal Oldest the oldest, fades out under the new note
static tUaBankVoice * take_voice(tUaBankVoices * v, const tUaPlay * play, uint8_t note) {
    int            limit    = (play->voiceLimit < 1) ? 1 : ((play->voiceLimit > UA_BANK_VOICES) ? UA_BANK_VOICES : play->voiceLimit);
    int            sounding = 0;
    tUaBankVoice * victim   = NULL;
    tUaBankVoice * oldest   = NULL;

    for (int i = 0; i < UA_BANK_VOICES; i++) {
        tUaBankVoice * voice = &v->voice[i];

        if (!voice->active || (voice->fadeStep > 0.0)) {
            continue;
        }

        if (play->piano && (voice->note == note)) {
            fade_out(v, voice);
            continue;
        }
        sounding++;

        if ((oldest == NULL) || ((int32_t)(voice->age - oldest->age) < 0)) {
            oldest = voice;
        }

        if (!play->stealOldest && (voice->pedalHeld || (voice->env.stage >= 5)) && ((victim == NULL) || (voice->env.gain < victim->env.gain))) {
            victim = voice;
        }
    }

    if (sounding >= limit) {
        fade_out(v, (play->stealOldest || (victim == NULL)) ? oldest : victim);
    }

    for (int i = 0; i < UA_BANK_VOICES; i++) {
        if (!v->voice[i].active) {
            return &v->voice[i];
        }
    }

    oldest = &v->voice[0];   // every slot busy, fading ones included: the oldest is taken outright

    for (int i = 1; i < UA_BANK_VOICES; i++) {
        if ((int32_t)(v->voice[i].age - oldest->age) < 0) {
            oldest = &v->voice[i];
        }
    }

    return oldest;
}

// notes §6: a voice's envelope with every dial's movement since the preset set it added, stage by stage
static tUaEosEnvelope edited_envelope(const tUaEosEnvelope * stored, const tUaEosEnvelope * dial, const tUaEosEnvelope * ref) {
    tUaEosEnvelope e = *stored;

    for (int k = 0; k < UA_EOS_STAGES; k++) {
        e.rate[k]  = (uint8_t)fmin(127, fmax(0, (int)stored->rate[k] + (int)dial->rate[k] - (int)ref->rate[k]));
        e.level[k] = (uint8_t)fmin(100, fmax(0, (int)stored->level[k] + (int)dial->level[k] - (int)ref->level[k]));
    }

    return e;
}

// notes §12: a zone's own level and pan - constant power, the centre at unity
static double pan_gain(const tEmuZone * zone, bool right) {
    double angle = (fmax(-1.0, fmin(1.0, zone->pan)) + 1.0) * 0.25 * M_PI;

    return (right ? sin(angle) : cos(angle)) * M_SQRT2 * pow(10.0, zone->volume / 20.0);
}

static int clamp_int(int v, int lo, int hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

// notes §18: dB a channel of the E5000 sits below full, by the steps its pan takes off it
static double pan_db(int below) {
    static const double kBelow[] = {0.0, 5.0, 11.0, 20.0, 34.0, 55.0};
    static const double kDb[]    = {0.0, -0.62, -1.81, -3.44, -7.12, -14.59};

    for (int k = 1; k < 6; k++) {
        if (below <= kBelow[k]) {
            return kDb[k - 1] + ((kDb[k] - kDb[k - 1]) * (below - kBelow[k - 1]) / (kBelow[k] - kBelow[k - 1]));
        }
    }

    return kDb[5] - (0.4 * (below - kBelow[5]));
}

// notes §18: the steps a pan position takes off one channel, a constant-power curve; fixed, the centre is balanced
static int pan_steps(int index, bool panBug) {
    if (!panBug && (index == 63)) {
        index = 64;
    }
    return (index <= 0) ? 256 : -((int)lround(632.0 * log2(sin(M_PI * index / 254.0))) >> 4);
}

// notes §18: an EOS voice's two channel gains from its volume and pan words, the cords included; 1 and 1 at 0 dB centre
static void eos_gains(int volumeWord, int panWord, bool panBug, double * left, double * right) {
    double volume = -VOLUME_DB_PER_STEP * (255 - clamp_int(volumeWord >> 4, 0, 255));
    int    index  = clamp_int((panWord >> (panBug ? 4 : 5)) + 64, 0, 127); // notes §18: 4.70 shifts one bit short
    double centre = pan_db(pan_steps(64, panBug));                         // notes §18: with the bug the left sits 0.26 dB under at centre
    int    belowL = pan_steps(index ^ 127, panBug), belowR = pan_steps(index, panBug);

    *left  = (belowL >= 200) ? 0.0 : pow(10.0, (volume + pan_db(belowL) - centre) / 20.0);
    *right = (belowR >= 200) ? 0.0 : pow(10.0, (volume + pan_db(belowR) - centre) / 20.0);
}

// notes §28: MIDI A..P's number in the preset's list, or -1
static int midi_knob(uint8_t source) {
    if ((source == 20) || (source == 21)) {
        return source - 20;                                   // A, B
    }
    return ((source >= 32) && (source <= 37)) ? (source - 30)           // C..H
           : (((source >= 40) && (source <= 47)) ? (source - 32) : -1); // I..P
}

// notes §33: a square wave of the source's note value, high first, from the voice's start
static int clock_source(const tUaBankVoice * voice, const tUaPlay * play, uint8_t source) {
    double beats = (double)voice->ticks * UA_MOD_ENV_TICK_S * play->tempo / 60.0;
    double cycle = beats / ldexp(8.0, 144 - (int)source);   // 144 is two bars of 4/4

    return ((cycle - floor(cycle)) < 0.5) ? 0x1000 : 0;
}

// notes §17: a cord source's value now, 0 for one not modelled
static int cord_source(const tUaBankVoice * voice, const tUaPlay * play, uint8_t source) {
    int key = voice->note << 5, vel = voice->velocity << 5, env = ua_mod_env_output(&voice->fenv), aux = ua_mod_env_output(&voice->aenv);

    int knob = midi_knob(source);

    if (knob >= 0) {   // notes §28: the preset's initial MIDI A..P, unipolar as Vel+
        int value = (voice->preset != NULL) ? voice->preset->controller[knob] : -1;

        return (value > 0) ? (value << 5) : 0;
    }

    switch (source) {
        case 4:   return voice->noteRandom;                                          // XfdRnd, notes §33

        case 14:  return (!voice->pedalHeld && (voice->env.stage < 4)) ? 0x1000 : 0; // Gate

        case 22:  return play->pedal ? 0x1000 : 0;                                   // FtSw1

        case 26:  return 127 << 5;                                                   // MidiVl, notes §33

        case 48:  return key + (int)lround(voice->glide * 32.0);                     // KeyGld, notes §35

        case 72: case 73: case 74:                                                   // VEnv+ ~ <
            return (int)lround(ua_eos_env_percent(&voice->env, play->depth) * 40.64) - ((source - 72) * 0x800);

        case 98:  return voice->white;

        case 99:  return voice->pink;

        case 100: case 101:
            return voice->random[source - 100];

        case 144: case 145: case 146: case 147: case 148: case 149:
            return clock_source(voice, play, source);

        case 161: return voice->dest[UA_DEST_SUM];

        case 162: return (voice->dest[UA_DEST_SWITCH] > 0) ? 0x1000 : 0;

        case 163: return abs(voice->dest[UA_DEST_ABS]);

        case 164: return (voice->dest[UA_DEST_DIODE] > 0) ? voice->dest[UA_DEST_DIODE] : 0;

        case 165: return voice->flip ? 0x1000 : 0;

        case 166: return (voice->dest[UA_DEST_QUANTIZE] + 0x80) & ~0xFF;

        case 167: return voice->dest[UA_DEST_GAIN4X] * 4;

        case 8:   return key;                       // Key+

        case 9:   return key - (60 << 5);           // Key~

        case 10:  return vel;                       // Vel+

        case 11:  return vel - (90 << 5);           // Vel~

        case 12:  return vel - (127 << 5);          // Vel<

        case 16:  return play->bendWord;            // PitWl

        case 17:  return play->modWord;             // ModWl

        case 18:  return play->pressureWord;        // Press

        case 80:  return env;                       // FEnv+

        case 81:  return env - 0x800;               // FEnv~

        case 82:  return env - 0x1000;              // FEnv<

        case 96:  return voice->lfo[0].minus;       // Lfo1~

        case 97:  return voice->lfo[0].plus;        // Lfo1+

        case 104: return voice->lfo[1].minus;       // Lfo2~

        case 105: return voice->lfo[1].plus;        // Lfo2+

        case 88:  return aux;                       // AEnv+

        case 89:  return aux - 0x800;               // AEnv~

        case 90:  return aux - 0x1000;              // AEnv<

        case 106: return voice->dest[UA_DEST_LAG0]; // Lag0in

        case 107: return voice->lagOut[0];          // Lag0

        case 108: return voice->dest[UA_DEST_LAG1]; // Lag1in

        case 109: return voice->lagOut[1];          // Lag1

        case SOURCE_DC: return 0x1000;              // DC

        default:  return 0;
    }
}

static bool cord_source_modelled(uint8_t source) {
    static const struct {
        uint8_t from, to;
    } kModelled[] = {{4, 4}, {8, 12}, {14, 14}, {16, 18}, {22, 22}, {26, 26}, {48, 48}, {72, 74}, {80, 82}, {88, 90}, {96, 101}, {104, 109}, {144, 149}, {160, 167}};

    for (size_t i = 0; i < (sizeof(kModelled) / sizeof(kModelled[0])); i++) {
        if ((source >= kModelled[i].from) && (source <= kModelled[i].to)) {
            return true;
        }
    }

    return midi_knob(source) >= 0;
}

// notes §20: where a bank's destination number lands - a destination word, a cord's amount (C00Amt..), or nowhere
#define DEST_CORD_AMOUNT    (168)

static int dest_word(uint8_t destination) {
    switch (destination) {
        case 47:          return UA_DEST_FINE;

        case 48:          return UA_DEST_PITCH;

        case DEST_CUTOFF: return UA_DEST_CUTOFF;

        case DEST_Q:      return UA_DEST_Q;

        case DEST_VOLUME: return UA_DEST_VOLUME;

        case DEST_PAN:    return UA_DEST_PAN;

        case 72:          return UA_DEST_RATES;

        case 73:          return UA_DEST_ATTACK;

        case 74:          return UA_DEST_DECAY;

        case 75:          return UA_DEST_RELEASE;

        case 80:          return UA_DEST_F_RATES;

        case 81:          return UA_DEST_F_ATTACK;

        case 82:          return UA_DEST_F_DECAY;

        case 83:          return UA_DEST_F_RELEASE;

        case 88:          return UA_DEST_A_RATES;

        case 89:          return UA_DEST_A_ATTACK;

        case 90:          return UA_DEST_A_DECAY;

        case 91:          return UA_DEST_A_RELEASE;

        case 106:         return UA_DEST_LAG0;

        case 108:         return UA_DEST_LAG1;

        case 8:           return UA_DEST_KEPT;

        case 50:          return UA_DEST_CHORUS;

        case 51:          return UA_DEST_CHORUS_DELAY;

        case 52:          return UA_DEST_START;

        case 66:          return UA_DEST_FADE;

        case 86:          return UA_DEST_F_TRIGGER;

        case 94:          return UA_DEST_A_TRIGGER;

        case 96:          return UA_DEST_LFO1_RATE;

        case 97:          return UA_DEST_LFO1_TRIGGER;

        case 104:         return UA_DEST_LFO2_RATE;

        case 105:         return UA_DEST_LFO2_TRIGGER;

        case 161: case 162: case 163: case 164: case 165: case 166: case 167:
            return UA_DEST_SUM + (destination - 161);

        default:          return -1;
    }
}

static bool dest_modelled(uint8_t destination) {
    return (dest_word(destination) >= 0) || ((destination >= DEST_CORD_AMOUNT) && (destination < DEST_CORD_AMOUNT + EMU_CORDS));
}

// notes §21: a stage's rate, less its cords' words in steps of 32 - its own (attack, decay or release), then the one
// for every stage
static uint8_t modulated_rate(uint8_t rate, int stage, const int16_t * words) {
    return (uint8_t)clamp_int(((rate << 5) - words[stage / 2] - words[3]) >> 5, 0, 127);
}

static void envelope_rates(tUaBankVoice * voice) {
    for (int k = 0; k < UA_EOS_STAGES; k++) {
        voice->amp.rate[k]       = modulated_rate(voice->ampBase.rate[k], k, &voice->dest[UA_DEST_ATTACK]);
        voice->filterEnv.rate[k] = modulated_rate(voice->filterEnvBase.rate[k], k, &voice->dest[UA_DEST_F_ATTACK]);   // notes §22
        voice->auxEnv.rate[k]    = modulated_rate(voice->auxEnvBase.rate[k], k, &voice->dest[UA_DEST_A_ATTACK]);
    }
}

// notes §23: a lag follows its input by 1/2^shift of the gap each tick
static void lag_tick(tUaBankVoice * voice) {
    for (int l = 0; l < 2; l++) {
        if (!voice->lagsSet) {
            voice->lagAcc[l] = (int32_t)voice->dest[UA_DEST_LAG0 + l] << voice->lagShift[l];
        }
        voice->lagAcc[l] += voice->dest[UA_DEST_LAG0 + l] - (voice->lagAcc[l] >> voice->lagShift[l]);
        voice->lagOut[l]  = (int16_t)(voice->lagAcc[l] >> voice->lagShift[l]);
    }

    voice->lagsSet = true;
}

// notes §17, §20: one 10 ms tick - each cord in turn adds what it has changed by to its destination, then the envelope
// and LFOs move and the filter, level, pan, pitch and envelope rates follow their words
// notes §26: a voice the bank gives no cords (an Emulator X voice) plays as a sample, its velocity from the dial
static bool has_cords(const tEmuZone * zone) {
    for (int c = 0; c < EMU_CORDS; c++) {
        if ((zone->cord[c].source != 0u) || (zone->cord[c].destination != 0u)) {
            return true;
        }
    }

    return false;
}

// notes §26: a voice without a filter of its own runs none while it is fully open
static uint8_t filter_type(const tUaBankVoice * voice, double freq, int q) {
    return (voice->plain && (freq >= 255) && (q == 0) && (voice->playsType <= 0x02)) ? 0xFF : voice->playsType;   // an open lowpass
}

// notes §34: what a window leaves of a voice at one value - 0 below or above it, a curve across its fades
static double window_gain(const tEmuWindow * w, double value, double power) {
    double part = 1.0;

    if ((value < w->low) || (value > w->high)) {
        return 0.0;
    }

    if (value < (double)w->low + w->lowFade) {
        part = (value - w->low) / w->lowFade;
    } else if (value > (double)w->high - w->highFade) {
        part = (w->high - value) / w->highFade;
    }
    return (part >= 1.0) ? 1.0 : pow(sin(0.5 * M_PI * part), power);
}

// notes §34: the voice's and its zone's key and velocity windows
static double start_window_gain(const tEmuVoiceStart * start, int key, int velocity) {
    double gain = 1.0;

    for (int k = 0; (k < 2) && (start->key[k].high > 0); k++) {
        gain *= window_gain(&start->key[k], key, KEY_FADE_POWER) * window_gain(&start->velocity[k], velocity, KEY_FADE_POWER);
    }

    return gain;
}

// notes §34: the window a cord moves through (AmpXfd)
static double cord_fade(const tUaBankVoice * voice) {
    const tEmuWindow * w = &voice->current.start.fade;

    return (w->high == 0) ? 1.0 : window_gain(w, clamp_int(voice->dest[UA_DEST_FADE], 0, 0xFE0) / 32.0, CORD_FADE_POWER);
}

// notes §26: such a voice keeps its own level and pan, moved by what the cords add to them
static void gains_at(const tUaBankVoice * voice, const tUaPlay * play, int volume, int pan, double * left, double * right) {
    double l0, r0;

    eos_gains(voice->volumeWord + voice->dest[UA_DEST_VOLUME] + volume, pan, play->panBug, left, right);

    if (voice->plain) {
        eos_gains(voice->volumeWord, voice->panWord, play->panBug, &l0, &r0);
        *left  = (l0 > 0.0) ? voice->plainL * (*left / l0) : 0.0;
        *right = (r0 > 0.0) ? voice->plainR * (*right / r0) : 0.0;
    }
}

// notes §31: a chorused mono voice is two, each four volume steps down and to its own side by the width
static void gains(tUaBankVoice * voice, const tUaPlay * play) {
    int    pan  = voice->panWord + voice->dest[UA_DEST_PAN];
    double fade = voice->ducked ? 0.0 : cord_fade(voice);

    if (voice->doubled && (voice->sample->channels != 2)) {
        int side = (voice->current.start.chorusWidth >> 1) + 64;
        int at   = pan >> 5;

        gains_at(voice, play, -CHORUS_VOLUME, (((at * side) >> 6) - side) * 32, &voice->targetL, &voice->targetR);
        gains_at(voice, play, -CHORUS_VOLUME, (((at * side) >> 6) + side) * 32, &voice->targetL2, &voice->targetR2);
        voice->targetL2 *= fade;
        voice->targetR2 *= fade;
    } else {
        gains_at(voice, play, 0, pan, &voice->targetL, &voice->targetR);
    }
    voice->targetL *= fade;
    voice->targetR *= fade;
}

// notes §31: how far each of the two sits from the voice's pitch, and the start of the second
static void chorus_tick(const tUaBankVoices * v, tUaBankVoice * voice) {
    const tEmuVoiceStart * start  = &voice->current.start;
    int                    amount = clamp_int(((start->chorusAmount << 5) + voice->dest[UA_DEST_CHORUS]) >> 6, -63, 63);

    if (!voice->doubled && ((amount != 0) || (start->chorusDelay != 0) || (voice->dest[UA_DEST_CHORUS_DELAY] >= 32))) {
        bool mono = voice->sample->channels != 2;

        voice->doubled   = true;   // the same place and level as one voice, to part from there
        voice->position2 = voice->position;
        voice->looping2  = voice->looping;
        voice->panL2     = mono ? 0.0 : voice->panL;
        voice->panR2     = voice->panR;
        voice->panR      = mono ? 0.0 : voice->panR;
    }
    double                 word   = CHIP_UNITY * voice->step * voice->pitch * v->hostRate / INSTRUMENT_RATE;

    voice->detune = (amount / 4096.0) + ((amount / 8.0) / fmax(1.0, word));
}

// notes §33: what the sources that move by themselves do each tick
static void sources_tick(tUaBankVoices * v, tUaBankVoice * voice) {
    bool high = voice->dest[UA_DEST_FLIPFLOP] > 0;

    voice->ticks++;
    voice->white    = ua_random_word(&v->seed);
    voice->pink    += (voice->white - voice->pink) >> 3;
    voice->flip     = (high && !voice->flipHigh) ? !voice->flip : voice->flip;
    voice->flipHigh = high;

    for (int e = 0; e < 2; e++) {   // uaModEnv notes §5
        bool on = voice->dest[UA_DEST_F_TRIGGER + e] > 0;

        if (on && !voice->triggered[e]) {
            ua_mod_env_retrigger((e == 0) ? &voice->fenv : &voice->aenv, (e == 0) ? &voice->filterEnv : &voice->auxEnv);
        }
        voice->triggered[e] = on;
    }
}

// notes §35: a glide's step, the same table as the envelopes' - an octave is GLIDE_OCTAVE of it
static void glide_tick(tUaBankVoice * voice) {
    if (voice->glide != 0.0) {
        double step = 12.0 * ua_mod_env_step(voice->current.start.glideRate) / GLIDE_OCTAVE;

        voice->glide = (voice->glide > 0.0) ? fmax(0.0, voice->glide - step) : fmin(0.0, voice->glide + step);
    }
}

// notes §25: where a cord's destination lands, a destination word or another cord's amount
static int16_t * cord_target(tUaBankVoice * voice, uint8_t d) {
    return (d >= DEST_CORD_AMOUNT) ? &voice->cordAmount[d - DEST_CORD_AMOUNT] : &voice->dest[dest_word(d)];
}

static void filter_tick(tUaBankVoices * v, tUaBankVoice * voice, const tUaPlay * play) {
    for (int c = 0; c < EMU_CORDS; c++) {
        if (!voice->cordOn[c]) {
            continue;
        }
        int     now   = (cord_source(voice, play, voice->cordSource[c]) * voice->cordAmount[c]) >> 12;
        int16_t moved = (int16_t)(now - voice->cordLast[c]);

        if (moved != 0) {
            uint8_t   d      = voice->cordDest[c];
            int16_t * target = cord_target(voice, d);

            *target            = (int16_t)(*target + moved);
            voice->cordLast[c] = (int16_t)(voice->cordLast[c] + moved);
        }
    }

    sources_tick(v, voice);
    ua_mod_env_tick(&voice->fenv, &voice->filterEnv);
    ua_mod_env_tick(&voice->aenv, &voice->auxEnv);
    ua_lfo_tick(&voice->lfo[0], voice->dest[UA_DEST_LFO1_RATE], voice->dest[UA_DEST_LFO1_TRIGGER], &v->seed);
    ua_lfo_tick(&voice->lfo[1], voice->dest[UA_DEST_LFO2_RATE], voice->dest[UA_DEST_LFO2_TRIGGER], &v->seed);
    lag_tick(voice);
    glide_tick(voice);
    double freq  = clamp_int((voice->baseFreq << 4) + voice->dest[UA_DEST_CUTOFF], 0, 255 << 4) / 16.0;   // notes §29: not truncated to whole steps
    int    q     = clamp_int(((voice->baseQ << 5) + voice->dest[UA_DEST_Q]) >> 5, 0, 127);

    if (voice->ducked) {   // notes §15: silent since the last tick - the new type starts afresh
        voice->playsType = voice->filterType;
        voice->freq      = freq;
        voice->q         = q;
        ua_filter_reset(&voice->filter);
        ua_filter_set(&voice->filter, filter_type(voice, freq, q), freq, q, voice->morph, v->hostRate);
        voice->refilter  = false;
        voice->ducked    = false;
    } else if (voice->filterType != voice->playsType) {
        voice->ducked = true;
    } else if ((freq != voice->freq) || (q != voice->q) || voice->refilter) {
        voice->freq     = freq;
        voice->q        = q;
        voice->refilter = false;
        ua_filter_glide(&voice->filter, filter_type(voice, freq, q), freq, q, voice->morph, v->hostRate, voice->filterGlides ? (int)lround(v->hostRate * UA_MOD_ENV_TICK_S) : 0);   // uaFilter notes §6
    }
    double pitch = pow(2.0, ((voice->dest[UA_DEST_PITCH] >> 1) + (voice->dest[UA_DEST_FINE] >> 6) + lround(voice->glide * 64.0)) / 768.0);   // notes §20: 1/64 semitone

    if (pitch != voice->pitch) {
        voice->pitch  = pitch;
        voice->cutoff = sampler_resample_cutoff(voice->step * pitch);
        voice->emu    = play->antiAlias ? -1 : ua_emu_setting(voice->step * pitch, v->hostRate);
    }
    chorus_tick(v, voice);
    gains(voice, play);
    envelope_rates(voice);
}

// notes §24: the zone with the modulation pages' dials, relative to the preset's first voice, once they hold its values
static tEmuZone dialled_zone(const tUaBankVoice * voice, const tUaPlay * play) {
    tEmuZone    edited = *voice->stored;
    tUaModDials ref;

    if (voice->plain && !voice->stored->filter.present) {   // notes §26: no filter of its own - one fully open, for the dials to move
        edited.filter = (tEmuFilter){
            .present = true, .type = 0x00, .freq = 255, .q = 0
        };
    }

    if (play->mod.set || voice->plain) {   // a loose sample's dials hold no preset's values: they are its own
        ua_mod_dials_from_zone(play->mod.set ? &voice->preset->zone[0] : voice->stored, &ref);
        ua_mod_dials_apply(&edited, &play->mod, &ref);
    }
    return edited;
}

// notes §25: dials moved while the voice sounds - each part follows from where it is, nothing restarts
static void follow_dials(tUaBankVoices * v, tUaBankVoice * voice, const tUaPlay * play) {
    tEmuZone         now = dialled_zone(voice, play);
    const tEmuZone * was = &voice->current;

    voice->applied  = play->mod;
    voice->baseFreq = now.filter.freq;
    voice->baseQ    = now.filter.q;

    if ((now.filter.type != voice->filterType) || (memcmp(now.filter.morph, voice->morph, sizeof(voice->morph)) != 0)) {
        voice->filterType = now.filter.type;
        voice->refilter   = true;   // the next tick sets the filter afresh
        memcpy(voice->morph, now.filter.morph, sizeof(voice->morph));
    }

    for (int c = 0; c < EMU_CORDS; c++) {
        const tEmuCord * a = &was->cord[c];
        const tEmuCord * b = &now.cord[c];

        if ((a->source != b->source) || (a->destination != b->destination)) {
            if (voice->cordOn[c]) {   // what it added leaves with it
                int16_t * target = cord_target(voice, voice->cordDest[c]);

                *target = (int16_t)(*target - voice->cordLast[c]);
            }
            voice->cordLast[c]   = 0;
            voice->cordOn[c]     = dest_modelled(b->destination) && cord_source_modelled(b->source);
            voice->cordSource[c] = b->source;
            voice->cordDest[c]   = b->destination;
        }
        voice->cordAmount[c] = (int16_t)(voice->cordAmount[c] + ((b->amount - a->amount) * 32));
    }

    ua_mod_env_from_bank(&now.filterEnv, &voice->filterEnvBase);
    ua_mod_env_from_bank(&now.auxEnv, &voice->auxEnvBase);
    voice->filterEnv = voice->filterEnvBase;
    voice->auxEnv    = voice->auxEnvBase;

    for (int l = 0; l < 2; l++) {
        uint8_t shift = (uint8_t)clamp_int(now.lag[l], 0, 15);

        if (shift != voice->lagShift[l]) {   // the smoothing goes on from where its output is
            voice->lagAcc[l]   = (int32_t)voice->lagOut[l] << shift;
            voice->lagShift[l] = shift;
        }
        voice->lfo[l].rate = clamp_int(voice->lfo[l].rate + now.lfo[l].rate - was->lfo[l].rate, 0, 127);

        if (now.lfo[l].shape != was->lfo[l].shape) {
            voice->lfo[l].shape = now.lfo[l].shape;
        }
    }

    voice->current   = now;
    envelope_rates(voice);
    (void)v;
}

static void start_filter(tUaBankVoices * v, tUaBankVoice * voice, const tEmuZone * stored, const tUaPlay * play) {
    voice->stored        = stored;
    voice->plain         = play->loose || !stored->filter.present || !has_cords(stored);
    voice->plainL        = voice->panL;   // notes §26: the level and pan the voice was given
    voice->plainR        = voice->panR;
    voice->current       = dialled_zone(voice, play);
    voice->applied       = play->mod;

    const tEmuZone * zone = &voice->current;

    voice->eos           = true;
    voice->pitch         = 1.0;
    voice->ampBase       = voice->amp;
    voice->level         = voice->plain ? voice->level : 1.0; // notes §18: velocity reaches an EOS voice through its cords, not the Velocity dial
    voice->volumeWord    = VOLUME_BASE_WORD + (int)lround(zone->volume * 32.0);
    voice->panWord       = (int)lround(zone->pan * 64.0) * 32;
    voice->filterType    = zone->filter.type;
    voice->playsType     = zone->filter.type;
    voice->baseFreq      = zone->filter.freq;
    voice->baseQ         = zone->filter.q;
    voice->freq          = zone->filter.freq;
    voice->q             = zone->filter.q;
    memcpy(voice->morph, zone->filter.morph, sizeof(voice->morph));
    ua_filter_set(&voice->filter, filter_type(voice, voice->freq, voice->q), voice->freq, voice->q, voice->morph, v->hostRate);

    for (int c = 0; c < EMU_CORDS; c++) {   // notes §20: a cord of no amount is kept, as a cord may give it one
        const tEmuCord * cord = &zone->cord[c];

        voice->cordOn[c]     = dest_modelled(cord->destination) && cord_source_modelled(cord->source);
        voice->cordSource[c] = cord->source;
        voice->cordDest[c]   = cord->destination;
        voice->cordAmount[c] = (int16_t)(cord->amount * 32);
        voice->cords        += voice->cordOn[c] ? 1 : 0;
    }

    uint64_t ticks = (uint64_t)((double)v->clock / (v->hostRate * UA_MOD_ENV_TICK_S));   // notes §25: every voice ticks, a cord may be added

    ua_mod_env_from_bank(&zone->filterEnv, &voice->filterEnv);
    ua_mod_env_start(&voice->fenv, &voice->filterEnv);
    ua_mod_env_from_bank(&zone->auxEnv, &voice->auxEnv);   // notes §22
    ua_mod_env_start(&voice->aenv, &voice->auxEnv);
    voice->filterEnvBase = voice->filterEnv;
    voice->auxEnvBase    = voice->auxEnv;

    for (int l = 0; l < 2; l++) {
        voice->lagShift[l] = (uint8_t)clamp_int(zone->lag[l], 0, 15);   // notes §23
        ua_lfo_start(&voice->lfo[l], &zone->lfo[l], ticks, &v->seed);
    }

    voice->noteRandom    = v->noteRandom;   // notes §33
    voice->random[0]     = ua_random_word(&v->seed);
    voice->random[1]     = ua_random_word(&v->seed);
    voice->windowGain    = start_window_gain(&zone->start, voice->note, voice->velocity);
    voice->level        *= voice->windowGain;
    voice->wait          = zone->start.delayMs * 0.001 * v->hostRate;
    voice->glide         = ((zone->start.glideRate > 0) && (v->lastNote >= 0) && !zone->start.fixedPitch) ? (double)(v->lastNote - voice->note) : 0.0;

    filter_tick(v, voice, play);   // the note's first setting at once; from the next tick, glides (uaFilter notes §6)
    voice->filterGlides  = true;
    voice->tickLeft      = v->hostRate * UA_MOD_ENV_TICK_S;
    voice->panL          = voice->targetL; // notes §18: a note starts at its level, it does not glide there
    voice->panR          = voice->targetR;
    voice->panL2         = voice->targetL2;
    voice->panR2         = voice->targetR2;

    // notes §32: where in the sample it starts, and §31: the two channels' starts apart
    int    from  = clamp_int((zone->start.startOffset << 5) + voice->dest[UA_DEST_START], 0, 4095);
    double apart = 2.0 * clamp_int(zone->start.chorusDelay + (voice->dest[UA_DEST_CHORUS_DELAY] >> 5), -32, 32);

    voice->position      = floor((double)voice->sample->frames * from / 4096.0);
    voice->position2     = voice->position + fmax(0.0, apart);
    voice->position     += fmax(0.0, -apart);
}

// the zones a key starts: those struck (release false) or those let go (true, notes §13)
// notes §19: whether a zone sounds for this key and velocity - the one test, for the voices and the panel
bool ua_bank_zone_sounds(const tEmuZone * zone, uint8_t note, int velocity, bool release) {
    return (zone->release == release) && (note >= zone->keyLow) && (note <= zone->keyHigh) && (velocity >= zone->velLow) && (velocity <= zone->velHigh);
}

// notes §7: a voice the bank gives a Solo mode ends its own last note
static void end_solo(tUaBankVoices * v, const tEmuPreset * preset, const tEmuZone * zone) {
    for (int i = 0; (zone->start.solo > 0) && (i < UA_BANK_VOICES); i++) {
        tUaBankVoice * voice = &v->voice[i];

        if (voice->active && (voice->preset == preset) && (voice->stored->voice == zone->voice) && (voice->age < v->noteAge)) {
            fade_out(v, voice);
        }
    }
}

static void start_zones(tUaBankVoices * v, const tEmuPreset * preset, const tUaEosEnvelope * envs, const tUaEosEnvelope * ref,
                        const tUaPlay * play, uint8_t note, float velocity, bool release) {
    int vel = (int)lroundf(velocity * 127.0f);

    v->noteRandom = ua_random_word(&v->seed) + 0x800;
    v->noteAge    = v->started;

    for (uint32_t z = 0; (preset != NULL) && (z < preset->zoneCount); z++) {
        const tEmuZone * zone  = &preset->zone[z];

        if (!ua_bank_zone_sounds(zone, note, vel, release)) {
            continue;
        }
        end_solo(v, preset, zone);
        tUaBankVoice *   voice = take_voice(v, play, note);
        int              root  = play->loose ? play->sample.rootKey : zone->rootNote;
        double           semis = ((play->nonTranspose || (!play->loose && zone->start.fixedPitch)) ? 0.0 : (double)note - root) + play->sample.tune + (play->loose ? 0.0 : zone->tune);   // an E4B zone's own tuning
        double           step  = (zone->sample->rate / v->hostRate) * pow(2.0, semis / 12.0);
        double           was   = voice->active ? voice->env.gain : 0.0;

        *voice = (tUaBankVoice){
            .amp      = edited_envelope(&envs[z], &play->eosEnv, ref),
            .preset   = preset,
            .sample   = zone->sample,
            .step     = step,
            .cutoff   = sampler_resample_cutoff(step),
            .emu      = play->antiAlias ? -1 : ua_emu_setting(step, v->hostRate),
            .level    = (1.0 - play->sample.velocity) + (play->sample.velocity * velocity),
            .panL     = pan_gain(zone, false),
            .panR     = pan_gain(zone, true),
            .oneShot  = !play->loose && (zone->oneShot || release),   // notes §13: a release zone plays to its end
            .fade     = 1.0,
            .note     = note,
            .velocity = (uint8_t)vel,
            .active   = true,
            .age      = v->started++,
            .baseStep = step,
            .semis    = semis,
            .semisNow = semis,
            .zoneTune = play->loose ? 0.0 : zone->tune,
            .zoneRoot = zone->rootNote,
        };
        ua_eos_env_start(&voice->env, was);

        start_filter(v, voice, zone, play);   // notes §15, §26: every voice, one without a filter of its own on the dials'.
    }
}

void ua_bank_voices_note_on(tUaBankVoices * v, const tEmuPreset * preset, const tUaEosEnvelope * envs, const tUaEosEnvelope * ref,
                            const tUaPlay * play, uint8_t note, float velocity) {
    if (play->solo) {   // notes §7: a new note ends what is sounding
        ua_bank_voices_fade_all(v);
    }
    start_zones(v, preset, envs, ref, play, note, velocity, false);
    v->lastNote                = note;
    v->keyVelocity[note & 127] = velocity;
    v->keyDown[note & 127]     = true;
}

void ua_bank_voices_release_zones(tUaBankVoices * v, const tEmuPreset * preset, const tUaEosEnvelope * envs, const tUaEosEnvelope * ref,
                                  const tUaPlay * play, uint8_t note) {
    if (v->keyDown[note & 127]) {   // only where this layer played the note
        v->keyDown[note & 127] = false;
        start_zones(v, preset, envs, ref, play, note, v->keyVelocity[note & 127], true);
    }
}

// notes §1: every note off releases - unless the sustain pedal is down, which holds the voice until it lifts (§9)
void ua_bank_voices_note_off(tUaBankVoices * v, uint8_t note, bool pedal) {
    for (int i = 0; i < UA_BANK_VOICES; i++) {
        tUaBankVoice * voice = &v->voice[i];

        if (voice->active && (voice->note == note) && !voice->pedalHeld && !voice->oneShot) {
            if (pedal) {
                voice->pedalHeld = true;
            } else {
                release_voice(voice);
            }
        }
    }
}

void ua_bank_voices_pedal_up(tUaBankVoices * v) {
    for (int i = 0; i < UA_BANK_VOICES; i++) {
        tUaBankVoice * voice = &v->voice[i];

        if (voice->active && voice->pedalHeld) {
            voice->pedalHeld = false;
            release_voice(voice);
        }
    }
}

// notes §2: a frame of the sample as it sounds - past the loop's end, round the loop again
static int64_t looped_index(const tEmuSample * s, bool looping, int64_t i) {
    int64_t start = s->loopStart;
    int64_t span  = (int64_t)s->loopEnd - start;

    if (!s->looped || ((i < (int64_t)s->loopEnd) && (!looping || (i >= start)))) {
        return i;
    }
    int64_t k     = (i - start) % span;

    return start + ((k < 0) ? (k + span) : k);
}

// source frames the voice's interpolator reaches either side of its position
static double tail(const tUaBankVoice * voice) {
    return (voice->emu >= 0) ? ua_emu_tail(voice->emu) : sampler_resample_tail(voice->cutoff);
}

static void interpolate(const tUaBankVoice * voice, const float * left, const float * right, uint32_t frames, double position, float * l, float * r) {
    if (voice->emu >= 0) {
        ua_emu_read2(left, right, frames, position, voice->emu, l, r);
    } else {
        sampler_resample_read2(left, right, frames, position, voice->cutoff, l, r);
    }
}

static void read_frame(const tUaBankVoice * voice, double position, bool looping, float * l, float * r) {
    const tEmuSample * s     = voice->sample;
    const float *      right = (s->channels == 2) ? s->data[1] : NULL;
    int64_t            reach = (int64_t)ceil(tail(voice)) + 2;
    int64_t            at    = (int64_t)floor(position);
    bool               seam  = s->looped && (((at + reach) >= (int64_t)s->loopEnd) || (looping && ((at - reach) < (int64_t)s->loopStart)));

    if (!seam) {
        interpolate(voice, s->data[0], right, s->frames, position, l, r);
        return;
    }
    // notes §2: the frames around the seam gathered in the order they sound, and read from there
    float              gl[GATHER_SIZE], gr[GATHER_SIZE];
    int64_t            from  = at - GATHER_HALF;

    for (int64_t k = 0; k < GATHER_SIZE; k++) {
        int64_t i  = looped_index(s, looping, from + k);
        bool    in = (i >= 0) && (i < (int64_t)s->frames);

        gl[k] = in ? s->data[0][i] : 0.0f;
        gr[k] = (in && (right != NULL)) ? right[i] : gl[k];
    }

    interpolate(voice, gl, (right != NULL) ? gr : NULL, GATHER_SIZE, position - (double)from, l, r);
}

// notes §2: a place moved on, round the loop when past its end
static void advance(const tEmuSample * s, double step, double * position, bool * looping) {
    *position += step;

    if (s->looped && (*position >= (double)s->loopEnd)) {
        *position -= (double)(s->loopEnd - s->loopStart) * floor((*position - s->loopStart) / (double)(s->loopEnd - s->loopStart));
        *looping   = true;
    }
}

// notes §27: Tune, Fine, Root Key and Non-Transpose followed while the note sounds
static double semitones(const tUaBankVoice * voice, const tUaPlay * play) {
    int root = play->loose ? play->sample.rootKey : voice->zoneRoot;

    return ((play->nonTranspose || (!play->loose && voice->stored->start.fixedPitch)) ? 0.0 : (double)voice->note - root) + play->sample.tune + voice->zoneTune;
}

static void follow_pitch(tUaBankVoices * v, tUaBankVoice * voice, const tUaPlay * play) {
    double semis = semitones(voice, play);
    double step;

    if (semis == voice->semisNow) {
        return;
    }
    voice->semisNow = semis;
    voice->step     = voice->baseStep * pow(2.0, (semis - voice->semis) / 12.0);
    step            = voice->step * (voice->eos ? voice->pitch : 1.0);
    voice->cutoff   = sampler_resample_cutoff(step);
    voice->emu      = play->antiAlias ? -1 : ua_emu_setting(step, v->hostRate);
}

// notes §30: the newest sounding voices' samples and places, newest first
static void publish_heads(tUaBankVoices * v) {
    bool taken[UA_BANK_VOICES] = {false};

    for (int h = 0; h < UA_BANK_HEADS; h++) {
        int best = -1;

        for (int i = 0; i < UA_BANK_VOICES; i++) {
            const tUaBankVoice * voice = &v->voice[i];

            if (voice->active && !taken[i] && (voice->fade > 0.0) && ((best < 0) || (voice->age > v->voice[best].age))) {
                best = i;
            }
        }

        if (best >= 0) {
            taken[best] = true;
            atomic_store(&v->headPosition[h], v->voice[best].position);
        }
        atomic_store(&v->headSample[h], (best >= 0) ? v->voice[best].sample : NULL);
    }
}

double ua_bank_voices_playhead(const tUaBankVoices * v, const tEmuSample * sample) {
    tUaBankVoices * w = (tUaBankVoices *)v;

    for (int h = 0; h < UA_BANK_HEADS; h++) {
        const tEmuSample * s = atomic_load(&w->headSample[h]);

        if (s == NULL) {
            break;
        }

        if (s == sample) {
            return atomic_load(&w->headPosition[h]);
        }
    }

    return -1.0;
}

void ua_bank_voices_render(tUaBankVoices * v, const tUaPlay * play, float * left, float * right, uint32_t frames) {
    double angle   = (play->sample.pan + 1.0) * 0.25 * M_PI;
    double targetL = cos(angle) * M_SQRT2 * play->sample.gain;
    double targetR = sin(angle) * M_SQRT2 * play->sample.gain;
    double dt      = 1.0 / v->hostRate;
    double k       = 1.0 - exp(-dt / OUTPUT_SMOOTH_S);
    float  gainL[OUTPUT_CHUNK], gainR[OUTPUT_CHUNK];

    v->clock += frames;

    if (!v->outSet) {
        v->outL   = targetL;
        v->outR   = targetR;
        v->outSet = true;
    }

    for (uint32_t at = 0; at < frames; at += OUTPUT_CHUNK) {
        uint32_t count = ((frames - at) < OUTPUT_CHUNK) ? (frames - at) : OUTPUT_CHUNK;

        for (uint32_t i = 0; i < count; i++) {
            v->outL += (targetL - v->outL) * k;
            v->outR += (targetR - v->outR) * k;
            gainL[i] = (float)v->outL;
            gainR[i] = (float)v->outR;
        }

        for (int n = 0; n < UA_BANK_VOICES; n++) {
            tUaBankVoice *     voice = &v->voice[n];
            const tEmuSample * s     = voice->sample;

            if (!voice->active) {
                continue;
            }

            if (voice->eos && !ua_mod_dials_equal(&voice->applied, &play->mod)) {   // notes §25
                follow_dials(v, voice, play);
            }
            follow_pitch(v, voice, play);
            double             end   = (double)s->frames + tail(voice);

            uint32_t           first = 0;

            if (voice->wait > 0.0) {   // notes §32
                first        = (voice->wait < count) ? (uint32_t)voice->wait : count;
                voice->wait -= count;
            }

            for (uint32_t i = first; i < count; i++) {
                double e    = ua_eos_env_step(&voice->env, &voice->amp, play->depth, dt);
                bool   done = ua_eos_env_done(&voice->env) || ((voice->env.stage >= 2) && ((e * voice->level) < SILENT_GAIN));   // notes §11

                if ((!s->looped && (voice->position >= end)) || (voice->fade <= 0.0) || done) {
                    voice->active = false;
                    break;
                }
                float  f    = (float)(voice->level * voice->fade * e);
                float  l, r;

                if (voice->eos) {   // notes §17, §25
                    if (voice->tickLeft <= 0.0) {
                        filter_tick(v, voice, play);
                        voice->tickLeft += v->hostRate * UA_MOD_ENV_TICK_S;
                    }
                    voice->panL     += (voice->targetL - voice->panL) / (voice->tickLeft + 1.0); // notes §18: glides to the tick's level
                    voice->panR     += (voice->targetR - voice->panR) / (voice->tickLeft + 1.0);

                    if (voice->doubled) {
                        voice->panL2 += (voice->targetL2 - voice->panL2) / (voice->tickLeft + 1.0);
                        voice->panR2 += (voice->targetR2 - voice->panR2) / (voice->tickLeft + 1.0);
                    }
                    voice->tickLeft -= 1.0;
                }
                double step = voice->step * (voice->eos ? voice->pitch * (voice->plain ? play->bend : 1.0) : play->bend);   // §26: the wheel bends a plain voice as before; notes §10, §20

                if (voice->doubled) {   // notes §31: one channel from each place
                    float skip;

                    read_frame(voice, voice->position, voice->looping, &l, &skip);
                    read_frame(voice, voice->position2, voice->looping2, &skip, &r);
                } else {
                    read_frame(voice, voice->position, voice->looping, &l, &r);
                }

                if (voice->filter.stages > 0) {   // notes §15
                    ua_filter_process(&voice->filter, &l, (right != NULL) ? &r : NULL);
                }

                if (voice->doubled && (s->channels != 2)) {
                    float a = l, b = r;

                    l = (a * (float)voice->panL) + (b * (float)voice->panL2);
                    r = (a * (float)voice->panR) + (b * (float)voice->panR2);
                } else {
                    l *= (float)voice->panL;
                    r *= (float)voice->panR;
                }
                left[at + i] += l * f * gainL[i];

                if (right != NULL) {
                    right[at + i] += r * f * gainR[i];
                }
                voice->fade  -= voice->fadeStep;
                advance(s, step * (1.0 - (voice->doubled ? voice->detune : 0.0)), &voice->position, &voice->looping);

                if (voice->doubled) {
                    advance(s, step * (1.0 + voice->detune), &voice->position2, &voice->looping2);
                }
            }
        }
    }

    publish_heads(v);
}

bool ua_bank_voices_use_other_than(const tUaBankVoices * v, const tEmuPreset * preset) {
    for (int i = 0; i < UA_BANK_VOICES; i++) {
        if (v->voice[i].active && (v->voice[i].preset != preset)) {
            return true;
        }
    }

    return false;
}
