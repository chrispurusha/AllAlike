/*
 * Z1Alike - the editor panel.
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
// Notes: Docs/code-notes/z1Draw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "z1Draw.h"
#include "z1FrontPanel.h"
#include "synthlibLevels.h"
#include "synthlibPanelUi.h"
#include "z1Hardware.h"
#include "z1Help.h"
#include "z1Params.h"

#include "synthlibUpdate.h"
#include "tooltip.h"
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

#include "z1Menu.h"
#include "z1Patch.h"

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

static const tZ1PatchHost * gHost;
static bool                 gClip;
static bool                 gLinkBusy;

// notes §18: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;

void z1_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
    gTapVoices = voices;
    gTapOutput = output;
}

void z1_draw_set_clip(bool on) {
    gClip = on;
}

void z1_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

// ---- Presets - notes §9: SynthLib's presetPanel does the work, this says what a sound is here --------------

static uint8_t device(void) {
    return (uint8_t)lround(gValue[kZ1ParamHwDevice] * 15.0);
}

static const tPresetPanelReader gReader      = {
    .device   = device,
    .expected =                                                                                                                 256,
    .silent   = "Nothing came back. Check the MIDI port, the Channel (the Z1's global MIDI channel), and that MIDI runs both ways.",
};

static tPresetPanelDesc         gPresetPanel = {
    .banks        = z1_presets,
    .sound        = "Single",
    .place        = ", from A000",
    .soundsFolder = z1_patch_sounds_folder,
    .canvasWidth  = Z1_CANVAS_W,
    .canvasHeight = Z1_CANVAS_H,
    .top          = TITLE_Y,
    .reader       = &gReader,
};

void z1_draw_set_host(const tZ1PatchHost * host) {
    gHost = host;
    preset_panel_init(&gPresetPanel, &host->sound);
}

void z1_draw_play_key(void * user, int note, double velocity) {
    if (gHost != NULL) {
        gHost->playKey(user, note, velocity);
    }
}

double z1_draw_tempo(void) {
    return ((gHost != NULL) && (preset_panel_user() != NULL)) ? gHost->tempo(preset_panel_user()) : 120.0;
}


// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is Z1Alike's own part

void z1_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

// ---- the X-Y pad, on the CONTROL page - z1Params notes §27 ------------------------------------------------

#define PAD_X       (22.0)   // on a card under the controller sections
#define PAD_Y       (431.0)
#define PAD_W       (816.0)
#define PAD_SIZE    (164.0)
#define PAD_DOT     (6.0)

static const tRectangle kPad     = {{PAD_X, PAD_Y}, {PAD_W, PAD_SIZE}};
static bool             gPadHeld = false;

static bool on_pad_page(void);
static tSynthLibPanelUi gPanelUi;

static double pad_fraction(double at, double from, double size) {
    return fmin(1.0, fmax(0.0, (at - from) / size));
}

static void draw_pad(void) {
    double x = gValue[kZ1ParamPadX], y = gValue[kZ1ParamPadY];
    tCoord mid = {PAD_X + (PAD_W / 2.0), PAD_Y + (PAD_SIZE / 2.0)};
    tCoord dot = {PAD_X + (x * PAD_W), PAD_Y + ((1.0 - y) * PAD_SIZE)};

    synthlib_panel_ui_draw_card((tRectangle){{MARGIN_X, PAD_Y - 23.0}, {Z1_CANVAS_W - (2.0 * MARGIN_X), PAD_SIZE + 29.0}}, "PAD", (tRgb)RGB_SECTION_CONTROL);
    set_rgb_colour((tRgb){0.12, 0.13, 0.15});
    render_rectangle(mainArea, kPad);
    set_rgb_colour((tRgb)RGB_GREY_3);
    render_line(mainArea, (tCoord){mid.x, PAD_Y}, (tCoord){mid.x, PAD_Y + PAD_SIZE}, 1.0);
    render_line(mainArea, (tCoord){PAD_X, mid.y}, (tCoord){PAD_X + PAD_W, mid.y}, 1.0);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_line(mainArea, (tCoord){dot.x, PAD_Y}, (tCoord){dot.x, PAD_Y + PAD_SIZE}, 1.0);
    render_line(mainArea, (tCoord){PAD_X, dot.y}, (tCoord){PAD_X + PAD_W, dot.y}, 1.0);
    set_rgb_colour(gPadHeld ? (tRgb)RGB_WHITE : (tRgb){0.45, 0.65, 0.75});
    render_circle_part(mainArea, dot, PAD_DOT, 16, 0, 16);
    tooltip_at(kPad, "X-Y Pad\nDrag to play the sound: across does one thing, up and down another, both up to the sound. It springs back unless Hold is on.");
}

bool z1_draw_pad_press(void * user, double x, double y) {
    if (!on_pad_page() || !within_rectangle((tCoord){x, y}, kPad)) {
        return false;
    }
    gPadHeld = true;
    z1_draw_pad_drag(user, x, y);
    return true;
}

bool z1_draw_pad_held(void) {
    return gPadHeld;
}

void z1_draw_pad_drag(void * user, double x, double y) {
    if (gPadHeld) {
        synthlib_panel_ui_edit(user, kZ1ParamPadX, pad_fraction(x, PAD_X, PAD_W));
        synthlib_panel_ui_edit(user, kZ1ParamPadY, 1.0 - pad_fraction(y, PAD_Y, PAD_SIZE));
    }
}

// z1Params notes §27: back to the centre on release, unless the program's Pad Hold is on
void z1_draw_pad_release(void * user) {
    gPadHeld = false;

    if ((gValue[kZ1ParamPadHold] < 0.5) && !z1_function_on(gValue, eZ1FnPadHold)) {   // z1Params notes §35: the Foot SW's Pad Hold too
        synthlib_panel_ui_edit(user, kZ1ParamPadX, 0.5);
        synthlib_panel_ui_edit(user, kZ1ParamPadY, 0.5);
    }
}

void z1_draw_pad_move(void * user, double x, double y, bool letGo) {
    synthlib_panel_ui_edit(user, kZ1ParamPadX, x);
    synthlib_panel_ui_edit(user, kZ1ParamPadY, y);

    if (letGo) {
        z1_draw_pad_release(user);
    }
}

// ---- the whole panel in a wide window - z1FrontPanel notes §4 ---------------------------------------------

#define WHOLE_BUTTON_W    (88.0)
#define WHOLE_BUTTON_H    (14.0)
#define WHOLE_LEVELS_W    (130.0)   // the meters' room at the right of the title row

static const tRectangle kWholeButton = {{(Z1_CANVAS_W - MARGIN_X) - WHOLE_BUTTON_W, 556.0}, {WHOLE_BUTTON_W, WHOLE_BUTTON_H}};
static const tRectangle kTabsButton  = {{Z1_WHOLE_W - WHOLE_LEVELS_W - WHOLE_BUTTON_W, TITLE_Y + 2.0}, {WHOLE_BUTTON_W, WHOLE_BUTTON_H}};

// the button that goes to the other layout, NULL where there is none
static const tRectangle * whole_button(void) {
    return gPanelUi.frontAlone ? &kTabsButton : ((synthlib_panel_ui_page() == Z1_FRONT_PAGE) ? &kWholeButton : NULL);
}

static void draw_whole_button(void) {
    const tRectangle * r      = whole_button();
    tRgb               colour = (tRgb)RGB_GREY_7;

    if (r != NULL) {
        synthlib_panel_ui_fitted_button(*r, gPanelUi.frontAlone ? "Back to Tabs" : "Whole Panel",
                                        synthlib_button_held(r) ? synthlib_button_held_colour(colour) : colour, (tRgb)RGB_BLACK);
        tooltip_at(*r, gPanelUi.frontAlone ? "Goes back to the tabs, in the usual window." : "Opens a wide window that shows all of the front panel at once.");
    }
}

void z1_draw_set_whole(bool whole) {
    gPanelUi.frontAlone       = whole;
    gPanelUi.front            = whole ? z1_front_panel_whole() : &gZ1FrontPanel;
    gPanelUi.canvasWidth      = whole ? Z1_WHOLE_W : Z1_CANVAS_W;
    gPresetPanel.canvasWidth  = whole ? (kTabsButton.coord.x + MARGIN_X - 8.0) : Z1_CANVAS_W;   // its row ends at the button
    gPresetPanel.canvasHeight = whole ? Z1_WHOLE_H : Z1_CANVAS_H;
}

void z1_draw_toggle_whole(void) {
    if ((gHost != NULL) && (preset_panel_user() != NULL)) {
        gHost->showWhole(preset_panel_user(), !gPanelUi.frontAlone);
    }
}

static void draw_after(void * user) {
    (void)user;
    draw_whole_button();

    if (on_pad_page()) {
        draw_pad();
    }
}

static void draw_before(void * user) {
    (void)user;
    (void)sllv_draw_taps(gTapVoices, gTapOutput, gClip, "Z1Alike", gPanelUi.canvasWidth);
    preset_panel_draw(PATCH_BAR_X);
}

static bool press(void * user, tCoord at) {
    const tRectangle * whole = whole_button();

    (void)user;

    if ((whole != NULL) && within_rectangle(at, draw_button_bounds(*whole))) {
        synthlib_button_press(whole);
        return true;
    }
    return preset_panel_press(at);
}

static bool release(void * user, const void * held, tCoord at) {
    const tRectangle * whole = whole_button();

    (void)user;

    if ((whole != NULL) && (held == whole)) {
        if (synthlib_button_clicked(held, whole, draw_button_bounds(*whole), at)) {
            z1_draw_toggle_whole();
        }
        return true;
    }
    return preset_panel_release(held, at);
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;
    return preset_panel_key(glfwKey, codepoint);
}

// notes §16: Link on but not working - amber, saying why
static const char * warning(void * user, uint32_t paramId) {
    (void)user;

    if (paramId != kZ1ParamHwLink) {
        return NULL;
    }

    if (hardware_link_port_index() < 0) {
        return "NO PORT";
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    preset_panel_draw_progress();
    SYNTHLIB_UPDATE_TICK("Z1Alike", "chrispurusha/AllAlike");
}

// z1Params notes §20, §24: an oscillator model's sections only while their slot plays that model
static bool shown(void * user, const tSynthLibSection * section, const double * values) {
    (void)user;

    for (uint32_t i = 0; i < gZ1ModelSectionCount; i++) {
        if (gZ1ModelSections[i].section == section) {
            return z1_slot_model(values, gZ1ModelSections[i].slot) == gZ1ModelSections[i].model;
        }
    }

    return true;
}

// z1Params notes §19: a Prophecy parameter the engine does not play yet is drawn dimmed; it still edits, loads and saves
static bool lit(void * user, uint32_t paramId, const double * values) {
    static const uint32_t kPlayed[] = {   // the controls the engine plays; the rest are drawn dim
        kZ1POsc1ReedOSCInstrumentType,                   kZ1POsc1ReedOSCPressureEG,                      kZ1POsc1ReedOSCPressureEGIntensity,             kZ1POsc1ReedOSCPressureEGIntModSource,           kZ1POsc1ReedOSCPressureEGIntModIntensity, kZ1POsc1ReedOSCPressureLFO, kZ1POsc1ReedOSCPressureLFOIntensity, kZ1POsc1ReedOSCPressureModSource, kZ1POsc1ReedOSCPressureModIntensity, kZ1POsc1ReedOSCReedModSource, kZ1POsc1ReedOSCReedModIntensity, kZ1POsc1ReedOSCNoiseLevel,
        kZ1ParamOsc1Type,                                kZ1ParamOsc2Type,                               kZ1POsc1CombFilterOSCNoiseLevel,                kZ1POsc1CombFilterOSCInputWaveForm,              kZ1POsc1CombFilterOSCInputWaveLevel,
        kZ1POsc1CombFilterOSCInputGain,                  kZ1POsc1CombFilterOSCCombFilterFeedback,        kZ1POsc1CombFilterOSCLoopLPFFrequency,
        kZ1POsc1CombFilterOSCFeedbackModEG,              kZ1POsc1CombFilterOSCFeedbackModEGIntensity,    kZ1POsc1CombFilterOSCFeedbackModSource,
        kZ1POsc1CombFilterOSCFeedbackModIntensity,       kZ1POsc2CombFilterOSCNoiseLevel,                kZ1POsc2CombFilterOSCInputWaveForm,
        kZ1POsc2CombFilterOSCInputWaveLevel,             kZ1POsc2CombFilterOSCInputGain,                 kZ1POsc2CombFilterOSCCombFilterFeedback,
        kZ1POsc2CombFilterOSCLoopLPFFrequency,           kZ1POsc2CombFilterOSCFeedbackModEG,             kZ1POsc2CombFilterOSCFeedbackModEGIntensity,
        kZ1POsc2CombFilterOSCFeedbackModSource,          kZ1POsc2CombFilterOSCFeedbackModIntensity,      kZ1POsc1VPMOSCCarrierWave,
        kZ1POsc1VPMOSCCarrierLevel,                      kZ1POsc1VPMOSCCarrierLevelModEG,                kZ1POsc1VPMOSCCarrierLevelModEGIntensity,
        kZ1POsc1VPMOSCCarrierLevelModSource,             kZ1POsc1VPMOSCCarrierLevelModIntensity,         kZ1POsc1VPMOSCCarrierTableShape,
        kZ1POsc1VPMOSCCarrierTableShapeModLFO,           kZ1POsc1VPMOSCCarrierTableShapeModLFOIntensity,
        kZ1POsc1VPMOSCCarrierTableShapeModSource,        kZ1POsc1VPMOSCCarrierTableShapeModIntensity,    kZ1POsc1VPMOSCCarrierFeedbackGain,
        kZ1POsc1VPMOSCModulatorFrequencySemiTone,        kZ1POsc1VPMOSCModulatorFrequencyFineTune,
        kZ1POsc1VPMOSCModulatorPitchKeyboardTrack,       kZ1POsc1VPMOSCModulatorPitchModSource,          kZ1POsc1VPMOSCModulatorPitchModIntensity,
        kZ1POsc1VPMOSCModulatorWave,                     kZ1POsc1VPMOSCModulatorLevel,                   kZ1POsc1VPMOSCModulatorLevelModEG,
        kZ1POsc1VPMOSCModulatorLevelModEGInt,            kZ1POsc1VPMOSCModulatorLevelModSource,          kZ1POsc1VPMOSCModulatorLevelModIntensity,
        kZ1POsc2VPMOSCCarrierWave,                       kZ1POsc2VPMOSCCarrierLevel,                     kZ1POsc2VPMOSCCarrierLevelModEG,
        kZ1POsc2VPMOSCCarrierLevelModEGIntensity,        kZ1POsc2VPMOSCCarrierLevelModSource,            kZ1POsc2VPMOSCCarrierLevelModIntensity,
        kZ1POsc2VPMOSCCarrierTableShape,                 kZ1POsc2VPMOSCCarrierTableShapeModLFO,          kZ1POsc2VPMOSCCarrierTableShapeModLFOIntensity,
        kZ1POsc2VPMOSCCarrierTableShapeModSource,        kZ1POsc2VPMOSCCarrierTableShapeModIntensity,    kZ1POsc2VPMOSCCarrierFeedbackGain,
        kZ1POsc2VPMOSCModulatorFrequencySemiTone,        kZ1POsc2VPMOSCModulatorFrequencyFineTune,
        kZ1POsc2VPMOSCModulatorPitchKeyboardTrack,       kZ1POsc2VPMOSCModulatorPitchModSource,          kZ1POsc2VPMOSCModulatorPitchModIntensity,
        kZ1POsc2VPMOSCModulatorWave,                     kZ1POsc2VPMOSCModulatorLevel,                   kZ1POsc2VPMOSCModulatorLevelModEG,
        kZ1POsc2VPMOSCModulatorLevelModEGInt,            kZ1POsc2VPMOSCModulatorLevelModSource,          kZ1POsc2VPMOSCModulatorLevelModIntensity,
        kZ1POsc2ModOSCModulationType,                    kZ1POsc2ModOSCInputSelect,                      kZ1POsc2ModOSCRingCarrierSelect,                kZ1POsc2ModOSCCrossCarrierSelect,
        kZ1POsc2ModOSCCrossModulationDepth,              kZ1POsc2ModOSCCrossModDepthModEG,               kZ1POsc2ModOSCCrossModDepthModEGIntensity,
        kZ1POsc2ModOSCCrossModDepthModSource,            kZ1POsc2ModOSCCrossModDepthModIntensity,        kZ1POsc2ModOSCSyncSlaveWaveSelect,              kZ1POsc2ModOSCSyncModulatorShape,
        kZ1PSubOSCPitchSource,                           kZ1PSubOSCRelativeSemiTone,                     kZ1PSubOSCRelativeFineTune,                     kZ1PSubOSCWaveForm,
        kZ1POSC2MixerOutput1Level,                       kZ1PSubOSCMixerOutput1Level,
        kZ1PFilter1CutoffFrequencyKBDTRKLowKey,          kZ1PFilter1CutoffFrequencyKBDTRKHighKey,        kZ1PFilter1CutoffFrequencyKBDTRKLowerIntensity, kZ1PFilter1CutoffFrequencyKBDTRKHigherIntensity,
        kZ1PFilter1CutoffFrequencyModEG,                 kZ1PFilter1CutoffFrequencyModEGInt,             kZ1PFilter1CutoffFrequencyModLFO,               kZ1PFilter1CutoffFrequencyModLFOInt,
        kZ1PFilter1CutoffFrequencyModSource,             kZ1PFilter1CutoffFrequencyModIntensity,         kZ1PEG1VelocityControlLevel,                    kZ1PEG2VelocityControlLevel,
        kZ1PEG3VelocityControlLevel,                     kZ1PEG4VelocityControlLevel,
        kZ1PEG1VelocityControlAttackTime,                kZ1PEG1VelocityControlDecayTime,                kZ1PEG1VelocityControlSlopeTime,                kZ1PEG1VelocityControlReleaseTime,
        kZ1PEG2VelocityControlAttackTime,                kZ1PEG2VelocityControlDecayTime,                kZ1PEG2VelocityControlSlopeTime,                kZ1PEG2VelocityControlReleaseTime,
        kZ1PEG3VelocityControlAttackTime,                kZ1PEG3VelocityControlDecayTime,                kZ1PEG3VelocityControlSlopeTime,                kZ1PEG3VelocityControlReleaseTime,
        kZ1PEG4VelocityControlAttackTime,                kZ1PEG4VelocityControlDecayTime,                kZ1PEG4VelocityControlSlopeTime,                kZ1PEG4VelocityControlReleaseTime,
        kZ1PFilterRouting,                               kZ1PFilter2FilterType,                          kZ1PFilter2InputTrim,                           kZ1PFilter2CutoffFrequency,
        kZ1PFilter2Resonance,                            kZ1PFilter2CutoffFrequencyKBDTRKLowKey,         kZ1PFilter2CutoffFrequencyKBDTRKHighKey,        kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity,
        kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity, kZ1PFilter2CutoffFrequencyModEG,                kZ1PFilter2CutoffFrequencyModEGInt,             kZ1PFilter2CutoffFrequencyModLFO,
        kZ1PFilter2CutoffFrequencyModLFOInt,             kZ1PFilter2CutoffFrequencyModSource,            kZ1PFilter2CutoffFrequencyModIntensity,         kZ1POSC1MixerOutput2Level,
        kZ1POSC2MixerOutput2Level,                       kZ1PSubOSCMixerOutput2Level,                    kZ1PAmp1Amplitude,                              kZ1PAmp1AmplitudeKBDTRKLowKey,
        kZ1PAmp1AmplitudeKBDTRKHighKey,                  kZ1PAmp1AmplitudeKBDTRKLowerIntensity,          kZ1PAmp1AmplitudeKBDTRKHigherIntensity,         kZ1PAmp1AmplitudeModEG,
        kZ1PAmp1AmplitudeModEGIntensity,                 kZ1PAmp1AmplitudeModSource,                     kZ1PAmp1AmplitudeModIntensity,                  kZ1PAmp2Amplitude,
        kZ1PAmp2AmplitudeKBDTRKLowKey,                   kZ1PAmp2AmplitudeKBDTRKHighKey,                 kZ1PAmp2AmplitudeKBDTRKLowerIntensity,          kZ1PAmp2AmplitudeKBDTRKHigherIntensity,
        kZ1PAmp2AmplitudeModEG,                          kZ1PAmp2AmplitudeModEGIntensity,                kZ1PAmp2AmplitudeModSource,                     kZ1PAmp2AmplitudeModIntensity,
        kZ1PAmpEGVelocityControlLevel,                   kZ1PAmpEGVelocityControlAttackTime,             kZ1PAmpEGVelocityControlDecayTime,              kZ1PAmpEGVelocityControlSlopeTime,
        kZ1PAmpEGVelocityControlReleaseTime,
        kZ1POutputPanpot,                                kZ1POutputPanpotModSource,                      kZ1POutputPanpotModIntensity,
        kZ1PWahResonance,                                kZ1PWahLowFrequency,                            kZ1PWahHighFrequency,                           kZ1PWahSweepSource,
        kZ1PWahSweepDirection,                           kZ1PWahLevel,                                   kZ1PWahEffectBalance,                           kZ1PDelayReverbSelect,
        kZ1PChorusFlangerDelayTime,                      kZ1PChorusFlangerFeedback,                      kZ1PChorusFlangerLFOSelect,                     kZ1PChorusFlangerDepth,
        kZ1PChorusFlangerEffectBalance,                  kZ1PDelayTime,                                  kZ1PDelayFeedback,                              kZ1PDelayHighDump,
        kZ1PDelayEffectBalance,
        kZ1PEG1StartLevel,                               kZ1PEG1AttackTime,                              kZ1PEG1AttackLevel,                             kZ1PEG1DecayTime,
        kZ1PEG1BreakPoint,                               kZ1PEG1SlopeTime,                               kZ1PEG1SustainLevel,                            kZ1PEG1ReleaseTime,
        kZ1PEG1ReleaseLevel,                             kZ1PEG2StartLevel,                              kZ1PEG2AttackTime,                              kZ1PEG2AttackLevel,
        kZ1PEG2DecayTime,                                kZ1PEG2BreakPoint,                              kZ1PEG2SlopeTime,                               kZ1PEG2SustainLevel,
        kZ1PEG2ReleaseTime,                              kZ1PEG2ReleaseLevel,                            kZ1PEG3StartLevel,                              kZ1PEG3AttackTime,
        kZ1PEG3AttackLevel,                              kZ1PEG3DecayTime,                               kZ1PEG3BreakPoint,                              kZ1PEG3SlopeTime,
        kZ1PEG3SustainLevel,                             kZ1PEG3ReleaseTime,                             kZ1PEG3ReleaseLevel,                            kZ1PEG4StartLevel,
        kZ1PEG4AttackTime,                               kZ1PEG4AttackLevel,                             kZ1PEG4DecayTime,                               kZ1PEG4BreakPoint,
        kZ1PEG4SlopeTime,                                kZ1PEG4SustainLevel,                            kZ1PEG4ReleaseTime,                             kZ1PEG4ReleaseLevel,
        kZ1PLFO1WaveForm,                                kZ1PLFO1KeySyncSW,                              kZ1PLFO1Mode,                                   kZ1PLFO1Frequency,
        kZ1PLFO1Offset,                                  kZ1PLFO1Delay,                                  kZ1PLFO1FadeIn,                                 kZ1PLFO2WaveForm,
        kZ1PLFO2KeySyncSW,                               kZ1PLFO2Mode,                                   kZ1PLFO2Frequency,                              kZ1PLFO2Offset,
        kZ1PLFO2Delay,                                   kZ1PLFO2FadeIn,                                 kZ1PLFO3WaveForm,                               kZ1PLFO3KeySyncSW,
        kZ1PLFO3Mode,                                    kZ1PLFO3Frequency,                              kZ1PLFO3Offset,                                 kZ1PLFO3Delay,
        kZ1PLFO3FadeIn,                                  kZ1PLFO4WaveForm,                               kZ1PLFO4KeySyncSW,                              kZ1PLFO4Mode,
        kZ1PLFO4Frequency,                               kZ1PLFO4Offset,                                 kZ1PLFO4Delay,                                  kZ1PLFO4FadeIn,
        kZ1POSC1PitchModLFO,                             kZ1POSC1PitchModLFOIntensity,                   kZ1POSC1PitchModLFOIntCCn1Control,              kZ1POSC1PitchModSrource,
        kZ1POSC1PitchModIntensity,                       kZ1POSC2PitchModLFO,                            kZ1POSC2PitchModLFOIntensity,                   kZ1POSC2PitchModLFOIntCCn1Control,
        kZ1POSC2PitchModSrource,                         kZ1POSC2PitchModIntensity,
    };

    (void)user;
    (void)values;

    for (size_t i = 0; i < sizeof(kPlayed) / sizeof(kPlayed[0]); i++) {
        if (paramId == kPlayed[i]) {
            return true;
        }
    }

    if ((paramId >= kZ1POsc1BrassOSCInstrumentType) && (paramId <= kZ1POsc1BrassOSCNoiseLevel)) {
        return true;
    }

    if ((paramId >= kZ1POsc1PluckOSCAttackLevel) && (paramId <= kZ1POsc1PluckOSCReleaseKeyboardTrack)) {
        return paramId != kZ1POsc1PluckOSCAttackEdge;   // the one the engine does not read
    }

    if (paramId >= kZ1POSC1WaveShapeBalanceModSource) {   // z1Params notes §36, §37: the Z1's own, added last, all played
        return true;
    }

    if (paramId >= kZ1PBOSC1ReedHPFFc) {   // z1Params notes §29: the models' own stages, after the rest
        return z1_block_played(paramId);
    }

    if (paramId >= kZ1ParamSw1Function) {   // z1Params notes §27: the switches and Pad Hold act; their functions not yet
        return paramId <= kZ1ParamFootSw;   // z1Params notes §35: the functions and modes act too
    }

    if (((paramId >= gZ1BlockFields[0].paramId) && (paramId < kZ1ParamOsc1Type)) || (paramId >= kZ1PBOSC1CombInputSelect)) {
        return z1_block_played(paramId);   // z1Params notes §23
    }
    return (paramId < kZ1ParamFirstProgram) || (paramId >= kZ1ParamAftertouch);   // the host's controllers play
}

// the Pitch EG has two dials of each name
static const char * tooltip(uint32_t paramId) {
    switch (paramId) {
        case kZ1PPitchEGKBDTRKLevel: return "How far this envelope's depth follows the keyboard. Above zero it is shallower on low notes, below zero on high ones.";

        case kZ1PPitchEGKBDTRKTime: return "How far this envelope's speed follows the keyboard. Above zero it is slower on high notes, below zero quicker.";

        case kZ1PPitchEGVelocityControlLevel: return "How far playing harder deepens this envelope. Below zero soft notes have more of it.";

        case kZ1PPitchEGVelocityControlTime: return "How far how hard you play changes this envelope's speed. Above zero soft notes are quicker, below zero hard ones are.";

        default: return NULL;
    }
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "Z1Alike",
    .canvasWidth = Z1_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .paramCount  = kZ1ParamCount,
    .front       = &gZ1FrontPanel,
    .frontPage   = Z1_FRONT_PAGE,
    .envSeconds  = z1_env_view_seconds,
    .envLevel    = z1_env_view_level,
    .tick        = tick,
    .help        = kZ1Help,
    .helpCount   = sizeof(kZ1Help) / sizeof(kZ1Help[0]),
    .hooks       = {
        .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = key, .warning = warning, .shown = shown, .lit = lit,
        .tooltip    = tooltip,
    },
};

static bool on_pad_page(void) {
    return !gPanelUi.frontAlone && (gPanelUi.pages != NULL) && (strcmp(gPanelUi.pages[synthlib_panel_ui_page()].title, "CONTROL") == 0);
}

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void z1_draw_init(const tZ1Page * pages, uint32_t pageCount, tZ1UnitText units, tZ1DialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = z1_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kZ1ParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gZ1Params[i].stepCount);
    }
}
