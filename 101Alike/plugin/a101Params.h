/*
 * 101Alike - its parameters' ids. They are saved in projects: a new one goes at the end.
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
// Notes: Docs/code-notes/a101Plugin.md - "// notes §k" refers there.

#ifndef __A101_PARAMS_H__
#define __A101_PARAMS_H__

#include "monoRand.h"
#include "monoSeq.h"
#include "sh101Circuit.h"

enum {
    kModRate = 0,   // MODULATOR
    kModWave,
    kVcoMod,        // VCO
    kRange,
    kPulseWidth,
    kPwmSource,
    kMixPulse,      // SOURCE MIXER
    kMixSaw,
    kMixSub,
    kSubMode,
    kMixNoise,
    kVcfFreq,       // VCF
    kVcfRes,
    kVcfEnv,
    kVcfMod,
    kVcfKybd,
    kVcaMode,       // VCA
    kEnvTrig,       // ENV
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    kTune,          // the controller
    kPortamento,
    kPortaMode,
    kTranspose,
    kBendVco,
    kBendVcf,
    kLfoMod,
    kVolume,
    kHeadroom,      // the plug-in's
    kBend,
    kModWheel,
    kProgram,                                   // notes §7: a host's program change
    kSeqFirst,                                  // notes §6: monoSeq.h's eMseqP*, in its order
    kRandFirst = kSeqFirst + eMseqParams,       // monoRand.h's eMrand*
    kPart0     = kRandFirst + eMrandParams,     // notes §9: sh101Circuit.h's parts
    kArpMode   = kPart0 + eShcParts,            // notes §10: the ARPEGGIO switch
    kArpRate,
    kHold,
    kPedal,                                     // the sustain pedal, holding as HOLD does
    kVelVcf,                                    // notes §12: ours, Off as the instrument has none
    kVelVca,
    kSeqOn,                                     // notes §6: ours, the sequencer plays in place of the arpeggio
    kSlide303,                                  // notes §13: ours, a TB-303's slide and accent
    kAccent303,
    kVelEnv,                                    // notes §12: velocity to the VCF's envelope
    kBendRange,                                 // notes §14: GLOBAL's
    kMasterTune,
    kOscReset,
    kVcfEnvMode,                                // notes §15: ours, the VCF's own ADSR
    kFAttack,
    kFDecay,
    kFSustain,
    kFRelease,
    kScatterType,                               // notes §16: ours
    kScatterDepth,
    kArpOn,                                     // notes §10: the ARPEGGIO switch's on, kArpMode its type
    kR196,                                      // notes §9: where R196 sits
    kAmpTone,                                   // notes §17: the effects, on SynthLib's fx modules
    kCrusher,
    kReverb,
    kDelayLevel,
    kDelayTime,
    kDelaySync,
    kEffects,                                   // GLOBAL's: Off is the voice alone
    kTails,                                     // notes §19: GLOBAL's
    kParamCount
};

#endif // __A101_PARAMS_H__
