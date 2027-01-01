/*
 * TempestAlike - the plug-in: parameters, notes, presets.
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
// Notes: Docs/code-notes/tpSynth.md - "// notes §k" refers there.

#ifndef TP_SYNTH_H
#define TP_SYNTH_H

#include <stdbool.h>
#include <stddef.h>

#include "synthlibLevels.h"
#include "synthlibPlugin.h"
#include "synthlibPresets.h"
#include "tpSeq.h"
#include "tpVoices.h"
#include "tpWide.h"

enum {   // ids are kept: a new parameter goes at the end. The first are the sound's own numbers - notes §1
    kSample3  = 14,
    kVoices,
    kSample4  = 20,
    kTune,
    kModWheel = TP_VALUES,
    kPitchBend,
    kPressure,
    kBreath,
    kExpression,
    kSlider1,
    kSlider2,
    kPress1,
    kPress2,
    kPedal1,
    kPedal2,
    kSustain,
    kOversample,
    kHeadroom,
    kProgram,   // hidden; a program change recalls that sound
    kAntiAlias,
    kPolarity,
    kPan,
    kDelayOn,
    kDelaySend,
    kDelayTime,
    kDelayRepeats,
    kDistort,
    kCompress,
    kOutput,
    kReverse,
    kFx1To,
    kFx1Amount,
    kFx2To,
    kFx2Amount,
    kFx3To,
    kFx3Amount,
    kFx4To,
    kFx4Amount,
    kSeqSync,
    kBeat,
    kQuantize,
    kSwing,
    kRoll,
    kWidePitch,   // eTpWides of them, notes §7
    kWideFeedback,
    kWideCutoff,
    kWideResonance,
    kWideAudioMod,
    kWideHighpass,
    kWideAttack,
    kWideDecay,
    kFx1From,
    kFx2From,
    kFx3From,
    kFx4From,
    kBeatFx1From, // three each
    kBeatFx1To,
    kBeatFx1Amount,
    kBeatFx2From,
    kBeatFx2To,
    kBeatFx2Amount,
    kBeatFx3From,
    kBeatFx3To,
    kBeatFx3Amount,
    kBeatFx4From,
    kBeatFx4To,
    kBeatFx4Amount,
    kPlayback,
    kLatch1,
    kLatch2,
    kBeatRoll,
    kBeatRollSize,
    kBeatAt,
    kPlayList,
    kMuteBeat,
    kClick,
    kClickLevel,
    kCountIn,
    kChokeNote,
    kCompAttack,
    kCompHold,
    kCompDecay,
    kCompAmount,
    kSlider3,
    kPress3,
    kSlider4,
    kPress4,
    kVelCurve,
    kFixedLevel,
    kFixedVelocity,
    kSolo,
    kMuteWhat,
    kParamCount
};

#define TP_BANKS        (24) // notes §2: ours, and the files in Banks

#define TP_LFO_RATES    (179)

extern const char *const tpOffOn[2];
extern const char *const tpShapeNames[104];
extern const char *const tpLfoNames[5];
extern const char *const tpRestartNames[4];
extern const char *const tpSourceNames[23];
extern const char *const tpDestinationNames[58];
extern const char *const tpAssignNames[2];
extern const char *const tpGlideNames[4];
extern const char *const tpModeNames[2];
extern const char *const tpPoleNames[2];
extern const char *const tpOversampleNames[4];
extern const char *const tpPolarityNames[2];
extern const char *const tpOutputNames[2];
extern const char *const tpDelayNames[12];
extern const char *const tpQuantizeNames[eTsqQuantizes];
extern const char *const tpBeatNames[TSQ_BEATS];
#define TP_SLIDER_SOURCES    (16)
#define TP_CURVES            (4)

extern const char *const tpSliderNames[TP_SLIDER_SOURCES];
extern const char *const tpBeatToNames[eTpWides + 2];
extern const char *const tpBeatAtNames[eTsqAts];
extern const char *const tpListNames[TSQ_LISTS + 1];
extern const char *const tpCountNames[eTsqCounts];
extern const char *const tpCurveNames[TP_CURVES + 1];
extern const char *const tpMuteNames[2];

bool tp_value_text(uint32_t id, const double * values, char * out, size_t len); // in its unit
int tp_step(uint32_t id, const double * values);
tSlLevels * tp_levels(void * inst);
tTpSeq * tp_seq(void * inst);
bool tp_write_clip(void * inst, const char * path, const char * name);          // the beat chosen, as a MIDI file
void tp_play_key(void * inst, int note, double velocity);                       // from the editor's thread, as it is to sound; 0 lets it go
int tp_curved(int curve, int velocity);                                         // notes §9: 1..127, curve 0 as it is
unsigned tp_struck(void * inst, int note, int * velocity);                      // how often so far, by hand or by the beat; the last velocity, or NULL
bool tp_silenced(void * inst);                                                  // muted, or another is soloed
double tp_tempo(void * inst);
const tSynthLibParam * tp_params(void);                                         // as Init has them
const tSlpDesc * tp_presets(int list);                                          // NULL past the banks there are
const char * tp_bank_name(int list);
int tp_preset_slot(void * inst, const tSlpDesc * list);                         // 1-based, 0 none
void tp_set_preset_slot(void * inst, const tSlpDesc * list, int slot);

#endif // TP_SYNTH_H
