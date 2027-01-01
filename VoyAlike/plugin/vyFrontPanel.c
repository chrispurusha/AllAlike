/*
 * VoyAlike - the instrument's front panel, as the PANEL tab.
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
// The instrument's own front panel, as the PANEL page.
// Notes: Docs/code-notes/vyFrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "vyFrontPanel.h"
#include "presetPanel.h"
#include "vyDraw.h"
#include "vyLfo.h"
#include "vyParams.h"
#include "vyVoyager.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE           SYNTHLIB_FRONT_NONE
#define OWN            SYNTHLIB_FRONT_OWN
#define CASE           (0x17181A)
#define BLOCK          (0x2C2D30)
#define WHITE          (0xE9EAE6)
#define SILVER         (0xC4C6C9)
#define LINE           (0x8E9093)
#define INK            (0x1B1C1E)
#define BLUE           (0x1C7FB0)
#define RED            (0xC22A33)
#define WOOD           (0x9A5F3C)
#define WOOD_DARK      (0x7C4A2D)
#define SURFACE        (0x0B0B0C)
#define COPPER         (0x4A3222)
#define SCALE          (0.314)              // notes §1
#define PANEL_X        (8.5)
#define PANEL_Y        (69.1)
#define PANEL_LEFT     (13.0)
#define PAD_X          (1072.0)
#define PAD_Y          (402.0)
#define PAD_W          (372.0)
#define PAD_H          (288.0)
#define BIG            (29.0)
#define SELECTOR       (21.0)
#define COLUMN         (43.0)               // a legend's width, canvas units
#define FREQ_STEPS     (1000)
#define LEVEL_STEPS    (127)
#define SWITCHED_ON    (100.0 / 127.0)      // a mixer switch with no level to go back to
#define OCTAVE_STEP    (16)                 // vyVoyager notes §8: the octave controller, a position
#define FULL           (16383.0)

enum {
    kKnobLfoRate = 0,
    kKnobLfoSync,
    kKnobTune,
    kKnobGlide,
    kKnobMwSource,
    kKnobMwDest,
    kKnobMwShaping,
    kKnobMwAmount,
    kKnobPedSource,
    kKnobPedDest,
    kKnobPedShaping,
    kKnobPedAmount,
    kKnobWave1,
    kKnobWave2,
    kKnobWave3,
    kKnobCutoff,
    kKnobSpacing,
    kKnobReso,
    kKnobTrack,
    kKnobAttackF,
    kKnobDecayF,
    kKnobSustainF,
    kKnobReleaseF,
    kKnobAmountF,
    kKnobAttackA,
    kKnobDecayA,
    kKnobSustainA,
    kKnobReleaseA,
    kKnobVolume,
    kKnobParams,                 // up to here a parameter each
    kKnobOctave1 = kKnobParams,  // notes §3
    kKnobOctave2,
    kKnobOctave3,
    kKnobFreq2,
    kKnobFreq3,
    kKnobMix,                    // and four more, in the order of kMixLevel
    kKnobNone = kKnobMix + 5
};
enum {
    kPressPanel = 0,
    kPressEdit,
    kPressMaster,
    kPressEnter,
    kPressCursor,
    kPressDown,
    kPressUp,
    kPressKbCont,
    kPressMix,                   // and four more
    kLedMidi = kPressMix + 5,
    kLedRate,
    kLedOverload
};
enum {
    kMenuEdit = 0,
    kMenuMaster
};
enum {
    kGroupCursor = 0             // notes §4: 1 while ENTER has gone into a page
};
enum {
    kMixExt = 0,
    kMixes  = 5
};

static const uint32_t kMixLevel[kMixes]       = {kVyParamExtLevel, kVyParamOsc1Level, kVyParamOsc2Level, kVyParamOsc3Level, kVyParamNoiseLevel};
static double         gSwitchedOff[kMixes];   // notes §3: the level a mixer switch took away, 0 for none
static int            gSwitchedPreset;

static const uint32_t kKnobParam[kKnobParams] = {
    [kKnobLfoRate]   = kVyParamLfo1Speed,      [kKnobLfoSync]    = kVyParamLfoSync,     [kKnobTune]      = kVyParamMasterTune,
    [kKnobGlide]     = kVyParamGlideRate,      [kKnobMwSource]   = kVyParamMwSource,    [kKnobMwDest]    = kVyParamMwDest,
    [kKnobMwShaping] = kVyParamMwShaping,      [kKnobMwAmount]   = kVyParamMwAmount,    [kKnobPedSource] = kVyParamPedSource,
    [kKnobPedDest]   = kVyParamPedDest,        [kKnobPedShaping] = kVyParamPedShaping,  [kKnobPedAmount] = kVyParamPedAmount,
    [kKnobWave1]     = kVyParamOsc1Width,      [kKnobWave2]      = kVyParamOsc2Width,   [kKnobWave3]     = kVyParamOsc3Wave,
    [kKnobCutoff]    = kVyParamCutoff,         [kKnobSpacing]    = kVyParamSpacing,     [kKnobReso]      = kVyParamResonance,
    [kKnobTrack]     = kVyParamFilterKeytrack, [kKnobAttackF]    = kVyParamEnvFAttack,  [kKnobDecayF]    = kVyParamEnvFDecay,
    [kKnobSustainF]  = kVyParamEnvFSustain,    [kKnobReleaseF]   = kVyParamEnvFRelease, [kKnobAmountF]   = kVyParamFilterEnvAmount,
    [kKnobAttackA]   = kVyParamEnvAAttack,     [kKnobDecayA]     = kVyParamEnvADecay,   [kKnobSustainA]  = kVyParamEnvASustain,
    [kKnobReleaseA]  = kVyParamEnvARelease,    [kKnobVolume]     = kVyParamVolume,
};

/* *INDENT-OFF* */   // hand-aligned: a row is a line of the panel, or a page of a menu
// notes §4
static const tSynthLibFrontItem kEditItems[] = {
    {kVyParamPot1Source, "SRC", "EDIT Pot Map 1"}, {kVyParamPot1Dest, "DEST", NULL},
    {kVyParamPot1Amount, "AMOUNT", "EDIT Pot Map 1"}, {kVyParamPot1Invert, "DIRECTION", NULL},
    {kVyParamPot2Source, "SRC", "EDIT Pot Map 2"}, {kVyParamPot2Dest, "DEST", NULL},
    {kVyParamPot2Amount, "AMOUNT", "EDIT Pot Map 2"}, {kVyParamPot2Invert, "DIRECTION", NULL},
    {kVyParamPot3Source, "SRC", "EDIT Pot Map 3"}, {kVyParamPot3Dest, "DEST", NULL},
    {kVyParamPot3Amount, "AMOUNT", "EDIT Pot Map 3"}, {kVyParamPot3Invert, "DIRECTION", NULL},
    {kVyParamPot4Source, "SRC", "EDIT Pot Map 4"}, {kVyParamPot4Dest, "DEST", NULL},
    {kVyParamPot4Amount, "AMOUNT", "EDIT Pot Map 4"}, {kVyParamPot4Invert, "DIRECTION", NULL},
    {kVyParamBendUp, "UP", "EDIT Pitch Bend Amt."}, {kVyParamBendDown, "DOWN", NULL},
    {kVyParamPgmMwSource, "PGM", "EDIT M-Wheel SRC"}, {NONE, NULL, NULL},
    {kVyParamPgmMwDest, "PGM", "EDIT M-Whl Dest."}, {NONE, NULL, NULL},
    {kVyParamPgmPedSource, "PGM", "EDIT Pedal SRC"}, {NONE, NULL, NULL},
    {kVyParamPgmPedDest, "PGM", "EDIT Pedal Dest."}, {NONE, NULL, NULL},
    {kVyParamPgmShape1Source, "SRC", "EDIT PGM Shap. 1 SRC"}, {kVyParamPgmShape1Value, "VALUE", NULL},
    {kVyParamPgmShape2Source, "SRC", "EDIT PGM Shap. 2 SRC"}, {kVyParamPgmShape2Value, "VALUE", NULL},
    {kVyParamKbMode, "MODE", "EDIT Keyboard Modes"}, {NONE, NULL, NULL},
    {kVyParamEnvFTrigger, "FILTER", "EDIT Trigger Modes"}, {kVyParamEnvATrigger, "VOLUME", NULL},
    {kVyParamVoyGlideMode, "MODE", "EDIT Glide Modes"}, {NONE, NULL, NULL},
    {kVyParamFilterAPoles, "FILTER A", "EDIT Filter Pole"}, {kVyParamFilterBPoles, "FILTER B", NULL},
    {kVyParamTsxDest, "X DEST", "EDIT T.S. Dest."}, {kVyParamTsxAmount, "X AMOUNT", NULL},
    {kVyParamTsyDest, "Y DEST", "EDIT T.S. Dest."}, {kVyParamTsyAmount, "Y AMOUNT", NULL},
    {kVyParamTsaDest, "A DEST", "EDIT T.S. Dest."}, {kVyParamTsaAmount, "A AMOUNT", NULL},
    {kVyParamTsxDir, "X DIR", "EDIT Touch Surface"}, {kVyParamTsxCtrl, "X CTRL NO", NULL},
    {kVyParamTsyDir, "Y DIR", "EDIT Touch Surface"}, {kVyParamTsyCtrl, "Y CTRL NO", NULL},
    {kVyParamTsaDir, "A DIR", "EDIT Touch Surface"}, {kVyParamTsaCtrl, "A CTRL NO", NULL},
    {kVyParamTsGateSwitch, "GATE", "EDIT Touch Surface"}, {kVyParamTsGateCtrl, "GATE CTRL NO", NULL},
    {kVyParamTsGatePolarity, "POLARITY", "EDIT Touch Surface"}, {kVyParamTsGateLfo, "LFO RESTART", NULL},
    {kVyParamTsMemModBus, "MEMORY", "EDIT T.S. Mod. Bus"}, {NONE, NULL, NULL},
    {kVyParamTsMemory, "MEMORY", "EDIT T.S. Global"}, {NONE, NULL, NULL},
};

static const tSynthLibFrontItem kMasterItems[] = {
    {kVyParamTranspose, "TRANSPOSE", NULL}, {kVyParamMaster, "OUTPUT", NULL},
    {kVyParamOutput, "OUTPUTS", NULL}, {kVyParamGlideOn, "GLIDE", NULL},
    {kVyParamReleaseOn, "RELEASE", NULL}, {kVyParamVoices, "VOICES", NULL},
    {kVyParamSameNote, "SAME NOTE", NULL}, {kVyParamHeadroom, "HEADROOM", NULL},
    {kVyParamHwLink, "LINK", NULL}, {kVyParamHwChannel, "MIDI CHANNEL", NULL},
    {kVyParamReceiveCc, "CC IN", NULL}, {kVyParamOversample, "OVERSAMPLE", NULL},
};

static const tSynthLibFrontMenu kMenus[] = {
    [kMenuEdit]   = {"EDIT Functions", kEditItems, COUNT(kEditItems), 0, 0},
    [kMenuMaster] = {"MASTER Functions", kMasterItems, COUNT(kMasterItems), 0, 0},
};

#define FILL(x, y, w, h, colour)          {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, colour, eSynthLibFrontNothing, 0, 0}
#define RULE(x1, y1, x2, y2)              {eSynthLibFrontLine, 0, x1, y1, x2, y2, NULL, NULL, LINE, 0, eSynthLibFrontNothing, 0, 0}
#define WIRE(y)                           {eSynthLibFrontLine, 0, PAD_X, y, PAD_X + PAD_W, y, NULL, NULL, COPPER, 0, eSynthLibFrontNothing, 0, 0}
#define TEXT(x, y, h, label, ink)         {eSynthLibFrontText, 0, x, y, 0, h, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define FIT(x, y, w, h, label, ink)       {eSynthLibFrontText, 0, x, y, w, h, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define LEFT(x, y, h, label, ink)         {eSynthLibFrontTextLeft, 0, x, y, 0, h, label, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define TAB(x, y, w, label)               FILL(x, y, w, 19, WHITE), FIT((x) + ((w) / 2.0), (y) + 2, ((w) * SCALE) - 3.0, 4.5, label, INK)
#define K(id, x, y, label)                {eSynthLibFrontKnob, id, x, y, 0, COLUMN, label, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define KB(id, x, y, label)               {eSynthLibFrontKnob, id, x, y, BIG, COLUMN + 3.0, label, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define S(id, x, y, label, places)        {eSynthLibFrontSelector, id, x, y, SELECTOR, COLUMN + 2.5, label, places, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define UPRIGHT(id, x, does, a, first)    {eSynthLibFrontSwitch, id, x, 650, 10.5, 25.5, NULL, NULL, 0, RED, does, a, first}
#define ACROSS(id, x, y, colour, does, a) {eSynthLibFrontSwitch, id, x, y, 25.0, 11.0, NULL, NULL, 0, colour, does, a, 0}
#define PUSH(id, x, label, b)             {eSynthLibFrontButton, id, x, 321, 0, 17.5, label, NULL, INK, 0, eSynthLibFrontProduct, 0, b}
#define LED(id, x, y)                     {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define SOURCES     "TRI\nSQR\nOSC 3\nS+H\nON\nNOISE|PGM"
#define DESTS       "PITCH\nOSC 2\nOSC 3\nFILT.\nWAVE\nLFO/|PGM"
#define SHAPINGS    "FILT.|ENV.\nVELO.\nPRESS.\nON/|PGM"
#define FEET        "32'\n16'\n8'\n4'\n2'\n1'"

// notes §1: x and y in one unit measured across the instrument, the same both ways
static const tSynthLibFrontPart kParts[] = {
    FILL(13, 22, 2429, 730, CASE),
    FILL(13, 22, 24, 730, WOOD),        FILL(2418, 22, 24, 730, WOOD),
    FILL(13, 752, 2429, 28, WOOD),      FILL(13, 752, 2429, 3, WOOD_DARK),
    FILL(60, 40, 945, 684, BLOCK),      FILL(1505, 40, 890, 684, BLOCK),
    FILL(60, 40, 945, 35, WHITE),       FILL(1505, 40, 890, 35, WHITE),

    // LFO, tune and glide
    TEXT(144, 45, 7.5, "LFO", INK),
    KB(kKnobLfoRate, 144, 182, "RATE"),
    LED(kLedRate, 200, 98),
    S(kKnobLfoSync, 144, 338, "LFO SYNC", "OFF/|SYNC\nMIDI\nKB\nENV.|GATE"),
    RULE(60, 408, 226, 408),
    K(kKnobTune, 144, 497, "FINE TUNE"),
    K(kKnobGlide, 144, 656, "GLIDE RATE"),
    RULE(228, 75, 228, 716),

    // the modulation busses
    TEXT(384, 45, 7.5, "MODULATION BUSSES", INK),
    TAB(228, 75, 104, "MOD. WHEEL"),    TAB(382, 75, 92, "PEDAL/ON"),
    S(kKnobMwSource, 304, 182, "SOURCE", SOURCES),
    S(kKnobMwDest, 304, 338, "DESTINATION", DESTS),
    S(kKnobMwShaping, 304, 497, "SHAPING", SHAPINGS),
    K(kKnobMwAmount, 304, 656, "AMOUNT"),
    RULE(381, 75, 381, 716),
    S(kKnobPedSource, 460, 182, "SOURCE", SOURCES),
    S(kKnobPedDest, 460, 338, "DESTINATION", DESTS),
    S(kKnobPedShaping, 460, 497, "SHAPING", SHAPINGS),
    K(kKnobPedAmount, 460, 656, "AMOUNT"),
    RULE(541, 40, 541, 716),

    // the oscillators
    TEXT(772, 45, 7.5, "OSCILLATORS", INK),
    TAB(541, 75, 24, "1"),              TAB(693, 75, 24, "2"),         TAB(848, 75, 24, "3"),
    RULE(693, 75, 693, 565),            RULE(848, 75, 848, 565),       RULE(541, 572, 1000, 572),
    KB(kKnobFreq2, 770, 187, "FREQUENCY"),
    KB(kKnobFreq3, 926, 187, "FREQUENCY"),
    S(kKnobOctave1, 617, 338, "OCTAVE", FEET),
    S(kKnobOctave2, 770, 338, "OCTAVE", FEET),
    S(kKnobOctave3, 926, 338, "OCTAVE", FEET),
    K(kKnobWave1, 617, 497, "WAVE"),    K(kKnobWave2, 770, 497, "WAVE"),    K(kKnobWave3, 926, 497, "WAVE"),
    TEXT(616, 583, 5.2, "1-2 SYNC", WHITE), TEXT(716, 583, 5.2, "3-1 FM", WHITE),
    TEXT(828, 583, 5.2, "3 KB CONT", WHITE), TEXT(932, 583, 5.2, "3 FREQ", WHITE),
    UPRIGHT(0, 616, eSynthLibFrontToggle, kVyParamOscSync, 1),
    UPRIGHT(0, 716, eSynthLibFrontToggle, kVyParamOscFm, 1),
    UPRIGHT(kPressKbCont, 828, eSynthLibFrontProduct, 0, 0),
    UPRIGHT(0, 932, eSynthLibFrontToggle, kVyParamOsc3Range, 0),
    LEFT(640, 612, 4.6, "ON", WHITE),   LEFT(740, 612, 4.6, "ON", WHITE),   LEFT(852, 612, 4.6, "OFF", WHITE),  LEFT(956, 612, 4.6, "LO", WHITE),
    LEFT(640, 674, 4.6, "OFF", WHITE),  LEFT(740, 674, 4.6, "OFF", WHITE),  LEFT(852, 674, 4.6, "ON", WHITE),   LEFT(956, 674, 4.6, "HI", WHITE),

    // the display, its buttons and the touch surface
    FILL(1016, 40, 484, 327, WHITE),
    FILL(1016, 75, 484, 26, CASE),
    TEXT(1258, 78, 6.8, "V o y A l i k e", WHITE),
    {eSynthLibFrontDisplay, 0, 1060, 116, 350, 134, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},
    LED(kLedMidi, 1455, 170),           TEXT(1455, 185, 4.8, "MIDI", INK),
    FILL(1016, 297, 484, 48, CASE),
    LED(kPressPanel, 1066, 278),        LED(kPressEdit, 1141, 278),    LED(kPressMaster, 1216, 278),
    TEXT(1405, 268, 5.0, "-", INK),     TEXT(1450, 268, 5.0, "+", INK),
    PUSH(kPressPanel, 1066, NULL, 0),  TEXT(1066, 347, 4.2, "PANEL", INK),
    PUSH(kPressEdit, 1141, NULL, 0),  TEXT(1141, 347, 4.2, "EDIT", INK),
    PUSH(kPressMaster, 1216, NULL, 0),  TEXT(1216, 347, 4.2, "MASTER", INK),
    PUSH(kPressEnter, 1283, NULL, 0),
    PUSH(kPressCursor, 1340, NULL, 0),
    TEXT(1281, 347, 4.2, "ENTER", INK), TEXT(1341, 347, 4.2, "CURSOR", INK),
    PUSH(kPressDown, 1405, NULL, SYNTHLIB_FRONT_REPEATS),  TEXT(1405, 347, 4.2, "-1", INK),
    PUSH(kPressUp, 1450, NULL, SYNTHLIB_FRONT_REPEATS),  TEXT(1450, 347, 4.2, "+1", INK),
    FILL(1016, 374, 484, 350, 0x1F2022),
    FILL(PAD_X - 10, PAD_Y - 10, PAD_W + 20, PAD_H + 20, 0x050505),
    FILL(PAD_X, PAD_Y, PAD_W, PAD_H, SURFACE),
    WIRE(420), WIRE(443), WIRE(466), WIRE(489), WIRE(512), WIRE(535), WIRE(558), WIRE(581), WIRE(604), WIRE(627), WIRE(650), WIRE(673),

    // the mixer
    TEXT(1632, 45, 7.5, "MIXER", INK),
    LED(kLedOverload, 1640, 95),
    RULE(1596, 115, 1754, 115),         TAB(1665, 115, 89, "EXTERNAL"),
    RULE(1596, 239, 1754, 239),         TAB(1643, 239, 111, "OSCILLATOR 1"),
    RULE(1596, 357, 1754, 357),         TAB(1643, 357, 111, "OSCILLATOR 2"),
    RULE(1596, 475, 1754, 475),         TAB(1643, 475, 111, "OSCILLATOR 3"),
    RULE(1596, 593, 1754, 593),         TAB(1695, 593, 59, "NOISE"),
    K(kKnobMix + 0, 1575, 180, NULL),   ACROSS(kPressMix + 0, 1697, 180, BLUE, eSynthLibFrontProduct, 0),   TEXT(1730, 201, 4.6, "ON", WHITE),
    K(kKnobMix + 1, 1575, 297, NULL),   ACROSS(kPressMix + 1, 1697, 297, BLUE, eSynthLibFrontProduct, 0),   TEXT(1730, 318, 4.6, "ON", WHITE),
    K(kKnobMix + 2, 1575, 415, NULL),   ACROSS(kPressMix + 2, 1697, 415, BLUE, eSynthLibFrontProduct, 0),   TEXT(1730, 436, 4.6, "ON", WHITE),
    K(kKnobMix + 3, 1575, 532, NULL),   ACROSS(kPressMix + 3, 1697, 532, BLUE, eSynthLibFrontProduct, 0),   TEXT(1730, 553, 4.6, "ON", WHITE),
    K(kKnobMix + 4, 1575, 651, NULL),   ACROSS(kPressMix + 4, 1697, 651, BLUE, eSynthLibFrontProduct, 0),   TEXT(1730, 672, 4.6, "ON", WHITE),
    RULE(1755, 40, 1755, 716),

    // the filters
    TEXT(1838, 45, 7.5, "FILTERS", INK),
    KB(kKnobCutoff, 1838, 180, "CUTOFF"),
    K(kKnobSpacing, 1838, 305, "SPACING"),
    K(kKnobReso, 1838, 421, "RESONANCE"),
    K(kKnobTrack, 1838, 537, "KB. CONT. AMOUNT"),
    RULE(1785, 593, 1921, 593),         TAB(1868, 593, 53, "MODE"),
    ACROSS(0, 1838, 643, RED, eSynthLibFrontToggle, kVyParamFilterType),
    FIT(1798, 668, 22.0, 4.0, "DUAL\nLOWPASS", WHITE), FIT(1880, 668, 22.0, 4.0, "HIGHPASS/\nLOWPASS", WHITE),
    RULE(1922, 40, 1922, 716),

    // the envelopes
    TEXT(2072, 45, 7.5, "ENVELOPES", INK),
    TAB(2016, 75, 57, "FILTER"),        TAB(2160, 75, 69, "VOLUME"),
    K(kKnobAttackF, 1998, 180, "ATTACK"),       K(kKnobAttackA, 2151, 180, "ATTACK"),
    K(kKnobDecayF, 1998, 305, "DECAY"),         K(kKnobDecayA, 2151, 305, "DECAY"),
    K(kKnobSustainF, 1998, 421, "SUSTAIN"),     K(kKnobSustainA, 2151, 421, "SUSTAIN"),
    K(kKnobReleaseF, 1998, 537, "RELEASE"),     K(kKnobReleaseA, 2151, 537, "RELEASE"),
    K(kKnobAmountF, 1998, 656, "AMOUNT TO FILTER"),
    RULE(2074, 75, 2074, 716),
    RULE(2098, 593, 2229, 593),         TAB(2150, 593, 79, "ENV. GATE"),
    {eSynthLibFrontSwitch, 0, 2151, 643, 25.0, 11.0, "ENV. GATE", NULL, 0, RED, eSynthLibFrontNothing, 0, 0},
    FIT(2115, 668, 22.0, 4.0, "KEYBOARD", 0x8A8C90), FIT(2196, 668, 22.0, 4.0, "ON/EXT.", 0x8A8C90),
    RULE(2230, 40, 2230, 716),

    // the output
    TEXT(2312, 45, 7.5, "OUTPUT", INK),
    KB(kKnobVolume, 2312, 180, "MASTER VOLUME"),
    K(kKnobNone, 2312, 421, "HEADPHONE\nVOLUME"),
    TEXT(2312, 583, 5.2, "HEADPHONES", 0x8A8C90),
    {eSynthLibFrontLed, 0, 2312, 640, 9.0, 0, NULL, NULL, 0, 0x9A9C9E, eSynthLibFrontNothing, 0, 0},
};
/* *INDENT-ON* */

tRectangle vy_front_pad(void) {
    return (tRectangle){{
                            PANEL_X + ((PAD_X - PANEL_LEFT) * SCALE), PANEL_Y + (PAD_Y * SCALE)
                        }, {
                            PAD_W * SCALE, PAD_H * SCALE
                        }
    };
}

// ---- Controls that are not one parameter - notes §3 ----------------------------------------------------------

static bool is_mix(uint32_t id) {
    return (id >= kKnobMix) && (id < (kKnobMix + kMixes));
}

// what a mixer switch took away holds while its level stays at 0 and the preset is the same
static double switched_off(int mix, const double * values) {
    if (gSwitchedPreset != preset_panel_preset()) {
        memset(gSwitchedOff, 0, sizeof(gSwitchedOff));
        gSwitchedPreset = preset_panel_preset();
    }

    if (values[kMixLevel[mix]] > 0.0) {
        gSwitchedOff[mix] = 0.0;
    }
    return gSwitchedOff[mix];
}

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    if (id < kKnobParams) {
        return kKnobParam[id];
    }

    if (is_mix(id)) {
        return (switched_off((int)(id - kKnobMix), values) > 0.0) ? OWN : kMixLevel[id - kKnobMix];
    }
    return (id < kKnobMix) ? OWN : NONE;
}

// an oscillator's Octave switch and Frequency, as the instrument's own controllers have them
static void osc_at(const double * values, int osc, int * octave, double * freq) {
    static const uint32_t kSemi[3] = {kVyParamOsc1Semitone, kVyParamOsc2Semitone, kVyParamOsc3Semitone};
    uint8_t               out[VY_VOYAGER_CC_OUT_MAX][3];
    int                   n        = vy_voyager_cc_out(values, kSemi[osc], 0, out);

    *octave = (n > 0) ? ((out[0][2] + (OCTAVE_STEP / 2)) / OCTAVE_STEP) : 3;
    *freq   = (n > 2) ? (((out[1][2] << 7) | out[2][2]) / FULL) : 0.5;
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    static const char *const kFeet[]     = {"32'", "16'", "8'", "4'", "2'", "1'"};
    static const char *const kMixNames[] = {"External", "Oscillator 1", "Oscillator 2", "Oscillator 3", "Noise"};
    int                      octave;
    double                   freq;

    (void)user;

    if (is_mix(id)) {
        double held = gSwitchedOff[id - kKnobMix];

        out->at    = (held > 0.0) ? held : values[kMixLevel[id - kKnobMix]];
        out->reset = SWITCHED_ON;
        out->steps = LEVEL_STEPS;
        snprintf(out->name, sizeof(out->name), "%s Level", kMixNames[id - kKnobMix]);
        snprintf(out->text, sizeof(out->text), "%.0f%s", out->at * LEVEL_STEPS, (held > 0.0) ? "  (off)" : "");
        return;
    }
    bool                     isFreq      = id >= kKnobFreq2;
    int                      osc         = isFreq ? (int)(id - kKnobFreq2 + 1) : (int)(id - kKnobOctave1);

    osc_at(values, osc, &octave, &freq);
    snprintf(out->name, sizeof(out->name), "Osc %d %s", osc + 1, isFreq ? "Frequency" : "Octave");

    if (isFreq) {
        out->at    = freq;
        out->reset = 0.5;
        out->steps = FREQ_STEPS;
        snprintf(out->text, sizeof(out->text), "%+.2f", (freq - 0.5) * 14.0);   // the panel's own scale, -7 to +7
    } else {
        out->at    = octave / 5.0;
        out->reset = 3.0 / 5.0;
        out->steps = 5;
        snprintf(out->text, sizeof(out->text), "%s", kFeet[octave]);
    }
}

static void controller(void * user, int control, int value, int fine) {
    tVyVoyagerCc s;
    uint32_t     ids[VY_VOYAGER_CC_MAX];
    double       to[VY_VOYAGER_CC_MAX];

    vy_voyager_cc_reset(&s);
    s.lsb[control] = fine;

    int          n = vy_voyager_cc(&s, synthlib_panel_ui_values(), control, value, ids, to);

    for (int i = 0; i < n; i++) {
        synthlib_front_panel_edit(user, ids[i], to[i]);
    }
}

static void turn(void * user, uint32_t id, double at) {
    static const int kFreq[2] = {10, 12};

    if (is_mix(id)) {
        gSwitchedOff[id - kKnobMix] = fmax(1.0 / LEVEL_STEPS, round(at * LEVEL_STEPS) / LEVEL_STEPS);
    } else if (id >= kKnobFreq2) {
        int v = (int)lround(at * FULL);

        controller(user, kFreq[id - kKnobFreq2], v >> 7, v & 127);
    } else {
        controller(user, 74 + (int)(id - kKnobOctave1), (int)lround(at * 5.0) * OCTAVE_STEP, 0);
    }
}

static void press_mix(void * user, int mix, const double * values) {
    double level = values[kMixLevel[mix]];
    double held  = switched_off(mix, values);

    if (level > 0.0) {
        gSwitchedOff[mix] = level;
        synthlib_front_panel_edit(user, kMixLevel[mix], 0.0);
    } else {
        synthlib_front_panel_edit(user, kMixLevel[mix], (held > 0.0) ? held : SWITCHED_ON);
        gSwitchedOff[mix] = 0.0;
    }
}

// ---- The buttons under the display - notes §4 ----------------------------------------------------------------

static void open_menu(uint32_t menu) {
    synthlib_front_panel_select(kGroupCursor, 0);
    synthlib_front_panel_toggle_menu(menu);
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    bool open   = synthlib_front_panel_menu_open();
    bool inside = open && (group[kGroupCursor] != 0);
    int  way    = (id == kPressUp) ? 1 : -1;

    if ((id >= kPressMix) && (id < (kPressMix + kMixes))) {
        press_mix(user, (int)(id - kPressMix), values);
        return;
    }

    switch (id) {
        case kPressPanel:

            if (synthlib_front_panel_menu_is(kMenuEdit)) {
                open_menu(kMenuEdit);
            } else if (synthlib_front_panel_menu_is(kMenuMaster)) {
                open_menu(kMenuMaster);
            }
            break;

        case kPressEdit: open_menu(kMenuEdit);
            break;

        case kPressMaster: open_menu(kMenuMaster);
            break;

        case kPressEnter:

            if (open) {
                synthlib_front_panel_select(kGroupCursor, inside ? 0 : 1);
            } else {
                preset_panel_load_browser();
            }
            break;

        case kPressCursor:

            if (inside) {
                synthlib_front_panel_move(1);
            } else if (open) {
                synthlib_front_panel_select(kGroupCursor, 1);
            }
            break;

        case kPressDown: case kPressUp:

            if (inside) {
                synthlib_front_panel_step(user, way);
            } else if (open) {
                synthlib_front_panel_page(way);
            } else {
                preset_panel_step(way);
            }
            break;

        case kPressKbCont: controller(user, 79, (values[kVyParamOsc3Keytrack] >= 0.5) ? 0 : 127, 0);
            break;

        default:
            break;
    }
}

// a lamp at the LFO's rate; its place in the cycle is its own
static bool rate_lamp(const double * values) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    double          cycles = fmod((double)t.tv_sec + ((double)t.tv_nsec * 1e-9), 1000.0) * vy_lfo_hz(values[kVyParamLfo1Speed] * 127.0);

    return (cycles - floor(cycles)) < 0.5;
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    if ((id >= kPressMix) && (id < (kPressMix + kMixes))) {
        return values[kMixLevel[id - kPressMix]] > 0.0;
    }

    switch (id) {
        case kPressPanel: return !synthlib_front_panel_menu_open();

        case kPressEdit: return synthlib_front_panel_menu_is(kMenuEdit);

        case kPressMaster: return synthlib_front_panel_menu_is(kMenuMaster);

        case kPressKbCont: return values[kVyParamOsc3Keytrack] >= 0.5;

        case kLedRate: return rate_lamp(values);

        case kLedOverload: return vy_draw_clip();

        default: return false;
    }
}

// ---- Tooltips ------------------------------------------------------------------------------------------------
/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kPressPanel, kPressPanel, "Panel\nGoes back to the sound on the display."},
    {eSynthLibFrontButton, kPressEdit, kPressEdit, "Edit\nOpens this sound's further settings on the display."},
    {eSynthLibFrontButton, kPressMaster, kPressMaster, "Master\nOpens the settings of the whole plug-in on the display."},
    {eSynthLibFrontButton, kPressEnter, kPressEnter, "Enter\nOpens the list of sounds, or goes into the page on the display and out again."},
    {eSynthLibFrontButton, kPressCursor, kPressCursor, "Cursor\nMoves to the next setting of the page on the display."},
    {eSynthLibFrontButton, kPressDown, kPressDown, "-1\nThe sound before this one. In a menu: the page before, or a lower value."},
    {eSynthLibFrontButton, kPressUp, kPressUp, "+1\nThe sound after this one. In a menu: the next page, or a higher value."},
    {eSynthLibFrontSwitch, kPressKbCont, kPressKbCont, "Oscillator 3 Keyboard Control\nOff holds oscillator 3 at one pitch whichever key is played, for a drone or a slow movement. On follows the keys."},
    {eSynthLibFrontSwitch, kPressMix + 0, kPressMix + 0, "Outside sound On\nWhether it is heard. Its knob keeps its place."},
    {eSynthLibFrontSwitch, kPressMix + 1, kPressMix + 1, "Oscillator 1 On\nWhether it is heard. Its knob keeps its place."},
    {eSynthLibFrontSwitch, kPressMix + 2, kPressMix + 2, "Oscillator 2 On\nWhether it is heard. Its knob keeps its place."},
    {eSynthLibFrontSwitch, kPressMix + 3, kPressMix + 3, "Oscillator 3 On\nWhether it is heard. Its knob keeps its place."},
    {eSynthLibFrontSwitch, kPressMix + 4, kPressMix + 4, "Noise On\nWhether it is heard. Its knob keeps its place."},
    {eSynthLibFrontKnob, kKnobMix + 0, kKnobMix + 0, "Outside sound Level\nHow loud it is in the mix. Loud ones push the filter harder, for a thicker tone."},
    {eSynthLibFrontKnob, kKnobMix + 1, kKnobMix + 1, "Oscillator 1 Level\nHow loud it is in the mix. Loud ones push the filter harder, for a thicker tone."},
    {eSynthLibFrontKnob, kKnobMix + 2, kKnobMix + 2, "Oscillator 2 Level\nHow loud it is in the mix. Loud ones push the filter harder, for a thicker tone."},
    {eSynthLibFrontKnob, kKnobMix + 3, kKnobMix + 3, "Oscillator 3 Level\nHow loud it is in the mix. Loud ones push the filter harder, for a thicker tone."},
    {eSynthLibFrontKnob, kKnobMix + 4, kKnobMix + 4, "Noise Level\nHow loud it is in the mix. Loud ones push the filter harder, for a thicker tone."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gVyFrontPanel = {
    .x             = PANEL_X,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .menus         = kMenus,
    .knobSize      =                       19.0,
    .buttonW       =                       12.0,
    .buttonH       =                       12.0,
    .ledSize       =                        4.0,
    .textH         =                        5.4,
    .legendsAbove  = true,
    .knobStyle     = eSynthLibFrontKnobsPointer,
    .placeH        =                        3.9,
    .textMinH      =                        3.2,
    .knobColour    = SILVER,
    .buttonColour  =                   0x36373A,
    .litColour     =                   0xFF3B30,
    .switchColour  = RED,
    .dimInk        =                   0x8A8C90,
    .shiftInk      = WHITE,
    .displayColour =                   0x8FA36B,
    .displayInk    =                   0x1A2213,
    .displayValues =                          2,
    .shiftGroup    =                         -1,
    .cursorGroup   = kGroupCursor + 1,
    .knob          = knob,
    .press         = press,
    .lit           = lit,
    .rest          = vy_draw_rest,
    .own           = own,
    .turn          = turn,
    .tips          = kTips,
    .tipCount      = COUNT(kTips),
};
