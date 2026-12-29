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

#include "pzLfo.h"
#include "pzParts.h"
#include "synthlibSynthParts.h"

#define DELAY_TICKS       (7500.0)   // notes §2: Delay 99
#define FADE_TICKS        (5.0)      // a step of Fade up to 50
#define FADE_LONG         (147.6)    // Fade 51
#define FADE_LONG_STEP    (23.1)     // and a step above it
#define PICK_START        (0.10)     // notes §1: the Guitar wave's bend begins, peaks and is let go
#define PICK_TOP          (0.68)
#define PICK_END          (0.93)
#define RATE_REACH        (8.0)
#define PHASE_STEPS       (65536.0)  // notes §3: a cycle

#define COUNT(a)    ((int)(sizeof(a) / sizeof((a)[0])))

double pz_along(const double(*points)[2], int count, double x) {
    int    i     = 1;

    while ((i < count - 1) && (x > points[i][0])) {
        i++;
    }
    double share = (x - points[i - 1][0]) / (points[i][0] - points[i - 1][0]);

    return points[i - 1][1] + (pz_limit(share, 0.0, 1.0) * (points[i][1] - points[i - 1][1]));
}

double pz_pitch_intensity(double intensity) {   // notes §4: finer for vibrato, two octaves at the end
    static const double kSemitones[][2] = {{0, 0}, {6, 0.1875}, {19, 1}, {43, 4}, {75, 12}, {99, 24}};

    return copysign(pz_along(kSemitones, COUNT(kSemitones), fabs(intensity)), intensity);
}

double pz_lfo_moved(double step, double least, double most, double by) {
    by    = pz_clip(by);
    step += by * ((by < 0.0) ? step : (fmin(most, RATE_REACH * fmax(step, least)) - step));
    return floor(step * PHASE_STEPS) / PHASE_STEPS;
}

static double turned(double phase, double by) {   // phase and by in cycles, back into 0..1
    phase += by;
    return phase - floor(phase);
}

static double tri(double phase) {   // 0, up to 1, down to -1, back
    return pz_triangle(pz_wrap(2.0 * phase));
}

static double saw(double phase) {   // 0 up to 1, then from -1
    return pz_wrap(2.0 * phase);
}

static double steps(double x, int levels, double span) {   // -1..1 in equal levels, changing where x crosses equal parts of span
    double at = floor(((x / span) + 1.0) * 0.5 * (levels - 2)) + 1.0;

    return ((2.0 * pz_limit(at, 0.0, levels - 1.0)) / (levels - 1.0)) - 1.0;
}

static double cube(double x) {   // 0..1 to -1..1, slow to leave the bottom
    return (2.0 * x * x * x) - 1.0;
}

static double pick(double phase) {   // notes §1: a string bent and let go
    if (phase < PICK_TOP) {
        return -cos(M_PI * pz_limit((phase - PICK_START) / (PICK_TOP - PICK_START), 0.0, 1.0));
    }
    return cos(M_PI * pz_limit((phase - PICK_TOP) / (PICK_END - PICK_TOP), 0.0, 1.0));
}

static double peak(double phase, double drawn) {   // a triangle whose peaks come early or late
    double half = turned(2.0 * phase, 0.0);
    double top  = 0.5 + (0.375 * drawn);
    double y    = (half < top) ? (half / top) : ((1.0 - half) / (1.0 - top));

    return (phase < 0.5) ? y : -y;
}

static double wave(const tPzLfo * lfo, uint32_t which) {
    double p = lfo->phase;

    switch (which) {
        case ePzLfoSine:
            return sin(2.0 * M_PI * p);

        case ePzLfoSine180:
            return -sin(2.0 * M_PI * p);

        case ePzLfoSine90:
            return cos(2.0 * M_PI * p);

        case ePzLfoSine270:
            return -cos(2.0 * M_PI * p);

        case ePzLfoTri90:
            return tri(turned(p, 0.25));

        case ePzLfoTri180:
            return -tri(p);

        case ePzLfoTri270:
            return -tri(turned(p, 0.25));

        case ePzLfoSawUp:
            return saw(p);

        case ePzLfoSawUp180:
            return (2.0 * p) - 1.0;

        case ePzLfoSawDown:
            return -saw(p);

        case ePzLfoSawDown180:
            return 1.0 - (2.0 * p);

        case ePzLfoSquare:
            return (p < 0.5) ? 1.0 : -1.0;

        case ePzLfoSquare180:
            return (p < 0.5) ? -1.0 : 1.0;

        case ePzLfoRandomTri:
        case ePzLfoRandomTri2:
            return tri(p) * lfo->chance;

        case ePzLfoRandomSquare:
            return (p < 0.5) ? lfo->before : -lfo->before;

        case ePzLfoRandomSteps:
            return lfo->drawn;

        case ePzLfoRandomPeak:
        case ePzLfoRandomPeak2:
            return peak(p, lfo->drawn);

        case ePzLfoGrowl:
        {
            double up = 0.5 * (1.0 - cos(2.0 * M_PI * p));

            return 1.0 - (2.0 * up * up);
        }

        case ePzLfoGuitar:
            return pick(p);

        case ePzLfoStepTri4:
            return steps(tri(p), 4, 2.0 / 3.0);

        case ePzLfoStepSaw4:
            return steps(saw(p), 4, 0.5);

        case ePzLfoStepTri3:
            return steps(tri(p), 3, 0.5) * ((fabs(tri(p)) < 0.5) ? 0.0 : 1.0);

        case ePzLfoStepSaw6:
            return steps(saw(p), 6, 2.0 / 3.0);

        case ePzLfoCubeUp:
            return cube(p);

        case ePzLfoCubeDown:
            return cube(1.0 - p);

        case ePzLfoCubeTri:
            return tri(p) * tri(p) * tri(p);

        case ePzLfoCubeHump:
            return cube(0.5 * (1.0 - tri(turned(p, 0.25))));

        case ePzLfoRandomVector:
            return lfo->before + ((lfo->drawn - lfo->before) * turned(2.0 * p, 0.0));

        case ePzLfoRandomStart:
            return tri(turned(p, lfo->start));

        default:
            return tri(p);
    }
}

// notes §1: the random waves draw at the start of a cycle, or at both its halves
static void draw(tPzLfo * lfo, uint32_t which) {
    bool second = lfo->phase >= 0.5;
    bool once   = (which == ePzLfoRandomTri) || (which == ePzLfoRandomSquare) || (which == ePzLfoRandomPeak);

    if ((second != lfo->second) && !(once && second)) {
        lfo->before = lfo->drawn;
        lfo->chance = pz_wander(lfo->chance, &lfo->seed);
        lfo->drawn  = pz_wander_signed(lfo->chance);
    }
    lfo->second = second;
}

void pz_lfo_sync(tPzLfo * lfo) {
    lfo->phase  = 0.0;
    lfo->part   = 0.0;
    lfo->second = true;                                           // so that the random waves draw
    lfo->hold   = true;
    lfo->start  = 0.5 * (1.0 + synthlib_next_random(&lfo->seed)); // of no matter before pz_lfo_start() has seeded it
}

void pz_lfo_start(tPzLfo * lfo, const tPzLfoSet * s, bool sync, uint32_t seed) {
    if (lfo->seed == 0) {   // once: a voice's draws go on from note to note
        lfo->seed   = seed | 1u;
        lfo->start  = 0.5 * (1.0 + synthlib_next_random(&lfo->seed));
        lfo->chance = 0.5 * (1.0 + synthlib_next_random(&lfo->seed));
        lfo->drawn  = pz_wander_signed(lfo->chance);
        lfo->before = pz_wander_signed(2.0 * lfo->chance);   // the one it would have followed
    }

    if (sync) {
        pz_lfo_sync(lfo);
    }
    lfo->wait   = s->stopped ? 0 : (int32_t)(DELAY_TICKS * pz_share_up(s->delay));
    lfo->fading = (s->fade > 0) ? 1 : (((s->fade < 0) && !s->stopped) ? -1 : 0);
    lfo->level  = (lfo->fading > 0) ? 0.0 : 1.0;
    draw(lfo, s->wave);
    lfo->raw    = wave(lfo, s->wave);
}

static void fade(tPzLfo * lfo, int32_t dial) {   // notes §2
    double size = fmin(99.0, fabs((double)dial));

    if (lfo->fading != 0) {
        lfo->level  = pz_limit(lfo->level + (lfo->fading / ((size <= 50.0) ? (FADE_TICKS * fmax(size, 0.2)) : (FADE_LONG + (FADE_LONG_STEP * (size - 51.0))))), 0.0, 1.0);
        lfo->fading = ((lfo->level <= 0.0) || (lfo->level >= 1.0)) ? 0 : lfo->fading;
    }
}

double pz_lfo_advance(tPzLfo * lfo, const tPzLfoSet * s, double ticks, double step) {
    lfo->part += ticks;

    while (lfo->part >= 1.0) {
        lfo->part -= 1.0;

        if (s->stopped) {
            continue;
        }

        if (lfo->wait > 0) {
            lfo->wait--;
        }

        if (lfo->wait == 0) {
            fade(lfo, s->fade);
        } else if (lfo->fading >= 0) {   // the wave waits with it; one that will fade out runs
            continue;
        }

        if (!lfo->hold) {
            lfo->phase = turned(lfo->phase, step);
        }
        lfo->hold  = false;
        draw(lfo, s->wave);
        lfo->raw   = wave(lfo, s->wave);
    }
    double offset = pz_clip(s->offset);

    lfo->value = pz_clip((lfo->raw * (1.0 - fabs(offset))) + offset) * lfo->level;   // notes §2: Offset leaves the wave less room
    return lfo->value;
}
