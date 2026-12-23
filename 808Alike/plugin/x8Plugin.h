/*
 * 808Alike - the plug-in: its parameters, shared by the plug-in and its panel.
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
// Notes: Docs/code-notes/x8Plugin.md - "// notes §k" refers there.

#ifndef X8_PLUGIN_H
#define X8_PLUGIN_H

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
    kBdTone,
    kBdDecay,
    kBdLevel,
    kBdPan,
    kSdTone,
    kSdSnappy,
    kSdLevel,
    kSdPan,
    kLtTuning,
    kLtLevel,
    kLtPan,
    kMtTuning,
    kMtLevel,
    kMtPan,
    kHtTuning,
    kHtLevel,
    kHtPan,
    kRsLevel,
    kRsPan,
    kCpLevel,
    kCpPan,
    kChLevel,
    kChPan,
    kOhDecay,
    kOhLevel,
    kOhPan,
    kCyTone,
    kCyDecay,
    kCyLevel,
    kCyPan,
    kCbLevel,
    kCbPan,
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
    kCyOut,
    kCbOut,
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
    kSdTune = kSolo0 + 11, // notes §10: the extras
    kRsTune,
    kCpTune,
    kChTune,
    kOhTune,
    kChDecay,
    kLtDecay,
    kMtDecay,
    kHtDecay,
    kSdBoard,             // notes §11: the CIRCUIT tab
    kSdC58,               // the snare's ten parts, in eTcSdPart's order
    kBdC41 = kSdC58 + 10, // then the others, in eTcPart's
    kCbR45 = kBdC41 + 20,
    kCbTune,              // notes §10: an extra, as the other Tunes
    kCircuitReset,        // notes §11: hidden, never saved: what CIRCUIT's BOARD buttons are drawn for
    kBdGain,              // notes §13: each voice's Gain, in the engine's voice order
    kSdGain,
    kLtGain,
    kMtGain,
    kHtGain,
    kRsGain,
    kCpGain,
    kChGain,
    kOhGain,
    kCyGain,
    kCbGain,
    kAntiAlias,           // notes §13: GLOBAL's
    kTails,               // notes §15: GLOBAL's
    kLtConga,             // notes §16: which of its two sounds a track plays
    kMtConga,
    kHtConga,
    kRsClaves,
    kCpMaracas,
    kParamCount
};

#define X8_CANVAS_W      (1220.0)
#define X8_CANVAS_H      (720.0)
#define X8_TRACKS        (11)
#define X8_TRACK_KEYS    {36, 38, 41, 45, 48, 37, 39, 42, 46, 49, 56} // notes §8: each voice's own key, the clip's too

tSlLevels * x8_levels(void * inst);                               // notes §5
tSynthLibLevels * x8_own_levels(void * inst, int voice);
tDsPlug * x8_seq(void * inst);                                    // notes §8
tDrRand * x8_rand(void * inst);                                   // notes §9
const tSlpDesc * x8_presets(int list);                            // notes §7: 0 the kits, 1 the patterns
int x8_preset_slot(void * inst, int list);
void x8_set_preset_slot(void * inst, int list, int slot);
bool x8_part_text(uint32_t id, double normalized, bool rev1, char * out, size_t len); // notes §11
bool x8_dial_text(uint32_t id, double normalized, char * out, size_t len);            // notes §2
void * x8_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

void x8_before_load(void * inst, const tSlpDesc * list);   // the main thread, before a preset's values. notes §15

#endif // X8_PLUGIN_H
