/*
 * TempestAlike - drums of our own, in place of samples the user does not have.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpStandIn.md - "// notes §k" refers there.

#ifndef TP_STAND_IN_H
#define TP_STAND_IN_H

#include <stdbool.h>
#include <stdint.h>

#define TPD_RATE     (44100.0)
#define TPD_NONE     (255)     // a layer's or part's level: it is left out
#define TPD_MODES    (10)
#define TPD_BANDS    (12)
#define TPD_SHORT    (8)

enum {                         // a drum's dials - notes §1; levels in half dB down, times 2 ms x 2^(v / 8) to -60 dB, notes in tenths
    eTpdHit,                   // notes §2: which strike of the 808 or 909
    eTpdHitPitch,              // tenths of a semitone, 480 as it is
    eTpdHitFade,               // a time; 255 none
    eTpdHitDrive,              // tenths
    eTpdHitLevel,
    eTpdBody,                  // notes §3: a sine; its note
    eTpdSweep,                 // half semitones, falling away
    eTpdSweepTime,             // a time, an eighth
    eTpdSweep2,
    eTpdSweep2Time,
    eTpdAttack,                                   // quarter ms
    eTpdTime,
    eTpdTail,                                     // hundredths of it that fall by the next
    eTpdTailTime,
    eTpdPhase,                                    // sixteenths of a cycle
    eTpdDrive,                                    // tenths
    eTpdBodyLevel,
    eTpdDrop,                                     // notes §4: the partials; half semitones, falling away
    eTpdDropTime,
    eTpdModeAttack,                               // quarter ms
    eTpdModeLevel,
    eTpdMode,                                     // each a note, a level and a time
    eTpdNoiseLevel = eTpdMode + (3 * TPD_MODES),  // notes §5
    eTpdNoiseAttack,                              // quarter ms
    eTpdBursts,                                   // 1 to 5
    eTpdBurstTime,                                // half ms
    eTpdNoiseTail,                                // half dB down, where the tails start
    eTpdNoiseStretch,                             // tenths: how much longer they are
    eTpdBand,                                     // each a level and a time
    eTpdBurstLevel = eTpdBand + (2 * TPD_BANDS),  // notes §6: the attack's burst
    eTpdBurstAt,                                  // when: tenths of a ms
    eTpdBurstSeed,
    eTpdShort,                                    // each a level and a time, quarter ms
    eTpdClickLevel = eTpdShort + (2 * TPD_SHORT), // notes §6: and its click
    eTpdClickAt,                                  // tenths of a ms
    eTpdClickWidth,                               // fiftieths of a ms
    eTpdClickDown,                                // 1: downward
    eTpdLevel,                                    // the whole's peak before the ceiling, half dB under +12
    eTpdCeiling,                                  // notes §7: no peak goes over it; the same
    eTpdBackwards,                                // 1: turned round
    eTpdDials
};

int tpd_hits(void);
int64_t tpd_layer(const uint16_t dial[eTpdDials], int layer, uint32_t seed, float * out, int64_t room);   // 0 strike, 1 body, 2 partials, 3 noise, 4 attack: frames made
int64_t tpd_render(const uint16_t dial[eTpdDials], uint32_t seed, float * out, int64_t room);             // frames made; out NULL: the most it would
void tpd_done(void);                                                                                      // frees what the strikes left: one thread renders
const uint16_t * tpd_drum(int number);                                                                    // NULL: we have none of that number

#endif // TP_STAND_IN_H
