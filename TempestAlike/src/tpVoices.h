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

#ifndef TP_VOICES_H
#define TP_VOICES_H

#include "halfband.h"
#include "tpBus.h"
#include "tpVoice.h"

#define TP_VOICES_MAX    (16)
#define TP_CHUNK         (32)        // the host's samples at a time
#define TP_HELD          (16)

typedef struct {                 // notes §3
    bool on;
    int  send, repeats;          // 0..127, 0..126
    int  ticks;                  // 96 a quarter
} tTpDelay;

typedef struct {
    int    velocity;             // the next one's, 0 none
    double left, close;          // samples to it, and to its end; 0 none
} tTpEcho;

typedef struct {
    tTpVoice  voice[TP_VOICES_MAX];
    int       note[TP_VOICES_MAX];   // -1 let go
    bool      pedalled[TP_VOICES_MAX];
    uint32_t  age[TP_VOICES_MAX], clock;
    int       limit;                 // notes §1: 1 is mono
    int       held[TP_HELD], heldCount;
    bool      pedal;
    double    rate;                  // the host's
    int       oversample;
    tHalfband half[2][3];
    tTpDelay  delay;
    tTpEcho   echo[TP_VOICES_MAX];
    double    tempo;
    tTpBus    bus;                   // all of them together
    bool      main;                  // through it, as the instrument's main outputs are
} tTpVoices;

void tpvs_init(tTpVoices * v, double rate, int oversample);
void tpvs_set_rate(tTpVoices * v, double rate, int oversample);
void tpvs_set(tTpVoices * v, int id, int value);
void tpvs_set_sample(tTpVoices * v, int which, int number);
void tpvs_set_clean(tTpVoices * v, bool clean);
void tpvs_play(tTpVoices * v, int which, int value);
void tpvs_set_tempo(tTpVoices * v, double tempo);
void tpvs_set_tune(tTpVoices * v, double cents);
void tpvs_set_limit(tTpVoices * v, int limit);
void tpvs_restart_lfos(tTpVoices * v, int when);   // the sound's Restart: 2 Beat, 3 Play
void tpvs_set_pan(tTpVoices * v, int pan);         // 0..127
void tpvs_set_fx(tTpVoices * v, int which, int to, int amount);
void tpvs_set_delay(tTpVoices * v, const tTpDelay * delay);
void tpvs_set_main(tTpVoices * v, bool main);
void tpvs_set_bus(tTpVoices * v, int distort, int compress);
void tpvs_set_bus_envelope(tTpVoices * v, int attack, int hold, int decay, int amount);
void tpvs_on(tTpVoices * v, int note, int velocity, const tTpTouch * touch);
void tpvs_off(tTpVoices * v, int note);
void tpvs_pedal(tTpVoices * v, bool down);
void tpvs_all_off(tTpVoices * v);
int tpvs_latency(int oversample);
void tpvs_render(tTpVoices * v, float * left, float * right, int frames);

#endif // TP_VOICES_H
