/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osBody.md - "// notes §k" refers there.

#ifndef __OS_BODY_H__
#define __OS_BODY_H__

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    eOsBodyDriveSoft = 0,   // notes §6: soft saturation after the oscillator
    eOsBodyDriveCrush,      // mixed with a sine of seven levels
    eOsBodyDriveSaw,        // mixed with a full saw
    eOsBodyDriveHum,        // mixed with a saw of six harmonics
    eOsBodyDriveThird,      // its third harmonic added
    eOsBodyDriveWave,       // notes §12: mixed with one cycle of a wave file
    eOsBodyDriveCount
} tOsBodyDrive;

// A kick body in plain units
typedef struct {
    double        startHz, endHz;               // notes §2: the sweep
    double        sweepMs;                      // how long it takes
    double        curve;                        // 0.01..1: its shape
    bool          hard;                         // notes §3: the exponential sweep, with its chirp and its first 5 ms pushed
    double        chirp;                        // 0.1..1.4: Hard's chirp lasts 150 ms x this
    double        deepHz;                       // notes §4: the pitch falls this much more, over Hold + Decay
    double        attackMs, holdMs, decayMs;    // notes §5
    double        phase;                        // 0..1 of a cycle, where the cosine starts
    double        drive;                        // notes §6: 0..6
    tOsBodyDrive  driveMode;
    double        lowCutHz;                     // notes §7: 0 is off
    double        fadeMs, fadeWidthMs, fadeCut; // notes §8: the dip under a click
    const float * wave;                         // notes §12: Wave's cycle, mono; NULL mixes in a sine
    uint32_t      waveFrames;
    bool          floatMath;                    // notes §13: the Classic sweep and Deep in 32-bit float (Precision 32-bit)
} tOsBody;

uint32_t os_body_frames(const tOsBody * b, double rate);
void os_body_round(tOsBody * b);   // notes §10: every setting to 32-bit float
// notes §1: the body, mono, peak 0.707 before drive; out holds os_body_frames()
void os_body_render(const tOsBody * b, double rate, float * out, uint32_t frames);
// notes §11: the same at 4x, filtered down - what the drive makes above half the rate is not folded back
bool os_body_render_clean(const tOsBody * b, double rate, float * out, uint32_t frames);

#endif // __OS_BODY_H__
