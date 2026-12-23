/*
 * Pulse2Alike - the editor panel.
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
// Notes: Docs/code-notes/p2Draw.md - "// notes §k" refers there.

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "p2Draw.h"
#include "synthlibPanelUi.h"
#include "synthlibNameField.h"
#include "p2Hardware.h"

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

#include "p2FrontPanel.h"
#include "p2Menu.h"
#include "p2Params.h"
#include "p2Patch.h"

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

#define MAX_PARAMS          (kP2ParamCount)  // every parameter, however many there come to be
#define MARGIN_X            (16.0)
#define TITLE_Y             (30.0)           // below the menu bar
#define TAB_Y               (58.0)
#define PAGE_Y              (90.0)
#define LABEL_H             (11.0)
#define PATCH_BUTTON_GAP    (6.0)
#define PATCH_ABOVE_TAB     (2)                    // AMP: the patch bar starts above it

// notes §2: the open value menu - which control it sets, and what was chosen

// notes §4: the patch bar
static const tP2PatchHost * gHost;
static bool                 gLinkBusy;
static bool                 gBackupRunning;
static int                  gBackupAsked, gBackupFound;

static bool                 gClip;

// notes §20: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;
static tSynthLibMeter       gMeterVoices, gMeterLeft, gMeterRight;

void p2_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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
    double          x          = P2_CANVAS_W - MARGIN_X - LEVELS_W;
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

void p2_draw_set_clip(bool on) {
    gClip = on;
}

// notes §4: a sound's CLASS (its last sound byte), as the instrument names it
static const char *const      kClassNames[] = {
    "ARP",  "ATMO", "BASS", "DRUM", "FX",   "KEYS", "LEAD", "MONO", "PAD",  "PERC",
    "POLY", "SEQ",  "DUB",  "LUSH", "STRG", "PLUK", "WIND", "NOIS", "EXFX", "INIT"
};
#define CLASS_COUNT    ((uint32_t)(sizeof(kClassNames) / sizeof(kClassNames[0])))
#define CLASS_BYTE     (7 + 127)   // the dump's header, then sound byte 127

uint8_t p2_draw_preset_class(int number) {
    uint8_t kind = preset_banks_single(p2_presets(), number)[CLASS_BYTE];

    return (kind < CLASS_COUNT) ? kind : (uint8_t)(CLASS_COUNT - 1);
}

const char * p2_draw_class_name(int kind) {
    return kClassNames[kind];
}

int p2_draw_class_count(void) {
    return (int)CLASS_COUNT;
}

static const tPresetPanelDesc gPresetPanel = {
    .banks         = p2_presets,
    .sound         = "Pulse 2 sound",
    .categories    = kClassNames,
    .categoryCount = CLASS_COUNT,
    .category      = p2_draw_preset_class,
    .flat          = true,
    .place         = "",
    .soundsFolder  = p2_patch_sounds_folder,
    .capitals      = true,
    .canvasWidth   = P2_CANVAS_W,
    .canvasHeight  = P2_CANVAS_H,
    .top           = TITLE_Y,
};

void p2_draw_set_host(const tP2PatchHost * host) {
    gHost = host;
    preset_panel_init(&gPresetPanel, &host->sound);
}

// ---- Backup Pulse 2 to Presets - notes §11 ---------------------------------------------------------------

void p2_draw_set_backup(bool running, int asked, int found) {
    gBackupRunning = running;
    gBackupAsked   = asked;
    gBackupFound   = found;
}

bool p2_draw_backing_up(void) {
    return gBackupRunning;
}

static void on_backup_confirmed(bool confirmed) {
    if (confirmed && (gHost != NULL) && (preset_panel_user() != NULL)) {
        int result = gHost->backup(preset_panel_user());

        if (result == eHardwareSent) {
            gBackupRunning = true;
            gBackupAsked   = gBackupFound = 0;
        } else {
            p2_draw_hardware_problem(result);
        }
    }
}

void p2_draw_backup(void) {
    show_confirm("Backup Pulse 2 to Presets",
                 "Read all 500 sounds from the Pulse 2 into the presets, replacing them? It takes under a minute; slots "
                 "that do not answer become INIT. Nothing on the Pulse 2 changes.", "Backup", on_backup_confirmed);
}

void p2_draw_cancel_backup(void) {
    if ((gHost != NULL) && (preset_panel_user() != NULL)) {
        gHost->cancelBackup(preset_panel_user());
    }
}

void p2_draw_backup_done(int found, bool stored) {
    char message[1200];

    if (found == 0) {
        show_alert("Backup Pulse 2 to Presets", "Cancelled. The presets are as they were.");
    } else if (!stored) {
        snprintf(message, sizeof(message), "Read %d sounds, but could not write %s.", found, p2_presets_path());
        show_alert("Backup Pulse 2 to Presets", message);
    } else {
        snprintf(message, sizeof(message), "Read %d sounds into the presets; %d slots did not answer and are INIT.", found,
                 P2_PATCH_SLOTS - found);
        show_alert("Backup Pulse 2 to Presets", message);
    }
}

// As SynthPatchLibEdit's "Backing Up Bank": a box over the panel, the count and a bar
static void draw_backup_progress(void) {
    double boxW = 360.0, boxH = 90.0, margin = 10.0, titleH = 24.0;
    double boxX = (P2_CANVAS_W - boxW) / 2.0, boxY = (P2_CANVAS_H - boxH) / 2.0;
    double barW = boxW - (margin * 2.0), barY = boxY + boxH - margin - 8.0;
    char   line[96];

    if (!gBackupRunning) {
        return;
    }
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_rectangle_with_border(mainArea, (tRectangle){{boxX, boxY}, {boxW, boxH}});
    set_rgb_colour((tRgb)RGB_GREY_3);
    render_rectangle(mainArea, (tRectangle){{boxX, boxY}, {boxW, titleH}});
    set_rgb_colour((tRgb)RGB_BLACK);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + 6.0}, {0.0, 13.0}}, "Backing Up Pulse 2");
    set_rgb_colour((tRgb)RGB_WHITE);
    snprintf(line, sizeof(line), "Sound %d of %d", gBackupAsked, P2_PATCH_SLOTS);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + titleH + margin}, {0.0, 13.0}}, line);
    snprintf(line, sizeof(line), "%d read so far (Pulse 2 > Cancel Backup to stop)", gBackupFound);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + titleH + margin + 19.0}, {0.0, 13.0}}, line);
    set_rgb_colour((tRgb)RGB_GREY_2);
    render_rectangle(mainArea, (tRectangle){{boxX + margin, barY}, {barW, 8.0}});
    set_rgb_colour((tRgb)RGB_GREEN_ON);
    render_rectangle(mainArea, (tRectangle){{boxX + margin, barY}, {barW * gBackupAsked / P2_PATCH_SLOTS, 8.0}});
}

void p2_draw_send_to_hardware(void) {
    if ((gHost != NULL) && (gHost->send != NULL) && (preset_panel_user() != NULL)) {
        int result = gHost->send(preset_panel_user());

        if (result != eHardwareSent) {
            p2_draw_hardware_problem(result);
        }
    }
}

// ---- Store Sound to Pulse 2 Slot - notes §13: one flash write, always confirmed; P500 is never offered ---------

static int gHardwareStoreTo;

static void on_hardware_store_confirmed(bool confirmed) {
    static char message[160];
    int         result = eHardwareNoMidi;

    if (!confirmed || (gHost == NULL) || (gHost->storeToHardware == NULL) || (preset_panel_user() == NULL)) {
        return;
    }
    result = gHost->storeToHardware(preset_panel_user(), gHardwareStoreTo);

    if (result == eHardwareSent) {
        snprintf(message, sizeof(message), "Stored to the Pulse 2's P%03d.", gHardwareStoreTo);
        show_alert("Store Sound to Pulse 2 Slot", message);
        return;
    }
    p2_draw_hardware_problem(result);
}

static void on_hardware_slot_chosen(int number) {
    static char message[320];

    gHardwareStoreTo = number;

    if ((gHardwareStoreTo < 1) || (gHardwareStoreTo > P2_HARDWARE_LAST_STORE_SLOT)) {
        p2_draw_hardware_problem(eHardwareBadSlot);
        return;
    }
    snprintf(message, sizeof(message),
             "Store \"%s\" to P%03d on the Pulse 2? This writes the instrument's memory. The slot held \"%s\" at the last backup.",
             preset_panel_name(), gHardwareStoreTo, preset_banks_name(p2_presets(), gHardwareStoreTo));
    show_confirm("Store Sound to Pulse 2 Slot", message, "Store", on_hardware_store_confirmed);
}

void p2_draw_store_to_hardware_browser(void) {
    preset_panel_choose("Store Sound to Pulse 2 Slot", "The Pulse 2 slot to store the sound into (P001-P499; P500 is the random generator).",
                        "Store...", P2_HARDWARE_LAST_STORE_SLOT, on_hardware_slot_chosen);
}

void p2_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

void p2_draw_hardware_problem(int result) {
    show_alert("Pulse 2", (result == eHardwareNotFound) ? "No MIDI port with \"Pulse\" in its name. Is the Pulse 2 connected by USB?"
               : (result == eHardwareBusy) ? "Another Pulse2Alike has the Pulse 2 (its Link is on), or a backup is running. Turn that off first."
               : (result == eHardwareBadSlot) ? "Only P001-P499 can be stored to: P500 is the Pulse 2's random sound generator."
               : "CoreMIDI would not send to the Pulse 2.");
}

double p2_draw_value(uint32_t paramId) {
    return (paramId < MAX_PARAMS) ? gValue[paramId] : 0.0;
}

void p2_draw_edit(uint32_t paramId, double normalized) {
    if ((paramId < MAX_PARAMS) && (gHost != NULL)) {
        synthlib_panel_ui_set_value(paramId, normalized);
        gHost->edit(preset_panel_user(), paramId, normalized);
    }
}

// ---- the arpeggiator's steps, on the ARP page - notes §7 ------------------------------------------------------

#define ARP_STEPS      (16)
#define STEPS_Y        (191.0)   // the second row of cards
#define STEPS_PAD      (5.0)     // inside their card
#define STEP_ROW_H     (17.0)
#define STEP_CELL_H    (14.0)

static const char *const kStepEvents[] = {"OFF", "SOFT", "NORM", "HARD", "EVEN", "ODD", "OCT+", "1ST", "RESET"};
static const char *const kStepTimes[]  = {"25%", "50%", "75%", "100%"};

const char * p2_draw_step_text(int field, int value) {
    return (field == 0) ? kStepEvents[value] : ((field == 1) ? kStepTimes[value] : ((value != 0) ? "ON" : "OFF"));
}

static tRectangle        gStepCell[ARP_STEPS][3];       // event, time, glide
static int               gStepMenuStep = -1, gStepMenuField = -1;

static int step_byte(int i) {
    long v = lround(gValue[kP2ParamArpStep1 + (uint32_t)i] * 127.0);

    return (int)((v < 0) ? 0 : ((v > 127) ? 127 : v));
}

static void draw_steps(void) {
    int    length = (int)lround(gValue[kP2ParamArpLength] * 15.0) + 1;
    double w      = (P2_CANVAS_W - (2.0 * MARGIN_X) - (2.0 * STEPS_PAD)) / ARP_STEPS;
    char   number[8];

    synthlib_panel_ui_draw_card((tRectangle){{MARGIN_X, STEPS_Y - 5.0}, {P2_CANVAS_W - (2.0 * MARGIN_X), 95.0}}, "STEPS", (tRgb)RGB_SECTION_PLAY);

    for (int i = 0; i < ARP_STEPS; i++) {
        int    b      = step_byte(i);
        int    event  = ((b & 0x0F) > 8) ? 8 : (b & 0x0F);
        double x      = MARGIN_X + STEPS_PAD + (i * w);
        tRgb   colour = (i < length) ? (tRgb){
            0.65, 0.65, 0.65
        }
                                                                : (tRgb)RGB_GREY_5;

        snprintf(number, sizeof(number), "%d", i + 1);
        set_rgb_colour((i < length) ? (tRgb)RGB_GREY_7 : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x + ((w - 3.0 - get_text_width(number, LABEL_H, eNoCache)) / 2.0) + 1.0, STEPS_Y + 18.0}, {0.0, LABEL_H}}, number);

        for (int f = 0; f < 3; f++) {
            gStepCell[i][f] = (tRectangle){{
                                               x, STEPS_Y + 33.0 + (f * STEP_ROW_H)
                                           }, {
                                               w - 3.0, STEP_CELL_H
                                           }
            };
        }

        synthlib_panel_ui_fitted_button(gStepCell[i][0], kStepEvents[event], colour, (tRgb)RGB_BLACK);
        synthlib_panel_ui_fitted_button(gStepCell[i][1], kStepTimes[(b >> 4) & 3], colour, (tRgb)RGB_BLACK);
        synthlib_panel_ui_fitted_button(gStepCell[i][2], (b & 0x40) ? "GLIDE" : "-", ((b & 0x40) && (i < length)) ? (tRgb)RGB_GREEN_ON : colour, (tRgb)RGB_BLACK);
    }
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is Pulse2Alike's own part

void p2_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

static void draw_before(void * user) {
    (void)user;
    // the clip lamp just after the title, and nothing to its right may start before it ends
    tRectangle clipRect = {{MARGIN_X + get_text_width("Pulse2Alike", 18.0, eNoCache) + 10.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}};

    synthlib_panel_ui_fitted_button(clipRect, "CLIP", gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_levels();
    preset_panel_draw(fmax(clipRect.coord.x + clipRect.size.w + (3.0 * PATCH_BUTTON_GAP), synthlib_panel_ui_tab_rect(PATCH_ABOVE_TAB).coord.x));
}

static tSynthLibPanelUi gPanelUi;   // below

static bool arp_page(void) {
    return (gPanelUi.pages != NULL) && (strcmp(gPanelUi.pages[synthlib_panel_ui_page()].title, "ARP") == 0);
}

static void draw_after(void * user) {
    (void)user;

    if (arp_page()) {
        draw_steps();
    }
}

static void step_edit(void * user, int i, int b) {
    synthlib_panel_ui_edit(user, kP2ParamArpStep1 + (uint32_t)i, b / 127.0);
}

static void step_chosen(void * user, int choice) {
    int b = step_byte(gStepMenuStep);

    b             = (gStepMenuField == 0) ? ((b & ~0x0F) | choice) : ((b & ~0x30) | (choice << 4));
    step_edit(user, gStepMenuStep, b);
    gStepMenuStep = -1;
}

// A press on a step: Event and Time open their lists, Glide toggles at once
static bool step_press(void * user, tCoord at) {
    for (int i = 0; i < ARP_STEPS; i++) {
        for (int f = 0; f < 3; f++) {
            if (!within_rectangle(at, draw_button_bounds(gStepCell[i][f]))) {
                continue;
            }

            if (f == 2) {
                step_edit(user, i, step_byte(i) ^ 0x40);
                return true;
            }
            gStepMenuStep  = i;
            gStepMenuField = f;
            synthlib_panel_ui_open_menu(gStepCell[i][f], (f == 0) ? kStepEvents : kStepTimes, (f == 0) ? 9 : 4, 1, 0.0, step_chosen, at);
            return true;
        }
    }

    return false;
}

// notes §10: a press on the name edits it; anywhere else while editing keeps the edit, then acts as usual
static bool press(void * user, tCoord at) {
    if (arp_page() && step_press(user, at)) {
        return true;
    }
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

    if (paramId != kP2ParamHwLink) {
        return NULL;
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    draw_backup_progress();
    SYNTHLIB_UPDATE_TICK("Pulse2Alike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "Pulse2Alike",
    .canvasWidth = P2_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .paramCount  = kP2ParamCount,
    .envSeconds  = p2_env_view_seconds,
    .envLevel    = p2_env_view_level,
    .tick        = tick,
    .front       = &gP2FrontPanel,
    .frontPage   = P2_FRONT_PAGE,
    .hooks       = {
        .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = key, .warning = warning,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void p2_draw_init(const tP2Page * pages, uint32_t pageCount, tP2UnitText units, tP2DialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = p2_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kP2ParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gP2Params[i].stepCount);
    }
}
