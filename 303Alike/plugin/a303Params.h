/*
 * 303Alike - its parameters' ids. They are saved in projects: a new one goes at the end.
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
// Notes: Docs/code-notes/a303Plugin.md - "// notes §k" refers there.

#ifndef __A303_PARAMS_H__
#define __A303_PARAMS_H__

#include "monoRand.h"
#include "monoSeq.h"
#include "tb303Circuit.h"

enum {
    kTuning = 0,
    kWaveform,
    kCutoff,
    kResonance,
    kEnvMod,
    kDecay,
    kAccent,
    kVolume,
    kSoftAttack,
    kBendRange,
    kHeadroom,
    kBend,
    kProgram,                                   // notes §7: a host's program change
    kSeqFirst,                                  // notes §6: monoSeq.h's eMseqP*, in its order
    kRandFirst  = kSeqFirst + eMseqParams,      // monoRand.h's eMrand*
    kPart0      = kRandFirst + eMrandParams,    // notes §9: tb303Circuit.h's parts
    kMasterTune = kPart0 + eTbcParts,           // notes §11: GLOBAL's
    kVcfTrim,                                   // notes §12: TM3
    kSmooth,                                    // notes §13: Smooth Cutoff
    kCondition,                                 // notes §14
    kDriveType,                                 // notes §15: the effects, on SynthLib's fx modules
    kDriveTone,
    kDriveDepth,
    kDelayType,
    kDelayTime,
    kDelayLevel,
    kDelaySync,
    kEffects,                                   // GLOBAL's: Off is the voice alone
    kTails,                                     // notes §17: GLOBAL's
    kParamCount
};

#endif // __A303_PARAMS_H__
