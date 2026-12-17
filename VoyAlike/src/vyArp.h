/*
 * VoyAlike - the arpeggiator.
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
// Notes: Docs/code-notes/vyArp.md - "// notes §k" refers there.

#ifndef __P2_ARP_H__
#define __P2_ARP_H__

#include <stdbool.h>
#include <stdint.h>

#define VY_ARP_NOTES                (32)
#define VY_ARP_STEPS                (16)
#define VY_ARP_TICKS_PER_QUARTER    (96.0)
#define VY_ARP_PENDING              (32)    // notes still sounding: a step can outlast 16 more (notes §10)

typedef enum {
    eVyArpOff = 0,
    eVyArpOn,
    eVyArpHold
} tVyArpActive;

// The sound's arpeggiator settings, as the parameters hold them (lists as their index).
typedef struct {
    int     active;            // tVyArpActive
    int     mode;              // UP, DOWN, ALT, RAND, #UP, #DWN, #ALT
    int     octaves;           // 1..10
    int     clock;             // 0..19, 1/1 .. 1/96
    int     duration;          // 0..14, 12.5% .. 1600%
    double  swing;             // the first step's share of a pair, 0..1 (0.5 straight)
    double  delay;             // -0.5..+0.5 of a step
    int     length;            // 1..16
    uint8_t steps[VY_ARP_STEPS];
    double  accent;            // the accent source, 0..127; negative when none
    bool    quirks;            // the instrument's own oddities (Anomalies)
} tVyArpSettings;

typedef void (*tVyArpNote)(void * user, int note, int velocity, bool on, bool glide);

typedef struct {
    uint8_t  key[VY_ARP_NOTES];        // in the order they came
    uint8_t  keyVelocity[VY_ARP_NOTES];
    int      keyCount;
    int      keysDown;
    bool     down[128];                  // which keys are physically held (notes §11)
    bool     running;
    double   nextStep;                   // in ticks, on the caller's clock
    uint32_t stepCount;                  // since the start: which half of a swing pair, and the pattern step
    uint32_t cycle;                      // pattern passes, for EVEN and ODD
    int      index;                      // in the note sequence
    uint8_t  pending[VY_ARP_PENDING];    // the notes playing, oldest first (notes §10)
    double   pendingOff[VY_ARP_PENDING]; // when each ends, in ticks
    int      pendingCount;
    uint32_t random;
} tVyArp;

void vy_arp_reset(tVyArp * a);
void vy_arp_key(tVyArp * a, const tVyArpSettings * s, int note, int velocity, bool down);
// Advance to `now` (ticks, 96 to a quarter note): plays the steps that fall due. synced: steps keep to the grid of
// the caller's clock (a host's beats) rather than starting from the first key.
void vy_arp_run(tVyArp * a, const tVyArpSettings * s, double now, bool synced, tVyArpNote emit, void * user);
void vy_arp_stop(tVyArp * a, tVyArpNote emit, void * user);   // ends what is sounding and forgets the keys
void vy_arp_forget_released(tVyArp * a);                      // drops the keys HOLD kept after they were let go

#endif // __P2_ARP_H__
