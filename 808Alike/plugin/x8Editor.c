/*
 * 808Alike - the editor: SynthLib's drawn panel, the drums on one tab and the global settings on another.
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

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibUpdate.h"
#include "synthlibVersion.h"
#include "contextMenu.h"
#include "alertDialog.h"
#include "synthlibPanelUi.h"
#include "synthlibPanelView.h"
#include "synthlibPresetBar.h"
#include "buttonPress.h"
#include "drumSeqGrid.h"

#include "x8Plugin.h"
#include "x8FrontPanel.h"
#include "x8Help.h"

#if defined (_WIN32)
#define FONT_PATH      alike_font_path()      // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#elif defined (__linux__)
#define FONT_PATH      alike_font_path()      // tools/linux/alikeLinux.c: Arial, or Liberation Sans
#else
#define FONT_PATH      "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif
#define TAB_Y          (58.0)
#define PAGE_Y         (90.0)
#define METER_H        (220.0)     // GLOBAL's, under each drum's MAIN/OWN
#define GLOBAL_PAGE    (4)
#define COUNT(a)           ((uint32_t)(sizeof(a) / sizeof((a)[0])))

#define KNOB(id, label)    {id, label, eSynthLibControlDial, 255, 0.0, 1.0, "%.0f", NULL, {0, 0, 0}}
#define MIX(id)            KNOB(id ## Gain, "Gain"), KNOB(id ## Level, "Level"), KNOB(id ## Pan, "Pan")   // notes §1, §13: after the drum's own knobs

// ---- The panel - notes §1 ---------------------------------------------------------------------------------------

static const char *const      kBoards[]              = {"REV 2", "REV 1"};
static const tSynthLibControl kBd[]                  = {KNOB(kBdTune, "Tune"), KNOB(kBdDecay, "Decay"), KNOB(kBdTone, "Tone"), MIX(kBd)};
static const tSynthLibControl kSd[]                  = {   // notes §12: the board first, a click flipping it
    {kSdBoard, "Board", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kBoards, {0, 0, 0}}, KNOB(kSdTune, "Tune"), KNOB(kSdTone, "Tone"), KNOB(kSdSnappy, "Snappy"), MIX(kSd),
};
#define SOUND(id, first, second)    {id, "Sound", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, (const char *const[]){first, second}, {0, 0, 0}} // notes §16
static const tSynthLibControl kLt[]                  = {SOUND(kLtConga, "TOM", "CONGA"), KNOB(kLtTuning, "Tuning"), KNOB(kLtDecay, "Decay"), MIX(kLt)};
static const tSynthLibControl kMt[]                  = {SOUND(kMtConga, "TOM", "CONGA"), KNOB(kMtTuning, "Tuning"), KNOB(kMtDecay, "Decay"), MIX(kMt)};
static const tSynthLibControl kHt[]                  = {SOUND(kHtConga, "TOM", "CONGA"), KNOB(kHtTuning, "Tuning"), KNOB(kHtDecay, "Decay"), MIX(kHt)};
static const tSynthLibControl kRs[]                  = {SOUND(kRsClaves, "RIM", "CLAVES"), KNOB(kRsTune, "Tune"), MIX(kRs)};
static const tSynthLibControl kCp[]                  = {SOUND(kCpMaracas, "CLAP", "MARACAS"), KNOB(kCpTune, "Tune"), MIX(kCp)};
static const tSynthLibControl kCb[]                  = {KNOB(kCbTune, "Tune"), MIX(kCb)};
static const tSynthLibControl kCy[]                  = {KNOB(kCyTone, "Tone"), KNOB(kCyDecay, "Decay"), MIX(kCy)};
static const tSynthLibControl kOh[]                  = {KNOB(kOhTune, "Tune"), KNOB(kOhDecay, "Decay"), MIX(kOh)};
static const tSynthLibControl kCh[]                  = {KNOB(kChTune, "Tune"), KNOB(kChDecay, "Decay"), MIX(kCh)};
static const tSynthLibControl kMaster[]              = {KNOB(kAccent, "Accent"), KNOB(kVolume, "Volume")};

#define OUT(id, label)    {id, label, eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOutNames, {0, 0, 0}}

static const char *const      kOutNames[]            = {"MAIN", "OWN"};
static const tSynthLibControl kOutputs[]             = { // notes §3
    OUT(kBdOut, "BD"),    OUT(kSdOut, "SD"),    OUT(kLtOut, "LT/LC"), OUT(kMtOut, "MT/MC"), OUT(kHtOut, "HT/HC"),
    OUT(kRsOut, "RS/CL"), OUT(kCpOut, "CP/MA"), OUT(kChOut, "CH"),    OUT(kOhOut, "OH"),    OUT(kCyOut, "CY"),   OUT(kCbOut,"CB"),
};

static const char *const      kHeadroomNames[]       = {"-30 DB", "-24 DB", "-18 DB", "-12 DB", "-9 DB", "-6 DB", "-3 DB", "0 DB"};
static const char *const      kSetNames[]            = {"Off", "On"};
static const tSynthLibControl kGlobal[]              = {
    {kAntiAlias,  "Anti-alias",  eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kSetNames,      {0, 0, 0}},   // notes §13
    {kHeadroom,   "Headroom",    eSynthLibControlDial,   7, 0.0, 1.0, NULL, kHeadroomNames, {0, 0, 0}},
    {kTails,      "Tails",       eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kSetNames,      {0, 0, 0}},   // notes §15
    {kSampleSets, "Sample Sets", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kSetNames,      {0, 0, 0}},   // notes §4
};

#define COLOUR_DRUM      {0.92, 0.55, 0.25}
#define COLOUR_TOM       {0.90, 0.75, 0.35}
#define COLOUR_METAL     {0.55, 0.75, 0.90}
#define COLOUR_MASTER    {0.80, 0.80, 0.80}

static const tSynthLibSection kVoices[]              = { // notes §1: the voices' order, three rows
    {"BASS DRUM",     COLOUR_DRUM,   kBd,     COUNT(kBd),     false, {0, 0, 0}, NULL},
    {"SNARE DRUM",    COLOUR_DRUM,   kSd,     COUNT(kSd),     false, {0, 0, 0}, NULL},
    {"LOW TOM/CONGA", COLOUR_TOM,    kLt,     COUNT(kLt),     true,  {0, 0, 0}, NULL},
    {"MID TOM/CONGA", COLOUR_TOM,    kMt,     COUNT(kMt),     false, {0, 0, 0}, NULL},
    {"HI TOM/CONGA",  COLOUR_TOM,    kHt,     COUNT(kHt),     false, {0, 0, 0}, NULL},
    {"RIM/CLAVES",    COLOUR_DRUM,   kRs,     COUNT(kRs),     true,  {0, 0, 0}, NULL},
    {"CLAP/MARACAS",  COLOUR_DRUM,   kCp,     COUNT(kCp),     false, {0, 0, 0}, NULL},
    {"CLOSED HAT",    COLOUR_METAL,  kCh,     COUNT(kCh),     false, {0, 0, 0}, NULL},
    {"OPEN HAT",      COLOUR_METAL,  kOh,     COUNT(kOh),     false, {0, 0, 0}, NULL},
    {"CYMBAL",        COLOUR_METAL,  kCy,     COUNT(kCy),     true,  {0, 0, 0}, NULL},
    {"COWBELL",       COLOUR_METAL,  kCb,     COUNT(kCb),     false, {0, 0, 0}, NULL},
    {"MASTER",        COLOUR_MASTER, kMaster, COUNT(kMaster), false, {0, 0, 0}, NULL},
};
static const tSynthLibSection kGlobals[]             = {
    {"OUTPUTS", COLOUR_MASTER,      kOutputs, COUNT(kOutputs), true,  {0, 0, 0}, NULL},
    {"PLUG-IN", RGB_SECTION_PLUGIN, kGlobal,  COUNT(kGlobal),  false, {0, 0, 0}, NULL},
};
#define PLAIN(id, label, steps, lo, step)    {id, label, eSynthLibControlDial, steps, lo, step, "%.0f", NULL, {0, 0, 0}}

static const char *const      kOffOn[]               = {"OFF", "ON"};
static const char *const      kScales[]              = {"1/16", "1/32", "1/8T", "1/16T"};
static const tSynthLibControl kSequencer[]           = { // notes §8
    {kSeqSync,  "Sync",  eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOffOn,  {0, 0, 0}},
    {kSeqScale, "Scale", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kScales, {0, 0, 0}},
    PLAIN(kSeqShuffle, "Shuffle", 25, 50.0, 1.0), PLAIN(kSeqFlam, "Flam", 45, 5.0, 1.0), PLAIN(kSeqAccent, "Accent", 100, 0.0, 1.0),
};
static const tSynthLibControl kRandomize[]           = { // notes §9: GEN and MOD's
    PLAIN(kRndDensity, "Density", 100, 0.0, 1.0), PLAIN(kRndVariation, "Variation", 100, 0.0, 1.0),
    PLAIN(kRndAccents, "Accents", 100, 0.0, 1.0), PLAIN(kRndSoft,      "Soft",      100, 0.0, 1.0),
    PLAIN(kRndRolls,   "Rolls",   100, 0.0, 1.0),
};
static const tSynthLibSection kSeqPage[]             = {
    {"SEQUENCER", COLOUR_MASTER, kSequencer, COUNT(kSequencer), false,      {0, 0, 0}, NULL},
    {"RANDOMIZE", {0.90,               0.45,             0.35}, kRandomize, COUNT(kRandomize), false,{0, 0, 0}, NULL},
};

#define PART(n, label)    KNOB(n, label)
#define BOARD(drum)       {kCircuitReset, "Reset", eSynthLibControlCustom, 1, 0.0, 1.0, NULL, (const char *const[]){"BOARD", drum}, {0, 0, 0}} // notes §11

static const tSynthLibControl kSdLower[]             = {PART(kSdC58, "C58"), PART(kSdC58 + 1, "C59"), PART(kSdC58 + 3, "R197"), PART(kSdC58 + 2, "R196")};
static const tSynthLibControl kSdUpper[]             = {PART(kSdC58 + 4, "C60"), PART(kSdC58 + 5, "C61"), PART(kSdC58 + 7, "R198"), PART(kSdC58 + 6, "R195")};
static const tSynthLibControl kSdFeed[]              = {   // notes §11: the board over its reset, then the trigger and Tone
    {kSdBoard, "Reset", eSynthLibControlCustom, 1, 0.0, 1.0, NULL, kBoards, {0, 0, 0}}, PART(kSdC58 + 8, "R191"), PART(kSdC58 + 9, "R200"), KNOB(kSdTone, "Tone"),
};
static const tSynthLibControl kBdParts[]             = {BOARD("BD"), PART(kBdC41, "C41"), PART(kBdC41 + 1, "C42"), PART(kBdC41 + 2, "R167"), PART(kBdC41 + 3, "R166")};
static const tSynthLibControl kLtParts[]             = {BOARD("LT"), PART(kBdC41 + 4, "C76"), PART(kBdC41 + 5, "C78"), PART(kBdC41 + 6, "R228")};
static const tSynthLibControl kMtParts[]             = {BOARD("MT"), PART(kBdC41 + 7, "C90"), PART(kBdC41 + 8, "C92"), PART(kBdC41 + 9, "R257")};
static const tSynthLibControl kHtParts[]             = {BOARD("HT"), PART(kBdC41 + 10, "C103"), PART(kBdC41 + 11, "C105"), PART(kBdC41 + 12, "R284")};
static const tSynthLibControl kRsParts[]             = {BOARD("RS"), PART(kBdC41 + 13, "C116"), PART(kBdC41 + 14, "C115"), PART(kBdC41 + 15, "R316"), PART(kBdC41 + 16, "R315")};
static const tSynthLibControl kCbParts[]             = {BOARD("CB"), PART(kBdC41 + 17, "C6"), PART(kBdC41 + 18, "R44"), PART(kBdC41 + 19, "C5"), PART(kBdC41 + 20, "R45")};
static const tSynthLibSection kCircuit[]             = { // notes §11
    {"SNARE: LOWER RESONATOR",  COLOUR_DRUM,  kSdLower, COUNT(kSdLower), false, {0, 0, 0}, NULL},
    {"SNARE: UPPER RESONATOR",  COLOUR_DRUM,  kSdUpper, COUNT(kSdUpper), false, {0, 0, 0}, NULL},
    {"SNARE: TRIGGER AND TONE", COLOUR_DRUM,  kSdFeed,  COUNT(kSdFeed),  false, {0, 0, 0}, NULL},
    {"BASS DRUM: BRIDGED-T",    COLOUR_DRUM,  kBdParts, COUNT(kBdParts), true,  {0, 0, 0}, NULL},
    {"RIM SHOT: BRIDGED-T",     COLOUR_DRUM,  kRsParts, COUNT(kRsParts), false, {0, 0, 0}, NULL},
    {"COWBELL: OSCILLATORS",    COLOUR_METAL, kCbParts, COUNT(kCbParts), false, {0, 0, 0}, NULL},
    {"LOW TOM: BRIDGED-T",      COLOUR_TOM,   kLtParts, COUNT(kLtParts), true,  {0, 0, 0}, NULL},
    {"MID TOM: BRIDGED-T",      COLOUR_TOM,   kMtParts, COUNT(kMtParts), false, {0, 0, 0}, NULL},
    {"HIGH TOM: BRIDGED-T",     COLOUR_TOM,   kHtParts, COUNT(kHtParts), false, {0, 0, 0}, NULL},
};
static const tSynthLibPage    kPages[]               = {
    {"808",     kVoices,  COUNT(kVoices) },
    {"SEQ",     kSeqPage, COUNT(kSeqPage)},
    {"CIRCUIT", kCircuit, COUNT(kCircuit)},
    {"PANEL",   NULL,                   0},   // x8FrontPanel.h X8_FRONT_PAGE
    {"GLOBAL",  kGlobals, COUNT(kGlobals)},
};

// ---- The SEQ tab - notes §8 ------------------------------------------------------------------------------------

static const char *const      kTrackNames[X8_TRACKS] = {
    "BASS DRUM", "SNARE DRUM", "LOW TOM", "MID TOM", "HI TOM", "RIM SHOT", "HAND CLAP", "CLOSED HAT", "OPEN HAT", "CYMBAL", "COWBELL",
};
static const eDrRole          kRoles[X8_TRACKS]      = {
    eDrKick, eDrSnare, eDrTom, eDrTom, eDrTom, eDrRim, eDrClap, eDrClosedHat, eDrOpenHat, eDrCrash, eDrCowbell,
};
static const uint8_t          kClipKeys[X8_TRACKS]   = X8_TRACK_KEYS;
static const tDsGrid          kGrid                  = {
    kTrackNames, X8_TRACKS, X8_CANVAS_W, X8_CANVAS_H, 1u, kRoles, kRndDensity, kMute0, kClipKeys, "808Alike", x8_seq, x8_rand,
};

static tRgb panel_colour(uint32_t paramId, tRgb colour) {   // notes §1: the extras darker
    return (((paramId >= kSdTune) && (paramId <= kHtDecay)) || (paramId == kCbTune)) ? (tRgb){
        colour.red * 0.6, colour.green * 0.6, colour.blue * 0.6
    }
                                                                                                                             : colour;
}

static bool panel_units(uint32_t paramId, const double * values, char * out, size_t len) {
    if ((paramId >= kSdC58) && (paramId <= kCbR45)) {   // notes §11: the board chosen
        return x8_part_text(paramId, values[paramId], values[kSdBoard] >= 0.5, out, len);
    }
    return x8_dial_text(paramId, values[paramId], out, len);
}

// ---- CIRCUIT's board buttons - notes §11 ----------------------------------------------------------------------

#define RESET_H       (14.0)                                                 // the tabs' height and text
#define RESET_STEP    (RESET_H + (2.0 * DRAW_BUTTON_MARGIN) + 6.0)           // a button and the tabs' gap

static tRectangle reset_rect(int row, double x, double w, tRectangle dial) { // in the dial's place; the snare's second under it
    return (tRectangle){{
                            x, dial.coord.y + (dial.size.h / 2.0) - (RESET_STEP / 2.0) + DRAW_BUTTON_MARGIN + (row * RESET_STEP)
                        }, {
                            w - 12.0, RESET_H
                        }
    };
}

static void drum_parts(const tSynthLibControl * c, uint32_t * first, uint32_t * last) {   // a button's parts
    static const struct {
        const char * drum;
        uint32_t     first, last;
    } kDrums[] = {{"BD", kBdC41,      kBdC41 + 3 }, {"LT", kBdC41 + 4,  kBdC41 + 6 }, {"MT", kBdC41 + 7,  kBdC41 + 9},
                  {"HT", kBdC41 + 10, kBdC41 + 12}, {"RS", kBdC41 + 13, kBdC41 + 16}, {"CB", kBdC41 + 17, kCbR45    }};

    *first = kSdC58;   // the snare's
    *last  = kSdC58 + 9;

    for (size_t i = 0; (c->paramId == kCircuitReset) && (i < sizeof(kDrums) / sizeof(kDrums[0])); i++) {
        if (strcmp(c->names[1], kDrums[i].drum) == 0) {
            *first = kDrums[i].first;
            *last  = kDrums[i].last;
        }
    }
}

static bool at_board(void * user, const tSynthLibControl * c) {   // every part at its dial's middle, the board's value
    uint32_t first, last;
    bool     board = true;

    drum_parts(c, &first, &last);

    for (uint32_t id = first; id <= last; id++) {
        board = board && (lround(synthlib_plugin_param_value(user, id) * 255.0) == 128);
    }

    return board;
}

static bool inside(tRectangle r, tCoord at) {
    return (at.x >= r.coord.x) && (at.x <= r.coord.x + r.size.w) && (at.y >= r.coord.y) && (at.y <= r.coord.y + r.size.h);
}

static void draw_reset(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tRgb colour) {
    tRgb black = {0.0, 0.0, 0.0};
    int  under = 0;

    if (c->paramId == kSdBoard) {   // the board in use, over its BOARD
        synthlib_panel_ui_fitted_button(reset_rect(0, x, w, dial), c->names[lround(synthlib_plugin_param_value(user, kSdBoard)) & 1], colour, black);
        under = 1;
    }
    synthlib_panel_ui_fitted_button(reset_rect(under, x, w, dial), "BOARD", at_board(user, c) ? colour : synthlib_button_off_colour(colour), black);
}

static bool release_reset(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tCoord at) {
    uint32_t first, last;

    if ((c->paramId == kSdBoard) && inside(reset_rect(0, x, w, dial), at)) {   // a flip; the dials stay, each a multiple of the board's value
        synthlib_panel_ui_edit(user, kSdBoard, (synthlib_plugin_param_value(user, kSdBoard) >= 0.5) ? 0.0 : 1.0);
        return true;
    }

    if (!inside(reset_rect((c->paramId == kSdBoard) ? 1 : 0, x, w, dial), at)) {
        return false;
    }
    drum_parts(c, &first, &last);

    for (uint32_t id = first; id <= last; id++) {
        synthlib_panel_ui_edit(user, id, 128.0 / 255.0);
    }

    return true;
}

static void draw_levels(void * user) {   // x8Plugin.md §5
    sllv_draw(x8_levels(user), "808Alike", X8_CANVAS_W);
    slpb_draw(user);

    if (synthlib_panel_ui_page() == GLOBAL_PAGE) {   // OUTPUTS' card, made deep enough for the meters
        synthlib_panel_ui_draw_card((tRectangle){{16.0, 85.0}, {651.0, METER_H + 78.0}}, NULL, (tRgb)RGB_WHITE);
    }

    if (synthlib_panel_ui_page() == 1) {   // SEQ: under the grid
        synthlib_panel_ui_draw_card((tRectangle){{16.0, 222.0}, {X8_CANVAS_W - 32.0, 480.0}}, NULL, (tRgb)RGB_WHITE);
    }
}

// ---- The preset bar - notes §7 ---------------------------------------------------------------------------------

static const tSlpDesc * bar_list(void * user) {   // the first row: the kits
    (void)user;
    return x8_presets(0);
}

static const tSlpDesc * bar_second(void * user) {   // the second: the patterns
    (void)user;
    return x8_presets(1);
}

static int bar_current(void * user, const tSlpDesc * d) {
    return x8_preset_slot(user, d == x8_presets(1));
}

static void bar_set_current(void * user, const tSlpDesc * d, int slot) {
    x8_set_preset_slot(user, d == x8_presets(1), slot);
}

static void bar_read_extra(void * user, const tSlpDesc * d, void * extra) {
    (void)d;
    memcpy(extra, dsq_lock(x8_seq(user)), sizeof(tDsPattern));
    dsq_unlock(x8_seq(user), false);
}

static void bar_write_extra(void * user, const tSlpDesc * d, const void * extra) {
    (void)d;
    memcpy(dsq_lock(x8_seq(user)), extra, sizeof(tDsPattern));
    dsq_unlock(x8_seq(user), true);
}

static const tSlpBarHost kBar = {bar_list, bar_current, bar_set_current, bar_read_extra, bar_write_extra, bar_second, 376.0};

static bool press_top(void * user, tCoord at) {
    return slpb_press(user, at) || dsg_press(&kGrid, user, at);
}

static bool release_top(void * user, const void * held, tCoord at) {
    return slpb_release(user, held, at) || dsg_release(&kGrid, user, held, at);
}

static bool key_top(void * user, int glfwKey, unsigned int codepoint) {
    return slpb_key(user, glfwKey, codepoint);
}

static void draw_grid(void * user) {
    dsg_draw(&kGrid, user);
}

static bool context_grid(void * user, double x, double y) {   // drumSeqGrid.md §6: a variation's menu
    return dsg_context(&kGrid, user, (tCoord){x, y});
}

static bool drag_grid(void * user, double x, double y, char * path, size_t len) {   // notes §8: the pattern as a clip
    int        slot = x8_preset_slot(user, 1);
    tSlpPreset p;

    if ((slot < 1) || (slp_get(x8_presets(1), slot - 1, true, &p, NULL) == eSlpEmpty) || (p.name[0] == 0)) {
        snprintf(p.name, sizeof(p.name), "Pattern");
    }
    return dsg_drag(&kGrid, user, (tCoord){x, y}, p.name, path, len);
}

static void draw_beside(void * user, uint32_t paramId, tRectangle column) {   // a voice's meters under its MAIN/OWN
    if ((paramId >= kBdOut) && (paramId <= kCbOut)) {
        sllv_pair_draw(x8_own_levels(user, (int)(paramId - kBdOut)), (tRectangle){{column.coord.x, column.coord.y + 50.0}, {column.size.w - 6.0, METER_H}});
    }
}

// ---- The menu bar ----------------------------------------------------------------------------------------------

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "808Alike plays every drum from circuits simulated from the TR-808's service notes: its schematics "
               "and parts, run sample by sample.\n\n"
               "808: each drum's own knobs, then its Gain, Level and Pan; MASTER's Accent and Volume last. The knobs read "
               "0 to 10 as the TR-808's are marked; BD Tune is an addition. Level is 0 dB at about seven tenths of "
               "its travel. The snare's Board, a click flipping it, picks its board: REV 2, the later TR-808s', or "
               "REV 1, the first boards', whose resonators sit higher.\n\n"
               "Keys follow the General MIDI drum map: 36 the bass drum, 38 the snare, 37 the rim shot, 39 the clap, "
               "42 and 46 the hats, 49 the cymbal, 56 the cowbell, 41/45/48 the toms, 62-64 the congas, 70 the "
               "maracas and 75 the claves. Velocity is each hit's level up to 100, a normal step; above it the "
               "hit is accented, by as much as Accent says at 127.\n\n"
               "GLOBAL: OUTPUTS sends a drum to its own output in place of the main mix, after its Level and Pan "
               "and before the Volume; a host that does not read that output keeps the drum in the mix. Headroom "
               "lowers every output.\n\n"
               "Sample Sets (On by default) saves processor time. A circuit costs a good deal to run, so each drum's "
               "hits are also rendered in the background, from the same circuit, and kept: up to eight of each drum, "
               "setting and velocity. A hit then plays one of those, picked at random and never the one just played, "
               "so a pattern still varies as the circuits do. Until a drum's renders are ready, and for a moment after "
               "its knobs or Accent move, the circuit itself plays, and fresh renders are made in the background. "
               "The renders take memory (some tens of megabytes in a busy pattern). Off runs every hit live.");
}

static void action_more_help(int index) {   // notes §1, §5-§7, §10, §11
    (void)index;
    show_alert("Gain, Circuit, Presets, Meters",
               "Gain, on the 808 tab, drives each drum into a soft ceiling before its Level: at 0.0 dB, the "
               "middle, a normal hit plays as it is; turned up, the hit grows louder until its peaks reach the "
               "ceiling (full scale at the main output with Level at 0 dB), then rounds and flattens them. The "
               "dial's dB are the drive's own scale: the gain is twice that, up to about +40 dB. Moving Gain makes "
               "no new Sample Sets renders: it acts on them as on the circuit. Anti-alias, on GLOBAL, keeps the "
               "harmonics the ceiling makes from folding back down; Off is the plain curve.\n\n"
               "The darker knobs on the 808 tab are additions: Tune on the snare, rim shot, clap, hats and cowbell (an "
               "octave either way, by playing the circuit faster or slower) and Decay on the closed hat and the toms "
               "(a quarter to four times as long).\n\n"
               "CIRCUIT: the parts that set each drum's pitch and shape, named and valued as in the service notes; "
               "turn one to fit a different value, a quarter to four times the board's, the dial's middle. Each "
               "drum's BOARD is lit while all its parts are the board's, and a click puts them back. On the snare "
               "the board itself sits above it, REV 2 or REV 1, a click flipping it as on the 808 tab; the parts "
               "keep their dials, each a multiple of the new board's value. Tone is the 808 tab's, here too.\n\n"
               "The preset bar: Kit saves and loads the drums' sound (the 808 and CIRCUIT tabs; GLOBAL "
               "stays as it is); Pat the pattern. A host's program change loads that Kit. Presets has the same commands. "
               "GLOBAL's Tails On lets hits still ringing end in the old kit's sound.\n\n"
               "The meters top right show the main output; CLIP lights for a while when it reaches full scale. "
               "On GLOBAL, each drum's meter is under its MAIN/OWN.\n\n"
               "Dials drag; Controls sets how. A double-click returns a dial to its default.");
}

static void action_seq_help(int index) {   // notes §8
    (void)index;
    show_alert("The Sequencer", dsg_help(0));
}

static void action_edit_help(int index) {   // notes §8
    (void)index;
    show_alert("Editing a Pattern", dsg_help(1));
}

static void action_rand_help(int index) {   // notes §9
    (void)index;
    show_alert("The Randomizer", dsg_help(2));
}

static void update_tick(void) {
    SYNTHLIB_UPDATE_TICK("808Alike", "chrispurusha/AllAlike");
}

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("808Alike"));
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole machine. The dials and the switches under the drums are the sound; "
               "START plays.\n\n"
               "The mode dial: 1ST PART and 2ND PART have the 16 keys write steps for the drum "
               "INSTRUMENT SELECT points at, MANUAL PLAY and PLAY have them pick patterns 1 to 16. The "
               "red button, then a key, sets the last step; at PATTERN CLEAR it clears.\n\n"
               "1ST PART is variations A and B, 2ND PART C and D. TAP plays E or F while held. Tempo is "
               "the host's.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[9];

    items[0] = (tMenuItem){
        "The Panel...", (tRgb)RGB_GREY_3, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "The PANEL Tab...", (tRgb)RGB_GREY_3, action_panel_tab_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Gain, Circuit, Presets, Meters...", (tRgb)RGB_GREY_3, action_more_help, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "The Sequencer...", (tRgb)RGB_GREY_3, action_seq_help, 0, NULL, 0, 0.0, NULL
    };
    items[4] = (tMenuItem){
        "Editing a Pattern...", (tRgb)RGB_GREY_3, action_edit_help, 0, NULL, 0, 0.0, NULL
    };
    items[5] = (tMenuItem){
        "The Randomizer...", (tRgb)RGB_GREY_3, action_rand_help, 0, NULL, 0, 0.0, NULL
    };
    items[6] = (tMenuItem){
        "Check for Updates...", (tRgb)RGB_GREY_3, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[7] = (tMenuItem){
        "About 808Alike...", (tRgb)RGB_GREY_3, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[8] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static const tMenuBarItem          kMenuBar[] = {
    {"Presets",  slpb_open_menu                      },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

// ---- The view -------------------------------------------------------------------------------------------------

static const tSynthLibPanelUi      gPanelUi   = {
    .product      = "808Alike",
    .canvasWidth  = X8_CANVAS_W,
    .tabsTop      = TAB_Y,
    .sectionsTop  = PAGE_Y,
    .cards        = true,
    .tabsAsTitled = true,
    .paramCount   = kParamCount,
    .pages        = kPages,
    .pageCount    = COUNT(kPages),
    .menuBar      = kMenuBar,
    .tick         = update_tick,
    .front        = &gX8FrontPanel,
    .frontPage    = X8_FRONT_PAGE,
    .help         = kX8Help,
    .helpCount    = sizeof(kX8Help) / sizeof(kX8Help[0]),
    .hooks        = {
        .units          = panel_units,
        .drawBefore     = draw_levels,
        .drawBeside     = draw_beside,
        .colour         = panel_colour,
        .drawAfter      = draw_grid,
        .drawControl    = draw_reset,
        .releaseControl = release_reset,
        .press          = press_top,
        .release        = release_top,
        .key            = key_top,
    },
};

static const tSynthLibPluginDesc * gDesc;   // the defaults a double-click returns to

static void panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);
    slpb_init(&kBar);
    slpb_set_around(x8_before_load, NULL);

    for (uint32_t i = 0; (gDesc != NULL) && (i < gDesc->numParams); i++) {
        synthlib_panel_ui_set_default(gDesc->params[i].id, gDesc->params[i].defaultNormalized);
    }
}

static const tSynthLibPanel        gPanel = {
    .canvasWidth  = X8_CANVAS_W,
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
    .dragOut      = drag_grid,
    .contextPress = context_grid,
};

void * x8_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    synthlib_panel_ui_prefs_init("808Alike");   // the dial mode and look
    gDesc = desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
