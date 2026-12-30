/*
 * 909Alike - the plug-in: its parameters, shared by the plug-in and its panel.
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
// Notes: Docs/code-notes/x9Plugin.md - "// notes §k" refers there.

#ifndef X9_PLUGIN_H
#define X9_PLUGIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "synthlibPlugin.h"
#include "synthlibLevels.h"
#include "synthlibPresets.h"
#include "drumSeq.h"
#include "drumRand.h"

enum {   // new ones at the end: a saved project names them by number
    kBdTune,
    kBdAttack,
    kBdDecay,
    kBdLevel,
    kBdPan,
    kSdTune,
    kSdTone,
    kSdSnappy,
    kSdLevel,
    kSdPan,
    kLtTune,
    kLtDecay,
    kLtLevel,
    kLtPan,
    kMtTune,
    kMtDecay,
    kMtLevel,
    kMtPan,
    kHtTune,
    kHtDecay,
    kHtLevel,
    kHtPan,
    kRsLevel,
    kRsPan,
    kCpLevel,
    kCpPan,
    kChDecay,
    kChLevel,
    kChPan,
    kOhDecay,
    kOhLevel,
    kOhPan,
    kCrTune,
    kCrLevel,
    kCrPan,
    kRdTune,
    kRdLevel,
    kRdPan,
    kAccent,
    kVolume,
    kBdOut,
    kSdOut,
    kLtOut,
    kMtOut,
    kHtOut,
    kRsOut,
    kCpOut,
    kChOut,
    kOhOut,
    kCrOut,
    kRdOut,
    kHeadroom,
    kSampleSets,
    kProgram,      // notes §7: hidden, a host's program change
    kSeqSync,      // notes §8: the sequencer
    kSeqScale,
    kSeqShuffle,
    kSeqFlam,
    kSeqAccent,
    kRndDensity,   // notes §9: the randomizer
    kRndVariation,
    kRndAccents,
    kRndSoft,
    kRndRolls,
    kRndTargets,           // hidden: a bit a track, then the accent row
    kMute0,                // notes §8: a voice's, in the engine's order
    kSolo0  = kMute0 + 11,
    kRsTune = kSolo0 + 11, // notes §10: the extras
    kCpTune,
    kChTune,
    kOhTune,
    kCrDecay,
    kRdDecay,
    kBdC14,        // notes §11: the CIRCUIT tab, in the engine's voice order
    kPartLast = kBdC14 + 17,
    kCircuitReset, // notes §11: hidden, never saved: what CIRCUIT's BOARD buttons are drawn for
    kBdGain,       // notes §12: each voice's Gain, in the engine's voice order
    kSdGain,
    kLtGain,
    kMtGain,
    kHtGain,
    kRsGain,
    kCpGain,
    kChGain,
    kOhGain,
    kCrGain,
    kRdGain,
    kAntiAlias,           // notes §12: GLOBAL's
    kTails,               // notes §14: GLOBAL's
    kHatSamples,          // notes §5: GLOBAL's
    kParamCount
};

#define X9_CANVAS_W      (1220.0)
#define X9_CANVAS_H      (720.0)
#define X9_TRACKS        (11)
#define X9_TRACK_KEYS    {36, 38, 41, 45, 48, 37, 39, 42, 46, 49, 51} // notes §8: each voice's own key, the clip's too

tSlLevels * x9_levels(void * inst);                                     // notes §6
tSynthLibLevels * x9_own_levels(void * inst, int voice);
tDsPlug * x9_seq(void * inst);                                          // notes §8
tDrRand * x9_rand(void * inst);                                         // notes §9
const tSlpDesc * x9_presets(int list);                                  // notes §7: 0 the kits, 1 the patterns
int x9_preset_slot(void * inst, int list);
void x9_set_preset_slot(void * inst, int list, int slot);
bool x9_dial_text(uint32_t id, double normalized, char * out, size_t len);   // notes §2
void * x9_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

void x9_before_load(void * inst, const tSlpDesc * list);   // the main thread, before a preset's values. notes §14

#endif // X9_PLUGIN_H
