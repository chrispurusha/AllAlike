/*
 * ProphAlike and Z1Alike - an LFO: its waves, its Delay and its Fade.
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
// Notes: Docs/code-notes/pzLfo.md - "// notes §k" refers there.

#ifndef __PZ_LFO_H__
#define __PZ_LFO_H__

#include <stdbool.h>
#include <stdint.h>

// notes §1: the waves, as both products number them
typedef enum {
    ePzLfoSine,
    ePzLfoSine180,
    ePzLfoSine90,
    ePzLfoSine270,
    ePzLfoTri,
    ePzLfoTri90,
    ePzLfoTri180,
    ePzLfoTri270,
    ePzLfoSawUp,
    ePzLfoSawUp180,
    ePzLfoSawDown,
    ePzLfoSawDown180,
    ePzLfoSquare,
    ePzLfoSquare180,
    ePzLfoRandomTri,
    ePzLfoRandomTri2,
    ePzLfoRandomSquare,
    ePzLfoRandomSteps,
    ePzLfoRandomPeak,
    ePzLfoRandomPeak2,
    ePzLfoGrowl,
    ePzLfoGuitar,
    ePzLfoStepTri4,
    ePzLfoStepSaw4,
    ePzLfoStepTri3,
    ePzLfoStepSaw6,
    ePzLfoCubeUp,
    ePzLfoCubeDown,
    ePzLfoCubeTri,
    ePzLfoCubeHump,
    ePzLfoRandomVector,
    ePzLfoRandomStart
} tPzLfoWave;

typedef struct {
    uint32_t wave;
    bool     stopped;    // the value it had as the note began, held
    double   delay;      // 0..99
    int32_t  fade;       // -99..99, below 0 out
    double   offset;     // -1..1
} tPzLfoSet;

typedef struct {
    double   phase;         // 0..1
    double   start;         // notes §1: where Random Start's cycle begins
    double   part;          // of a tick, to come
    double   chance;        // pzParts notes §8: what the random waves draw, 0..1
    double   drawn, before; // the same, -1..1, and the one it follows
    bool     second;        // in the second half of its cycle
    bool     hold;          // the tick after a sync leaves the phase alone
    uint32_t seed;
    int32_t  wait;          // ticks of Delay to go
    double   level;         // the fade's, 0..1
    int      fading;        // 1 in, -1 out, 0 done
    double   raw, value;
} tPzLfo;

void pz_lfo_start(tPzLfo * lfo, const tPzLfoSet * s, bool sync, uint32_t seed);
void pz_lfo_sync(tPzLfo * lfo);   // back to the start of its wave
// ticks: how many have passed, in fractions; step: cycles a tick
double pz_lfo_advance(tPzLfo * lfo, const tPzLfoSet * s, double ticks, double step);

// notes §3: a rate, moved -1..1 by its modulation, up to eight times as fast or down to a stand
double pz_lfo_moved(double step, double least, double most, double by);

// notes §4: semitones at a pitch modulation intensity, -99..99
double pz_pitch_intensity(double intensity);

// a value along straight lines through points, each {x, y}
double pz_along(const double(*points)[2], int count, double x);

#endif // __PZ_LFO_H__
