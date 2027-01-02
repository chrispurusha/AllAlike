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
// Notes: Docs/code-notes/waEngine.md
#ifndef WA_ENGINE_H
#define WA_ENGINE_H

#include <stdbool.h>
#include <stdint.h>

#include "waProgram.h"
#include "waSample.h"
#include "waWaves.h"

#define WA_VOICES          (18)
#define WA_ENGINE_SLOTS    (2)

typedef struct tWaEngine tWaEngine;

tWaEngine * wa_engine_create(void);
void wa_engine_free(tWaEngine * e);
bool wa_engine_rate(tWaEngine * e, double rate);                       // not on the audio thread

// Between blocks, on the audio thread
void wa_engine_program(tWaEngine * e, const tWaProgram * p);           // live: sounding voices follow
void wa_engine_wave(tWaEngine * e, int slot, const tWaTable * table);  // oscillator 1's, NULL silent
bool wa_engine_sample(tWaEngine * e, int slot, const tWaInst * inst);  // oscillator 2's; true if it changed
void wa_engine_voices(tWaEngine * e, int most);
void wa_engine_clean(tWaEngine * e, bool clean);                       // without the aliasing

void wa_engine_note_on(tWaEngine * e, int note, int velocity);         // 1 to 127
void wa_engine_note_off(tWaEngine * e, int note);
void wa_engine_pedal(tWaEngine * e, bool down);
void wa_engine_wheel(tWaEngine * e, int value);
void wa_engine_pressure(tWaEngine * e, int value);
void wa_engine_bend(tWaEngine * e, double semitones);                  // tuning and transposition too
void wa_engine_silence(tWaEngine * e);                                 // at once, effects as well

void wa_engine_run(tWaEngine * e, float * left, float * right, uint32_t frames);
uint32_t wa_engine_latency(const tWaEngine * e);                       // frames

// For the panel
int wa_engine_sounding(const tWaEngine * e);
float wa_engine_lfo(const tWaEngine * e, int slot, int lfo);           // -1 to 1

double wa_attack_seconds(double step);                                 // the dials' times, 0 to 127
double wa_decay_seconds(double step);                                  // of a fall to 1/e
double wa_lfo_hertz(double step);

#endif // WA_ENGINE_H
