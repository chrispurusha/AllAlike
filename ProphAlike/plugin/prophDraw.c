/*
 * ProphAlike - the editor panel.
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
// Notes: Docs/code-notes/prophDraw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "prophDraw.h"
#include "synthlibPanelUi.h"
#include "prophHardware.h"
#include "prophParams.h"

#include "synthlibUpdate.h"
#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "geometry.h"
#include "synthlibHost.h"
#include "synthlibTypes.h"
#include "utilsGraphics.h"
#include "meterView.h"
#include "renderBackend.h"
#include "contextMenu.h"
#include "buttonPress.h"
#include "inputState.h"
#include "fileBrowser.h"
#include "bankBrowser.h"
#include "presetPanel.h"
#include "menuBar.h"
#include "synthlibPopups.h"

#include "prophFrontPanel.h"
#include "prophMenu.h"
#include "prophPatch.h"

#define gValue                    synthlib_panel_ui_values() // the panel holds the host's values

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH      alike_font_path()              // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#elif defined (__linux__)
#define FONT_PATH      alike_font_path()              // tools/linux/alikeLinux.c: Arial, or Liberation Sans
#else
#define FONT_PATH      "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MARGIN_X       (16.0)
#define TITLE_Y        (30.0)                // below the menu bar
#define TAB_Y          (58.0)
#define PAGE_Y         (90.0)
#define PATCH_BAR_X    (300.0)

static const tProphPatchHost * gHost;
static bool                    gClip;
static bool                    gLinkBusy;

// notes §18: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap *    gTapVoices;
static const tSynthLibTap *    gTapOutput;
static tSynthLibMeter          gMeterVoices, gMeterLeft, gMeterRight;

void proph_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
    gTapVoices = voices;
    gTapOutput = output;
}

#define LEVELS_W        (102.0)
#define SCOPE_W         (74.0)
#define LEVELS_Y        (23.0)
#define LEVELS_H        (32.0)
#define METER_W         (6.0)
#define METER_GAP       (2.0)
#define SCOPE_COLOUR    {0.40, 0.95, 0.60}

// notes §18
static void draw_levels(void) {
    struct timespec now;
    double          x          = PROPH_CANVAS_W - MARGIN_X - LEVELS_W;
    float           l, r;

    if ((gTapVoices == NULL) || (gTapOutput == NULL)) {
        return;
    }
    clock_gettime(CLOCK_MONOTONIC, &now);
    double          seconds    = (double)now.tv_sec + ((double)now.tv_nsec * 1e-9);

    bool            voiceMeter = (gTapVoices != gTapOutput); // one tap where there are no effects to come after the voices

    if (voiceMeter) {
        synthlib_tap_take_peaks((tSynthLibTap *)gTapVoices, &l, &r);
        synthlib_meter_update(&gMeterVoices, fmaxf(l, r), seconds);
    } else {
        x += METER_W + (2.0 * METER_GAP);
    }
    synthlib_tap_take_peaks((tSynthLibTap *)gTapOutput, &l, &r);
    synthlib_meter_update(&gMeterLeft, l, seconds);
    synthlib_meter_update(&gMeterRight, r, seconds);

    synthlib_scope_draw((tRectangle){{x, LEVELS_Y}, {SCOPE_W, LEVELS_H}}, gTapVoices, (tRgb)SCOPE_COLOUR);
    x += SCOPE_W + (2.0 * METER_GAP);

    if (voiceMeter) {
        synthlib_meter_draw((tRectangle){{x, LEVELS_Y}, {METER_W, LEVELS_H}}, &gMeterVoices);
        x += METER_W + (2.0 * METER_GAP);
    }
    synthlib_meter_draw((tRectangle){{x, LEVELS_Y}, {METER_W, LEVELS_H}}, &gMeterLeft);
    synthlib_meter_draw((tRectangle){{x + METER_W + METER_GAP, LEVELS_Y}, {METER_W, LEVELS_H}}, &gMeterRight);
}

void proph_draw_set_clip(bool on) {
    gClip = on;
}

void proph_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

// ---- Presets - notes §9: SynthLib's presetPanel does the work, this says what a sound is here --------------

static uint8_t device(void) {
    return (uint8_t)lround(gValue[kProphParamHwDevice] * 15.0);
}

static const tPresetPanelReader gReader      = {
    .device   = device,
    .expected = PROPH_PRESETS,
    .silent   = "Nothing came back. Check the MIDI port, the Channel (the Prophecy's global MIDI channel), and that MIDI runs both ways.",
};

static const tPresetPanelDesc   gPresetPanel = {
    .banks        = proph_presets,
    .sound        = "Single",
    .place        = ", from A000",
    .soundsFolder = proph_patch_sounds_folder,
    .canvasWidth  = PROPH_CANVAS_W,
    .canvasHeight = PROPH_CANVAS_H,
    .top          = TITLE_Y,
    .reader       = &gReader,
};

void proph_draw_set_host(const tProphPatchHost * host) {
    gHost = host;
    preset_panel_init(&gPresetPanel, &host->sound);
}

void proph_draw_play_key(void * user, int note, double velocity) {
    if (gHost != NULL) {
        gHost->playKey(user, note, velocity);
    }
}

double proph_draw_tempo(void) {
    return ((gHost != NULL) && (preset_panel_user() != NULL)) ? gHost->tempo(preset_panel_user()) : 120.0;
}

static int category_of(int number) {
    static double normalized[kProphParamCount];

    proph_patch_from_single(preset_banks_single(proph_presets(), number), normalized);
    return (int)lround(normalized[kProphPProgramCategory] * gProphParams[kProphPProgramCategory].stepCount);
}

void proph_draw_step_category(int direction) {
    int count = preset_banks_count(proph_presets());
    int from  = (preset_panel_preset() > 0) ? (preset_panel_preset() - 1) : 0;

    for (int k = 1; (preset_panel_preset() > 0) && (k < count); k++) {
        int at = (((from + (direction * k)) % count) + count) % count;

        if (category_of(at + 1) == category_of(preset_panel_preset())) {
            preset_panel_load(at + 1);
            return;
        }
    }
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is ProphAlike's own part

void proph_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

static void draw_before(void * user) {
    (void)user;
    synthlib_panel_ui_fitted_button((tRectangle){{MARGIN_X + 92.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}}, "CLIP",
                                    gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_levels();
    preset_panel_draw(PATCH_BAR_X);
}

static bool press(void * user, tCoord at) {
    (void)user;
    return preset_panel_press(at);
}

static bool release(void * user, const void * held, tCoord at) {
    (void)user;
    return preset_panel_release(held, at);
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;
    return preset_panel_key(glfwKey, codepoint);
}

// notes §16: Link on but not working - amber, saying why
static const char * warning(void * user, uint32_t paramId) {
    (void)user;

    if (paramId != kProphParamHwLink) {
        return NULL;
    }

    if (hardware_link_port()[0] == '\0') {
        return "NO PORT";
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    preset_panel_draw_progress();
    SYNTHLIB_UPDATE_TICK("ProphAlike", "chrispurusha/AllAlike");
}

// prophParams notes §20: an oscillator model's sections only while the OSC Set puts that model in their slot
static bool shown(void * user, const tSynthLibSection * section, const double * values) {
    int oscSet = (int)lround(values[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount);

    (void)user;

    for (uint32_t i = 0; i < gProphModelSectionCount; i++) {
        if (gProphModelSections[i].section == section) {
            return proph_osc_set_model(oscSet, gProphModelSections[i].slot) == gProphModelSections[i].model;
        }
    }

    return true;
}

// prophParams notes §19: a Prophecy parameter the engine does not play yet is drawn dimmed; it still edits, loads and saves
static bool lit(void * user, uint32_t paramId, const double * values) {
    static const uint32_t kPlayed[] = {   // the controls the engine plays; the rest are drawn dim
        kProphPOsc1ReedOSCInstrumentType,                   kProphPOsc1ReedOSCPressureEG,                      kProphPOsc1ReedOSCPressureEGIntensity,             kProphPOsc1ReedOSCPressureEGIntModSource,           kProphPOsc1ReedOSCPressureEGIntModIntensity, kProphPOsc1ReedOSCPressureLFO, kProphPOsc1ReedOSCPressureLFOIntensity, kProphPOsc1ReedOSCPressureModSource, kProphPOsc1ReedOSCPressureModIntensity, kProphPOsc1ReedOSCReedModSource, kProphPOsc1ReedOSCReedModIntensity, kProphPOsc1ReedOSCNoiseLevel,
        kProphPOSCSet,                                      kProphPOsc1CombFilterOSCNoiseLevel,                kProphPOsc1CombFilterOSCInputWaveForm,             kProphPOsc1CombFilterOSCInputWaveLevel,
        kProphPOsc1CombFilterOSCInputGain,                  kProphPOsc1CombFilterOSCCombFilterFeedback,        kProphPOsc1CombFilterOSCLoopLPFFrequency,
        kProphPOsc1CombFilterOSCFeedbackModEG,              kProphPOsc1CombFilterOSCFeedbackModEGIntensity,    kProphPOsc1CombFilterOSCFeedbackModSource,
        kProphPOsc1CombFilterOSCFeedbackModIntensity,       kProphPOsc2CombFilterOSCNoiseLevel,                kProphPOsc2CombFilterOSCInputWaveForm,
        kProphPOsc2CombFilterOSCInputWaveLevel,             kProphPOsc2CombFilterOSCInputGain,                 kProphPOsc2CombFilterOSCCombFilterFeedback,
        kProphPOsc2CombFilterOSCLoopLPFFrequency,           kProphPOsc2CombFilterOSCFeedbackModEG,             kProphPOsc2CombFilterOSCFeedbackModEGIntensity,
        kProphPOsc2CombFilterOSCFeedbackModSource,          kProphPOsc2CombFilterOSCFeedbackModIntensity,      kProphPOsc1VPMOSCCarrierWave,
        kProphPOsc1VPMOSCCarrierLevel,                      kProphPOsc1VPMOSCCarrierLevelModEG,                kProphPOsc1VPMOSCCarrierLevelModEGIntensity,
        kProphPOsc1VPMOSCCarrierLevelModSource,             kProphPOsc1VPMOSCCarrierLevelModIntensity,         kProphPOsc1VPMOSCCarrierTableShape,
        kProphPOsc1VPMOSCCarrierTableShapeModLFO,           kProphPOsc1VPMOSCCarrierTableShapeModLFOIntensity,
        kProphPOsc1VPMOSCCarrierTableShapeModSource,        kProphPOsc1VPMOSCCarrierTableShapeModIntensity,    kProphPOsc1VPMOSCCarrierFeedbackGain,
        kProphPOsc1VPMOSCModulatorFrequencySemiTone,        kProphPOsc1VPMOSCModulatorFrequencyFineTune,
        kProphPOsc1VPMOSCModulatorPitchKeyboardTrack,       kProphPOsc1VPMOSCModulatorPitchModSource,          kProphPOsc1VPMOSCModulatorPitchModIntensity,
        kProphPOsc1VPMOSCModulatorWave,                     kProphPOsc1VPMOSCModulatorLevel,                   kProphPOsc1VPMOSCModulatorLevelModEG,
        kProphPOsc1VPMOSCModulatorLevelModEGInt,            kProphPOsc1VPMOSCModulatorLevelModSource,          kProphPOsc1VPMOSCModulatorLevelModIntensity,
        kProphPOsc2VPMOSCCarrierWave,                       kProphPOsc2VPMOSCCarrierLevel,                     kProphPOsc2VPMOSCCarrierLevelModEG,
        kProphPOsc2VPMOSCCarrierLevelModEGIntensity,        kProphPOsc2VPMOSCCarrierLevelModSource,            kProphPOsc2VPMOSCCarrierLevelModIntensity,
        kProphPOsc2VPMOSCCarrierTableShape,                 kProphPOsc2VPMOSCCarrierTableShapeModLFO,          kProphPOsc2VPMOSCCarrierTableShapeModLFOIntensity,
        kProphPOsc2VPMOSCCarrierTableShapeModSource,        kProphPOsc2VPMOSCCarrierTableShapeModIntensity,    kProphPOsc2VPMOSCCarrierFeedbackGain,
        kProphPOsc2VPMOSCModulatorFrequencySemiTone,        kProphPOsc2VPMOSCModulatorFrequencyFineTune,
        kProphPOsc2VPMOSCModulatorPitchKeyboardTrack,       kProphPOsc2VPMOSCModulatorPitchModSource,          kProphPOsc2VPMOSCModulatorPitchModIntensity,
        kProphPOsc2VPMOSCModulatorWave,                     kProphPOsc2VPMOSCModulatorLevel,                   kProphPOsc2VPMOSCModulatorLevelModEG,
        kProphPOsc2VPMOSCModulatorLevelModEGInt,            kProphPOsc2VPMOSCModulatorLevelModSource,          kProphPOsc2VPMOSCModulatorLevelModIntensity,
        kProphPOsc2ModOSCModulationType,                    kProphPOsc2ModOSCInputSelect,                      kProphPOsc2ModOSCRingCarrierSelect,                kProphPOsc2ModOSCCrossCarrierSelect,
        kProphPOsc2ModOSCCrossModulationDepth,              kProphPOsc2ModOSCCrossModDepthModEG,               kProphPOsc2ModOSCCrossModDepthModEGIntensity,
        kProphPOsc2ModOSCCrossModDepthModSource,            kProphPOsc2ModOSCCrossModDepthModIntensity,        kProphPOsc2ModOSCSyncSlaveWaveSelect,              kProphPOsc2ModOSCSyncModulatorShape,
        kProphPSubOSCPitchSource,                           kProphPSubOSCRelativeSemiTone,                     kProphPSubOSCRelativeFineTune,                     kProphPSubOSCWaveForm,
        kProphPOSC2MixerOutput1Level,                       kProphPSubOSCMixerOutput1Level,
        kProphPFilter1CutoffFrequencyKBDTRKLowKey,          kProphPFilter1CutoffFrequencyKBDTRKHighKey,        kProphPFilter1CutoffFrequencyKBDTRKLowerIntensity, kProphPFilter1CutoffFrequencyKBDTRKHigherIntensity,
        kProphPFilter1CutoffFrequencyModEG,                 kProphPFilter1CutoffFrequencyModEGInt,             kProphPFilter1CutoffFrequencyModLFO,               kProphPFilter1CutoffFrequencyModLFOInt,
        kProphPFilter1CutoffFrequencyModSource,             kProphPFilter1CutoffFrequencyModIntensity,         kProphPEG1VelocityControlLevel,                    kProphPEG2VelocityControlLevel,
        kProphPEG3VelocityControlLevel,                     kProphPEG4VelocityControlLevel,
        kProphPEG1VelocityControlAttackTime,                kProphPEG1VelocityControlDecayTime,                kProphPEG1VelocityControlSlopeTime,                kProphPEG1VelocityControlReleaseTime,
        kProphPEG2VelocityControlAttackTime,                kProphPEG2VelocityControlDecayTime,                kProphPEG2VelocityControlSlopeTime,                kProphPEG2VelocityControlReleaseTime,
        kProphPEG3VelocityControlAttackTime,                kProphPEG3VelocityControlDecayTime,                kProphPEG3VelocityControlSlopeTime,                kProphPEG3VelocityControlReleaseTime,
        kProphPEG4VelocityControlAttackTime,                kProphPEG4VelocityControlDecayTime,                kProphPEG4VelocityControlSlopeTime,                kProphPEG4VelocityControlReleaseTime,
        kProphPFilterRouting,                               kProphPFilter2FilterType,                          kProphPFilter2InputTrim,                           kProphPFilter2CutoffFrequency,
        kProphPFilter2Resonance,                            kProphPFilter2CutoffFrequencyKBDTRKLowKey,         kProphPFilter2CutoffFrequencyKBDTRKHighKey,        kProphPFilter2CutoffFrequencyKBDTRKLowerIntensity,
        kProphPFilter2CutoffFrequencyKBDTRKHigherIntensity, kProphPFilter2CutoffFrequencyModEG,                kProphPFilter2CutoffFrequencyModEGInt,             kProphPFilter2CutoffFrequencyModLFO,
        kProphPFilter2CutoffFrequencyModLFOInt,             kProphPFilter2CutoffFrequencyModSource,            kProphPFilter2CutoffFrequencyModIntensity,         kProphPOSC1MixerOutput2Level,
        kProphPOSC2MixerOutput2Level,                       kProphPSubOSCMixerOutput2Level,                    kProphPAmp1Amplitude,                              kProphPAmp1AmplitudeKBDTRKLowKey,
        kProphPAmp1AmplitudeKBDTRKHighKey,                  kProphPAmp1AmplitudeKBDTRKLowerIntensity,          kProphPAmp1AmplitudeKBDTRKHigherIntensity,         kProphPAmp1AmplitudeModEG,
        kProphPAmp1AmplitudeModEGIntensity,                 kProphPAmp1AmplitudeModSource,                     kProphPAmp1AmplitudeModIntensity,                  kProphPAmp2Amplitude,
        kProphPAmp2AmplitudeKBDTRKLowKey,                   kProphPAmp2AmplitudeKBDTRKHighKey,                 kProphPAmp2AmplitudeKBDTRKLowerIntensity,          kProphPAmp2AmplitudeKBDTRKHigherIntensity,
        kProphPAmp2AmplitudeModEG,                          kProphPAmp2AmplitudeModEGIntensity,                kProphPAmp2AmplitudeModSource,                     kProphPAmp2AmplitudeModIntensity,
        kProphPAmpEGVelocityControlLevel,                   kProphPAmpEGVelocityControlAttackTime,             kProphPAmpEGVelocityControlDecayTime,              kProphPAmpEGVelocityControlSlopeTime,
        kProphPAmpEGVelocityControlReleaseTime,
        kProphP2BandPEQHighFreq,                            kProphP2BandPEQHighQ,                              kProphP2BandPEQHighGain,                           kProphP2BandPEQLowFreq,
        kProphP2BandPEQLowQ,                                kProphP2BandPEQLowGain,                            kProphPOutputPanpot,                               kProphPOutputPanpotModSource,                       kProphPOutputPanpotModIntensity,
        kProphPWahResonance,                                kProphPWahLowFrequency,                            kProphPWahHighFrequency,                           kProphPWahSweepSource,
        kProphPWahSweepDirection,                           kProphPWahLevel,                                   kProphPWahEffectBalance,                           kProphPDelayReverbSelect,
        kProphPChorusFlangerDelayTime,                      kProphPChorusFlangerFeedback,                      kProphPChorusFlangerLFOSelect,                     kProphPChorusFlangerDepth,
        kProphPChorusFlangerEffectBalance,                  kProphPDelayTime,                                  kProphPDelayFeedback,                              kProphPDelayHighDump,
        kProphPDelayEffectBalance,
        kProphPEG1StartLevel,                               kProphPEG1AttackTime,                              kProphPEG1AttackLevel,                             kProphPEG1DecayTime,
        kProphPEG1BreakPoint,                               kProphPEG1SlopeTime,                               kProphPEG1SustainLevel,                            kProphPEG1ReleaseTime,
        kProphPEG1ReleaseLevel,                             kProphPEG2StartLevel,                              kProphPEG2AttackTime,                              kProphPEG2AttackLevel,
        kProphPEG2DecayTime,                                kProphPEG2BreakPoint,                              kProphPEG2SlopeTime,                               kProphPEG2SustainLevel,
        kProphPEG2ReleaseTime,                              kProphPEG2ReleaseLevel,                            kProphPEG3StartLevel,                              kProphPEG3AttackTime,
        kProphPEG3AttackLevel,                              kProphPEG3DecayTime,                               kProphPEG3BreakPoint,                              kProphPEG3SlopeTime,
        kProphPEG3SustainLevel,                             kProphPEG3ReleaseTime,                             kProphPEG3ReleaseLevel,                            kProphPEG4StartLevel,
        kProphPEG4AttackTime,                               kProphPEG4AttackLevel,                             kProphPEG4DecayTime,                               kProphPEG4BreakPoint,
        kProphPEG4SlopeTime,                                kProphPEG4SustainLevel,                            kProphPEG4ReleaseTime,                             kProphPEG4ReleaseLevel,
        kProphPLFO1WaveForm,                                kProphPLFO1KeySyncSW,                              kProphPLFO1Mode,                                   kProphPLFO1Frequency,
        kProphPLFO1Offset,                                  kProphPLFO1Delay,                                  kProphPLFO1FadeIn,                                 kProphPLFO2WaveForm,
        kProphPLFO2KeySyncSW,                               kProphPLFO2Mode,                                   kProphPLFO2Frequency,                              kProphPLFO2Offset,
        kProphPLFO2Delay,                                   kProphPLFO2FadeIn,                                 kProphPLFO3WaveForm,                               kProphPLFO3KeySyncSW,
        kProphPLFO3Mode,                                    kProphPLFO3Frequency,                              kProphPLFO3Offset,                                 kProphPLFO3Delay,
        kProphPLFO3FadeIn,                                  kProphPLFO4WaveForm,                               kProphPLFO4KeySyncSW,                              kProphPLFO4Mode,
        kProphPLFO4Frequency,                               kProphPLFO4Offset,                                 kProphPLFO4Delay,                                  kProphPLFO4FadeIn,
        kProphPOSC1PitchModLFO,                             kProphPOSC1PitchModLFOIntensity,                   kProphPOSC1PitchModLFOIntCCn1Control,              kProphPOSC1PitchModSrource,
        kProphPOSC1PitchModIntensity,                       kProphPOSC2PitchModLFO,                            kProphPOSC2PitchModLFOIntensity,                   kProphPOSC2PitchModLFOIntCCn1Control,
        kProphPOSC2PitchModSrource,                         kProphPOSC2PitchModIntensity,
    };

    (void)user;
    (void)values;

    for (size_t i = 0; i < sizeof(kPlayed) / sizeof(kPlayed[0]); i++) {
        if (paramId == kPlayed[i]) {
            return true;
        }
    }

    return (paramId < kProphParamFirstProgram) || (paramId >= kProphParamAftertouch);   // the host's controllers play
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "ProphAlike",
    .canvasWidth = PROPH_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .front       = &gProphFrontPanel,
    .frontPage   = PROPH_FRONT_PAGE,
    .paramCount  = kProphParamCount,
    .envSeconds  = proph_env_view_seconds,
    .envLevel    = proph_env_view_level,
    .tick        = tick,
    .hooks       = {
        .drawBefore = draw_before, .press = press, .release = release, .key = key, .warning = warning, .shown = shown, .lit = lit,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void proph_draw_init(const tProphPage * pages, uint32_t pageCount, tProphUnitText units, tProphDialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = proph_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kProphParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gProphParams[i].stepCount);
    }
}
