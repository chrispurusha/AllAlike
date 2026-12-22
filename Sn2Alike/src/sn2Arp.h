/*
 * Sn2Alike - the arpeggiator.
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
// Notes: Docs/code-notes/sn2Arp.md - "// notes §k" refers there.

#ifndef __SN2_ARP_H__
#define __SN2_ARP_H__

#include <stdbool.h>
#include <stdint.h>

#define SN2_ARP_KEYS      (32)
#define SN2_ARP_EVENTS    (128)
#define SN2_ARP_CYCLE     (2 * SN2_ARP_KEYS * 4)   // notes §3: up and down over four octaves
#define SN2_ARP_MONO      (181)
#define SN2_ARP_POLY      (192)

// notes §2: a stored pattern - the keys a mono one names, its steps, where they start in gSn2ArpSteps
typedef struct {
    uint8_t  notes;
    uint8_t  steps;
    uint16_t first;
} tSn2ArpPattern;

// notes §2: a key number 1-12 (mono) or semitones -36..36 (poly), and the step byte
typedef struct {
    int8_t  note;
    uint8_t step;
} tSn2ArpStep;

extern const tSn2ArpPattern gSn2ArpMono[SN2_ARP_MONO];
extern const tSn2ArpPattern gSn2ArpPoly[SN2_ARP_POLY];
extern const tSn2ArpStep    gSn2ArpSteps[];

// The arpeggiator's settings, in the program's own terms (notes §1)
typedef struct {
    bool on;
    int  bank;           // 0 Mono, 1 Poly, 2 User
    int  pattern;        // 0..127
    int  sync;           // 0 Off, 1 32nd triplet .. 34 8 bars dotted
    int  gate;           // 0..3: 25, 50, 75, 99%
    int  octaves;        // 1..4
    int  fill;           // 0 Off-Up, On-Up, Off-Down, On-Down, Off-Played, 5 On-Played
    int  velocity;       // 0 Played, 1 Full, 2 Half, 3 Programmed
    bool keysync;
    int  quantise;       // 0 Off, 1..4 Mode 1..4
    bool latch;
    bool latchPattern;   // Latch type Pattern: stops at the end of the pattern once the keys are up
    bool constant;       // notes §7: a poly pattern at its own pitch, one note a step
    bool mute;           // notes §7: runs, silent
    int  transpose;      // notes §8: semitones, on every note
} tSn2ArpSettings;

// A note the arpeggiator starts or stops, at a frame of the span it was run over
typedef struct {
    uint32_t frame;
    uint8_t  note;
    float    velocity;
    bool     on;
} tSn2ArpEvent;

typedef struct {
    uint8_t  key[SN2_ARP_KEYS];        // in the order played, latched ones included
    float    keyVelocity[SN2_ARP_KEYS];
    bool     keyDown[SN2_ARP_KEYS];
    uint32_t keys;
    bool     replace;                  // latched: the next key starts a new set
    bool     running;
    bool     stopAtEnd;                // notes §6: Latch type Pattern, keys up
    bool     fresh;                    // notes §3: the next step starts the pattern
    bool     starting;                 // notes §5: waiting for the clock's next tick to begin
    double   clock;                    // notes §5: the free-running clock, the part of a tick gone
    bool     restart;                  // notes §5: Keysync, at the next step
    bool     changed;                  // notes §3: the keys changed since the last step
    double   tick;                     // ticks into the current step, 24 a beat
    uint32_t stepTicks;
    uint32_t step;                     // a stored pattern's step, or the place in an algorithm's cycle
    uint32_t cycle;                    // cycles completed: the octave, and notes §4's alternation
    uint32_t picks;                    // notes §3: random notes chosen
    int      lastKey, lastOctave;      // notes §3: the note last chosen
    int      lastPick;                 // pattern 9's
    uint8_t  pool[SN2_ARP_KEYS];       // pattern 10's keys still to come
    uint32_t poolCount;
    uint16_t random;                   // notes §3
    uint8_t  sounding[SN2_ARP_KEYS];
    uint32_t soundingCount;
    double   offTick;                  // when they stop, ticks into the step; below 0 not this step
} tSn2Arp;

void sn2_arp_reset(tSn2Arp * a);
// A key into the arpeggiator; anything it starts or stops at once goes to events at frame 0. Returns how many
uint32_t sn2_arp_key(tSn2Arp * a, const tSn2ArpSettings * s, uint8_t note, float velocity, bool down, tSn2ArpEvent * events);
// Runs it over frames at the host's rate and tempo; fills events (at most SN2_ARP_EVENTS) and returns how many
uint32_t sn2_arp_run(tSn2Arp * a, const tSn2ArpSettings * s, uint32_t frames, double rate, double bpm, tSn2ArpEvent * events);
// notes §6: the keys held only by a latch let go
uint32_t sn2_arp_let_go(tSn2Arp * a, tSn2ArpEvent * events);
// Stops it, every note it has sounding into events; returns how many
uint32_t sn2_arp_stop(tSn2Arp * a, tSn2ArpEvent * events);

#endif // __SN2_ARP_H__
