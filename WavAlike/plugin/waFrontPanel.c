/*
 * WavAlike - the instrument's own front panel, a tab of the editor.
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
// Notes: Docs/code-notes/waFrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "waEffects.h"
#include "waFrontPanel.h"
#include "waParams.h"
#include "waSound.h"
#include "synthlibPanelUi.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE           SYNTHLIB_FRONT_NONE
#define OWN            SYNTHLIB_FRONT_OWN

#define SCALE          (0.2056)    // notes §1: the table's units to the canvas
#define PANEL_X        (8.0)
#define PANEL_Y        (92.0)
#define LEFT_EDGE      (96.0)
#define TOP_EDGE       (362.0)

#define BODY           (0xA83037)
#define BLACK          (0x0A0A0B)
#define GREY           (0x7F868B)
#define WHITE          (0xFAFAFA)
#define FAINT          (0x84898D)
#define RED            (0xFF4438)
#define GREEN          (0x5CC94A)
#define LIGHT_KEY      (0xB9BCC0)
#define BLINK_HZ       (2.5)
#define LOWEST_KEY     (36)
#define WHITE_KEYS     (29)
#define TAP_LONGEST    (2.26)      // the delay's longest

enum {                             // the knobs: 0 to kMorphed - 1 as the parameters stand, then
    kKnobGlide = kMorphed,
    kKnobTreble,
    kKnobBass,
    kKnobTempo,
    kKnobDelay,
    kKnobDrive,
    kKnobReverb,
    kKnobMaster,
    kKnobRotary,
    kKnobDial1,                    // the oscillators' own, by their figures
    kKnobDial2
};
enum {
    kBlockLfo1 = 0,
    kBlockLfo2,
    kBlockMod,
    kBlockOsc1,
    kBlockOsc2,
    kBlockFilter,
    kBlocks
};
enum {                             // buttons, each with the lights beside it
    kPressBlock = 0,
    kPressMorph = kBlocks,
    kPressStep  = kPressMorph + WA_MORPHS,    // one for each of kSteps
    kPressSlotA = kPressStep + 16,
    kPressSlotB,
    kPressShift,
    kPressStore,
    kPressUp,
    kPressDown,
    kPressOctaveDown,
    kPressOctaveUp,
    kPressTap,
    kLedMorph,
    kLedSlot    = kLedMorph + WA_MORPHS,
    kLedAlways  = kLedSlot + WA_SLOTS,        // printed
    kLedMorphed,                              // a green one for each knob a morph moves, and the delay's
    kLedStep    = kLedMorphed + kMorphed + 1, // eight for each of kSteps
    kLedShifted = kLedStep + (16 * 8),        // one for each of kShiftLit
    kLedOctave  = kLedShifted + 8,
    kLedLfo     = kLedOctave + 5,             // the LFOs, the mod envelope, the delay
    kLedCentre  = kLedLfo + 4,                // lit at 0: mod amount, semitones, treble, bass
    kArrow      = kLedCentre + 4              // six a block
};
enum {
    kDigits1,
    kDigits2
};

/* *INDENT-OFF* */   // hand-aligned
static const uint32_t kBlockOf[kBlocks]   = {kLfo1Dest, kLfo2Dest, kModDest, kOsc1Wave, kOsc2Wave, kFiltType};
static const uint32_t kBlockShift[kBlocks] = {kLfo1Poly, NONE, kModAr, kOsc1Sync, kOsc2Skip, NONE};   // what SHIFT and the button flips

// notes §2: a button that steps a parameter; what SHIFT makes it flip; the values each of its lights shows, a bit each
enum {kSMono, kSVibrato, kSLfo1, kSLfo2, kSOscMod, kSTrack, kSSlope, kSVelocity, kSChorus, kSFeedback, kSDelay, kSAmp, kSReverbType, kSReverb, kSChord};
static const struct { uint32_t param, shifted; uint8_t lights[3]; } kSteps[] = {
    {kMono,          NONE,         {0x02, 0x04}},          // legato, mono
    {kVibrato,       NONE,         {0x06, 0x1C, 0x30}},    // from the lowest: DLY1, and A.T. two of them, WHL the other two
    {kLfo1Wave,      NONE,         {0x11, 0x1A, 0x0C}},    // triangle, saw, square; random the upper two, smooth the lower
    {kLfo2Wave,      kLfo2Single,  {0x11, 0x1A, 0x0C}},
    {kOscModType,    NONE,         {0x02, 0x04}},
    {kFiltTrack,     NONE,         {0x0A, 0x0C}},          // 1/3, 2/3, both for 1
    {kFiltSlope,     NONE,         {0x02}},
    {kFiltVel,       NONE,         {0x02}},
    {kChorus,        NONE,         {0x0A, 0x0C}},
    {kDelayFeedback, kDelayStereo, {0x0A, 0x0C}},
    {kDelayOn,       NONE,         {0x02}},
    {kAmpOn,         NONE,         {0x02}},
    {kReverbType,    NONE,         {0x03, 0x0E, 0x18}},    // room, stage, hall; a pair for the soft one between
    {kReverbOn,      NONE,         {0x02}},
    {kChord,         NONE,         {0x02}},
};
static const uint32_t kShiftLit[] = {kLfo1Poly, kLfo2Single, kModAr, kOsc1Sync, kOsc2Skip, kDelayStereo};
static const uint32_t kCentred[4] = {kModAmount, kOsc2Semi, kTreble, kBass};

static const tSynthLibFrontItem kSystemItems[] = {   // notes §3
    {kTranspose,   "", "Transpose"},      {kTune,        "", "Fine Tune"},    {kBendRange, "", "Pitch Bend"},
    {kVibratoRate, "", "Vibrato Rate"},   {kVoices,      "", "Voices"},       {kHeadroom,  "", "Headroom"},
};
static const tSynthLibFrontMenu kMenus[] = {{"System", kSystemItems, COUNT(kSystemItems), 0, 0}};

#define X(x)         ((x) - LEFT_EDGE)
#define Y(y)         ((y) - TOP_EDGE)
#define R(x)         ((x) + 2270.0)     // the right half of the panel
#define PART(kind, id, x, y, w, h, text, ink, fill, does, a, b)    {eSynthLibFront ## kind, id, X(x), Y(y), w, h, text, NULL, ink, fill, eSynthLibFront ## does, a, b}
#define PLATE(x, y, x2, y2, c)          PART(Plate, 0, x, y, (x2) - (x), (y2) - (y), NULL, 0, c, Nothing, 0, 0)
#define ROUND(x, y, x2, y2, r, c)       PART(Round, 0, x, y, (x2) - (x), (y2) - (y), NULL, 0, c, Nothing, 0, r)
#define LINE(x, y, x2, y2, ink)         {eSynthLibFrontLine, 0, X(x), Y(y), X(x2), Y(y2), NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define TEXT_H       4.5
#define MID(y, h)    ((y) - ((h) * 0.6 / SCALE))
#define FIT(x, y, w, h, text, ink)      PART(Text, 0, x, MID(y, h), w, h, text, ink, 0, Nothing, 0, 0)
#define NAME(x, y, text)                FIT(x, y, 36, TEXT_H, text, WHITE)
#define DIM(x, y, text)                 FIT(x, y, 36, TEXT_H, text, FAINT)
#define FROM(x, y, text)                PART(TextLeft, 0, x, MID(y, TEXT_H), 0, TEXT_H, text, WHITE, 0, Nothing, 0, 0)
#define UPTO(x, y, text)                PART(TextRight, 0, x, MID(y, TEXT_H), 0, TEXT_H, text, WHITE, 0, Nothing, 0, 0)
#define LED(x, y, id, c)                PART(Led, id, x, y, 0, 0, NULL, 0, c, Product, 0, 0)
#define STEPLED(x, y, step, n)          LED(x, y, kLedStep + ((step) * 8) + (n), RED)
#define DEADLED(x, y)                   PART(Led, 0, x, y, 0, 0, NULL, 0, RED, Nothing, 0, 0)
#define PUSH(x, y, id)                  PART(Button, id, x, y, 0, 0, NULL, WHITE, 0, Product, 0, 0)
#define PALE(x, y, id)                  PART(Button, id, x, y, 0, 0, NULL, WHITE, LIGHT_KEY, Product, 0, 0)
#define STEP(x, y, step)                PUSH(x, y, kPressStep + (step))
#define FIG(x, y, text)                 FIT(x, y, 14, 3.9, text, WHITE)
#define POT(x, y, id)                   PART(Knob, id, x, y, 0, 0, NULL, WHITE, 0, Nothing, 1, 0)
#define SMOOTH(x, y, r)                 ROUND((x) - (r), (y) - (r), (x) + (r), (y) + (r), r, 0x74787C), ROUND((x) - (r) * 0.95, (y) - (r) * 0.97, (x) + (r) * 0.85, (y) + (r) * 0.83, (r) * 0.9, 0x868A8E)   // over the mark of an endless one
#define TENTHS(x, y) \
    FIG((x) - 49, (y) + 51, "0"), FIG((x) - 70, (y) + 23, "1"), FIG((x) - 70, (y) - 10, "2"), FIG((x) - 56, (y) - 40, "3"), FIG((x) - 31, (y) - 61, "4"), FIG(x, (y) - 68, "5"), \
    FIG((x) + 31, (y) - 61, "6"), FIG((x) + 56, (y) - 40, "7"), FIG((x) + 70, (y) - 10, "8"), FIG((x) + 67, (y) + 23, "9"), FIG((x) + 50, (y) + 51, "10")
#define KNOB(x, y, id)                  TENTHS(x, y), POT(x, y, id)
#define MORPHED(x, y, id, dx, text)     KNOB(x, y, id), LED((x) - (dx), (y) + 88, kLedMorphed + (id), GREEN), FROM((x) - (dx) + 20, (y) + 88, text)
#define ARROWS(x, y, block) \
    PLATE((x) - 32, (y) - 64, (x) + 32, (y) + 64, 0x050505), \
    PART(Arrow, kArrow + ((block) * 6) + 0, (x) - 14, (y) - 45, 4.6, 0, NULL, 0, RED, Product, 0, -1), PART(Arrow, kArrow + ((block) * 6) + 1, (x) - 14, y, 4.6, 0, NULL, 0, RED, Product, 0, -1), \
    PART(Arrow, kArrow + ((block) * 6) + 2, (x) - 14, (y) + 45, 4.6, 0, NULL, 0, RED, Product, 0, -1), PART(Arrow, kArrow + ((block) * 6) + 3, (x) + 14, (y) - 45, 4.6, 0, NULL, 0, RED, Product, 0, 1), \
    PART(Arrow, kArrow + ((block) * 6) + 4, (x) + 14, y, 4.6, 0, NULL, 0, RED, Product, 0, 1), PART(Arrow, kArrow + ((block) * 6) + 5, (x) + 14, (y) + 45, 4.6, 0, NULL, 0, RED, Product, 0, 1)
#define SIDES(x, y, l1, l2, l3, r1, r2, r3) \
    UPTO((x) - 38, (y) - 45, l1), UPTO((x) - 38, y, l2), UPTO((x) - 38, (y) + 45, l3), FROM((x) + 39, (y) - 45, r1), FROM((x) + 39, y, r2), FROM((x) + 39, (y) + 45, r3)
#define GLYPH(x, y, points)             PART(Stroke, 0, x, y, 7.6, 4.6, points, WHITE, 0, Nothing, 0, 0)
#define W_SQUARE     "0900505999"
#define W_FALL       "090099"
#define W_RISE       "099099"
#define W_ROOF       "095099"
#define W_STEPS      "0925203733535169679098"
#define W_SMOOTH     "09182030394861727989"
#define TITLE(x, y, w, text)            ROUND((x) - ((w) / 2.0), (y) - 15, (x) + ((w) / 2.0), (y) + 15, 14, BLACK), FIT(x, y, (w) * SCALE - 3, 5.0, text, WHITE)
#define FRAME(x, y, x2, y2)             ROUND(x, y, x2, y2, 14, GREY), ROUND((x) + 4, (y) + 4, (x2) - 4, (y2) - 4, 11, BLACK)

// notes §1: places read off the instrument's own drawing
static const tSynthLibFrontPart kParts[] = {
    PLATE(96, 362, 4298, 2107, BODY),            ROUND(129, 393, 4281, 1389, 80, BLACK),   PLATE(129, 600, 1296, 2090, BLACK),
    FIT(642, 379, 40, 4.1, "HEADPHONES", WHITE), FIT(825, 379, 30, 4.1, "LEFT OUT", WHITE), FIT(952, 379, 30, 4.1, "RIGHT OUT", WHITE), FIT(1308, 379, 20, 4.1, "USB", WHITE),
    FIT(1878, 379, 30, 4.1, "MIDI IN", WHITE),   FIT(2059, 379, 30, 4.1, "MIDI OUT", WHITE), FIT(2222, 379, 27, 4.1, "SUSTAIN PEDAL", WHITE), FIT(2369, 379, 27, 4.1, "CONTROL PEDAL", WHITE),

    // the left edge
    NAME(292, 463, "MASTER LEVEL"),              POT(290, 547, kKnobMaster),
    DEADLED(243, 678),                           FROM(263, 678, "MIDI"),                   DEADLED(243, 743),                   FROM(262, 743, "STORE"),
    PART(Button, kPressStore, 290, 811, 0, 0, NULL, WHITE, 0xD9502C, Product, 0, 0),       DIM(290, 866, "STORE AS"),
    NAME(290, 917, "PROGRAM"),                   PUSH(290, 971, kPressUp),                 DIM(290, 1023, "BANK+"),             PUSH(290, 1076, kPressDown),      DIM(290, 1128, "BANK-"),
    PART(Arrow, kLedAlways, 388, 971, 7.4, 0, NULL, 0, WHITE, Product, 0, -2),                     PART(Arrow, kLedAlways, 388, 1076, 7.4, 0, NULL, 0, WHITE, Product, 0, 2),
    PLATE(416, 956, 892, 1100, 0x1B1C1E),        PART(Display, 0, 429, 969, 450, 118, NULL, 0, 0, Nothing, 0, 0),
    PART(Knob, kKnobRotary, 290, 1281, 38, 0, NULL, WHITE, 0x74787C, Nothing, 1, 1), SMOOTH(290, 1281, 86),
    LED(502, 1217, kLedSlot, RED),            FROM(523, 1217, "SLOT A"),                PUSH(559, 1286, kPressSlotA),        DIM(559, 1338, "SYSTEM"),
    LED(691, 1217, kLedSlot + 1, RED),            FROM(712, 1217, "SLOT B"),                PUSH(749, 1286, kPressSlotB),        DIM(749, 1338, "MIDI"),
    NAME(915, 1168, "SHIFT"),                    PART(Button, kPressShift, 915, 1266, 13.4, 27, NULL, WHITE, LIGHT_KEY, Product, 0, 0),
    LINE(264, 1439, 312, 1439, WHITE),           LINE(264, 1439, 264, 1577, WHITE),        LINE(264, 1577, 300, 1577, WHITE),
    LED(337, 1439, kLedOctave, RED),             LED(381, 1439, kLedOctave + 1, RED),      LED(425, 1439, kLedOctave + 2, RED), LED(469, 1439, kLedOctave + 3, RED), LED(512, 1439, kLedOctave + 4, RED),
    FIT(425, 1472, 44, TEXT_H, "OCTAVE SHIFT", WHITE), PUSH(356, 1526, kPressOctaveDown),  PUSH(496, 1526, kPressOctaveUp),     DIM(354, 1579, "GLOBAL"),         DIM(496, 1579, "PANIC"),
    STEPLED(642, 1458, kSChord, 0),              FROM(663, 1458, "CHORD"),                 STEP(699, 1526, kSChord),            DIM(701, 1579, "SORT MODE"),
    PLATE(866, 1473, 1129, 1577, 0x1D1B1B),      PART(Wheel, 0, 998, 1525, 46, 18.6, NULL, 0, 0xD9A860, Nothing, 0, 2),
    ROUND(940, 1690, 1060, 2050, 16, 0x1D1B1B),  PART(Wheel, 1, 1000, 1870, 15, 66, NULL, 0, 0x55585C, Nothing, 0, 1),

    // mono, vibrato and the morphs
    ROUND(396, 417, 759, 700, 16, GREY),         TITLE(575, 414, 238, "MONO MODE"),        STEPLED(442, 506, kSMono, 1),        FROM(462, 506, "MONO"),           STEPLED(442, 549, kSMono, 0), FROM(462, 550, "LEGATO"),
    STEP(500, 618, kSMono),                      NAME(500, 672, "SOUND INIT"),             KNOB(666, 547, kKnobGlide),          NAME(664, 628, "GLIDE"),
    ROUND(774, 417, 986, 700, 16, GREY),         TITLE(879, 414, 164, "VIBRATO"),          STEPLED(881, 461, kSVibrato, 2),     STEPLED(881, 505, kSVibrato, 1),  STEPLED(881, 549, kSVibrato, 0),
    UPTO(860, 461, "DLY3"),                      UPTO(860, 505, "DLY2"),                   UPTO(860, 549, "DLY1"),              FROM(918, 485, "WHL"),            FROM(918, 529, "A.T."),
    LINE(898, 463, 907, 466, WHITE),             LINE(907, 466, 907, 503, WHITE),          LINE(907, 507, 907, 546, WHITE),     LINE(898, 549, 907, 546, WHITE),  LINE(898, 505, 907, 505, WHITE),
    STEP(881, 618, kSVibrato),                   NAME(881, 672, "SAMP INIT"),
    ROUND(396, 715, 986, 880, 16, GREY),         TITLE(693, 708, 244, "MORPH PROG"),
    LED(442, 743, kLedMorph, GREEN),           FROM(462, 743, "VELOCITY"),               PUSH(500, 812, kPressMorph),         LED(633, 743, kLedMorph + 1, GREEN), FROM(653, 743, "WHEEL/PED"), PUSH(691, 812, kPressMorph + 1),
    LED(824, 743, kLedMorph + 2, GREEN),       FROM(844, 743, "KEYBOARD"),               PUSH(882, 812, kPressMorph + 2),     LINE(430, 864, 595, 864, WHITE),  NAME(691, 864, "MORPH CLEAR"), LINE(786, 864, 951, 864, WHITE),

    // the LFOs and the mod envelope
#define LFO_LIGHTS(y, step, shape) \
    GLYPH(1262, y, W_SQUARE), GLYPH(1262, (y) + 44, shape), GLYPH(1262, (y) + 88, W_ROOF), STEPLED(1304, y, step, 2), STEPLED(1304, (y) + 44, step, 1), STEPLED(1304, (y) + 88, step, 0), \
    LINE(1319, (y) + 2, 1327, (y) + 6, WHITE), LINE(1327, (y) + 6, 1327, (y) + 40, WHITE), LINE(1319, (y) + 44, 1327, (y) + 44, WHITE), LINE(1327, (y) + 48, 1327, (y) + 82, WHITE), \
    LINE(1319, (y) + 87, 1327, (y) + 82, WHITE), GLYPH(1358, (y) + 25, W_STEPS), GLYPH(1358, (y) + 69, W_SMOOTH), STEP(1304, (y) + 157, step)
    ROUND(1001, 417, 1817, 700, 16, GREY),       TITLE(1096, 414, 114, "LFO 1"),           MORPHED(1093, 547, kLfo1Rate, 57, "RATE"), LED(1181, 479, kLedLfo, RED),
    LFO_LIGHTS(462, kSLfo1, W_RISE),             ARROWS(1518, 504, kBlockLfo1),            SIDES(1518, 504, "OSCMOD", "PAN", "FILTER", "SHAPE1", "SHAPE2", "OSC2"), PUSH(1519, 618, kPressBlock + kBlockLfo1),
    LED(1462, 681, kLedShifted, RED),            FROM(1485, 683, "POLY"),                  MORPHED(1720, 547, kLfo1Amount, 57, "AMOUNT"),
    ROUND(1001, 715, 1817, 1012, 16, GREY),      TITLE(1096, 708, 114, "LFO 2"),           MORPHED(1093, 866, kLfo2Rate, 57, "RATE"), LED(1181, 798, kLedLfo + 1, RED),
    LFO_LIGHTS(765, kSLfo2, W_FALL),             ARROWS(1518, 807, kBlockLfo2),            SIDES(1518, 807, "OSCMOD", "RES", "FILTER", "SHAPE1", "OSC1", "OSC2"),    PUSH(1518, 920, kPressBlock + kBlockLfo2),
    LED(1247, 989, kLedShifted + 1, RED),        FROM(1267, 989, "SINGLE"),                MORPHED(1720, 866, kLfo2Amount, 57, "AMOUNT"),
    ROUND(1001, 1028, 1817, 1316, 16, GREY),     TITLE(1129, 1021, 180, "MOD ENV"),        MORPHED(1093, 1185, kModAttack, 57, "ATTACK"), LED(1181, 1118, kLedLfo + 2, RED),
    MORPHED(1326, 1185, kModDecay, 57, "DEC/REL"), ARROWS(1518, 1099, kBlockMod),          SIDES(1518, 1099, "OSCMOD", "OSCMIX", "FILTER", "SHAPE2", "OSC1", "OSC2"), PUSH(1519, 1214, kPressBlock + kBlockMod),
    LED(1462, 1282, kLedShifted + 2, RED),       FROM(1482, 1282, "AR"),                   GLYPH(1534, 1282, "09307099"),
    FIG(1720, 1116, "0"), FIG(1650, 1165, "-5"), FIG(1785, 1165, "5"), FIG(1658, 1236, "-10"), FIG(1773, 1236, "10"), POT(1720, 1185, kModAmount),
    LINE(1720, 1102, 1720, 1059, WHITE),         LINE(1720, 1059, 1778, 1059, WHITE),      LED(1792, 1059, kLedCentre, RED),    LED(1663, 1273, kLedMorphed + kModAmount, GREEN), FROM(1683, 1273, "AMOUNT"),

    // the oscillators
    ROUND(1832, 417, 2602, 1316, 16, GREY),      PLATE(2221, 417, 2226, 835, BLACK),       PLATE(2068, 830, 2226, 835, BLACK),  PLATE(2068, 830, 2073, 1316, BLACK),
    PLATE(1832, 990, 2070, 995, BLACK),          PLATE(2070, 1075, 2384, 1080, BLACK),     PLATE(2379, 1075, 2384, 1316, BLACK),
    TITLE(2031, 414, 122, "OSC 1"),              ARROWS(1933, 504, kBlockOsc1),            GLYPH(1872, 461, W_SQUARE),          GLYPH(1872, 504, W_FALL),         GLYPH(1872, 549, W_ROOF),
    FROM(1973, 459, "WAVE"),                     FROM(1973, 504, "FM"),                    FROM(1973, 549, "MISC"),             PUSH(1933, 618, kPressBlock + kBlockOsc1),
    LED(1876, 685, kLedShifted + 3, RED),        FROM(1896, 685, "SYNC MODE"),             PART(Digits, kDigits1, 2040, 447, 150, 112, NULL, 0xFF7A50, 0x2E080A, Nothing, 2, 0),
    PART(Knob, kKnobDial1, 2119, 718, 26, 0, NULL, WHITE, 0x74787C, Nothing, 1, 1), SMOOTH(2119, 718, 59),        MORPHED(1950, 866, kOsc1Shape, 57, "SHAPE1"),
    TITLE(1951, 993, 182, "OSC MOD"),            MORPHED(1950, 1093, kOscModAmount, 57, "AMOUNT"), STEPLED(1863, 1236, kSOscMod, 1), FROM(1882, 1236, "PM"),       STEPLED(1863, 1279, kSOscMod, 0), FROM(1882, 1279, "FM"),
    STEP(1990, 1257, kSOscMod),
    TITLE(R(141), 414, 126, "OSC 2"),            ARROWS(R(51), 504, kBlockOsc2),           GLYPH(2261, 461, W_SQUARE),          GLYPH(2261, 504, W_FALL),         GLYPH(2261, 549, W_ROOF),
    FROM(R(91), 459, "SAMP"),                    FROM(R(91), 504, "FM"),                   FROM(R(91), 549, "SWAV"),            PUSH(R(49), 618, kPressBlock + kBlockOsc2),
    LED(2262, 685, kLedShifted + 4, RED),        FROM(2283, 674, "SKIP SAMP"),             FROM(2283, 699, "ATTACK"),           PART(Digits, kDigits2, R(160), 449, 145, 108, NULL, 0xFF7A50, 0x2E080A, Nothing, 2, 0),
    PART(Knob, kKnobDial2, R(227), 718, 26, 0, NULL, WHITE, 0x74787C, Nothing, 1, 1), SMOOTH(R(227), 718, 59),      MORPHED(2239, 940, kOsc2Shape, 57, "SHAPE2/DEC"),
    FIG(R(227), 873, "0"), FIG(R(152), 922, "-12"), FIG(R(295), 922, "12"), FIG(R(164), 993, "-24"), FIG(R(281), 993, "24"), POT(R(227), 940, kOsc2Semi),
    LINE(R(227), 855, R(227), 833, WHITE),       LINE(R(227), 833, R(158), 833, WHITE),    LED(R(143), 855, kLedCentre + 1, RED), LED(R(170), 1028, kLedMorphed + kOsc2Semi, GREEN), FROM(R(190), 1028, "SEMI TONES"),
    TITLE(2227, 1077, 164, "OSC MIX"),           POT(2239, 1185, kOscMix),                 FIG(2164, 1235, "OSC1"),             FIG(2309, 1235, "OSC2"),          LED(2182, 1273, kLedMorphed + kOscMix, GREEN), FROM(2218, 1273, "MIX"),
    FIG(R(227), 1117, "0"), FIG(R(174), 1236, "-"), FIG(R(275), 1236, "+"), POT(R(227), 1185, kOsc2Fine), LED(R(170), 1273, kLedMorphed + kOsc2Fine, GREEN), FROM(R(189), 1273, "FINE TUNE"),

    // the envelopes and the filter
    ROUND(R(348), 417, R(1259), 673, 16, GREY),  TITLE(R(803), 414, 178, "AMP ENV"),
    MORPHED(R(458), 547, kAmpAttack, 57, "ATTACK"), MORPHED(R(690), 547, kAmpDecay, 57, "DECAY"), MORPHED(R(922), 547, kAmpSustain, 57, "SUSTAIN"), MORPHED(R(1153), 547, kAmpRelease, 57, "RELEASE"),
    ROUND(R(348), 688, R(1259), 1316, 16, GREY), TITLE(R(802), 681, 134, "FILTER"),
    MORPHED(R(458), 792, kFiltAttack, 57, "ATTACK"), MORPHED(R(690), 792, kFiltDecay, 57, "DECAY"), MORPHED(R(922), 792, kFiltSustain, 57, "SUSTAIN"), MORPHED(R(1153), 792, kFiltRelease, 57, "RELEASE"),
    NAME(R(536), 923, "KB TRACK"),               STEPLED(R(410), 962, kSTrack, 1),         FROM(R(428), 962, "2/3"),            STEPLED(R(410), 1006, kSTrack, 0), FROM(R(428), 1006, "1/3"),
    LINE(R(395), 965, R(384), 968, WHITE),       LINE(R(384), 968, R(384), 1000, WHITE),   LINE(R(384), 1000, R(395), 1004, WHITE), FIG(R(371), 984, "1"),        STEP(R(537), 984, kSTrack),
    NAME(R(844), 923, "SLOPE"),                  NAME(R(746), 965, "12dB"),                STEPLED(R(749), 993, kSSlope, 0),    STEP(R(845), 984, kSSlope),
    NAME(R(1153), 923, "VELOCITY"),              NAME(R(1057), 965, "ON"),                 STEPLED(R(1057), 993, kSVelocity, 0), STEP(R(1153), 984, kSVelocity),
    MORPHED(R(458), 1185, kFreq, 57, "FREQ"),    MORPHED(R(690), 1185, kRes, 57, "RES/VOCAL"), FIT(R(922), 1060, 30, 5.0, "TYPE", WHITE), ARROWS(R(922), 1144, kBlockFilter),
    SIDES(R(922), 1144, "BP", "HP", "LP", "COMB", "MULTI", "VOCAL"), PUSH(R(922), 1258, kPressBlock + kBlockFilter), MORPHED(R(1153), 1185, kEnvAmount, 57, "ENV AMT"),

    // the output and the effects
    ROUND(R(1274), 417, R(1489), 673, 16, GREY), TITLE(R(1383), 414, 162, "OUTPUT"),       MORPHED(R(1385), 547, kLevel, 57, "LEVEL"),
    ROUND(R(1274), 688, R(1489), 1143, 16, GREY), TITLE(R(1382), 681, 72, "EQ"),
#define GAIN(x, y, id, name, led) \
    FIG(x, (y) - 68, "0"), FIG((x) - 53, (y) - 48, "-5"), FIG((x) + 48, (y) - 48, "5"), FIG((x) - 76, y, "-10"), FIG((x) + 72, y, "10"), FIG((x) - 72, (y) + 52, "-15dB"), FIG((x) + 64, (y) + 52, "15dB"), \
    POT(x, y, id), NAME(x, (y) + 88, name), LINE(x, (y) - 82, x, (y) - 90, WHITE), LINE(x, (y) - 90, (x) - 68, (y) - 90, WHITE), LED((x) - 83, (y) - 77, led, RED)
    GAIN(R(1385), 792, kKnobTreble, "TREBLE", kLedCentre + 2),                             GAIN(R(1385), 1023, kKnobBass, "BASS", kLedCentre + 3),
    ROUND(R(1274), 1158, R(1489), 1315, 16, GREY), TITLE(R(1382), 1151, 160, "CHORUS"),    STEPLED(R(1328), 1190, kSChorus, 0), FROM(R(1346), 1190, "1"),         STEPLED(R(1411), 1190, kSChorus, 1), FROM(R(1430), 1190, "2"),
    PALE(R(1385), 1258, kPressStep + kSChorus),
    FRAME(R(1502), 417, R(1722), 1316),          TITLE(R(1614), 414, 134, "DELAY"),        KNOB(R(1616), 547, kKnobTempo),      NAME(R(1616), 636, "TEMPO"),      LED(R(1529), 480, kLedLfo + 3, RED),
    NAME(R(1633), 680, "FEEDBACK"),              STEP(R(1635), 740, kSFeedback),           STEPLED(R(1525), 719, kSFeedback, 1), FROM(R(1543), 719, "2"),         STEPLED(R(1525), 763, kSFeedback, 0), FROM(R(1544), 763, "1"),
    LED(R(1578), 808, kLedShifted + 5, RED),     FROM(R(1598), 808, "STEREO"),             KNOB(R(1616), 960, kKnobDelay),      LED(R(1559), 1048, kLedMorphed + kMorphed, GREEN), FROM(R(1577), 1048, "AMOUNT"),
    NAME(R(1618), 1088, "TAP TEMPO"),            PUSH(R(1616), 1144, kPressTap),           NAME(R(1533), 1240, "ON"),           STEPLED(R(1533), 1267, kSDelay, 0), PALE(R(1629), 1258, kPressStep + kSDelay),
    FRAME(R(1734), 417, R(1957), 770),           TITLE(R(1845), 414, 192, "TUBE AMP"),     KNOB(R(1848), 547, kKnobDrive),      NAME(R(1848), 636, "DRIVE"),      NAME(R(1758), 678, "ON"), STEPLED(R(1756), 705, kSAmp, 0),
    PALE(R(1852), 696, kPressStep + kSAmp),
    FRAME(R(1734), 781, R(1960), 1316),          TITLE(R(1845), 775, 146, "REVERB"),       KNOB(R(1848), 882, kKnobReverb),     NAME(R(1798), 952, "DRY"),        NAME(R(1897), 952, "WET"),
    UPTO(R(1826), 990, "HALL"),                  UPTO(R(1826), 1033, "STAGE"),             UPTO(R(1826), 1077, "ROOM"),         STEPLED(R(1848), 989, kSReverbType, 2), STEPLED(R(1848), 1032, kSReverbType, 1), STEPLED(R(1848), 1076, kSReverbType, 0),
    LINE(R(1863), 990, R(1872), 993, WHITE),     LINE(R(1872), 993, R(1872), 1028, WHITE), LINE(R(1863), 1032, R(1872), 1032, WHITE), LINE(R(1872), 1037, R(1872), 1072, WHITE), LINE(R(1863), 1076, R(1872), 1072, WHITE),
    PART(TextLeft, 0, R(1883), MID(1000, 3.9), 0, 3.9, "HALL", WHITE, 0, Nothing, 0, 0),   PART(TextLeft, 0, R(1883), MID(1020, 3.9), 0, 3.9, "SOFT", WHITE, 0, Nothing, 0, 0),
    PART(TextLeft, 0, R(1883), MID(1047, 3.9), 0, 3.9, "STAGE", WHITE, 0, Nothing, 0, 0),  PART(TextLeft, 0, R(1883), MID(1067, 3.9), 0, 3.9, "SOFT", WHITE, 0, Nothing, 0, 0),
    STEP(R(1848), 1144, kSReverbType),           NAME(R(1758), 1240, "ON"),                STEPLED(R(1756), 1267, kSReverb, 0), PALE(R(1852), 1258, kPressStep + kSReverb),

    FIT(3380, 1358, 120, 8.0, "WavAlike", WHITE),
    PART(Keys, 0, 1376, 1467, 2880, 640, NULL, 0, 0, Nothing, LOWEST_KEY, WHITE_KEYS),
};
/* *INDENT-ON* */

static const tWaFrontHost * gHost;
static bool                 gShift;
static int                  gMorph = -1;    // the group its knobs set now
static double               gTapped;

void wa_front_panel_init(const tWaFrontHost * host) {
    gHost = host;
}

static uint32_t base(void * user) {
    return (uint32_t)gHost->focus(user) * kSlotStride;
}

static uint32_t here(void * user, uint32_t id) {   // a parameter of the slot in focus, or one of both slots'
    return (id < kSlotStride) ? (base(user) + id) : id;
}

static bool blink(double hz) {
    double at = synthlib_front_panel_time() * hz;

    return (at - floor(at)) < 0.5;
}

static void step_on(void * user, const double * values, uint32_t id) {
    synthlib_front_panel_set_step(user, id, (wa_step(values, id) + 1) % (gWaParams[id].stepCount + 1));
}

// ---- The knobs - notes §2 --------------------------------------------------------------------------------------

static uint32_t dial_param(void * user, uint32_t id, const double * values) {   // what an oscillator's own dial chooses from
    static const uint32_t kOf[2][3] = {{kOsc1Table, kOsc1Fm, kOsc1Misc}, {kOsc2Inst, kOsc2Fm, kOsc2Swave}};
    int                   osc       = (id == kKnobDial2) ? 1 : 0;
    int                   wave      = wa_step(values, here(user, osc ? kOsc2Wave : kOsc1Wave));

    return (wave >= 3) ? here(user, kOf[osc][wave - 3]) : NONE;
}

static uint32_t knob_of(void * user, uint32_t id, const double * values) {   // one knob, two settings: a sample has no shape
    return ((id == kOsc2Shape) && ((wa_step(values, here(user, kOsc2Wave)) % 2) == 1) && (wa_step(values, here(user, kOsc2Wave)) >= 3)) ? kOsc2Decay : id;
}

static uint32_t delay_morph(int group) {                                    // the wheel alone moves the delay's amount
    return (group == 1) ? kDelayMorph : NONE;
}

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;

    switch (id) {
        case kKnobGlide:    return here(user, kGlide);

        case kKnobTreble:   return here(user, kTreble);

        case kKnobBass:     return here(user, kBass);

        case kKnobTempo:    return kDelayTempo;

        case kKnobDelay:    return (gMorph >= 0) ? delay_morph(gMorph) : kDelayAmount;

        case kKnobDrive:    return kDrive;

        case kKnobReverb:   return kReverbMix;

        case kKnobMaster:   return kVolume;

        case kKnobRotary:   return synthlib_front_panel_menu_open() ? synthlib_front_panel_current() : OWN;

        case kKnobDial1:
        case kKnobDial2:    return dial_param(user, id, values);

        default:            return base(user) + ((gMorph >= 0) ? (kMorphFirst + ((uint32_t)gMorph * kMorphed)) : 0) + knob_of(user, id, values);
    }
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {   // the rotary, through the programs
    int last = gHost->slots(user), now = gHost->slot(user);

    (void)id;
    (void)values;
    out->steps = (last > 1) ? (last - 1) : 1;
    out->at    = (double)((now > 0) ? (now - 1) : 0) / out->steps;
    out->reset = out->at;
    snprintf(out->name, sizeof(out->name), "Program");
    gHost->name(user, out->text, sizeof(out->text));
}

static void turn(void * user, uint32_t id, double at) {
    int to = (int)lround(at * (gHost->slots(user) - 1)) + 1;

    (void)id;

    if (to != gHost->slot(user)) {
        gHost->load(user, to);
    }
}

// ---- The buttons - notes §2 ------------------------------------------------------------------------------------

static void press_slot(void * user, int slot, const double * values) {
    uint32_t it = ((uint32_t)slot * kSlotStride) + kSlotOn, other = ((uint32_t)(1 - slot) * kSlotStride) + kSlotOn;

    if (gShift) {   // SYSTEM; the MIDI menu has nothing of a plug-in's
        if (slot == 0) {
            synthlib_front_panel_toggle_menu(0);
        }
    } else if (gHost->focus(user) != slot) {
        gHost->setFocus(user, slot);

        if (wa_step(values, it) == 0) {   // alone; pressed again, the other joins it
            synthlib_front_panel_edit(user, it, 1.0);
            synthlib_front_panel_edit(user, other, 0.0);
        }
    } else {
        synthlib_front_panel_edit(user, it, 1.0);
        synthlib_front_panel_edit(user, other, (wa_step(values, other) == 0) ? 1.0 : 0.0);
    }
}

static void press_morph(void * user, int group) {
    if (gShift) {
        for (uint32_t k = 0; k < kMorphed; k++) {
            synthlib_front_panel_edit(user, base(user) + kMorphFirst + ((uint32_t)group * kMorphed) + k, 0.5);
        }

        if (delay_morph(group) != NONE) {
            synthlib_front_panel_edit(user, delay_morph(group), 0.5);
        }
    } else {
        gMorph = (gMorph == group) ? -1 : group;
    }
}

static void press_step(void * user, int step, const double * values) {
    if ((kSteps[step].param == kChord) && (wa_step(values, kChord) == 0)) {
        gHost->takeChord(user);
    }

    if (gShift && ((step == kSMono) || (step == kSVibrato))) {
        gHost->init(user, gHost->focus(user));
    } else if (gShift && (kSteps[step].shifted != NONE)) {
        step_on(user, values, here(user, kSteps[step].shifted));
    } else {
        step_on(user, values, here(user, kSteps[step].param));
    }
}

static void tap(void * user) {   // notes §2: the time between two presses, on the knob's own scale
    double now = synthlib_front_panel_time(), gap = now - gTapped;

    gTapped = now;

    if ((gap >= 0.064) && (gap <= TAP_LONGEST)) {
        synthlib_front_panel_set_step(user, kDelayTempo, (int)lround(65535.0 * wa_delay_tempo(gap)));
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;

    if (id == kPressShift) {
        gShift = !gShift;
        return;
    }

    if (id < kPressMorph) {
        uint32_t shifted = kBlockShift[id];

        step_on(user, values, here(user, (gShift && (shifted != NONE)) ? shifted : kBlockOf[id]));
    } else if (id < kPressStep) {
        press_morph(user, (int)(id - kPressMorph));
    } else if (id < kPressSlotA) {
        press_step(user, (int)(id - kPressStep), values);
    } else if (id <= kPressSlotB) {
        press_slot(user, (int)(id - kPressSlotA), values);
    } else if (id == kPressStore) {
        gHost->store(user);
    } else if ((id == kPressUp) || (id == kPressDown)) {
        int by = (id == kPressUp) ? 1 : -1;

        if (synthlib_front_panel_menu_open()) {
            synthlib_front_panel_page(by);
            return;
        }

        if (gShift) {
            gHost->nextBank(user, by);
            gShift = false;
            return;
        }
        int to = gHost->slot(user) + by;

        gHost->load(user, (to < 1) ? 1 : ((to > gHost->slots(user)) ? gHost->slots(user) : to));
    } else if (gShift && (id == kPressOctaveUp)) {
        gHost->panic(user);
    } else if ((id == kPressOctaveDown) || (id == kPressOctaveUp)) {
        synthlib_front_panel_set_step(user, here(user, kOctave), wa_step(values, here(user, kOctave)) + ((id == kPressOctaveUp) ? 1 : -1));
    } else if (id == kPressTap) {
        tap(user);
    }
    gShift = false;   // as if it had been held for the one press
}

// ---- The lights ------------------------------------------------------------------------------------------------

static int block_place(int block, int step) {   // which of the six arrows, down the left and then the right; 6 the last two
    static const int8_t kLeftUp[7] = {2, 1, 0, 3, 4, 5, 6};

    return ((block == kBlockOsc1) || (block == kBlockOsc2)) ? step : kLeftUp[step];
}

static bool morph_used(const double * values, uint32_t slot, int group) {
    for (uint32_t k = 0; k < kMorphed; k++) {
        if (fabs(values[slot + kMorphFirst + ((uint32_t)group * kMorphed) + k] - 0.5) > 0.001) {
            return true;
        }
    }

    return (delay_morph(group) != NONE) && (fabs(values[delay_morph(group)] - 0.5) > 0.001);
}

static bool knob_morphed(const double * values, uint32_t slot, uint32_t id) {
    for (int g = 0; g < WA_MORPHS; g++) {
        uint32_t at = (id == kMorphed) ? delay_morph(g) : (slot + kMorphFirst + ((uint32_t)g * kMorphed) + id);

        if ((at != NONE) && ((gMorph < 0) || (gMorph == g)) && (fabs(values[at] - 0.5) > 0.001)) {
            return true;
        }
    }

    return false;
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    uint32_t slot = base(user);

    (void)group;

    if (id >= kArrow) {
        int block = (int)(id - kArrow) / 6, at = (int)(id - kArrow) % 6;
        int place = block_place(block, wa_step(values, slot + kBlockOf[block]));

        if (place == 6) {   // two at once: shapes 1 and 2, or oscillators 1 and 2
            return (block == kBlockLfo1) ? ((at == 3) || (at == 4)) : (at >= 4);
        }
        return place == at;
    }

    if (id >= kLedCentre) {
        uint32_t p = slot + kCentred[id - kLedCentre];

        return wa_step(values, p) + (int)gWaParams[p].plainMin == 0;
    }

    if (id >= kLedLfo) {
        if (id < kLedLfo + 2) {
            return gHost->lfo(user, gHost->focus(user), (int)(id - kLedLfo)) > 0.0f;
        }
        return (id == kLedLfo + 3) && blink(1.0 / wa_delay_time(wa_step(values, kDelayTempo) / 65536.0));
    }

    if (id >= kLedOctave) {
        return wa_step(values, slot + kOctave) == (int)(id - kLedOctave);
    }

    if (id >= kLedShifted) {
        return values[here(user, kShiftLit[id - kLedShifted])] >= 0.5;
    }

    if (id >= kLedStep) {
        int step = (int)(id - kLedStep) / 8;

        return ((kSteps[step].lights[(id - kLedStep) % 8] >> wa_step(values, here(user, kSteps[step].param))) & 1) != 0;
    }

    if (id >= kLedMorphed) {
        return knob_morphed(values, slot, knob_of(user, id - kLedMorphed, values));
    }

    if (id == kLedAlways) {
        return true;
    }

    if (id >= kLedSlot) {
        int  s    = (int)(id - kLedSlot);
        bool both = (wa_step(values, kSlotOn) != 0) && (wa_step(values, kSlotStride + kSlotOn) != 0);

        return (wa_step(values, ((uint32_t)s * kSlotStride) + kSlotOn) != 0) && (!both || (gHost->focus(user) != s) || blink(BLINK_HZ));
    }

    if (id >= kLedMorph) {
        int g = (int)(id - kLedMorph);

        return (g == gMorph) ? blink(BLINK_HZ) : morph_used(values, slot, g);
    }
    return (id == kPressShift) && gShift;
}

// ---- The displays ----------------------------------------------------------------------------------------------

static void rest(void * user, char * upper, char * lower, size_t len) {
    int slot = gHost->slot(user);

    gHost->name(user, upper, len);

    if (gMorph >= 0) {
        static const char *const kOf[WA_MORPHS] = {"Velocity", "Wheel/Ped", "Keyboard"};

        snprintf(lower, len, "Morph %s", kOf[gMorph]);
    } else if (slot > 0) {
        snprintf(lower, len, "%d:%02d", gHost->bank(user) + 1, slot);
    }
}

static void digits(void * user, uint32_t id, const double * values, char * out, size_t len) {
    static const char *const kMiscs[] = {"n1", "n2", "n3", "S0", "SA", "SS", "PF"};
    uint32_t                 param    = dial_param(user, (id == kDigits2) ? kKnobDial2 : kKnobDial1, values);

    if (param == NONE) {
        out[0] = '\0';
        return;
    }
    int                      step     = wa_step(values, param);

    if ((param % kSlotStride) == kOsc1Misc) {
        snprintf(out, len, "%s", kMiscs[step]);
    } else if (((param % kSlotStride) == kOsc1Fm) || ((param % kSlotStride) == kOsc2Fm)) {   // the ratio, and a point for feedback
        const char * name     = wa_names(param)[step];
        bool         feedback = strstr(name, "+FB") != NULL;

        if (step == 0) {
            snprintf(out, len, "Cr");
        } else if (step < 19) {
            snprintf(out, len, " %c%s", name[5], feedback ? "." : "");
        } else {
            bool last = feedback && (step >= 32);   // the last five by their first number alone

            snprintf(out, len, feedback ? "%c.%c" : "%c%c", name[5], last ? 'F' : name[7]);
        }
    } else {
        snprintf(out, len, "%2d", step + 1);
    }
}

// ---- The stick, the wheel and the keys -------------------------------------------------------------------------

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {
    if (id == 0) {
        synthlib_front_panel_edit(user, kBend, (phase == eSynthLibFrontUp) ? gWaParams[kBend].defaultNormalized : x);
    } else {
        synthlib_front_panel_edit(user, kWheel, y);
    }
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;

    if (id == 0) {
        *x = values[kBend];
    } else {
        *y = values[kWheel];
    }
    return true;
}

static void key(void * user, int note, double velocity) {
    gHost->key(user, note, velocity);
}

// ---- Tooltips -----------------------------------------------------------------------------------------------
// The buttons and the big dial, whose names are printed beside them rather than being their own

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kPressBlock + kBlockLfo1, kPressBlock + kBlockLfo1, "LFO 1 Destination\nSteps through what the LFO moves. With Shift: one LFO for each note, or one for all."},
    {eSynthLibFrontButton, kPressBlock + kBlockLfo2, kPressBlock + kBlockLfo2, "LFO 2 Destination\nSteps through what the LFO moves."},
    {eSynthLibFrontButton, kPressBlock + kBlockMod, kPressBlock + kBlockMod, "Mod Envelope Destination\nSteps through what the envelope moves. With Shift: holds its peak while the key is down."},
    {eSynthLibFrontButton, kPressBlock + kBlockOsc1, kPressBlock + kBlockOsc1, "Oscillator 1 Waveform\nSteps through its waveforms: its basic tone before the filter. With Shift: Sync."},
    {eSynthLibFrontButton, kPressBlock + kBlockOsc2, kPressBlock + kBlockOsc2, "Oscillator 2 Waveform\nSteps through its waveforms and samples. With Shift: skips a sample's attack."},
    {eSynthLibFrontButton, kPressBlock + kBlockFilter, kPressBlock + kBlockFilter, "Filter Type\nSteps through what the filter does: low-pass, high-pass, band-pass, comb, several peaks or vowels."},
    {eSynthLibFrontButton, kPressMorph, kPressMorph, "Morph: Velocity\nWhile lit, the knobs set how far playing harder moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressMorph + 1, kPressMorph + 1, "Morph: Wheel\nWhile lit, the knobs set how far the wheel moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressMorph + 2, kPressMorph + 2, "Morph: Keyboard\nWhile lit, the knobs set how far playing higher moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressStep + kSMono, kPressStep + kSMono, "Mono / Legato\nPlays chords, or one note at a time. With Legato, joined notes do not start the envelopes again."},
    {eSynthLibFrontButton, kPressStep + kSVibrato, kPressStep + kSVibrato, "Vibrato\nSteps through what brings the vibrato in: a wait, finger pressure or the wheel."},
    {eSynthLibFrontButton, kPressStep + kSLfo1, kPressStep + kSLfo1, "LFO 1 Waveform\nSteps through the path the LFO takes."},
    {eSynthLibFrontButton, kPressStep + kSLfo2, kPressStep + kSLfo2, "LFO 2 Waveform\nSteps through the path the LFO takes. With Shift: a single cycle for each note."},
    {eSynthLibFrontButton, kPressStep + kSOscMod, kPressStep + kSOscMod, "Oscillator Modulation\nSteps through how oscillator 2 bends oscillator 1: not at all, FM or PM."},
    {eSynthLibFrontButton, kPressStep + kSTrack, kPressStep + kSTrack, "Keyboard Track\nSteps through how far the filter follows the keyboard, so high notes stay as bright as low ones."},
    {eSynthLibFrontButton, kPressStep + kSSlope, kPressStep + kSSlope, "Filter Slope\nHow steeply the filter cuts: 24 dB is rounder and darker, 12 dB more open."},
    {eSynthLibFrontButton, kPressStep + kSVelocity, kPressStep + kSVelocity, "Filter Velocity\nOn makes harder playing open the filter further."},
    {eSynthLibFrontButton, kPressStep + kSChorus, kPressStep + kSChorus, "Chorus\nSteps through off and three strengths of chorus for this slot."},
    {eSynthLibFrontButton, kPressStep + kSFeedback, kPressStep + kSFeedback, "Delay Feedback\nSteps through how many repeats there are. With Shift: the repeats go from side to side."},
    {eSynthLibFrontButton, kPressStep + kSDelay, kPressStep + kSDelay, "Delay On\nSwitches the delay in or out."},
    {eSynthLibFrontButton, kPressStep + kSAmp, kPressStep + kSAmp, "Tube Amp On\nSwitches the amplifier's drive in or out."},
    {eSynthLibFrontButton, kPressStep + kSReverbType, kPressStep + kSReverbType, "Reverb Type\nSteps through the kinds of space."},
    {eSynthLibFrontButton, kPressStep + kSReverb, kPressStep + kSReverb, "Reverb On\nSwitches the reverb in or out."},
    {eSynthLibFrontButton, kPressStep + kSChord, kPressStep + kSChord, "Chord\nRemembers the chord held as it is switched on, and plays it from every key."},
    {eSynthLibFrontButton, kPressSlotA, kPressSlotA, "Slot A\nShows slot A on the panel. Again adds slot B to it, or takes it away. With Shift: the system settings."},
    {eSynthLibFrontButton, kPressSlotB, kPressSlotB, "Slot B\nShows slot B on the panel. Again adds slot A to it, or takes it away."},
    {eSynthLibFrontButton, kPressShift, kPressShift, "Shift\nGives the next button its second job, printed beside it."},
    {eSynthLibFrontButton, kPressStore, kPressStore, "Store\nStores this sound among your programs."},
    {eSynthLibFrontButton, kPressUp, kPressUp, "Program Up\nGoes on to the next program, or to the next page of a menu. With Shift: the next bank."},
    {eSynthLibFrontButton, kPressDown, kPressDown, "Program Down\nGoes back to the last program, or to the last page of a menu. With Shift: the bank before."},
    {eSynthLibFrontButton, kPressOctaveDown, kPressOctaveDown, "Octave Down\nMoves this slot down an octave."},
    {eSynthLibFrontButton, kPressOctaveUp, kPressOctaveUp, "Octave Up\nMoves this slot up an octave. With Shift: silences everything."},
    {eSynthLibFrontButton, kPressTap, kPressTap, "Tap Tempo\nSets the delay to the time between two presses."},
    {eSynthLibFrontKnob, kKnobRotary, kKnobRotary, "Dial\nGoes through the programs, or turns the setting a menu shows. With Shift: a bank at a time."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gWaFrontPanel = {
    .x                = PANEL_X,
    .y                = PANEL_Y,
    .scaleX           = SCALE,
    .scaleY           = SCALE,
    .parts            = kParts,
    .count            = COUNT(kParts),
    .menus            = kMenus,
    .fillTop          =                   84.0,
    .fillBottom       =                  458.0,
    .knobSize         =                   22.0,
    .buttonW          =                   29.0,
    .buttonH          =                   14.6,
    .ledSize          =                    4.6,
    .textH            = TEXT_H,
    .textMinH         =                    2.6,
    .slotButtons      = true,
    .knobStyle        = eSynthLibFrontKnobsCap,
    .knobFigures      = true,      // which each knob here draws for itself
    .knobColour       =               0x232326,
    .buttonColour     =               0x55585C,
    .litColour        = RED,
    .dimInk           = FAINT,
    .shiftInk         = FAINT,
    .displayColour    =               0x35B4EE,
    .displayInk       =               0x0A1A26,
    .displayValues    =                      1,
    .displayTwoLines  = true,
    .displayTitleOnly = true,
    .displayPad       =                    4.0,
    .shiftGroup       =                     -1,
    .knob             = knob,
    .press            = press,
    .lit              = lit,
    .rest             = rest,
    .own              = own,
    .turn             = turn,
    .move             = move,
    .spot             = spot,
    .key              = key,
    .digits           = digits,
    .tips             = kTips,                 .tipCount= COUNT(kTips),
};
