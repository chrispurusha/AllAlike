/*
 * 909Alike - the editor: SynthLib's drawn panel, the drums on one tab and the global settings on another.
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

#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibVersion.h"
#include "contextMenu.h"
#include "alertDialog.h"
#include "synthlibPanelUi.h"
#include "synthlibPanelView.h"
#include "utilsGraphics.h"

#include "x9Plugin.h"
#include "x9Engine.h"

#define FONT_PATH    "/System/Library/Fonts/Supplemental/Arial.ttf"
#define TAB_Y        (58.0)
#define PAGE_Y       (90.0)
#define COUNT(a)           ((uint32_t)(sizeof(a) / sizeof((a)[0])))

#define KNOB(id, label)    {id, label, eSynthLibControlDial, 255, 0.0, 1.0, "%.0f", NULL, {0, 0, 0}}
#define MIX(id)            KNOB(id ## Level, "Level"), KNOB(id ## Pan, "Pan")   // notes §1: after the drum's own knobs

// ---- The panel - notes §1 ---------------------------------------------------------------------------------------

static const tSynthLibControl kBd[]            = {KNOB(kBdTune, "Tune"), KNOB(kBdAttack, "Attack"), KNOB(kBdDecay, "Decay"), MIX(kBd)};
static const tSynthLibControl kSd[]            = {KNOB(kSdTune, "Tune"), KNOB(kSdTone, "Tone"), KNOB(kSdSnappy, "Snappy"), MIX(kSd)};
static const tSynthLibControl kLt[]            = {KNOB(kLtTune, "Tune"), KNOB(kLtDecay, "Decay"), MIX(kLt)};
static const tSynthLibControl kMt[]            = {KNOB(kMtTune, "Tune"), KNOB(kMtDecay, "Decay"), MIX(kMt)};
static const tSynthLibControl kHt[]            = {KNOB(kHtTune, "Tune"), KNOB(kHtDecay, "Decay"), MIX(kHt)};
static const tSynthLibControl kRs[]            = {MIX(kRs)};
static const tSynthLibControl kCp[]            = {MIX(kCp)};
static const tSynthLibControl kCh[]            = {KNOB(kChDecay, "Decay"), MIX(kCh)};
static const tSynthLibControl kOh[]            = {KNOB(kOhDecay, "Decay"), MIX(kOh)};
static const tSynthLibControl kCr[]            = {KNOB(kCrTune, "Tune"), MIX(kCr)};
static const tSynthLibControl kRd[]            = {KNOB(kRdTune, "Tune"), MIX(kRd)};
static const tSynthLibControl kMaster[]        = {KNOB(kAccent, "Accent"), KNOB(kVolume, "Volume")};

#define OUT(id, label)    {id, label, eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOutNames, {0, 0, 0}}

static const char *const      kOutNames[]      = {"MAIN", "OWN"};
static const tSynthLibControl kOutputs[]       = {   // notes §3
    OUT(kBdOut, "BD"), OUT(kSdOut, "SD"), OUT(kLtOut, "LT"), OUT(kMtOut, "MT"),    OUT(kHtOut, "HT"),   OUT(kRsOut, "RS"),
    OUT(kCpOut, "CP"), OUT(kChOut, "CH"), OUT(kOhOut, "OH"), OUT(kCrOut, "CRASH"), OUT(kRdOut, "RIDE"),
};

static const char *const      kHeadroomNames[] = {"0 DB", "-3 DB", "-6 DB", "-9 DB", "-12 DB", "-18 DB", "-24 DB", "-30 DB"};
static const char *const      kSetNames[]      = {"Off", "On"};
static const tSynthLibControl kGlobal[]        = {
    {kHeadroom,   "Headroom",    eSynthLibControlDial,   7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
    {kSampleSets, "Sample Sets", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kSetNames,      {0, 0, 0}},   // notes §4
};

#define COLOUR_DRUM      {0.92, 0.55, 0.25}
#define COLOUR_TOM       {0.90, 0.75, 0.35}
#define COLOUR_METAL     {0.55, 0.75, 0.90}
#define COLOUR_MASTER    {0.80, 0.80, 0.80}

static const tSynthLibSection kVoices[]        = { // notes §1: the TR-909's panel order
    {"BASS DRUM",  COLOUR_DRUM,   kBd,     COUNT(kBd),     false, {0, 0, 0}, NULL},
    {"SNARE DRUM", COLOUR_DRUM,   kSd,     COUNT(kSd),     false, {0, 0, 0}, NULL},
    {"LOW TOM",    COLOUR_TOM,    kLt,     COUNT(kLt),     false, {0, 0, 0}, NULL},
    {"MID TOM",    COLOUR_TOM,    kMt,     COUNT(kMt),     false, {0, 0, 0}, NULL},
    {"HI TOM",     COLOUR_TOM,    kHt,     COUNT(kHt),     true,  {0, 0, 0}, NULL},
    {"RIM SHOT",   COLOUR_DRUM,   kRs,     COUNT(kRs),     false, {0, 0, 0}, NULL},
    {"HAND CLAP",  COLOUR_DRUM,   kCp,     COUNT(kCp),     false, {0, 0, 0}, NULL},
    {"CLOSED HAT", COLOUR_METAL,  kCh,     COUNT(kCh),     false, {0, 0, 0}, NULL},
    {"OPEN HAT",   COLOUR_METAL,  kOh,     COUNT(kOh),     false, {0, 0, 0}, NULL},
    {"CRASH",      COLOUR_METAL,  kCr,     COUNT(kCr),     false, {0, 0, 0}, NULL},
    {"RIDE",       COLOUR_METAL,  kRd,     COUNT(kRd),     false, {0, 0, 0}, NULL},
    {"MASTER",     COLOUR_MASTER, kMaster, COUNT(kMaster), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kGlobals[]       = {
    {"OUTPUTS", COLOUR_MASTER,      kOutputs, COUNT(kOutputs), true,  {0, 0, 0}, NULL},
    {"PLUG-IN", RGB_SECTION_PLUGIN, kGlobal,  COUNT(kGlobal),  false, {0, 0, 0}, NULL},
};
static const tSynthLibPage    kPages[]         = {
    {"909",    kVoices,  COUNT(kVoices) },
    {"GLOBAL", kGlobals, COUNT(kGlobals)},
};

static void draw_rom_notice(void * user) {   // notes §5: no sample ROMs, no hats or cymbals
    (void)user;

    if (!x9_rom_found()) {
        set_rgb_colour((tRgb){0.85, 0.6, 0.15});
        render_text(mainArea, (tRectangle){{180.0, 34.0}, {0.0, 14.0}},
                    "No sample ROMs: the hats and cymbals are silent. See Help > Sample ROMs.");
    }
}

static bool panel_units(uint32_t paramId, const double * values, char * out, size_t len) {
    return x9_dial_text(paramId, values[paramId], out, len);
}

// ---- The menu bar ----------------------------------------------------------------------------------------------

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "909Alike plays every drum from circuits simulated from the TR-909's service notes: its schematics "
               "and parts, run sample by sample. The hats and cymbals are circuits too, around the sample memories "
               "the TR-909 reads; see Sample ROMs.\n\n"
               "909: each drum's own knobs, then its Level and Pan; MASTER's Accent and Volume last. The knobs read "
               "0 to 10 as the TR-909's are marked. Level is 0 dB at about seven tenths of its travel. The hats are "
               "one circuit, as on the TR-909: either hat cuts the other, and both Decay knobs reach both hats.\n\n"
               "Keys follow the General MIDI drum map: 36 the bass drum, 38 the snare, 37 the rim shot, 39 the clap, "
               "41/45/48 the toms, 42 and 46 the hats, 49 the crash and 51 the ride. Velocity is each hit's level up "
               "to 100, a normal step; above it the hit is accented, by as much as Accent says at 127.\n\n"
               "GLOBAL: OUTPUTS sends a drum to its own output in place of the main mix, after its Level and Pan "
               "and before the Volume; a host that does not read that output keeps the drum in the mix. Headroom "
               "lowers every output.\n\n"
               "Sample Sets (On by default) saves processor time. A circuit costs a good deal to run, so each drum's "
               "hits are also rendered in the background, from the same circuit, and kept: up to eight of each drum, "
               "setting and velocity. A hit then plays one of those, picked at random and never the one just played, "
               "so a pattern still varies as the circuits do. Until a drum's renders are ready, and for a moment after "
               "its knobs or Accent move, the circuit itself plays, and fresh renders are made in the background. "
               "The renders take memory (some tens of megabytes in a busy pattern). Off runs every hit live.\n\n"
               "Dials drag; Controls sets how. A double-click returns a dial to its default.");
}

static void action_rom_help(int index) {
    (void)index;
    show_alert("Sample ROMs",
               "The TR-909's hats and cymbals play 6-bit samples from three mask ROMs (HN61256P) through their own "
               "circuits. 909Alike does not include them: they are not ours to give. With dumps of your own, put the "
               "three 32 KB files in\n\n"
               "    ~/Library/Application Support/909Alike/Samples/\n\n"
               "named as dumps usually are: hn61256p__c43.ic69 (hats), hn61256p__c42.ic62 (crash) and "
               "hn61256p__c44.ic54 (ride); any 32 KB file whose name holds c43, c42 or c44 is taken too. "
               "Then reload the plug-in. Without them those four drums are silent, and the panel says so.");
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("909Alike"));
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[4];

    items[0] = (tMenuItem){
        "The Panel...", (tRgb)RGB_GREY_3, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "Sample ROMs...", (tRgb)RGB_GREY_3, action_rom_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "About 909Alike...", (tRgb)RGB_GREY_3, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static const tMenuBarItem          kMenuBar[] = {
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

// ---- The view -------------------------------------------------------------------------------------------------

static const tSynthLibPanelUi      gPanelUi   = {
    .product     = "909Alike",
    .canvasWidth = X9_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .paramCount  = kParamCount,
    .pages       = kPages,
    .pageCount   = COUNT(kPages),
    .menuBar     = kMenuBar,
    .hooks       = {
        .units      = panel_units,
        .drawBefore = draw_rom_notice,
    },
};

static const tSynthLibPluginDesc * gDesc;   // the defaults a double-click returns to

static void panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; (gDesc != NULL) && (i < gDesc->numParams); i++) {
        synthlib_panel_ui_set_default(gDesc->params[i].id, gDesc->params[i].defaultNormalized);
    }
}

static const tSynthLibPanel        gPanel = {
    .canvasWidth  = X9_CANVAS_W,
    .init         = panel_init,
    .sync         = synthlib_panel_ui_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = synthlib_panel_ui_pointer,
    .menuActive   = synthlib_panel_ui_menu_active,
};

void * x9_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    synthlib_panel_ui_prefs_init("909Alike");   // the dial mode and look
    gDesc = desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
