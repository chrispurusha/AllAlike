/*
 * Restrike - hits, and the voices they sound in.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/rsVoice.md - "// notes §k" refers there.

#ifndef RS_VOICE_H
#define RS_VOICE_H

#include "rsModel.h"

#define RS_VOICES     (24)
#define RS_STAGES     (3)     // band-passes in a row: notes §2
#define RS_CHUNK      (32)
#define RS_RUNNING    (32)    // noises caught in full flow: notes §2

typedef struct {
    const tRsModel * model, * other;    // other NULL for none
    float            morph;
    float            velocity;          // 0..1
    float            tune;              // semitones
    float            bend, bendMs;      // added to the model's own glide
    float            spread;            // 1: the modes as they are
    float            decay, noiseDecay; // 1 as they are
    float            body, noise;       // gains
    float            snap;              // dB on the first 10 ms
    float            tone;              // dB an octave, about 1 kHz
    float            touch;             // 0..1: what the velocity does
    float            human;             // 1: as two takes of one player differ
    float            pan;               // -1..1
    float            level;
    uint8_t          pad, choke;        // 0 none
    uint32_t         wait;              // frames
} tRsHit;

typedef struct {
    bool     active;
    uint8_t  pad, choke;
    uint32_t wait, age, seed;
    float    fade, fadeStep;
    uint32_t fadeWait;
    // modes, one array each so that they are worked side by side
    int      modes;
    float    re[RS_MODES], im[RS_MODES], turnRe[RS_MODES], turnIm[RS_MODES], fall[RS_MODES], turn[RS_MODES], left[RS_MODES], right[RS_MODES];
    float    firstRe[RS_MODES], firstIm[RS_MODES];
    uint32_t start[RS_MODES];
    bool     late;                                  // some are still to start
    uint32_t attack;                                // frames
    float    bend[RS_POINTS], swell[RS_POINTS];
    uint32_t bendAt[RS_POINTS], swellAt[RS_POINTS]; // frames
    int      bendPoint, swellPoint;                 // RS_POINTS once it is over
    float    plain;                                 // the first mode's own fall
    float    glide, glideFall;                      // the Bend dials'
    float    lean[RS_BANDS], leaning[RS_BANDS];     // notes §2: how far each band has come in
    // noise
    float    db[RS_POINTS][RS_BANDS];
    uint32_t until[RS_POINTS];
    int      point;
    uint32_t pointLeft;
    bool     hiss, wide;
    float    gain[RS_BANDS], ratio[RS_BANDS];
    float    g[RS_BANDS], a[RS_BANDS];
    float    s1[2][RS_STAGES][RS_BANDS], s2[2][RS_STAGES][RS_BANDS];
    float    same, apart, noiseLeft, noiseRight;
} tRsVoice;

typedef struct {
    double   rate;
    float    even[RS_BANDS];           // brings each band to a level of 1
    float    s1[RS_RUNNING][RS_STAGES][RS_BANDS], s2[RS_RUNNING][RS_STAGES][RS_BANDS];
    uint32_t seed;
    tRsVoice voice[RS_VOICES];
} tRsEngine;

void rs_engine_init(tRsEngine * e, double rate);
void rs_engine_hit(tRsEngine * e, const tRsHit * hit);
void rs_engine_silence(tRsEngine * e);
bool rs_engine_render(tRsEngine * e, float * left, float * right, uint32_t frames);   // adds; false when nothing sounds
void rs_engine_stop_pad(tRsEngine * e, uint8_t pad, float ms, uint32_t wait);

float rs_attack(uint32_t at, uint32_t frames);                                          // 0..1: how far the modes have come in

// The bands alone, for what measures with them (rsLearn): notes §2
void rs_band_settings(double rate, float tune, float g[RS_BANDS], float a[RS_BANDS]);
void rs_band_step(float even, float odd, const float * g, const float * a, float(*s1)[RS_BANDS], float(*s2)[RS_BANDS], float * out);

#endif
