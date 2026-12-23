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

#ifndef X8_ENGINE_H
#define X8_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fxVoiceDrive.h"
#include "halfband.h"
#include "sampleSets.h"
#include "tr808Circuit.h"

#define X8_VOICES    (11) // BD, SD, LT, MT, HT, RS, CP, CH, OH, CY, CB: tr808Circuit's numbers
#define X8_EVENTS    (256)
#define X8_PARTS     (10) // notes §6: the most parts a voice's CIRCUIT dials reach

typedef struct {          // notes §6: a voice run faster or slower than the host's clock
    double ratio, phase;
    float  prev, cur;
} tX8Vari;

typedef struct {
    tTr808Circuit * circuit;
    tTr808Circuit * spare, * rest;  // notes §8: the tail's, and the circuit as it starts
    bool            tail;           // this engine is a tail: it takes no hits,
    uint16_t        done;           // and these voices of it have finished
    double          hostRate, rate; // notes §1: the circuits run at rate, 1 or 2 times the host's
    int             over;
    tHalfband       hb[X8_VOICES];
    double          knob[X8_VOICES][3];                 // what tr808c_knobs() was last given
    double          accent;                             // 0..1: how far over a normal step full velocity reaches
    tX8Vari         vari[X8_VOICES];                    // notes §6: the Tune extras
    double          decay[X8_VOICES];                   // the Decay extras' factors
    double          part[X8_VOICES][X8_PARTS];          // and the parts' values: the snare's own, the others' ratios
    tFxVoiceDrive   drive[X8_VOICES];                   // notes §7: each voice's Gain, before its Level
    int             gain[X8_VOICES];                    // the panel's 0..255
    tFxRamp         gainL[X8_VOICES], gainR[X8_VOICES]; // notes §4
    int             glide;                              // samples
    bool            plain;                              // notes §7: Anti-alias off
    uint16_t        own;                                // voices sent to their own outputs
    struct {
        uint32_t offset;
        uint8_t  key, velocity;
    }                  event[X8_EVENTS];
    int                eventCount;
    tSsetRow           cin[X8_VOICES];             // notes §3: the sample sets
    tSset *            sets;
    struct tX8Shadow * shadow;
    tSsetSound         sound[X8_VOICES][2];        // per sound on the key pair (claves, maracas apart)
    uint16_t           playing;
    float              retrigFade, chokeFade;
} tX8Engine;

bool x8_init(tX8Engine * e, double hostRate);                             // not on the audio thread
bool x8_set_rate(tX8Engine * e, double hostRate);                         // nor this
void x8_free(tX8Engine * e);
uint32_t x8_latency(const tX8Engine * e);                                 // host samples
void x8_knobs(tX8Engine * e, int voice, double a, double b, double c);    // tr808c_knobs()'s, 0..1
void x8_mix(tX8Engine * e, int voice, double gain, double pan, bool own); // pan 0..1, 0.5 the middle
void x8_accent(tX8Engine * e, double accent);
void x8_gain(tX8Engine * e, int voice, int gain);                         // notes §7: the panel's 0..255, 128 unity
void x8_sample_sets(tX8Engine * e, bool on);
void x8_antialias(tX8Engine * e, bool on);                                // notes §7
void x8_tune(tX8Engine * e, int voice, double ratio);                     // notes §6: the speed a voice runs at
void x8_decay(tX8Engine * e, int voice, double factor);                   // tr808c_decay()'s
void x8_parts(tX8Engine * e, int voice, const double * values);           // the snare's values, the others' ratios
int x8_part_count(int voice);                                             // how many x8_parts() takes, 0 none
void x8_note(tX8Engine * e, uint8_t key, uint8_t velocity, uint32_t offset);
bool x8_ringing(tX8Engine * e);                                           // any voice still sounding
void x8_hand_over(tX8Engine * e, tX8Engine * tail);                       // notes §8: what sounds goes to tail, e at rest with the same settings
void x8_tail_end(tX8Engine * tail);                                       // lets go of the sample sets it plays
// own: a pair per voice, or NULLs; meter: the same, every voice's after its Level and Pan, or NULL. notes §5
void x8_render(tX8Engine * e, float * left, float * right, float *const * own, float *const * meter, uint32_t frames);
int x8_key_voice(uint8_t key, bool * alternate);                                                 // notes §2: -1 for a key that plays nothing

#endif // X8_ENGINE_H
