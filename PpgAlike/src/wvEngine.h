/*
 * PpgAlike - eight voices: oscillators, converter, filter, amplifier and output.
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
// Notes: Docs/code-notes/wvEngine.md - "// notes §k" refers there.

#ifndef WV_ENGINE_H
#define WV_ENGINE_H

#include <stdbool.h>
#include <stdint.h>

#include "wvControl.h"
#include "wvFilter.h"

#define WV_RATE      (25.0e6 / 136.0)         // each oscillator's, 183823.5 Hz
#define WV_TAPS      (128)
#define WV_PHASES    (256)

typedef enum {   // KEYB
    eWvPoly8,
    eWvPoly4,
    eWvPoly2,
    eWvMono,
    eWvKeybModes
} eWvKeyb;

typedef struct {
    uint32_t phase;
    uint8_t  wave, target;                 // the wave sounding; the one last asked for
    float    level, late;                  // the step being held; the sample before, its edges rounded. notes §6
    float    at, slope;                    // Smooth Scan's place in the table, and its move per control step. notes §7
    uint32_t asked;                        // when the target last moved
} tWvOsc;

typedef struct {
    tWvOsc    osc[2];                      // the main one, the sub
    float     cutoff, loudness, dc, block; // smoothed codes, the two coupling capacitors
    float     cutoffRate, loudnessRate, gain;
    float     from, slide;                 // the gain, a straight line between settings. notes §8
    int       at;                          // samples into it
    int       window;                      // samples left of the turn's fast smoothing. notes §8
    int       running;                     // samples a silent voice's filter still has to run. notes §8
    int       smoothing;                   // the nibble the two rates are for
    tWvFilter filter;
} tWvVoice;

typedef struct {
    tWvControl control;
    uint8_t    waves[2 * WV_WAVES][WV_STEPS];      // the program's table, then the upper one
    int        table;
    tWvVoice   voice[WV_VOICES];
    double     tickAt, passAt;                     // samples to the next. notes §1
    uint32_t   samples;
    int        turn;
    int8_t     key[WV_VOICES];                     // the MIDI note a voice was started by, -1 none
    int        semitones[WV_VOICES];
    int        keyb;
    float      openHz, resTrim;
    bool       bleed;                              // notes §4
    bool       antiAlias, smoothScan;              // notes §6, §7
    double     rate, position;                     // the host's; how far into the ring the next output is
    float      ring[2 * WV_TAPS];
    int        ringAt;
    float      fir[WV_PHASES + 1][WV_TAPS];
} tWvEngine;

void wv_engine_init(tWvEngine * e, double rate);
void wv_engine_rom(tWvEngine * e, const tWvRom * rom);       // silent until it has one
void wv_engine_table(tWvEngine * e, int table);
void wv_engine_note(tWvEngine * e, int note, int velocity);  // 0 lets it go
void wv_engine_all_off(tWvEngine * e);
void wv_engine_hand_over(tWvEngine * next, tWvEngine * old); // next: the same instrument, silent; old lets its notes go. notes §9
bool wv_engine_done(const tWvEngine * e);                    // every note released and gone
void wv_engine_render(tWvEngine * e, float * out, uint32_t frames);
uint32_t wv_engine_latency(const tWvEngine * e);

#endif // WV_ENGINE_H
