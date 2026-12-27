/*
 * TiAlike - the oscillators.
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
// Notes: Docs/code-notes/tiOsc.md - "// notes §k" refers there.

#ifndef __TI_OSC_H__
#define __TI_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define TI_WAVE_SIZE     (2048)
#define TI_WAVE_MIPS     (10)
#define TI_WAVE_COUNT    (64)

// Builds the tables once; call before any audio
void ti_osc_init(void);

// One sample of a wave (0 sine, 1 triangle, 2.. spectral) at phase 0..1, band-limited for increment
double ti_osc_wave(int wave, double phase, double increment);

// notes §1: the classic oscillator. shape 0..127 runs wave > saw > pulse, width 0..127
double ti_osc_classic(int wave, double shape, double width, double phase, double increment, bool steady);   // steady: notes §2b

// notes §2c: restarted by another oscillator whenever that one wraps, both at steady pitches; only where the long corrections are built in
double ti_osc_classic_synced(int wave, double shape, double width, double phase, double increment, double masterPhase, double masterIncrement, double restart);
bool ti_osc_long_edges(void);

typedef enum {
    eTiFmRaised,
    eTiFmTriangle,
    eTiFmValue,
    eTiFmWave
} tTiFmShape;

// notes §9c: what Osc 2 takes from its voice for one sample
typedef struct {
    double     phase;       // where it starts
    double     clockStep;   // of its own points, for each of Osc 1's
    double     phaseStep;   // a point, without FM
    double     swing;       // FM: how far the step moves, as a share of itself
    tTiFmShape fm;
    double     modulator;   // for eTiFmValue
    int        wave;        // for eTiFmWave: Osc 1's
    double     shape;
} tTiOscSecond;

// notes §9: the classic oscillator with Anti-alias off - the instrument's own points, filter and interpolation
typedef struct {
    double       point[5];                                    // the newest point first
    double       out[2];                                      // the filter's last two outputs, older first
    double       place;                                       // points into the cycle, last pass
    int          points;                                      // per cycle, frozen while a cycle plays
    double       ratio;                                       // synced: the slave's frequency over the master's, whose phase drives it; 0 when free
    bool         synced;                                      // notes §9: made on the master's points (the ratio may be negative under FM)
    bool         second;                                      // notes §9c: Osc 2 beside Osc 1, on its points
    bool         turned;                                      // notes §9c: Osc 2 has begun a new cycle since this was last cleared
    tTiOscSecond next;
    double       clock;                                       // notes §9c: Osc 2's own, 0..1 to its next point
    double       ownPoint, ownBefore;                         // notes §9c: its last two points
    double       master, masterInc, slave, slaveInc, restart; // notes §9: synced, both phases at the sample's start and their steps
    double       subPoint[5];                                 // notes §9: the sub square on the same points, flipping at each wrap
    double       subOut[2];
    double       subSign;
    double       taken;                                 // notes §9a: the place the newest point was given
    bool         takenSet;
    bool         started;
} tTiOscPoints;

int ti_osc_points_per_cycle(double frequency, double rate);
double ti_osc_classic_points(tTiOscPoints * g, int points, int wave, double shape, double width, double phase, double increment);
// notes §9: Osc 2 synced to Osc 1, made on Osc 1's points; Osc 1's phase and increment, then Osc 2's
double ti_osc_classic_points_synced(tTiOscPoints * g, int points, int wave, double shape, double width, double phase, double increment, double slavePhase, double slaveIncrement, double restart);
// notes §9: the sub square made on the same points as the last call, -1..1
// notes §9d: a Classic Osc 1 as FM Mode 2 reads it, the saw at `saw` and the wave at `phase`
double ti_osc_fm_wave(int wave, double shape, double saw, double phase, double increment);
// notes §9c: the clock and phase steps, with the instrument's own rounding
void ti_osc_second_steps(tTiOscSecond * second, int masterPoints, int ownPoints, double masterIncrement, double increment);
// notes §9c: Osc 2 with Sync off, beside Osc 1 whatever its type; Osc 1's points, phase and increment
double ti_osc_classic_points_second(tTiOscPoints * g, int points, int wave, double shape, double width, double phase, double increment, const tTiOscSecond * second);

double ti_osc_points_sub(const tTiOscPoints * g);

// notes §10: Osc 3 with Anti-alias off - the plain wave averaged over each sample's span of phase
double ti_osc_box_saw(double phase, double increment);
double ti_osc_box_pulse(double phase, double increment, double duty);
double ti_osc_classic_box(int wave, double shape, double width, double phase, double increment);

// notes §5a: a wavetable loaded by the user, built as the instrument's are; Wave 100 on Osc 1 or Osc 2 reads it
#define TI_WAVETABLE_USER       (100)     // Osc 1's; Osc 2's is the next
#define TI_USER_TABLE_FRAMES    (256)

typedef struct {
    int   frames, size;
    float data[];
} tTiUserTable;

tTiUserTable * ti_osc_user_table(const float * cycles, int frames, int cycle);
void ti_osc_user_table_free(tTiUserTable * u);
const float * ti_osc_user_table_cycle(const tTiUserTable * u, int frame);
void ti_osc_set_user_tables(const tTiUserTable * osc1, const tTiUserTable * osc2);

// notes §4: the HyperSaw, up to nine saws set against one another
#define TI_HYPER_SAWS    (9)

typedef struct {
    int    count;
    double ratio[TI_HYPER_SAWS];   // of the note's frequency
    double gain[TI_HYPER_SAWS];
} tTiHyper;

void ti_osc_hyper(double density, double spread, tTiHyper * h);
// notes §4a: subVolume (0..127) crossfades each saw into a square an octave below it; odd tracks each saw's half of that square
double ti_osc_hyper_sample(const tTiHyper * h, double * phases, bool * odd, double increment, double subVolume, bool steady);

// notes §11: what the band-limited shapes miss of the instrument's top, put right over five samples
typedef enum {
    eTiToneClassic = 0,
    eTiToneHyper,
    eTiToneCount
} eTiTone;

#define TI_TONE_GAP     (4)
#define TI_TONE_PAST    (4 * TI_TONE_GAP)

typedef struct {
    double h[3];   // the middle, the pair beside it and the outer pair
    int    gap;    // samples between them
} tTiTone;

typedef struct {
    double past[TI_TONE_PAST];
    int    at;
} tTiTonePast;

void ti_osc_tone(eTiTone which, double rate, tTiTone * t);
double ti_osc_tone_run(const tTiTone * t, tTiTonePast * p, double x);

// notes §5: the Wavetable oscillator. index 0..127 runs through the table's frames, smooth 0..127 (Smooth)
// The tables are built once, on a thread of their own that ti_osc_init() starts; until a table is ready
// it plays silence. An offline render waits for them first.
void ti_osc_wavetables_start(void);
void ti_osc_wavetables_wait(void);
double ti_osc_wavetable_weight(double between, double smooth);
double ti_osc_wavetable(int table, double index, double smooth, double phase, double increment);

// notes §6: Wave PWM - the table read twice, the copies' rates from Detune, offset by Pulse Width
void ti_osc_pwm_detune(double detune, double * down, double * up);   // the two copies' rates, against the note's
double ti_osc_wave_pwm(int table, double index, double smooth, const double twin[2], double width, double increment);

// notes §7-§8: Grain and Formant. k: how much faster than the note the wave is read within a grain
double ti_osc_grain_window(double x);
double ti_osc_grain(int table, double index, double smooth, double k, double phase, double increment);
// grain: the half-rate phase, then streams A and B's detune drift (cycles); k: A's and B's
double ti_osc_grain_pair(int table, double index, double smooth, const double k[2], const double grain[3], double increment);

double ti_osc_sine(double phase);
double ti_osc_triangle(double phase);
double ti_osc_saw(double phase, double increment, bool steady);
double ti_osc_square(double phase, double increment, bool steady);
double ti_osc_pulse(double phase, double increment, double duty, bool steady);

#endif // __TI_OSC_H__
