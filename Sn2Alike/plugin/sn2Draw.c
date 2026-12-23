/*
 * Sn2Alike - the editor panel.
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
// Notes: Docs/code-notes/sn2Draw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "sn2Draw.h"
#include "synthlibPanelUi.h"
#include "sn2Hardware.h"
#include "sn2FrontPanel.h"
#include "sn2Params.h"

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

#include "sn2Menu.h"
#include "sn2Patch.h"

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

static const tSn2PatchHost * gHost;
static bool                  gClip;
static bool                  gLinkBusy;

// notes §18: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap *  gTapVoices;
static const tSynthLibTap *  gTapOutput;
static tSynthLibMeter        gMeterVoices, gMeterLeft, gMeterRight;

void sn2_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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
    double          x          = SN2_CANVAS_W - MARGIN_X - LEVELS_W;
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

void sn2_draw_set_clip(bool on) {
    gClip = on;
}

void sn2_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

// ---- Presets - notes §9: SynthLib's presetPanel does the work, this says what a sound is here --------------

static uint8_t device(void) {
    return (uint8_t)lround(gValue[kSn2ParamHwChannel] * 15.0);
}

static const tPresetPanelReader gReader      = {
    .device   = device,
    .expected =                                                                                 1424,
    .silent   = "Nothing came back. Check the MIDI port, the Channel, and that MIDI runs both ways.",
};

static const tPresetPanelDesc   gPresetPanel = {
    .banks        = sn2_presets,
    .sound        = "Single",
    .place        = ", from A000",
    .soundsFolder = sn2_patch_sounds_folder,
    .canvasWidth  = SN2_CANVAS_W,
    .canvasHeight = SN2_CANVAS_H,
    .top          = TITLE_Y,
    .reader       = &gReader,
};

void sn2_draw_set_host(const tSn2PatchHost * host) {
    gHost = host;
    preset_panel_init(&gPresetPanel, &host->sound);
}

bool sn2_draw_clip(void) {
    return gClip;
}

void sn2_draw_rest(void * user, char * upper, char * lower, size_t len) {
    (void)user;
    char label[12];

    preset_panel_label(label, sizeof(label));
    snprintf(upper, len, "%s%s%s", label, (label[0] != '\0') ? "  " : "", preset_panel_name());
    snprintf(lower, len, "%s", ((label[0] != '\0') && preset_panel_edited()) ? "Program, edited" : "Program");
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is Sn2Alike's own part

void sn2_draw_set_mouse(double x, double y) {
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

    if (paramId != kSn2ParamHwLink) {
        return NULL;
    }

    if (hardware_link_port()[0] == '\0') {
        return "NO PORT";
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    preset_panel_draw_progress();
    SYNTHLIB_UPDATE_TICK("Sn2Alike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "Sn2Alike",
    .canvasWidth = SN2_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .paramCount  = kSn2ParamCount,
    .envSeconds  = sn2_env_view_seconds,
    .envLevel    = sn2_env_view_level,
    .tick        = tick,
    .front       = &gSn2FrontPanel,
    .frontPage   = SN2_FRONT_PAGE,
    .hooks       = {
        .drawBefore = draw_before, .press = press, .release = release, .key = key, .warning = warning,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void sn2_draw_init(const tSn2Page * pages, uint32_t pageCount, tSn2UnitText units, tSn2DialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = sn2_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kSn2ParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gSn2Params[i].stepCount);
    }
}
