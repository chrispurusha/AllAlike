/*
 * Z1Alike - the arpeggiator, as the instrument plays it.
 *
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
// Notes: Docs/code-notes/z1Arp.md - "// notes §k" refers there.

#ifndef __Z1_ARP_H__
#define __Z1_ARP_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_ARP_PATTERNS             (20)  // UP, DOWN, ALT1, ALT2, RANDOM, U1-1 .. U3-5
#define Z1_ARP_FIRST_USER           (5)
#define Z1_ARP_RECORD               (256) // notes §2: one pattern, as the instrument stores it
#define Z1_ARP_STEPS                (36)
#define Z1_ARP_STEP_BYTES           (6)
#define Z1_ARP_TONES                (10)
#define Z1_ARP_KEYS                 (32)
#define Z1_ARP_PENDING              (128)
#define Z1_ARP_TICKS_PER_QUARTER    (24.0)
#define Z1_ARP_RESOLUTIONS          (6)   // 16T, 16, 8T, 8, 4T, 4

// notes §2: where each setting sits in a record
enum {
    kZ1ArpName      = 0,  // 16 characters
    kZ1ArpKind      = 16, // 0-4 the fixed patterns, 5 a user pattern
    kZ1ArpSort      = 18,
    kZ1ArpTop       = 19, // the scan zone
    kZ1ArpBottom    = 20,
    kZ1ArpVelocity  = 21, // 1..127, 128 the key's own, 129 each step's
    kZ1ArpGate      = 24, // 0..100 %, 101 each step's
    kZ1ArpSwing     = 27, // signed, -50..50 %
    kZ1ArpLength    = 29, // 1..36
    kZ1ArpType      = 30, // As Played, Fill, Running Up, Up & Down
    kZ1ArpOctMotion = 31, // Up, Down, Both, Parallel
    kZ1ArpSteps     = 40  // 36 x Z1_ARP_STEP_BYTES
};
// notes §2: a step's bytes
enum {
    kZ1ArpStepTonesHigh = 0,   // tones 8-9
    kZ1ArpStepTonesLow  = 1,   // tones 0-7
    kZ1ArpStepPitch     = 2,   // signed semitones
    kZ1ArpStepFlam      = 3,   // signed
    kZ1ArpStepVelocity  = 4,   // 1..127, 128 the key's own
    kZ1ArpStepGate      = 5    // 0 off, 1..100 %, 101 legato
};
#define Z1_ARP_VELOCITY_KEY     (128)
#define Z1_ARP_VELOCITY_STEP    (129)
#define Z1_ARP_GATE_STEP        (101)
#define Z1_ARP_GATE_LEGATO      (101)

void z1_arp_factory(uint8_t records[Z1_ARP_PATTERNS][Z1_ARP_RECORD]);   // notes §13: the patterns a new instance has

// What the arpeggiator plays from, this block - the program's settings and the selected pattern
typedef struct {
    bool            on;
    int             pattern;      // 0..19
    const uint8_t * record;       // that pattern's record
    int             octaves;      // 1..4
    bool            latch;
    bool            keySync;
    bool            synced;       // the host plays: the grid is its song position (notes §3)
    int             resolution;   // 0..5
    int             velocityKnob; // -127..127, 0 the pattern's own (notes §8)
    int             gateKnob;
    int             timing;       // notes §12: 0 exact, 1 the Z1's latency, 2 its jitter, 3 both
    double          ticksPerMs;
} tZ1ArpSettings;

// tick: when, on the caller's clock; velocity 1..127, 0 for a note-off
typedef void (*tZ1ArpEmit)(void * user, double tick, int note, int velocity);

// a note a step has decided on, waiting for its onset (notes §10: a flam delays it)
typedef struct {
    int    note, velocity, tone;
    double on, off;
    double at;   // the onset before any lateness (notes §12)
} tZ1ArpScheduled;

typedef struct {
    uint8_t         key[Z1_ARP_KEYS]; // in the order they came
    uint8_t         keyVelocity[Z1_ARP_KEYS];
    bool            keyHeld[Z1_ARP_KEYS];
    int             keyCount;
    double          origin;  // the grid's step 0, in ticks (notes §3)
    double          cursor;  // every step before this has played
    double          hold;    // no step sounds before this: the last one's flam is still running (notes §10)
    int64_t         base;    // the grid step a user pattern's step 1 fell on (notes §7)
    bool            restart; // Key Sync: the next step starts the pattern again
    bool            fresh;   // notes §4: switched on, the first keys wrap within one octave
    bool            cleared; // notes §4: new keys cleared the latched ones, as after a pause
    uint32_t        place;   // fixed patterns: the position counter (notes §4)
    uint16_t        random;  // notes §6
    uint32_t        randomSeed;
    uint32_t        noise;   // notes §12
    int             pendingNote[Z1_ARP_PENDING];
    double          pendingOff[Z1_ARP_PENDING];
    int8_t          pendingTone[Z1_ARP_PENDING]; // a legato step's tone, held until that tone plays again (notes §9)
    int             pendingCount;
    tZ1ArpScheduled scheduled[Z1_ARP_PENDING];
    int             scheduledCount;
} tZ1Arp;

void z1_arp_reset(tZ1Arp * a, double now);
// A key the arpeggiator takes, at tick now (notes §7)
void z1_arp_key(tZ1Arp * a, const tZ1ArpSettings * s, int note, int velocity, bool down, double now, tZ1ArpEmit emit, void * user);
// Plays everything due before tick to
void z1_arp_advance(tZ1Arp * a, const tZ1ArpSettings * s, double to, tZ1ArpEmit emit, void * user);
// Ends whatever is sounding, at tick now, and forgets the keys
void z1_arp_stop(tZ1Arp * a, double now, tZ1ArpEmit emit, void * user);
void z1_arp_shift(tZ1Arp * a, double ticks);
void z1_arp_unlatch(tZ1Arp * a);
double z1_arp_step_clocks(int resolution);

#endif // __Z1_ARP_H__
