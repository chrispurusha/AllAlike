/*
 * TiAlike - the Chorus types after Classic.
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

#ifndef __TI_CHORUS_H__
#define __TI_CHORUS_H__

#include <stdbool.h>
#include <stdint.h>

// The Chorus types after Classic: code-notes/tiEffects.md §26

#define TI_CHORUS_TAPS    (4096)   // a power of two: 544 samples at 48 kHz, up to 192 kHz

enum {
    eTiChorusOff,
    eTiChorusClassic,
    eTiChorusVintage,
    eTiChorusHyper,
    eTiChorusAir,
    eTiChorusVibrato,
    eTiChorusRotary
};

typedef struct {
    double at, step;    // delay in samples, and its change a sample
    double last;        // the reading's last output
} tTiChorusTap;

typedef struct {
    double in, out;
} tTiChorusPole;

typedef struct {
    double b0, b1, a1, a2;
    double z[2];
} tTiChorusSection;

// tiEffects notes §26e: one microphone's side of the Rotary Speaker
typedef struct {
    tTiChorusPole shelf, high;
    tTiChorusTap  direct, echo[5];
    float         line[TI_CHORUS_TAPS], room[TI_CHORUS_TAPS];
    double        before, now;
} tTiRotarySide;

typedef struct {
    double           rate;
    uint32_t         left;                         // samples to the next control step
    bool             set;                          // false: the next step jumps instead of gliding
    double           distance, speed[2];           // smoothed settings
    double           phase[3];                     // cycles
    float            line[2][TI_CHORUS_TAPS];
    uint32_t         at;
    tTiChorusTap     tap[2][3];
    tTiChorusPole    low[2], high[2];
    tTiChorusSection tone[2];
    double           gain[4], gainStep[4];         // dry and the wet voices
    double           split;                        // the crossover's coefficient
    double           lowSplit, highSplit;          // the rotors' two corners
    // the Rotary Speaker
    uint32_t         stride, skip;
    tTiChorusSection band[2], drumHigh;
    tTiChorusPole    drumShelf, drumLow;
    float            drum[TI_CHORUS_TAPS];
    tTiChorusTap     drumDirect, drumEcho[3];
    tTiRotarySide    side[2];
    double           level[8], levelStep[8];
} tTiChorus;

void ti_chorus_init(tTiChorus * c, double rate);
void ti_chorus_reset(tTiChorus * c);
bool ti_chorus_runs(const uint8_t * pageA);            // one of these types, and not a setting that passes the sound through
void ti_chorus_render(tTiChorus * c, const uint8_t * pageA, float * left, float * right, uint32_t frames);
double ti_chorus_type_rate(uint8_t type, double dial); // Hz
double ti_chorus_split_hz(double dial);

#endif // __TI_CHORUS_H__
