/*
 * VoyAlike - the editor panel.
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
// Notes: Docs/code-notes/vyDraw.md - "// notes §k" refers there.

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "vyDraw.h"
#include "synthlibPanelUi.h"
#include "synthlibNameField.h"
#include "vyHardware.h"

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

#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"
#include "synthlibGlobals.h"

#include "vyFrontPanel.h"
#include "vyMenu.h"
#include "vyParams.h"
#include "vyPatch.h"

#define gValue                    synthlib_panel_ui_values() // the panel holds the host's values

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH           alike_font_path()         // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#elif defined (__linux__)
#define FONT_PATH           alike_font_path()         // tools/linux/alikeLinux.c: Arial, or Liberation Sans
#else
#define FONT_PATH           "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MAX_PARAMS          (kVyParamCount)  // every parameter, however many there come to be
#define MARGIN_X            (16.0)
#define TITLE_Y             (30.0)           // below the menu bar
#define TAB_Y               (58.0)
#define PAGE_Y              (90.0)
#define LABEL_H             (11.0)
#define PATCH_BUTTON_GAP    (6.0)
#define PATCH_ABOVE_TAB     (2)                    // AMP: the patch bar starts above it

// notes §2: the open value menu - which control it sets, and what was chosen

// notes §4: the patch bar
static const tVyPatchHost * gHost;
static bool                 gLinkBusy;

static bool                 gClip;

// notes §20: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;
static tSynthLibMeter       gMeterVoices, gMeterLeft, gMeterRight;

void vy_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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
    double          x          = VY_CANVAS_W - MARGIN_X - LEVELS_W;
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

void vy_draw_set_clip(bool on) {
    gClip = on;
}

// notes §4: the Voyager's Sound Categories, as it names them
static const char *const kCategoryNames[] = {
    "Not Assigned", "Piano",       "Organs",    "Strings", "Clav",     "Pads",      "Soft Lead",   "Bright Lead", "Res Lead", "Sync",       "Brass",
    "Horn",         "Instruments", "Evolution", "Motion",  "Interval", "Synth",     "Vox",         "Bells",       "Sequence", "Percussion", "Model D",
    "Classic",      "Generic",     "Harmonics", "Ring",    "Noise",    "Soft Bass", "Bright Bass", "Res Bass",    "Sub Bass", "Sound FX"
};

#define CATEGORY_COUNT    ((uint32_t)(sizeof(kCategoryNames) / sizeof(kCategoryNames[0])))

static uint8_t category(int number) {
    uint8_t kind = vy_presets_category(number);

    return (kind < CATEGORY_COUNT) ? kind : 0;
}

static tPresetPanelDesc  gPresetPanel     = {
    .banks         = vy_presets,
    .sound         = "Voyager sound",
    .categories    = kCategoryNames,
    .categoryCount = CATEGORY_COUNT,
    .category      = category,
    .place         = "",
    .soundsFolder  = vy_patch_sounds_folder,
    .capitals      = true,
    .canvasWidth   = VY_CANVAS_W,
    .canvasHeight  = VY_CANVAS_H,
    .top           = TITLE_Y,
    .count         = vy_presets_count,
    .name          = vy_presets_name,
};

// notes §4: one numbered list, or banks of 128 once any is added
void vy_draw_set_host(const tVyPatchHost * host) {
    gHost                    = host;
    gPresetPanel.flat        = vy_presets_count() <= VY_PATCH_SLOTS;
    gPresetPanel.loadMessage = gPresetPanel.flat ? NULL : "Bank 1 is the Voyager's own; the rest are the banks added.";
    preset_panel_init(&gPresetPanel, &host->sound);
}

bool vy_draw_clip(void) {
    return gClip;
}

void vy_draw_send_to_hardware(void) {
    if ((gHost != NULL) && (gHost->send != NULL) && (preset_panel_user() != NULL)) {
        int result = gHost->send(preset_panel_user());

        if (result != eHardwareSent) {
            vy_draw_hardware_problem(result);
        }
    }
}

void vy_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

void vy_draw_hardware_problem(int result) {
    char message[300];

    if (result == eHardwareNotFound) {
        snprintf(message, sizeof(message), "No MIDI port named like \"%s\". Pick the one the Voyager is on in Voyager > MIDI Port.", hardware_link_port());
    } else {
        snprintf(message, sizeof(message), "%s",
                 (result == eHardwareBusy) ? "Another VoyAlike has the Voyager (its Link is on). Turn that off first."
                 : (result == eHardwareNoReply) ? "The Voyager did not answer a Panel Dump request. Is its MIDI OUT connected back to the same port, and is it on the Channel set?"
                 : "CoreMIDI would not send to the Voyager.");
    }
    show_alert("Voyager", message);
}

double vy_draw_value(uint32_t paramId) {
    return (paramId < MAX_PARAMS) ? gValue[paramId] : 0.0;
}

void vy_draw_edit(uint32_t paramId, double normalized) {
    if ((paramId < MAX_PARAMS) && (gHost != NULL)) {
        synthlib_panel_ui_set_value(paramId, normalized);
        gHost->edit(preset_panel_user(), paramId, normalized);
    }
}

// The front panel's display with nothing else on it
void vy_draw_rest(void * user, char * upper, char * lower, size_t len) {
    char label[16] = "Sound";

    (void)user;

    if (preset_panel_preset() > 0) {
        preset_panel_label(label, sizeof(label));
    }
    snprintf(upper, len, "%s%s", label, ((preset_panel_preset() > 0) && preset_panel_edited()) ? "  edited" : "");
    snprintf(lower, len, "%s", preset_panel_name());
}

// ---- the Touch Surface, on the TOUCH page - notes §21 ----------------------------------------------------------

#define PAD_X       (566.0)  // on the TOUCH PAD card, right of each axis's own dial
#define PAD_Y       (208.0)
#define PAD_W       (129.0)  // the instrument's proportions
#define PAD_H       (100.0)
#define PAD_CARD    {{364.0, 186.0}, {400.0, 127.0}}  // its section's, carried on down the page
#define PAD_A_W     (24.0)
#define PAD_GAP     (6.0)
#define PAD_DOT     (5.0)

static const tRectangle kPad     = {{PAD_X, PAD_Y}, {PAD_W, PAD_H}};
static const tRectangle kPadA    = {{PAD_X + PAD_W + PAD_GAP, PAD_Y}, {PAD_A_W, PAD_H}};
static int              gPadHeld = -1;     // 0 the X/Y square, 1 the A strip, -1 neither
static const tVyPage *  gPanelUiPages;     // vy_draw_init's

static bool page_is(const char * title) {
    return (gPanelUiPages != NULL) && (strcmp(gPanelUiPages[synthlib_panel_ui_page()].title, title) == 0);
}

// the front panel's surface has no strip for A: its spot's size shows it, and Shift with a drag up or down sets it
static tRectangle pad_area(void) {
    return page_is("PANEL") ? vy_front_pad() : kPad;
}

static double pad_fraction(double at, double from, double size) {
    return fmin(1.0, fmax(0.0, (at - from) / size));
}

static void draw_pad(void) {
    double x = gValue[kVyParamTouchX], y = gValue[kVyParamTouchY], a = gValue[kVyParamTouchA];
    tCoord dot = {kPad.coord.x + (x * PAD_W), kPad.coord.y + ((1.0 - y) * PAD_H)};

    set_rgb_colour((tRgb){0.12, 0.13, 0.15});
    render_rectangle(mainArea, kPad);
    render_rectangle(mainArea, kPadA);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_line(mainArea, (tCoord){dot.x, kPad.coord.y}, (tCoord){dot.x, kPad.coord.y + PAD_H}, 1.0);
    render_line(mainArea, (tCoord){kPad.coord.x, dot.y}, (tCoord){kPad.coord.x + PAD_W, dot.y}, 1.0);
    set_rgb_colour((gPadHeld == 0) ? (tRgb)RGB_WHITE : (tRgb){0.45, 0.65, 0.75});
    render_circle_part(mainArea, dot, PAD_DOT, 16, 0, 16);
    set_rgb_colour((gPadHeld == 1) ? (tRgb)RGB_WHITE : (tRgb){0.45, 0.65, 0.75});
    render_rectangle(mainArea, (tRectangle){{kPadA.coord.x, kPadA.coord.y + ((1.0 - a) * PAD_H)}, {PAD_A_W, a * PAD_H}});
    set_rgb_colour((tRgb)RGB_GREY_7);
    render_text(mainArea, (tRectangle){{kPad.coord.x + 4.0, kPad.coord.y + PAD_H - LABEL_H - 3.0}, {0.0, LABEL_H}}, "X");
    render_text(mainArea, (tRectangle){{kPad.coord.x + 4.0, kPad.coord.y + 3.0}, {0.0, LABEL_H}}, "Y");
    render_text(mainArea, (tRectangle){{kPadA.coord.x + 8.0, kPadA.coord.y + 3.0}, {0.0, LABEL_H}}, "A");
}

static void draw_front_pad(void) {
    tRectangle pad  = vy_front_pad();
    double     a    = gValue[kVyParamTouchA];
    bool       held = gPadHeld == 0;
    double     r    = 3.0 + (9.0 * a);
    tCoord     spot = {pad.coord.x + (gValue[kVyParamTouchX] * pad.size.w), pad.coord.y + ((1.0 - gValue[kVyParamTouchY]) * pad.size.h)};

    spot.x = fmin(pad.coord.x + pad.size.w - r, fmax(pad.coord.x + r, spot.x));
    spot.y = fmin(pad.coord.y + pad.size.h - r, fmax(pad.coord.y + r, spot.y));
    set_rgb_colour(held ? (tRgb){0.95, 0.62, 0.35}
                                                   : (tRgb){0.36, 0.25, 0.18});
    render_circle_part(mainArea, spot, r, 32, 0, 32);
    set_rgb_colour(held ? (tRgb)RGB_WHITE : (tRgb){0.62, 0.44, 0.32});
    render_circle_part(mainArea, spot, 1.8, 16, 0, 16);
}

bool vy_draw_pad_press(void * user, double x, double y) {
    tCoord at = {x, y};

    if (!page_is("TOUCH") && !page_is("PANEL")) {
        return false;
    }
    gPadHeld = within_rectangle(at, pad_area()) ? 0 : ((page_is("TOUCH") && within_rectangle(at, kPadA)) ? 1 : -1);

    if (gPadHeld < 0) {
        return false;
    }
    vy_draw_pad_drag(user, x, y);
    return true;
}

bool vy_draw_pad_held(void) {
    return gPadHeld >= 0;
}

void vy_draw_pad_drag(void * user, double x, double y) {
    tRectangle pad = pad_area();

    if ((gPadHeld == 0) && page_is("PANEL") && shift_modifier_held()) {
        synthlib_panel_ui_edit(user, kVyParamTouchA, 1.0 - pad_fraction(y, pad.coord.y, pad.size.h));
    } else if (gPadHeld == 0) {
        synthlib_panel_ui_edit(user, kVyParamTouchX, pad_fraction(x, pad.coord.x, pad.size.w));
        synthlib_panel_ui_edit(user, kVyParamTouchY, 1.0 - pad_fraction(y, pad.coord.y, pad.size.h));
    } else if (gPadHeld == 1) {
        synthlib_panel_ui_edit(user, kVyParamTouchA, 1.0 - pad_fraction(y, kPadA.coord.y, PAD_H));
    }
}

void vy_draw_pad_release(void) {
    gPadHeld = -1;
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is VoyAlike's own part

void vy_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

static void draw_before(void * user) {
    (void)user;

    if (page_is("TOUCH")) {
        synthlib_panel_ui_draw_card((tRectangle)PAD_CARD, NULL, (tRgb)RGB_WHITE);
    }
    // the clip lamp just after the title, and nothing to its right may start before it ends
    tRectangle clipRect = {{MARGIN_X + get_text_width("VoyAlike", 18.0, eNoCache) + 10.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}};

    synthlib_panel_ui_fitted_button(clipRect, "CLIP", gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_levels();
    preset_panel_draw(fmax(clipRect.coord.x + clipRect.size.w + (3.0 * PATCH_BUTTON_GAP), synthlib_panel_ui_tab_rect(PATCH_ABOVE_TAB).coord.x));
}

static tSynthLibPanelUi gPanelUi;   // below

static void draw_after(void * user) {
    (void)user;

    if (page_is("TOUCH")) {
        draw_pad();
    } else if (page_is("PANEL")) {
        draw_front_pad();
    }
}

// notes §10: a press on the name edits it; anywhere else while editing keeps the edit, then acts as usual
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

    if (paramId != kVyParamHwLink) {
        return NULL;
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    SYNTHLIB_UPDATE_TICK("VoyAlike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "VoyAlike",
    .canvasWidth = VY_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .front       = &gVyFrontPanel,
    .frontPage   = VY_FRONT_PAGE,
    .paramCount  = kVyParamCount,
    .envSeconds  = vy_env_view_seconds,
    .envLevel    = vy_env_view_level,
    .tick        = tick,
    .hooks       = {
        .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = key, .warning = warning,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void vy_draw_init(const tVyPage * pages, uint32_t pageCount, tVyUnitText units, tVyDialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUiPages          = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = vy_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gVyParams[i].stepCount);
    }
}
