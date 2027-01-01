/*
 * TempestAlike - its window.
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
// Notes: Docs/code-notes/tpEditor.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "fileBrowser.h"
#include "prefs.h"
#include "samplerSample.h"
#include "alertDialog.h"
#include "contextMenu.h"
#include "synthlibDefs.h"
#include "synthlibPanelUi.h"
#include "synthlibPanelView.h"
#include "synthlibPresetBar.h"
#include "synthlibVersion.h"
#include "tpEditor.h"
#include "tpFrontPanel.h"
#include "tpHelp.h"
#include "tpKinds.h"
#include "tpListPage.h"
#include "tpSeqPage.h"
#include "tpSamples.h"
#include "tpSynth.h"

#if defined (_WIN32) || defined (__linux__)
#define FONT_PATH    alike_font_path()        // tools/windows/alikeWin.c, tools/linux/alikeLinux.c
#else
#define FONT_PATH    "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif
#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

#define COLOUR_OSC    {0.36, 0.58, 0.86}
#define COLOUR_SMP    {0.36, 0.72, 0.78}
#define COLOUR_MIX    {0.40, 0.72, 0.56}
#define COLOUR_VCF    {0.90, 0.60, 0.30}
#define COLOUR_VCA    {0.86, 0.42, 0.36}
#define COLOUR_MOD    {0.62, 0.50, 0.86}

/* *INDENT-OFF* */
#define KNOB(id, label)                {id, label, eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}}   // its steps are the parameter's
#define CHOICE(id, label, top, names)  {id, label, eSynthLibControlChoice, top, 0.0, 1.0, NULL, names, {0, 0, 0}}
#define TOGGLE(id, label)              {id, label, eSynthLibControlToggle, 1, 0.0, 1.0, NULL, tpOffOn, {0, 0, 0}}
#define SAMPLE(id)                     {id, "Sample", eSynthLibControlCustom, 464, 0.0, 1.0, NULL, NULL, {0, 0, 0}}, \
                                       {id, "", eSynthLibControlGap, 0, 0.0, 1.0, NULL, NULL, {0, 0, 0}}   // notes §1
static const tSynthLibControl kOsc1[] = {
    KNOB(eTpShape1, "Shape"),
    KNOB(eTpFreq1, "Freq"),
    KNOB(eTpFine1, "Fine"),
    KNOB(eTpGlide1, "Glide"),
    TOGGLE(eTpKey1, "Key"),
    TOGGLE(eTpReset1, "Reset"),
    TOGGLE(eTpSync, "Sync 2"),
};
static const tSynthLibControl kOsc2[] = {
    KNOB(eTpShape2, "Shape"),
    KNOB(eTpFreq2, "Freq"),
    KNOB(eTpFine2, "Fine"),
    KNOB(eTpGlide2, "Glide"),
    TOGGLE(eTpKey2, "Key"),
    TOGGLE(eTpReset2, "Reset"),
};
static const tSynthLibControl kOsc3[] = {
    SAMPLE(kSample3),
    KNOB(eTpFreq3, "Freq"),
    KNOB(eTpFine3, "Fine"),
    KNOB(eTpGlide3, "Glide"),
    TOGGLE(eTpKey3, "Key"),
    TOGGLE(eTpReverse3, "Reverse"),
};
static const tSynthLibControl kOsc4[] = {
    SAMPLE(kSample4),
    KNOB(eTpFreq4, "Freq"),
    KNOB(eTpFine4, "Fine"),
    KNOB(eTpGlide4, "Glide"),
    TOGGLE(eTpKey4, "Key"),
    TOGGLE(eTpReverse4, "Reverse"),
};
static const tSynthLibControl kPitch[] = {
    CHOICE(eTpGlideMode, "Glide", 3, tpGlideNames),
    KNOB(eTpBendRange, "Bend"),
    KNOB(eTpSlop, "Slop"),
    CHOICE(eTpKeyAssign, "Keys", 1, tpAssignNames),
};
static const tSynthLibControl kMix[] = {
    KNOB(eTpMix, "Osc 1/2"),
    KNOB(eTpSub, "Sub"),
    KNOB(eTpLevel3, "Osc 3"),
    KNOB(eTpLevel4, "Osc 4"),
    KNOB(eTpPrePost, "Post Filt"),
    KNOB(eTpFeedback, "Feedback"),
};
static const tSynthLibControl kLowpass[] = {
    KNOB(eTpCutoff, "Freq"),
    KNOB(eTpResonance, "Res"),
    CHOICE(eTpFourPole, "Poles", 1, tpPoleNames),
    KNOB(eTpKeyCutoff, "Key"),
    KNOB(eTpAudioMod, "Audio Mod"),
};
static const tSynthLibControl kHighpass[] = {
    KNOB(eTpHighpass, "Freq"),
    KNOB(eTpKeyHighpass, "Key"),
};
static const tSynthLibControl kAmp[] = {
    KNOB(eTpVcaLevel, "VCA Level"),
    KNOB(eTpVolume, "Volume"),
};
static const tSynthLibControl kOutputs[] = {
    KNOB(kPan, "Pan"),
    TOGGLE(kReverse, "Reverse"),
    CHOICE(kOutput, "Output", 1, tpOutputNames),
    KNOB(kDistort, "Distort"),
    KNOB(kCompress, "Compress"),
};
static const tSynthLibControl kCompEnv[] = {
    KNOB(kCompAttack, "Attack"),
    KNOB(kCompHold, "Peak"),
    KNOB(kCompDecay, "Decay"),
    KNOB(kCompAmount, "Amount"),
};
static const tSynthLibControl kDelay[] = {
    TOGGLE(kDelayOn, "Delay"),
    KNOB(kDelaySend, "Send"),
    CHOICE(kDelayTime, "Time", 11, tpDelayNames),
    KNOB(kDelayRepeats, "Repeats"),
};
static const tSynthLibControl kNoteFx[] = {
    CHOICE(kFx1From, "FX 1 From", 5, tpSliderNames),
    CHOICE(kFx1To, "To", 57, tpDestinationNames),
    KNOB(kFx1Amount, "Amount"),
    CHOICE(kFx2From, "FX 2 From", 5, tpSliderNames),
    CHOICE(kFx2To, "To", 57, tpDestinationNames),
    KNOB(kFx2Amount, "Amount"),
    CHOICE(kFx3From, "FX 3 From", 5, tpSliderNames),
    CHOICE(kFx3To, "To", 57, tpDestinationNames),
    KNOB(kFx3Amount, "Amount"),
    CHOICE(kFx4From, "FX 4 From", 5, tpSliderNames),
    CHOICE(kFx4To, "To", 57, tpDestinationNames),
    KNOB(kFx4Amount, "Amount"),
};
static const tSynthLibControl kBeatControls[] = {
    TOGGLE(kSeqSync, "Follow Host"),
    CHOICE(kQuantize, "Quantize", 7, tpQuantizeNames),
    KNOB(kSwing, "Swing"),
    TOGGLE(kRoll, "Roll"),
    CHOICE(kBeatAt, "Change At", eTsqAts - 1, tpBeatAtNames),
};
static const tSynthLibControl kClicks[] = {
    TOGGLE(kClick, "Click"),
    KNOB(kClickLevel, "Level"),
    CHOICE(kCountIn, "Count In", eTsqCounts - 1, tpCountNames),
};
static const tSynthLibControl kWhole[] = {
    KNOB(kWidePitch, "Osc Pitch"),
    KNOB(kWideAudioMod, "Audio Mod"),
    KNOB(kWideCutoff, "LP Freq"),
    KNOB(kWideResonance, "Resonance"),
    KNOB(kWideHighpass, "HP Freq"),
    KNOB(kWideFeedback, "Feedback"),
    KNOB(kWideAttack, "Attack"),
    KNOB(kWideDecay, "Decay"),
};
#define BEAT_FX(n)    CHOICE(kBeatFx ## n ## From, "FX " #n " From", 5, tpSliderNames), CHOICE(kBeatFx ## n ## To, "To", eTpWides + 1, tpBeatToNames), KNOB(kBeatFx ## n ## Amount, "Amount")
static const tSynthLibControl kBeatFx[] = {
    BEAT_FX(1),
    BEAT_FX(2),
    BEAT_FX(3),
    BEAT_FX(4),
};
static const tSynthLibControl kSliders[] = {
    KNOB(kSlider1, "Slider 1"),
    KNOB(kPress1, "1 Press"),
    TOGGLE(kLatch1, "1 Latch"),
    KNOB(kSlider2, "Slider 2"),
    KNOB(kPress2, "2 Press"),
    TOGGLE(kLatch2, "2 Latch"),
    KNOB(kSlider3, "Slider 3"),
    KNOB(kPress3, "3 Press"),
    KNOB(kSlider4, "Slider 4"),
    KNOB(kPress4, "4 Press"),
    TOGGLE(kPlayback, "Playback"),
};
static const tSynthLibControl kMutes[] = {
    TOGGLE(kMuteBeat, "Mute"),
    TOGGLE(kSolo, "Solo"),
    CHOICE(kMuteWhat, "Silences", 1, tpMuteNames),
};
static const tSynthLibControl kRolls[] = {
    TOGGLE(kBeatRoll, "Roll"),
    CHOICE(kBeatRollSize, "Size", eTsq32T, tpQuantizeNames),
};
static const tSynthLibControl kEnvMode[] = {
    CHOICE(eTpEnvMode, "Shape", 1, tpModeNames),
};
static const tSynthLibControl kPitchEnv[] = {
    CHOICE(eTpPitchDest, "To", 57, tpDestinationNames),
    KNOB(eTpPitchDest + 1, "Amount"),
    KNOB(eTpPitchDest + 2, "Velocity"),
    KNOB(eTpPitchEnv, "Delay"),
    KNOB(eTpPitchEnv + 1, "Attack"),
    KNOB(eTpPeaks, "Peak"),
    KNOB(eTpPitchEnv + 2, "Decay"),
    KNOB(eTpPitchEnv + 3, "Sustain"),
    KNOB(eTpPitchEnv + 4, "Release"),
};
static const tSynthLibControl kFilterEnv[] = {
    KNOB(eTpFilterAmount, "Amount"),
    KNOB(eTpFilterVelocity, "Velocity"),
    KNOB(eTpFilterEnv, "Delay"),
    KNOB(eTpFilterEnv + 1, "Attack"),
    KNOB(eTpPeaks + 1, "Peak"),
    KNOB(eTpFilterEnv + 2, "Decay"),
    KNOB(eTpFilterEnv + 3, "Sustain"),
    KNOB(eTpFilterEnv + 4, "Release"),
};
static const tSynthLibControl kAmpEnv[] = {
    KNOB(eTpAmpAmount, "Amount"),
    KNOB(eTpAmpVelocity, "Velocity"),
    KNOB(eTpAmpEnv, "Delay"),
    KNOB(eTpAmpEnv + 1, "Attack"),
    KNOB(eTpPeaks + 2, "Peak"),
    KNOB(eTpAmpEnv + 2, "Decay"),
    KNOB(eTpAmpEnv + 3, "Sustain"),
    KNOB(eTpAmpEnv + 4, "Release"),
};
static const tSynthLibControl kAux1Env[] = {
    CHOICE(eTpAux1Dest, "To", 57, tpDestinationNames),
    KNOB(eTpAux1Dest + 1, "Amount"),
    KNOB(eTpAux1Dest + 2, "Velocity"),
    KNOB(eTpAux1Env, "Delay"),
    KNOB(eTpAux1Env + 1, "Attack"),
    KNOB(eTpPeaks + 3, "Peak"),
    KNOB(eTpAux1Env + 2, "Decay"),
    KNOB(eTpAux1Env + 3, "Sustain"),
    KNOB(eTpAux1Env + 4, "Release"),
};
static const tSynthLibControl kAux2Env[] = {
    CHOICE(eTpAux2Dest, "To", 57, tpDestinationNames),
    KNOB(eTpAux2Dest + 1, "Amount"),
    KNOB(eTpAux2Dest + 2, "Velocity"),
    KNOB(eTpAux2Env, "Delay"),
    KNOB(eTpAux2Env + 1, "Attack"),
    KNOB(eTpPeaks + 4, "Peak"),
    KNOB(eTpAux2Env + 2, "Decay"),
    KNOB(eTpAux2Env + 3, "Sustain"),
    KNOB(eTpAux2Env + 4, "Release"),
};
static const tSynthLibControl kLfo1[] = {
    KNOB(eTpLfo1, "Rate"),
    CHOICE(eTpLfo1 + 1, "Shape", 4, tpLfoNames),
    KNOB(eTpLfo1 + 2, "Amount"),
    CHOICE(eTpLfo1 + 3, "To", 57, tpDestinationNames),
    CHOICE(eTpRestart1, "Restart", 3, tpRestartNames),
};
static const tSynthLibControl kLfo2[] = {
    KNOB(eTpLfo2, "Rate"),
    CHOICE(eTpLfo2 + 1, "Shape", 4, tpLfoNames),
    KNOB(eTpLfo2 + 2, "Amount"),
    CHOICE(eTpLfo2 + 3, "To", 57, tpDestinationNames),
    CHOICE(eTpRestart2, "Restart", 3, tpRestartNames),
};
static const tSynthLibControl kMod1[] = {
    CHOICE(eTpSlots + 0, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 1, "Amount"),
    CHOICE(eTpSlots + 2, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod2[] = {
    CHOICE(eTpSlots + 3, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 4, "Amount"),
    CHOICE(eTpSlots + 5, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod3[] = {
    CHOICE(eTpSlots + 6, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 7, "Amount"),
    CHOICE(eTpSlots + 8, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod4[] = {
    CHOICE(eTpSlots + 9, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 10, "Amount"),
    CHOICE(eTpSlots + 11, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod5[] = {
    CHOICE(eTpSlots + 12, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 13, "Amount"),
    CHOICE(eTpSlots + 14, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod6[] = {
    CHOICE(eTpSlots + 15, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 16, "Amount"),
    CHOICE(eTpSlots + 17, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod7[] = {
    CHOICE(eTpSlots + 18, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 19, "Amount"),
    CHOICE(eTpSlots + 20, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kMod8[] = {
    CHOICE(eTpSlots + 21, "From", 22, tpSourceNames),
    KNOB(eTpSlots + 22, "Amount"),
    CHOICE(eTpSlots + 23, "To", 57, tpDestinationNames),
};
static const tSynthLibControl kPlayers[] = {
    KNOB(kSlider1, "Slider 1"),
    KNOB(kPress1, "1 Press"),
    KNOB(kSlider2, "Slider 2"),
    KNOB(kPress2, "2 Press"),
    KNOB(kModWheel, "Mod Whl"),
    KNOB(kPressure, "Pressure"),
    KNOB(kBreath, "Breath"),
    KNOB(kExpression, "Expr"),
    KNOB(kPedal1, "Pedal 1"),
    KNOB(kPedal2, "Pedal 2"),
};
static const tSynthLibControl kPlugin[] = {
    KNOB(kVoices, "Voices"),
    KNOB(kTune, "Tune"),
    CHOICE(kOversample, "Oversample", 3, tpOversampleNames),
    TOGGLE(kAntiAlias, "Anti-alias"),
    KNOB(kHeadroom, "Headroom"),
    CHOICE(kPolarity, "Polarity", 1, tpPolarityNames),
    KNOB(kChokeNote, "Choke Note"),
};
static const tSynthLibControl kPlaying[] = {
    CHOICE(kVelCurve, "Velocity", TP_CURVES, tpCurveNames),
    TOGGLE(kFixedLevel, "Fixed Level"),
    KNOB(kFixedVelocity, "Fixed Vel"),
};
static const tSynthLibSection kSound[] = {
    {"OSC 1", COLOUR_OSC, kOsc1, COUNT(kOsc1), false, {0, 0, 0}, NULL},
    {"OSC 2", COLOUR_OSC, kOsc2, COUNT(kOsc2), false, {0, 0, 0}, NULL},
    {"OSC 3", COLOUR_SMP, kOsc3, COUNT(kOsc3), false, {0, 0, 0}, NULL},
    {"OSC 4", COLOUR_SMP, kOsc4, COUNT(kOsc4), false, {0, 0, 0}, NULL},
    {"PITCH", COLOUR_OSC, kPitch, COUNT(kPitch), false, {0, 0, 0}, NULL},
    {"MIX", COLOUR_MIX, kMix, COUNT(kMix), false, {0, 0, 0}, NULL},
    {"LOWPASS", COLOUR_VCF, kLowpass, COUNT(kLowpass), false, {0, 0, 0}, NULL},
    {"HIGHPASS", COLOUR_VCF, kHighpass, COUNT(kHighpass), false, {0, 0, 0}, NULL},
    {"AMP", COLOUR_VCA, kAmp, COUNT(kAmp), false, {0, 0, 0}, NULL},
    {"MODE", COLOUR_MOD, kEnvMode, COUNT(kEnvMode), false, {0, 0, 0}, NULL},
    {"PITCH ENVELOPE", COLOUR_OSC, kPitchEnv, COUNT(kPitchEnv), false, {0, 0, 0}, NULL},
    {"FILTER ENVELOPE", COLOUR_VCF, kFilterEnv, COUNT(kFilterEnv), false, {0, 0, 0}, NULL},
    {"AMP ENVELOPE", COLOUR_VCA, kAmpEnv, COUNT(kAmpEnv), false, {0, 0, 0}, NULL},
    {"AUX 1 ENVELOPE", COLOUR_MOD, kAux1Env, COUNT(kAux1Env), false, {0, 0, 0}, NULL},
    {"AUX 2 ENVELOPE", COLOUR_MOD, kAux2Env, COUNT(kAux2Env), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kModulation[] = {
    {"LFO 1", COLOUR_MOD, kLfo1, COUNT(kLfo1), false, {0, 0, 0}, NULL},
    {"LFO 2", COLOUR_MOD, kLfo2, COUNT(kLfo2), false, {0, 0, 0}, NULL},
    {"MOD 1", COLOUR_MIX, kMod1, COUNT(kMod1), false, {0, 0, 0}, NULL},
    {"MOD 2", COLOUR_MIX, kMod2, COUNT(kMod2), false, {0, 0, 0}, NULL},
    {"MOD 3", COLOUR_MIX, kMod3, COUNT(kMod3), false, {0, 0, 0}, NULL},
    {"MOD 4", COLOUR_MIX, kMod4, COUNT(kMod4), false, {0, 0, 0}, NULL},
    {"MOD 5", COLOUR_MIX, kMod5, COUNT(kMod5), false, {0, 0, 0}, NULL},
    {"MOD 6", COLOUR_MIX, kMod6, COUNT(kMod6), false, {0, 0, 0}, NULL},
    {"MOD 7", COLOUR_MIX, kMod7, COUNT(kMod7), false, {0, 0, 0}, NULL},
    {"MOD 8", COLOUR_MIX, kMod8, COUNT(kMod8), false, {0, 0, 0}, NULL},
    {"PLAYED", COLOUR_OSC, kPlayers, COUNT(kPlayers), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kSeq[] = {
    {"BEAT", COLOUR_VCF, kBeatControls, COUNT(kBeatControls), false, {0, 0, 0}, NULL},
    {"NOTE FX", COLOUR_MOD, kNoteFx, COUNT(kNoteFx), false, {0, 0, 0}, NULL},
    {"DELAY", COLOUR_MIX, kDelay, COUNT(kDelay), true, {0, 0, 0}, NULL},
    {"OUTPUT", COLOUR_VCA, kOutputs, COUNT(kOutputs), false, {0, 0, 0}, NULL},
    {"COMPRESSOR ENVELOPE", COLOUR_VCA, kCompEnv, COUNT(kCompEnv), false, {0, 0, 0}, NULL},
    {"CLICK", COLOUR_VCF, kClicks, COUNT(kClicks), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kBeatPage[] = {
    {"WHOLE BEAT", COLOUR_VCF, kWhole, COUNT(kWhole), false, {0, 0, 0}, NULL},
    {"BEAT FX", COLOUR_MOD, kBeatFx, COUNT(kBeatFx), false, {0, 0, 0}, NULL},
    {"SLIDERS", COLOUR_OSC, kSliders, COUNT(kSliders), true, {0, 0, 0}, NULL},
    {"BEAT ROLL", COLOUR_VCF, kRolls, COUNT(kRolls), false, {0, 0, 0}, NULL},
    {"MUTE", COLOUR_VCA, kMutes, COUNT(kMutes), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kGlobal[] = {
    {"PLAYED BY HAND", COLOUR_VCA, kPlaying, COUNT(kPlaying), false, {0, 0, 0}, NULL},
    {"PLUG-IN", RGB_SECTION_PLUGIN, kPlugin, COUNT(kPlugin), false, {0, 0, 0}, NULL},
};
static const tSynthLibPage    kPages[] = {
    {"SOUND",      kSound,      COUNT(kSound)     },
    {"MODULATION", kModulation, COUNT(kModulation)},
    {"SEQ",        kSeq,        COUNT(kSeq)       },   // TP_SEQ_PAGE
    {"BEAT",       kBeatPage,   COUNT(kBeatPage)  },   // TP_LIST_PAGE
    {"PANEL",      NULL,        0                 },   // TP_FRONT_PAGE
    {"GLOBAL",     kGlobal,     COUNT(kGlobal)    },
};
/* *INDENT-ON* */

// ---- The preset bar --------------------------------------------------------------------------------------------

static const tSlpDesc * gShown;         // the bank the row names

static const tSlpDesc * bar_list(void * user) {
    (void)user;
    return (gShown != NULL) ? gShown : tp_presets(0);
}

static int bar_current(void * user, const tSlpDesc * d) {
    return tp_preset_slot(user, d);
}

static void bar_set_current(void * user, const tSlpDesc * d, int slot) {
    gShown = d;
    tp_set_preset_slot(user, d, slot);
}

static const tSlpDesc * bank(void * user, int index, const char ** name) {
    (void)user;

    if (name != NULL) {
        *name = tp_bank_name(index);
    }
    return tp_presets(index);
}

static const tSlpBarHost kBar                = {.list = bar_list, .current = bar_current, .setCurrent = bar_set_current};

// ---- The samples' list - notes §1 -------------------------------------------------------------------------------

#define GROUPS    (11)

static const struct {
    const char * name;
    int          first;
}                        kGroups[GROUPS + 1] = {
    {"Noise",      1}, {"Kicks",       11}, {"Rims",   61}, {"Snares",         84}, {"Hi-Hats", 129}, {"Cymbals", 196}, {"Toms", 219}, {"Claps", 255},
    {"Cowbells", 266}, {"Percussion", 276}, {"Waves", 367}, {NULL,     TP_SAMPLES}
};

static tMenuItem         gSampleItem[TP_SAMPLES + GROUPS], gGroupItem[GROUPS + 4];
static char              gSampleName[TP_SAMPLES][32];
static void *            gUser;                          // the instance shown
static uint32_t          gChoosing           = kSample3; // whose list is open

static void action_sample(int index) {
    if (gUser != NULL) {
        synthlib_panel_ui_edit(gUser, gChoosing, gContextMenu.items[index].param / (double)(TP_SAMPLES - 1));
    }
}

static int               gFileFor; // the sample a file is being chosen for

static bool audio_file(const char * name) {
    return sampler_sample_is_audio_file(name);
}

static void on_own_file(const char * path) {
    char why[512] = "";

    if ((path != NULL) && !tps_use(gFileFor, path, why, sizeof(why))) {
        show_alert("That File Was Not Used", why);
    }
}

static void action_own_file(int index) {   // tpSamples notes §4
    gFileFor = (int)gContextMenu.items[index].param;
    set_file_browser_filter(audio_file);
    set_file_browser_start_directory_provider(NULL);
    set_file_browser_directory_changed_callback(NULL);
    open_file_browser_read(on_own_file);
}

static void action_take_out(int index) {
    char why[512] = "";

    if (!tps_take_out((int)gContextMenu.items[index].param, why, sizeof(why))) {
        show_alert("Your File Is Still There", why);
    }
}

static void open_sample_menu(tCoord anchor) {
    int at = 0, last = GROUPS + 1, now = (int)lround(synthlib_panel_ui_values()[gChoosing] * (TP_SAMPLES - 1));

    gGroupItem[0] = (tMenuItem){
        "Off", (tRgb)RGB_GREY_3, action_sample, 0, NULL, 0, 0.0, NULL
    };

    for (int g = 0; g < GROUPS; g++) {
        int  first = kGroups[g].first, end = kGroups[g + 1].first;
        bool here = (now >= first) && (now < end);

        gGroupItem[g + 1] = (tMenuItem){
            (char *)kGroups[g].name, here ? (tRgb)RGB_GREEN_ON : (tRgb)RGB_GREY_3, NULL, 0, &gSampleItem[at], (uint32_t)(((end - first) + 23) / 24), 0.0, NULL
        };

        for (int i = first; i < end; i++) {   // greyed: nothing to play
            tps_name(i, gSampleName[i], sizeof(gSampleName[i]));
            gSampleItem[at++] = (tMenuItem){
                gSampleName[i], (i == now) ? (tRgb)RGB_GREEN_ON : (tps_sample(i) != NULL) ? (tRgb)RGB_GREY_3 : (tRgb)RGB_GREY_5, action_sample, (uint32_t)i, NULL, 0, 0.0, NULL
            };
        }

        gSampleItem[at++] = (tMenuItem){
            NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
        };
    }

    if (now > 0) {
        gGroupItem[last++] = (tMenuItem){
            "Use My Own File Here...", (tRgb)RGB_GREY_3, action_own_file, (uint32_t)now, NULL, 0, 0.0, NULL
        };
    }

    if (tps_mine(now)) {
        gGroupItem[last++] = (tMenuItem){
            "Take My File Out", (tRgb)RGB_GREY_3, action_take_out, (uint32_t)now, NULL, 0, 0.0, NULL
        };
    }
    gGroupItem[last] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, gGroupItem, 0, 0.0);
}

static tRectangle sample_rect(double x, double w, tRectangle dial) {   // over the gap after it too
    return (tRectangle){{
                            x + 2.0, dial.coord.y + ((dial.size.h - 16.0) / 2.0)
                        }, {
                            (2.0 * w) - 4.0, 16.0
                        }
    };
}

static void draw_sample(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tRgb colour) {   // its own colour: a stand-in, or nothing to play
    char name[32];
    int  now = (int)lround(synthlib_panel_ui_values()[c->paramId] * (TP_SAMPLES - 1));

    (void)user;
    tps_name(now, name, sizeof(name));
    synthlib_panel_ui_fitted_button(sample_rect(x, w, dial), name, (now == 0) ? colour : (tps_sample(now) == NULL) ? (tRgb){0.95, 0.65, 0.20}
                                                                                                                                              : tps_sample(now)->ours ? (tRgb){0.45, 0.70, 0.95}
                                                                                                                                                                                                 : colour, (tRgb){0.0, 0.0, 0.0});
}

static bool release_sample(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tCoord at) {
    tRectangle r = sample_rect(x, w, dial);

    (void)at;
    gUser     = user;
    gChoosing = c->paramId;
    open_sample_menu((tCoord){r.coord.x, r.coord.y + r.size.h});
    return true;
}

// ---- What the panel shows ---------------------------------------------------------------------------------------

static bool lit(void * user, uint32_t id, const double * values) {   // notes §2: what does nothing as it stands
    (void)user;

    if ((id >= eTpSlots) && (id < eTpPeaks)) {
        uint32_t from = eTpSlots + (((id - eTpSlots) / 3) * 3);

        return (id == from) || (tp_step(from, values) > 0);
    }

    switch (id) {
        case eTpLfo1 + 1:
        case eTpLfo1 + 2:
        case eTpRestart1:     return tp_step(eTpLfo1 + 3, values) > 0;

        case eTpLfo2 + 1:
        case eTpLfo2 + 2:
        case eTpRestart2:     return tp_step(eTpLfo2 + 3, values) > 0;

        case eTpPitchEnv + 3:
        case eTpPitchEnv + 4:
        case eTpFilterEnv + 3:
        case eTpFilterEnv + 4:
        case eTpAmpEnv + 3:
        case eTpAmpEnv + 4:
        case eTpAux1Env + 3:
        case eTpAux1Env + 4:
        case eTpAux2Env + 3:
        case eTpAux2Env + 4:  return tp_step(eTpEnvMode, values) > 0;

        case eTpPeaks:
        case eTpPeaks + 1:
        case eTpPeaks + 2:
        case eTpPeaks + 3:
        case eTpPeaks + 4:    return tp_step(eTpEnvMode, values) == 0;

        case eTpKeyAssign:    return tp_step(kVoices, values) == 0;

        case kFx1Amount:
        case kFx2Amount:
        case kFx3Amount:
        case kFx4Amount:      return tp_step(id - 1, values) > 0;

        case kDelaySend:
        case kDelayTime:
        case kDelayRepeats:   return tp_step(kDelayOn, values) > 0;

        case kBeatFx1Amount:
        case kBeatFx2Amount:
        case kBeatFx3Amount:
        case kBeatFx4Amount:  return tp_step(id - 1, values) > 0;

        case kFx1From:
        case kFx2From:
        case kFx3From:
        case kFx4From:        return tp_step(kFx1To + (2 * (id - kFx1From)), values) > 0;

        case kBeatFx1From:
        case kBeatFx2From:
        case kBeatFx3From:
        case kBeatFx4From:    return tp_step(id + 1, values) > 0;

        case kFixedVelocity:  return tp_step(kFixedLevel, values) > 0;

        case kVelCurve:       return tp_step(kFixedLevel, values) == 0;

        case kClickLevel:     return (tp_step(kClick, values) > 0) || (tp_step(kCountIn, values) > 0);

        case kCompAttack:
        case kCompHold:
        case kCompDecay:      return (tp_step(kOutput, values) == 0) && (tp_step(kCompAmount, values) != 127);

        case kDistort:
        case kCompAmount:
        case kCompress:       return tp_step(kOutput, values) == 0;

        default:              return true;
    }
}

static void draw_before(void * user) {
    gUser = user;

    for (int i = 0; tp_presets(i) != NULL; i++) {   // the bank follows the instance shown
        if (tp_preset_slot(user, tp_presets(i)) > 0) {
            gShown = tp_presets(i);
        }
    }

    sllv_draw(tp_levels(user), "TempestAlike", TP_CANVAS_W);
    slpb_draw(user);
}

static void draw_after(void * user) {
    tpsp_draw(user);
    tplp_draw(user);
}

// ---- The menu bar ----------------------------------------------------------------------------------------------

static void action_help(int index) {
    (void)index;
    show_alert("The Panel",
               "SOUND runs in the signal's order: two analogue-style oscillators and two that play samples, their mix, the lowpass, "
               "the highpass and the amplifier. Turn a dial by dragging it; a double-click returns it to its default.\n\n"
               "Osc 1 and 2: Shape goes from Off through saw, triangle and saw-triangle to pulses of every width. Key makes the pitch follow the "
               "keyboard, and Reset starts the wave from the same place on every note. Sync 2 restarts oscillator 1 with "
               "oscillator 2. The sub is an octave under oscillator 1.\n\n"
               "Osc 3 and 4: click the name to choose a sample. An amber name has no sample, and is silent; a blue one marked (stand-in) is a sound of our own, not the instrument's - see Samples > About the Samples. Of the noises only 4, 6 and 8 "
               "can be tuned. Post Filt takes the samples round both filters.\n\n"
               "Feedback returns the output to the filter's input. Audio Mod moves the lowpass by oscillator 1.\n\n"
               "Envelopes: AD plays each envelope through, with Peak holding it at the top; ADSR waits for the key.\n\n"
               "MODULATION: the LFOs' slowest-to-fastest rates are followed by ones locked to the host's tempo. Eight slots take "
               "any source to any destination.\n\n"
               "SEQ holds sixteen beats of one to four bars. Click a step to put a hit in or take it out; the row under it shows one of the "
               "nine things chosen at its left, and is dragged. A half-width step lies between this grid's: change Quantize to see it. "
               "Follow Host starts and stops with the song; START plays without it. REC writes down what is played, ERASE removes the hits "
               "as they pass (all of them if the beat is stopped). COPY, then a beat's number, copies it there. DRAG MIDI goes to a track. "
               "Roll repeats a held key at Quantize.\n\n"
               "TIME is the beat's own time signature. Change At says when another beat takes over, Count In plays a bar of clicks before a "
               "beat started with START.\n\n"
               "NOTE FX: FX 1 to 4 follow the slider, press, pedal, bend or wheel chosen in From when played by hand, and are each hit's own in a beat. "
               "Delay strikes the note again, softer each time, on the voice it had; with Voices at Mono a new hit cuts it off. "
               "Output: Main has the instrument's distortion and compressor, which holds loud sounds back a little even at 0; "
               "Voice goes round both. The compressor's envelope starts with every note and pulls the whole output down by up to 19 dB, or lifts it, by Amount; a note while it runs starts it "
               "again only when it has ended.\n\n"
               "BEAT: WHOLE BEAT moves the sound under everything it plays without changing the sound itself; REVERT BEAT FX puts it back. "
               "BEAT FX has the sliders do it. Solo silences every other TempestAlike in the same program, and is not saved. Silences says "
               "whether Mute and Solo stop the keys too, or the beat alone. Playback applies the sliders' note effects to the beat's own hits as well, and writes them in "
               "while recording. Latch keeps a strip of the PANEL page where it was let go. Beat Roll repeats a small part of the beat. "
               "PLAY LIST is up to 99 steps, each a beat for a number of bars: click a step, or the +, then a beat. LOOP TO STEP goes round "
               "from the step chosen (an amber mark), STOP ends there. REC LIST writes down the beats as you change them.\n\n"
               "GLOBAL: Velocity bends how hard a key counts, by one of four curves, from 1, which asks the most, to 4. Fixed "
               "Level gives every key Fixed Vel. With Voices at Mono, Keys chooses whether a legato note starts the envelopes again. Oversample trades CPU for "
               "less aliasing, and is held to 384 kHz inside. Anti-alias plays the samples and waves clean; off, they are read as the "
               "instrument reads them, with its false tones. Headroom lowers the output. "
               "Choke Note is a key that plays nothing and cuts this sound off, as another pad would on the instrument. "
               "Polarity: Inverted is upside down, as the instrument's own output is.\n\n"
               "PANEL is the instrument's front panel. Select, the envelope buttons and LFO2 choose what the knobs turn, Shift the "
               "lower legends, and Shift with a \"Show\" button opens its page on the display. Shift with Latch On turns that strip into slider 3 or "
               "4. Bank B has sixteen lower tunings. Save/Load opens the presets, and with Shift stores this one. BPM shows the host's tempo; "
               "in the application it sets it, as does tapping PLAY with Shift.");
}

static void action_samples(int index) {
    char folder[1024], other[1024], also[1200] = "", text[3000];

    (void)index;
    tps_folder(folder, sizeof(folder));
    tps_other(other, sizeof(other));

    if (other[0] != '\0') {
        snprintf(also, sizeof(also), "\nand, for what is not there,\n%s", other);
    }
    snprintf(text, sizeof(text), "%d of %d samples found in\n%s%s\n\n%d more are stand-ins of our own.\n\nA file is named by its number, as \"012 Name.wav\", with \" loop\" before the ending "
             "if it repeats. Samples > Look Again reads what has been added since.", tps_found(), TP_SAMPLES - 1, folder, also, tps_ours());
    show_alert("The Samples", text);
}

static void action_about_samples(int index) {
    (void)index;
    show_alert("About the Samples",
               "The Tempest's own samples are recordings that belong to its maker, so they are not in this plug-in and never will be. That is where "
               "this public version compromises: it generates sounds of its own in their place. Everything else works without them.\n\n"
               "STAND-INS: for each of them the plug-in makes a sound of the same kind by itself, with a similar level, attack, pitch, length and brightness. "
               "They are not the originals and do not sound just like them. Each is called by its kind and number with (stand-in), in "
               "the list and wherever it is chosen, and its button is blue. An amber button has nothing to play.\n\n"
               "YOUR OWN, one at a time: choose the sample, click its button again and pick Use My Own File Here. A copy goes in the samples folder under its "
               "number and plays wherever that sample is used, in every sound. Take My File Out goes back to the stand-in; the file is kept in the folder Replaced. "
               "For many at once, see Samples > Where They Are; if you have a folder of them already, Samples > Use a Folder I Have plays them from there.\n\n"
               "FROM YOUR OWN TEMPEST, for your own use:\n"
               "1. Start from a sound with everything off but Osc 3: its Level full, Key Follow off, Freq and Fine in the middle, no modulation, "
               "delay, distortion or compressor.\n"
               "2. Send it round the filters (Post), or open the lowpass, with no resonance, and put the highpass at 0.\n"
               "3. Set the envelopes to AD with no attack and a long Peak and Decay, so that the sample ends by itself.\n"
               "4. Record one voice output at 44.1 kHz or more, below clipping, one hit of each sample. Several hits averaged have less "
               "hiss.\n"
               "5. Cut each just before it starts and where it ends, leave their levels as they were beside each other, and save as WAV: "
               "\"012 Name.wav\".\n"
               "6. Waves and noises repeat: cut a wave to whole cycles, meeting smoothly, and end the name with \" loop\": \"400 Name loop.wav\". "
               "A wave must come out at middle C when middle C is played.\n\n"
               "Waves and noises tick on the Tempest itself: see Samples > Ticking Loops.\n\n"
               "Then Samples > Look Again. Please keep such recordings to yourself.");
}

static void action_ticking(int index) {
    (void)index;
    show_alert("Ticking Loops",
               "On the Tempest the waves (367 to 463) and noises (1 to 10) do not join up properly where they repeat: a fine tick or buzz lies under a "
               "held note. Drums play once and are not affected.\n\n"
               "It is a fault in the firmware of the Tempest's sample player, SAM, and not in your recording. After the last point of a loop it should head "
               "for the first; it reads past the end instead, holds still for one point, then jumps. Only its maker can put that right.\n\n"
               "This plug-in joins its loops properly, but a recording has the tick in it. To mend a wave:\n"
               "1. Record it two octaves below middle C at 44.1 kHz.\n"
               "2. Cut exactly one cycle, about 674 samples, starting just after the jump. The flat step, about five samples, is then at its end.\n"
               "3. Replace the step with a straight line from the point before it to the first sample of the cycle.\n"
               "4. Change the file's rate to 176.4 kHz without converting it, so that it plays at middle C. End its name with \" loop\".\n\n"
               "A noise: cut one whole turn, or a few seconds between two ticks, and crossfade a millisecond where it joins.\n\n"
               "The README has more.");
}

static void action_look(int index) {
    (void)index;
    tps_open();
}

static void use_other(const char * path) {   // tpSamples notes §5
    prefs_set_string_in("TempestAlike", "samples", path);
    tps_set_other(path);
    tps_open();
}

static void on_other(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        use_other(path);
    }
}

static void action_other(int index) {
    (void)index;
    set_file_browser_start_directory_provider(NULL);
    set_file_browser_directory_changed_callback(NULL);
    open_file_browser_folder(on_other, "A Folder of Your Samples");
}

static void action_no_other(int index) {
    (void)index;
    use_other("");
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("TempestAlike"));
}

static void open_items(tCoord anchor, const char * first, void (*one)(int), const char * second, void (*two)(int), const char * third, void (*three)(int), const char * fourth, void (*four)(int)) {   // the last two may be NULL
    static tMenuItem items[5];

    items[0] = (tMenuItem){
        (char *)first, (tRgb)RGB_GREY_3, one, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        (char *)second, (tRgb)RGB_GREY_3, two, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        (char *)third, (tRgb)RGB_GREY_3, three, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        (char *)fourth, (tRgb)RGB_GREY_3, four, 0, NULL, 0, 0.0, NULL
    };
    items[4] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static void open_samples_menu(tCoord anchor) {
    static tMenuItem items[7];

    static const struct {
        char * title;
        void   (*action)(int);
    }                kItem[6] = {
        {"Look Again",             action_look         },
        {"Where They Are...",      action_samples      },
        {"Use a Folder I Have...", action_other        },
        {"About the Samples...",   action_about_samples},
        {"Ticking Loops...",       action_ticking      },
        {"Stop Using That Folder", action_no_other     },
    };
    char             other[1024];
    int              count;

    tps_other(other, sizeof(other));
    count        = (other[0] != '\0') ? 6 : 5;

    for (int i = 0; i < count; i++) {
        items[i] = (tMenuItem){
            kItem[i].title, (tRgb)RGB_GREY_3, kItem[i].action, 0, NULL, 0, 0.0, NULL
        };
    }

    items[count] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static void open_help_menu(tCoord anchor) {
    open_items(anchor, "The Panel...", action_help, "About TempestAlike...", action_about, NULL, NULL, NULL, NULL);
}

static const tMenuBarItem          kMenuBar[] = {
    {"Presets",  slpb_open_menu                      },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Samples",  open_samples_menu                   },
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

// ---- The view --------------------------------------------------------------------------------------------------

static bool press(void * user, tCoord at) {
    return tpsp_press(user, at) || tplp_press(user, at) || slpb_press(user, at);
}

static bool release(void * user, const void * held, tCoord at) {
    return tpsp_release(user, held, at) || tplp_release(user, held, at) || slpb_release(user, held, at);
}

static const tSynthLibPanelUi      gPanelUi   = {
    .product     = "TempestAlike",
    .canvasWidth = TP_CANVAS_W,
    .tabsTop     =                                 58.0,
    .cards       = true,
    .sectionsTop =                                 90.0,
    .paramCount  = kParamCount,
    .pages       = kPages,
    .pageCount   = COUNT(kPages),
    .menuBar     = kMenuBar,
    .front       = &gTpFrontPanel,
    .frontPage   = TP_FRONT_PAGE,
    .help        = kTpHelp,
    .helpCount   = sizeof(kTpHelp) / sizeof(kTpHelp[0]),
    .hooks       = {.units = tp_value_text,             .lit= lit, .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = slpb_key, .drawControl = draw_sample, .releaseControl = release_sample},
};

static const tSynthLibPluginDesc * gDesc;

static const char * front_sound(void * user) {
    static char      name[SLP_NAME + 1];
    const tSlpDesc * d    = bar_list(user);
    tSlpPreset       preset;
    int              slot = tp_preset_slot(user, d);

    if ((slot < 1) || (slp_get(d, slot - 1, true, &preset, NULL) == eSlpEmpty)) {
        return "Its own sound";
    }
    snprintf(name, sizeof(name), "%s", preset.name);
    return name;
}

// The sounds by category - tpFrontPanel notes §5

static struct {                           // before the first sound loaded from the panel
    const void *     user;                // NULL for none
    const tSlpDesc * list;
    int              slot;
    double           values[kParamCount];
}                       gBefore;
static const tSlpDesc * gLoaded;          // the last from the panel, and its slot
static int              gLoadedSlot;
static const tSlpDesc * gKindOf;          // the sound in use when a category was last turned to
static int              gKindOfSlot;
static int              gKind;

#define INDEX_S    (0.5)                   // how often the names are looked at again, as one can be stored
#define PRESETS    (TP_BANKS * SLP_SLOTS)

static struct {                            // every sound there is, in its bank's order
    char   name[PRESETS][SLP_NAME + 1];
    int8_t kind[PRESETS];                  // -1 for an empty slot
    double when;
}                       gIndex = {.when = -1e9};

static int list_index(const tSlpDesc * d) {
    for (int i = 0; tp_presets(i) != NULL; i++) {
        if (tp_presets(i) == d) {
            return i;
        }
    }

    return 0;
}

static void index_sounds(void) {
    static tSlpPreset preset;
    double            now = synthlib_front_panel_time();

    if (now - gIndex.when < INDEX_S) {
        return;
    }
    gIndex.when = now;

    for (int i = 0; i < PRESETS; i++) {
        const tSlpDesc * d    = tp_presets(i / SLP_SLOTS);
        int              bank = (d != NULL) ? tp_kind_of_bank(tp_bank_name(i / SLP_SLOTS)) : -1;

        if ((d == NULL) || (slp_get(d, i % SLP_SLOTS, true, &preset, NULL) == eSlpEmpty)) {
            gIndex.kind[i]    = -1;
            gIndex.name[i][0] = '\0';
        } else if ((gIndex.name[i][0] == '\0') || (strcmp(gIndex.name[i], preset.name) != 0)) {
            memcpy(gIndex.name[i], preset.name, sizeof(gIndex.name[i]));
            gIndex.kind[i] = (int8_t)((bank >= 0) ? bank : tp_kind_of_sound(preset.name));
        }
    }
}

static int sound_now(void * user) {   // its place in the index, -1 for none
    const tSlpDesc * d    = bar_list(user);
    int              slot = tp_preset_slot(user, d);

    return (slot > 0) ? (list_index(d) * SLP_SLOTS) + slot - 1 : -1;
}

static int kind_shown(void * user) {   // the one turned to, until another sound is loaded
    const tSlpDesc * d = bar_list(user);
    int              slot = tp_preset_slot(user, d), now = sound_now(user);

    index_sounds();

    if ((gKindOf != d) || (gKindOfSlot != slot)) {
        gKindOf     = d;
        gKindOfSlot = slot;
        gKind       = ((now >= 0) && (gIndex.kind[now] >= 0)) ? gIndex.kind[now] : gKind;
    }
    return gKind;
}

static bool front_changed(void * user) {
    return (gBefore.user == user) && (bar_list(user) == gLoaded) && (tp_preset_slot(user, gLoaded) == gLoadedSlot);
}

static void front_load_slot(void * user, int list, int slot) {
    const tSlpDesc * d = bar_list(user);

    if (!front_changed(user)) {
        gBefore.user = user;
        gBefore.list = d;
        gBefore.slot = tp_preset_slot(user, d);
        memcpy(gBefore.values, synthlib_panel_ui_values(), sizeof(gBefore.values));
    }
    slpb_load(user, list, slot);
    gLoaded     = tp_presets(list);
    gLoadedSlot = slot;
}

static void front_revert(void * user) {
    const tSlpDesc * d = gBefore.list;

    for (uint32_t i = 0; i < d->idCount; i++) {
        uint32_t id = d->ids[i];

        if (fabs(synthlib_panel_ui_values()[id] - gBefore.values[id]) > 1e-9) {
            synthlib_panel_ui_edit(user, id, gBefore.values[id]);
        }
    }

    bar_set_current(user, d, gBefore.slot);
    gBefore.user = NULL;
}

static int front_category(void * user, int * count, char * name, size_t len) {
    int kind = kind_shown(user);

    *count = TP_KINDS;

    if (name != NULL) {
        snprintf(name, len, "%s", (kind == eTpMisc) ? "Misc" : tp_kind_name(kind));   // as wide as the knob's column
    }
    return kind;
}

static void front_choose_category(void * user, int kind) {
    (void)kind_shown(user);
    gKind = ((kind >= 0) && (kind < TP_KINDS)) ? kind : gKind;
}

static int front_place(void * user, int * count) {
    int kind = kind_shown(user), now = sound_now(user), place = 0;

    *count = 0;

    for (int i = 0; i < PRESETS; i++) {
        if (gIndex.kind[i] == kind) {
            (*count)++;
            place = (i == now) ? *count : place;
        }
    }

    return place;
}

static void front_load(void * user, int place) {
    int kind = kind_shown(user);

    for (int i = 0; i < PRESETS; i++) {
        if ((gIndex.kind[i] == kind) && (--place == 0)) {
            front_load_slot(user, i / SLP_SLOTS, (i % SLP_SLOTS) + 1);
            return;
        }
    }
}

static void front_step(void * user, int direction) {   // round the category shown
    int count = 0, place = front_place(user, &count);

    if (count > 0) {
        place = (place < 1) ? ((direction > 0) ? 1 : count) : (((place - 1 + direction + count) % count) + 1);
        front_load(user, place);
    }
}

static void front_files(void * user, bool store, tCoord anchor) {
    if (store) {
        slpb_open_store(user);
    } else {
        slpb_open_menu(anchor);
    }
}

static const tTpFrontHost kFront = {
    .key    = tp_play_key, .sound = front_sound, .step = front_step, .files = front_files, .category = front_category, .chooseCategory = front_choose_category, .place = front_place, .load = front_load, .changed = front_changed,
    .revert = front_revert
};

static void panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);
    slpb_init(&kBar);
    slpb_set_banks(bank);
    tp_front_panel_init(&kFront);

    for (uint32_t i = 0; (gDesc != NULL) && (i < gDesc->numParams); i++) {
        synthlib_panel_ui_set_default(gDesc->params[i].id, tp_params()[i].defaultNormalized);
        synthlib_panel_ui_set_steps(gDesc->params[i].id, gDesc->params[i].stepCount);
    }
}

// the SEQ page's values follow the pointer; everything else is the panel's

static bool grab(void * user, double x, double y) {
    return synthlib_panel_ui_press(user, x, y) || tpsp_dragging();
}

static bool keeps_pointer(void * user) {
    return tpsp_dragging() || synthlib_panel_ui_keeps_pointer(user);
}

static void drag_to(void * user, double x, double y) {
    if (tpsp_dragging()) {
        tpsp_drag_to(user, (tCoord){x, y});
    } else {
        synthlib_panel_ui_drag_to(user, x, y);
    }
}

static void let_go(void * user, double x, double y) {
    tpsp_let_go();
    synthlib_panel_ui_release(user, x, y);
}

static bool drag_out(void * user, double x, double y, char * path, size_t len) {
    return tpsp_drag_out(user, (tCoord){x, y}, path, len);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = TP_CANVAS_W,
    .init         = panel_init,
    .sync         = synthlib_panel_ui_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = grab,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = keeps_pointer,
    .dragTo       = drag_to,
    .release      = let_go,
    .dragOut      = drag_out,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = synthlib_panel_ui_pointer,
    .menuActive   = synthlib_panel_ui_menu_active,
};

void * tp_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    synthlib_panel_ui_prefs_init("TempestAlike");   // the dial mode and look
    gDesc = desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
