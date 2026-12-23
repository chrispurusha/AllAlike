/*
 * Nl3Alike - the editor panel.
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
// Notes: Docs/code-notes/nl3Draw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "nl3Draw.h"
#include "nl3FrontPanel.h"
#include "synthlibPanelUi.h"
#include "nl3Hardware.h"
#include "nl3Params.h"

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

#include "nl3Menu.h"
#include "nl3Patch.h"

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

static const tNl3PatchHost * gHost;
static bool                  gClip;

// notes §20: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap *  gTapVoices;
static const tSynthLibTap *  gTapOutput;
static tSynthLibMeter        gMeterVoices, gMeterLeft, gMeterRight;

void nl3_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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

// notes §20
static void draw_levels(void) {
    struct timespec now;
    double          x          = NL3_CANVAS_W - MARGIN_X - LEVELS_W;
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

void nl3_draw_set_clip(bool on) {
    gClip = on;
}

// ---- Presets - notes §9: SynthLib's presetPanel does the work, this says what a sound is here --------------

// notes §13: a program's Sound Category (byte 23 of its dump), as the instrument names it; 14 is no category
static const char *const        kCategoryNames[] = {
    "Acoustic", "Arpeggio", "Bass",  "Classic", "Drum",  "Fantasy", "FX", "Lead",
    "Organ",    "Pad",      "Piano", "Synth",   "User1", "User2",   "No Cat"
};
#define CATEGORY_COUNT    ((uint32_t)(sizeof(kCategoryNames) / sizeof(kCategoryNames[0])))
#define CATEGORY_AT       (23)

static uint8_t slot_category(int n) {
    uint8_t c = preset_banks_single(nl3_presets(), n)[CATEGORY_AT];

    return (c < CATEGORY_COUNT) ? c : (uint8_t)(CATEGORY_COUNT - 1);   // out of range is shown as No Cat
}

static uint8_t device(void) {
    return (uint8_t)lround(gValue[kNl3ParamHwDevice] * 127.0);
}

static const tPresetPanelReader gReader          = {
    .device   = device,
    .expected =                                                                                       1024,
    .silent   = "Nothing came back. Check the MIDI port, the Device number, and that MIDI runs both ways.",
};

static const tPresetPanelDesc   gPresetPanel     = {
    .banks         = nl3_presets,
    .sound         = "Single",
    .categories    = kCategoryNames,
    .categoryCount = CATEGORY_COUNT,
    .category      = slot_category,
    .labelInName   = true,
    .place         = ", at their own locations",
    .soundsFolder  = nl3_patch_sounds_folder,
    .canvasWidth   = NL3_CANVAS_W,
    .canvasHeight  = NL3_CANVAS_H,
    .top           = TITLE_Y,
    .reader        = &gReader,
};

void nl3_draw_set_host(const tNl3PatchHost * host) {
    gHost = host;
    preset_panel_init(&gPresetPanel, &host->sound);
}

void nl3_draw_play_key(void * user, int note, double velocity) {
    if (gHost != NULL) {
        gHost->playKey(user, note, velocity);
    }
}

void nl3_draw_panic(void * user) {
    if (gHost != NULL) {
        gHost->panic(user);
    }
}

double nl3_draw_tempo(void) {
    return ((gHost != NULL) && (preset_panel_user() != NULL)) ? gHost->tempo(preset_panel_user()) : 120.0;
}

const char * nl3_draw_category(void) {
    return kCategoryNames[(preset_panel_preset() > 0) ? slot_category(preset_panel_preset()) : (CATEGORY_COUNT - 1)];
}

void nl3_draw_step_sort(void) {
    bank_browser_set_sort_mode((bank_browser_sort_mode() + 1) % 3);
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is Nl3Alike's own part

void nl3_draw_set_mouse(double x, double y) {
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

    if (paramId != kNl3ParamHwLink) {
        return NULL;
    }

    if (hardware_link_port()[0] == '\0') {
        return "NO PORT";
    }
    return NULL;
}

static void tick(void) {
    preset_panel_draw_progress();
    SYNTHLIB_UPDATE_TICK("Nl3Alike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "Nl3Alike",
    .canvasWidth = NL3_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .front       = &gNl3FrontPanel,
    .frontPage   = NL3_FRONT_PAGE,
    .paramCount  = kNl3ParamCount,
    .envSeconds  = nl3_env_view_seconds,
    .envLevel    = nl3_env_view_level,
    .tick        = tick,
    .hooks       = {
        .drawBefore = draw_before, .press = press, .release = release, .key = key, .warning = warning,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void nl3_draw_init(const tNl3Page * pages, uint32_t pageCount, tNl3UnitText units, tNl3DialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = nl3_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kNl3ParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gNl3Params[i].stepCount);
    }
}
