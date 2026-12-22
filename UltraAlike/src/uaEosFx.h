/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaEosFx.md - "// notes §k" refers there. The instrument's two effects: A a reverb and
// multitap network, B a chorus, flanger, delay or distortion, which can feed A.

#ifndef __UA_EOS_FX_H__
#define __UA_EOS_FX_H__

#include <stdbool.h>
#include <stdint.h>

#define UA_EOS_FX_A_TYPES    (45)   // 0 Off
#define UA_EOS_FX_B_TYPES    (33)
#define UA_EOS_FX_CHUNK      (64)
#define UA_REVERB_STAGES     (6)
#define UA_REVERB_PAST       (16)   // samples back the damping can reach, at any host rate

extern const char *const gUaEosFxANames[];
extern const char *const gUaEosFxBNames[];

typedef struct {
    int typeA, decay, damp, bIntoA, sendA;      // 0..90, 0..127, 0..127, percent
    int typeB, feedback, rate, delay, sendB;    // 0..127 each, percent
} tUaEosFx;

typedef struct {
    double   rate, scale;
    float *  memory;
    uint32_t reverbSize, lineSize;
    // A
    int      typeA;                             // what it runs, until its fade lets it change
    float    wetA, sendA, openA;
    float *  stage[2][UA_REVERB_STAGES];
    uint32_t length[2][UA_REVERB_STAGES], at[2][UA_REVERB_STAGES];
    float    past[2][UA_REVERB_PAST];
    uint32_t pastAt, spread;
    float    fir[3], ring[2];
    uint32_t quietA;                            // frames since anything was heard
    // B
    int      typeB;
    float    wetB, sendB, openB;
    float *  line;
    uint32_t write;
    double   phase, delay, lead;
    float    echo, dcIn[2], dcOut[2];
    uint32_t quietB;
} tUaEosFxState;

bool ua_eos_fx_prepare(tUaEosFxState * s, double rate);                     // allocates: never on the audio thread
void ua_eos_fx_free(tUaEosFxState * s);
void ua_eos_fx_reset(tUaEosFxState * s);
bool ua_eos_fx_on(const tUaEosFxState * s, const tUaEosFx * fx);            // false: nothing to do
void ua_eos_fx_process(tUaEosFxState * s, const tUaEosFx * fx, float * left, float * right, uint32_t frames);
void ua_eos_fx_a_defaults(int type, int * decay, int * damp);               // notes §5: what choosing a type sets
void ua_eos_fx_b_defaults(int type, int * feedback, int * rate, int * delay);
bool ua_eos_fx_b_has_delay(int type);                                       // its Delay dial acts
bool ua_eos_fx_b_has_lfo(int type);
double ua_eos_fx_b_hz(int rate);

#endif // __UA_EOS_FX_H__
