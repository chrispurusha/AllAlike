/*
 * 909Alike - the engine: the circuit voices, their mixer and outputs, and their sample sets.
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
// Notes: Docs/code-notes/x9Engine.md - "// notes §k" refers there.

#ifndef X9_ENGINE_H
#define X9_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fxVoiceDrive.h"
#include "halfband.h"
#include "sampleSets.h"
#include "tr909Circuit.h"

#define X9_VOICES    (11) // BD, SD, LT, MT, HT, RS, CP, CH, OH, CR, RD: tr909Circuit's numbers
#define X9_EVENTS    (256)
#define X9_PARTS     (4)  // notes §6: the most parts a voice's CIRCUIT dials reach

typedef struct {          // notes §6: a voice run faster or slower than the host's clock
    double ratio, phase;
    float  prev, cur;
} tX9Vari;

typedef struct {
    tTr909Circuit * circuit;
    tTr909Circuit * spare, * rest;  // notes §9: the tail's, and the circuit as it starts
    bool            tail;           // this engine is a tail: it takes no hits,
    uint16_t        done;           // and these voices of it have finished
    double          hostRate, rate; // notes §1: the circuits run at rate, 1 or 2 times the host's
    int             over;
    tHalfband       hb[X9_VOICES];
    double          knob[X9_VOICES][3];
    double          accent;                             // 0..1: how far over a normal step full velocity reaches
    tX9Vari         vari[X9_VOICES];                    // notes §6: the Tune extras, or a hat's clock
    double          decay[X9_VOICES];                   // the Decay extras' factors
    double          part[X9_VOICES][X9_PARTS];          // and the parts' ratios to the board's
    tFxVoiceDrive   drive[X9_VOICES];                   // notes §8: each voice's Gain, before its Level
    int             gain[X9_VOICES];                    // the panel's 0..255
    tFxRamp         gainL[X9_VOICES], gainR[X9_VOICES]; // notes §4
    int             glide;                              // samples
    bool            plain;                              // notes §8: Anti-alias off
    bool            standIns;                           // notes §5b: the hats and cymbals play ours, whatever the user has
    uint16_t        own;                                // voices sent to their own outputs
    struct {
        uint32_t offset;
        uint8_t  key, velocity;
    }                  event[X9_EVENTS];
    int                eventCount;
    tSsetRow           cin[X9_VOICES];   // notes §3: the sample sets
    tSset *            sets;
    struct tX9Shadow * shadow;
    tSsetSound         sound[X9_VOICES];
    uint16_t           playing;
    float              retrigFade;
} tX9Engine;

void x9_rom_load(void);                                                   // notes §5: the hats' and cymbals' samples, once a process
bool x9_sample_folder(char * out, size_t size);                           // where the user puts them
int x9_file_drum(const char * name);                                      // notes §5: which of the four a file is for, 0..3, or -1
int x9_rom_yours(void);                                                   // how many of the four play the user's own
bool x9_init(tX9Engine * e, double hostRate);                             // not on the audio thread
bool x9_set_rate(tX9Engine * e, double hostRate);                         // nor this
void x9_free(tX9Engine * e);
uint32_t x9_latency(const tX9Engine * e);                                 // host samples
void x9_knobs(tX9Engine * e, int voice, double a, double b, double c);    // tr909c_knobs()'s, 0..1
void x9_mix(tX9Engine * e, int voice, double gain, double pan, bool own); // pan 0..1, 0.5 the middle
void x9_accent(tX9Engine * e, double accent);
void x9_gain(tX9Engine * e, int voice, int gain);                         // notes §8: the panel's 0..255, 128 unity
void x9_sample_sets(tX9Engine * e, bool on);
void x9_stand_ins(tX9Engine * e, bool on);                                // notes §5b
void x9_antialias(tX9Engine * e, bool on);                                // notes §8
void x9_tune(tX9Engine * e, int voice, double ratio);                     // notes §6: the speed a voice runs at
void x9_decay(tX9Engine * e, int voice, double factor);                   // the cymbals'
void x9_parts(tX9Engine * e, int voice, const double * ratios);           // over the board's
int x9_part_count(int voice);                                             // how many x9_parts() takes, 0 none
void x9_note(tX9Engine * e, uint8_t key, uint8_t velocity, uint32_t offset);
bool x9_ringing(tX9Engine * e);                                           // any voice still sounding
void x9_hand_over(tX9Engine * e, tX9Engine * tail);                       // notes §9: what sounds goes to tail, e at rest with the same settings
void x9_tail_end(tX9Engine * tail);                                       // lets go of the sample sets it plays
// own: a pair per voice, or NULLs; meter: the same, every voice's after its Level and Pan, or NULL. notes §7
void x9_render(tX9Engine * e, float * left, float * right, float *const * own, float *const * meter, uint32_t frames);
int x9_key_voice(uint8_t key);                                                                   // notes §2: -1 for a key that plays nothing

#endif // X9_ENGINE_H
