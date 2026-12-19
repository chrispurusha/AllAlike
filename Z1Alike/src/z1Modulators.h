/*
 * Z1Alike - the modulators: EG 1-4 and LFO 1-4.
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
// Notes: Docs/code-notes/z1Modulators.md - "// notes §k" refers there.

#ifndef __Z1_MODULATORS_H__
#define __Z1_MODULATORS_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_MOD_EGS     (4)
#define Z1_MOD_LFOS    (4)

// notes §9: a modulation source, a mod source number, and its intensity, -99..99
typedef struct {
    int    source;
    double intensity;
} tZ1Route;

// notes §1: one of EG 1-4, levels -1..1, times the panel's 0..99
typedef struct {
    double   start, attackLevel, breakPoint, sustain, releaseLevel;
    uint32_t attack, decay, slope, release;
    double   velocityLevel;   // -99..99, notes §7
    double   velocityTime[4]; // -99..99 for Attack, Decay, Slope, Release, notes §8
    double   keyTime[4];      // -99..99, the same four, notes §8a
    tZ1Route levelMod;        // notes §9: EG Level Mod, EG Time Mod, then each segment's own from one source
    tZ1Route timeMod;
    int      nodeSource;
    double   nodeIntensity[4];
} tZ1ModEgSound;

typedef enum {
    eZ1ModEgIdle = 0,
    eZ1ModEgAttack,
    eZ1ModEgDecay,
    eZ1ModEgSlope,
    eZ1ModEgSustain,
    eZ1ModEgRelease,
    eZ1ModEgDone
} tZ1ModEgStage;

typedef struct {
    tZ1ModEgStage stage;
    double        level, from, to, ms, length;      // ms: into the segment; length: the segment's
    double        gain;                             // notes §7: from the note's velocity
    double        velocity, note;                   // notes §8: the note's, for its segments' times
    double        levelDrop;                        // notes §9: -1..0, what the level modulation takes away
    double        timeSteps[4];                     // notes §9
    double        share;                            // the part of its time the segment takes (voices notes §48)
    bool          dwell;                            // a zero-time segment, holding its end level a tick (notes §2a)
    double        value;                            // level x gain: what it modulates by
} tZ1ModEg;

// notes §3: one of LFO 1-4
typedef struct {
    uint32_t wave;      // 0..31
    uint32_t keySync;   // notes §12: 0 Off, 1 by Timbre, 2 by Voice
    uint32_t mode;      // ON, OFF, BOTH
    uint32_t frequency; // 0..199
    double   offset;    // -1..1
    uint32_t delay;     // 0..99
    int32_t  fade;      // -99..99
    int32_t  ampSource; // Amplitude Mod.Source, a mod source number (voices notes §26)
    double   ampIntensity;
    int32_t  keyTrack;  // notes §3a: Frequency KBD TRK, -99..99
    double   freqCc1;   // Frequency CC#1 Control, -99..99
    int32_t  freqSource;
    double   freqIntensity;
    tZ1Route freqMod2;      // notes §10
    double   syncHz;        // notes §11: MIDI Sync's rate, 0 when it runs by Frequency
} tZ1ModLfoSound;

typedef struct {
    uint16_t phase;
    uint16_t previous;   // the phase a tick before: the random waves draw at its crossings
    uint16_t random;     // notes §4: the random register
    uint16_t startPhase; // notes §4a: TRI Random's, drawn at each sync
    int16_t  raw;        // the wave this tick
    int32_t  delayCount; // notes §6: ticks of Delay to go; negative, a Delay before fading out
    int32_t  fadeLevel;  // 0..0x7FFF
    double   ticks;      // fractions of a tick to come
    double   value;
} tZ1ModLfo;

// velocity 0..1, used only as the key goes down
void z1_mod_eg_gate(tZ1ModEg * eg, const tZ1ModEgSound * sound, bool on, double velocity, double note);
// notes §9: the three sources now, -1..1
void z1_mod_eg_modulate(tZ1ModEg * eg, const tZ1ModEgSound * sound, double level, double time, double node);
void z1_mod_eg_start_at(tZ1ModEg * eg, const tZ1ModEgSound * sound, double value);   // voices notes §48
double z1_mod_eg_advance(tZ1ModEg * eg, const tZ1ModEgSound * sound, double ms);

void z1_mod_lfo_start(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound, uint32_t seed);
void z1_mod_lfo_sync(tZ1ModLfo * lfo);   // notes §12: back to the start of its wave
// frequencyMod -0x7FFF..0x7FFF (notes §3a)
double z1_mod_lfo_advance(tZ1ModLfo * lfo, const tZ1ModLfoSound * sound, double ms, int32_t frequencyMod);
int32_t z1_mod_lfo_key_track(int32_t keyTrack, double note);
int32_t z1_mod_word(double v);
uint16_t z1_mod_random(uint16_t r);   // notes §4: the instrument's 16-bit random register, one step

// notes §5: semitones at a pitch modulation intensity, -99..99
double z1_pitch_intensity(double intensity);

#endif // __Z1_MODULATORS_H__
