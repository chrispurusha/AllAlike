/*
 * WavAlike - a program: the values of its two sounds and its effects, and the reader for program files.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waProgram.md
#ifndef WA_PROGRAM_H
#define WA_PROGRAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WA_MORPH_KINDS    (3)

typedef enum {                          // in the order a program file holds them
    eWaOctave,
    eWaMono,
    eWaGlide,
    eWaVibrato,
    eWaLfo1Wave,
    eWaLfo1Dest,
    eWaLfo1Poly,
    eWaLfo1Rate,
    eWaLfo1Amount,
    eWaLfo2Wave,
    eWaLfo2Dest,
    eWaLfo2Single,
    eWaLfo2Rate,
    eWaLfo2Amount,
    eWaModAttack,
    eWaModDecay,
    eWaModAmount,
    eWaModDest,
    eWaModStay,
    eWaOsc1Wave,
    eWaOsc1Fm,
    eWaOsc1Misc,
    eWaOsc1Table,
    eWaOsc1Shape,
    eWaOsc2Wave,
    eWaOsc2Fm,
    eWaOsc2Swave,
    eWaOsc2Inst,
    eWaOsc2Skip,
    eWaOsc2Decay,
    eWaOsc2Semi,
    eWaOsc2Fine,
    eWaOsc2Shape,
    eWaOsc1Sync,
    eWaOscModType,
    eWaOscModAmount,
    eWaOscMix,
    eWaAmpAttack,
    eWaAmpDecay,
    eWaAmpSustain,
    eWaAmpRelease,
    eWaFilterAttack,
    eWaFilterDecay,
    eWaFilterSustain,
    eWaFilterRelease,
    eWaFilterType,
    eWaTrack,
    eWaSlope,
    eWaFilterVelocity,
    eWaFreq,
    eWaRes,
    eWaEnvAmount,
    eWaLevel,
    eWaTreble,
    eWaBass,
    eWaChorus,
    eWaValues
} tWaValue;

typedef enum {
    eWaWheel,
    eWaVelocity,
    eWaKeyboard
} tWaMorph;

enum {
    eWaOscPulse,
    eWaOscRead,                         // oscillator 1: a wavetable. 2: a sample
    eWaOscFm,
    eWaOscOther,                        // oscillator 1: miscellaneous. 2: a sampled wave
    eWaOscTriangle,
    eWaOscSaw
};
enum {
    eWaVibratoOff,
    eWaVibratoDelay1,
    eWaVibratoDelay2,
    eWaVibratoDelay3,
    eWaVibratoWheel,
    eWaVibratoPressure
};

typedef struct {
    int16_t value[eWaValues];
    int8_t  morph[eWaValues][WA_MORPH_KINDS];       // added at the top of each
} tWaSound;

typedef struct {
    uint16_t delayTempo;                // of 65536
    uint8_t  delayOn, delayFeedback, delayStereo, delayAmount;
    int8_t   delayMorph;                // the wheel's; nothing else moves it
    uint8_t  ampOn, drive, reverbOn, reverbType, reverbMix;
} tWaFxValues;

typedef struct {
    tWaSound    sound[2];
    bool        plays[2];
    uint8_t     focus;
    uint8_t     vibratoRate;            // 0 to 100
    bool        chordOn;
    uint64_t    chord;                  // bit 0 is a semitone above the key
    tWaFxValues fx;
} tWaProgram;

bool wa_program_read(tWaProgram * p, const uint8_t * file, size_t size);

#endif // WA_PROGRAM_H
