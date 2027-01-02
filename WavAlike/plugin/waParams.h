/*
 * WavAlike - the plug-in's parameters and what its halves share.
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
// Notes: Docs/code-notes/waParams.md - "// notes §k" refers there.
#ifndef WA_PARAMS_H
#define WA_PARAMS_H

#include "synthlibPlugin.h"

#define WA_SLOTS     (2)
#define WA_MORPHS    (3)     // velocity, wheel/pedal, keyboard
#define WA_CHORDS    (4)     // twelve notes each, from a semitone above the key

// One slot's knobs a morph may move, first and in this order; then the rest of the slot's. X(id, title, lowest, highest, default)
#define WA_MORPHED(X)                                                                         \
   X(kLfo1Rate, "LFO 1 Rate", 0, 127, 64)  X(kLfo1Amount, "LFO 1 Amount", 0, 127, 0)          \
   X(kLfo2Rate, "LFO 2 Rate", 0, 127, 64)  X(kLfo2Amount, "LFO 2 Amount", 0, 127, 0)          \
   X(kModAttack, "Mod Env Attack", 0, 127, 0)   X(kModDecay, "Mod Env Dec/Rel", 0, 127, 64)   \
   X(kModAmount, "Mod Env Amount", -64, 63, 0)   X(kOsc1Shape, "Osc 1 Shape", 0, 127, 0)      \
   X(kOscModAmount, "Osc Mod Amount", 0, 127, 0)   X(kOsc2Shape, "Osc 2 Shape", 0, 127, 0)    \
   X(kOsc2Decay, "Osc 2 Sample Decay", 0, 127, 127)                                           \
   X(kOsc2Semi, "Osc 2 Semi Tones", -24, 24, 0)   X(kOsc2Fine, "Osc 2 Fine Tune", -64, 63, 0) \
   X(kOscMix, "Osc Mix", 0, 127, 0)   X(kAmpAttack, "Amp Attack", 0, 127, 0)                  \
   X(kAmpDecay, "Amp Decay", 0, 127, 64)  X(kAmpSustain, "Amp Sustain", 0, 127, 127)          \
   X(kAmpRelease, "Amp Release", 0, 127, 30)  X(kFiltAttack, "Filter Attack", 0, 127, 0)      \
   X(kFiltDecay, "Filter Decay", 0, 127, 64)  X(kFiltSustain, "Filter Sustain", 0, 127, 0)    \
   X(kFiltRelease, "Filter Release", 0, 127, 30)  X(kFreq, "Filter Freq", 0, 127, 127)        \
   X(kRes, "Filter Res/Vocal", 0, 127, 0)   X(kEnvAmount, "Filter Env Amt", 0, 127, 0)        \
   X(kLevel, "Output Level", 0, 127, 100)

#define WA_SLOT(X)                                                                     \
   X(kOsc1Wave, "Osc 1 Wave", 0, 5, 1)   X(kOsc1Sync, "Osc 1 Sync", 0, 1, 0)           \
   X(kOsc1Table, "Osc 1 Wavetable", 0, 61, 0)   X(kOsc1Fm, "Osc 1 FM", 0, 36, 0)       \
   X(kOsc1Misc, "Osc 1 Misc", 0, 6, 0)   X(kOscModType, "Osc Mod Type", 0, 2, 0)       \
   X(kOsc2Wave, "Osc 2 Wave", 0, 5, 1)   X(kOsc2Skip, "Osc 2 Skip Attack", 0, 1, 0)    \
   X(kOsc2Inst, "Osc 2 Sample", 0, 199, 0)   X(kOsc2Fm, "Osc 2 FM", 0, 36, 0)          \
   X(kOsc2Swave, "Osc 2 Sampled Wave", 0, 21, 0)   X(kLfo1Wave, "LFO 1 Wave", 0, 4, 0) \
   X(kLfo1Dest, "LFO 1 Dest", 0, 6, 0)   X(kLfo1Poly, "LFO 1 Poly", 0, 1, 0)           \
   X(kLfo2Wave, "LFO 2 Wave", 0, 4, 0)   X(kLfo2Dest, "LFO 2 Dest", 0, 6, 0)           \
   X(kLfo2Single, "LFO 2 Single", 0, 1, 0)   X(kModDest, "Mod Env Dest", 0, 6, 0)      \
   X(kModAr, "Mod Env AR", 0, 1, 0)   X(kFiltType, "Filter Type", 0, 5, 0)             \
   X(kFiltSlope, "Filter Slope", 0, 1, 0)   X(kFiltTrack, "Filter KB Track", 0, 3, 0)  \
   X(kFiltVel, "Filter Velocity", 0, 1, 0)   X(kMono, "Mono Mode", 0, 2, 0)            \
   X(kGlide, "Glide", 0, 127, 0)  X(kVibrato, "Vibrato", 0, 5, 0)                      \
   X(kOctave, "Octave Shift", -2, 2, 0)                                                \
   X(kTreble, "EQ Treble", -64, 63, 0)   X(kBass, "EQ Bass", -64, 63, 0)               \
   X(kChorus, "Chorus", 0, 3, 0)   X(kSlotOn, "On", 0, 1, 0)

// Both slots'
#define WA_SHARED(X)                                                                          \
   X(kDelayOn, "Delay", 0, 1, 0)    X(kDelayTempo, "Delay Tempo", 0, 65535, 32768)            \
   X(kDelayFeedback, "Delay Feedback", 0, 3, 1)    X(kDelayStereo, "Delay Stereo", 0, 1, 0)   \
   X(kDelayAmount, "Delay Amount", 0, 127, 40)   X(kAmpOn, "Tube Amp", 0, 1, 0)               \
   X(kDrive, "Tube Amp Drive", 0, 127, 0)    X(kReverbOn, "Reverb", 0, 1, 0)                  \
   X(kReverbType, "Reverb Type", 0, 4, 2)    X(kReverbMix, "Reverb Dry/Wet", 0, 127, 40)      \
   X(kDelayMorph, "Whl Delay Amount", -127, 127, 0)                                           \
   X(kVibratoRate, "Vibrato Rate", 0, 100, 40)   X(kChord, "Chord Memory", 0, 1, 0)           \
   X(kChord1, "Chord Notes 1-12", 0, 4095, 0)     X(kChord2, "Chord Notes 13-24", 0, 4095, 0) \
   X(kChord3, "Chord Notes 25-36", 0, 4095, 0)    X(kChord4, "Chord Notes 37-48", 0, 4095, 0) \
   X(kVolume, "Volume", 0, 127, 100)  X(kTranspose, "Transpose", -6, 6, 0)                    \
   X(kTune, "Fine Tune", -50, 50, 0)    X(kBendRange, "Pitch Bend", 1, 12, 2)                 \
   X(kWheel, "Mod Wheel", 0, 127, 0)                                                          \
   X(kBend, "Bend", -8192, 8191, 0)   X(kPressure, "Aftertouch", 0, 127, 0)                   \
   X(kSustain, "Sustain Pedal", 0, 1, 0)    X(kVoices, "Voices", 1, 18, 18)                   \
   X(kAntiAlias, "Anti-alias", 0, 1, 1)                                                       \
   X(kHeadroom, "Headroom", 0, 7, 5)    X(kProgram, "Program", 0, 127, 0)                     \
   X(kTails, "Tails", 0, 1, 1)

#define WA_ID(id, title, low, top, at)    id,
enum {
    WA_MORPHED(WA_ID)
    kMorphed,                                      // how many a morph may move
    kSlotFirst   = kMorphed - 1,
    WA_SLOT(WA_ID)
    kMorphFirst,                                   // the ranges: kMorphed of each morph, -127 to 127
    kSlotStride  = kMorphFirst + (WA_MORPHS * kMorphed),
    kSharedFirst = (WA_SLOTS * kSlotStride) - 1,
    WA_SHARED(WA_ID)
    kParamCount
};

extern tSynthLibParam gWaParams[kParamCount];

void wa_params_init(void);                                                   // before anything reads the table
const char * const * wa_names(uint32_t id);                                  // a list's entries, NULL for a number; id as in slot A
bool wa_text(uint32_t id, const double * values, char * out, size_t len);    // any id
int wa_step(const double * values, uint32_t id);                             // from 0

#endif // WA_PARAMS_H
