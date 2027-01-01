/*
 * 101Alike - the instrument's front panel, as the PANEL tab.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/a101FrontPanel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "a101FrontPanel.h"
#include "a101Params.h"
#include "synthlibPanelUi.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define SCALE         (0.625)              // notes §1
#define PANEL_X       (32.0)
#define PANEL_Y       (88.0)
#define PANEL_LEFT    (5.0)

#define CASE          (0x615F56)
#define STRIP         (0x5A584F)
#define DARK          (0x35342F)
#define WHITE         (0xF1F1EC)
#define BEIGE         (0xD3CDBC)
#define BLACK         (0x202022)
#define ORANGE        (0xFF8420)
#define GREEN         (0x58E060)
#define SMALL         (4.6)
#define SLIDER_W      (11.5)
#define SLIDER_H      (75.6)
#define LOWEST        (41)                 // the keyboard's F
#define SEQ_KEYS      (kSeqFirst + eMseqPKeys)

enum {
    kPressLoad,
    kPressPlay,
    kPressDown,
    kPressUpDown,
    kPressUp,
    kPressOctaves,
    kLedOn
};
enum {kStick};
enum {
    eTypeUp,
    eTypeUpDown,
    eTypeDown,
    eTypes
};                                                  // and again over two octaves

// ---- What is on it - notes §1: every knob, slider and switch is its parameter -----------------------------------

/* *INDENT-OFF* */   // hand-aligned
#define PLATE(x, y, w, h, fill)      {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define ROUND(x, y, w, h, fill, b)   {eSynthLibFrontRound, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, b}
#define LINE(x, y, x2, y2, ink)      {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 1}
#define RULE(x, y, x2, y2)           LINE(x, y, x2, y2, WHITE)
#define FIT(x, y, w, h, text)        {eSynthLibFrontText, 0, x, y, w, h, text, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define NAME(x, y, w, text)          FIT(x, (y) - 5, w, 6.0, text)
#define TINY(x, y, w, text)          FIT(x, (y) - 4, w, SMALL, text)
#define TITLE(x, text)               FIT(x, 90, 110, 9.0, text)
#define DRAWN(x, y, w, h, points)    {eSynthLibFrontStroke, 0, x, y, w, h, points, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 1}
#define SINE(x, y)                   DRAWN(x, y, 8, 4, "052132445667788795")
#define SQUARE(x, y)                 DRAWN(x, y, 8, 5, "090050599990")
#define SLIDE(x, id, line, scale)    {eSynthLibFrontSlider, id, x, 203, SLIDER_W, SLIDER_H, NULL, NULL, WHITE, line, eSynthLibFrontNothing, scale, 0}
#define DOWNWARD(x, id)              {eSynthLibFrontSlider, id, x, 203, SLIDER_W, SLIDER_H, NULL, NULL, WHITE, ORANGE, eSynthLibFrontNothing, 0, 2}
#define SHORT(x, id)                 {eSynthLibFrontSlider, id, x, 541, SLIDER_W, 57.5, NULL, NULL, WHITE, ORANGE, eSynthLibFrontNothing, 3, 0}
#define ACROSS(x, y, w, id, b)       {eSynthLibFrontSlider, id, x, y, w, 9.5, NULL, NULL, WHITE, 0xE6E2D8, eSynthLibFrontNothing, 0, b}
#define FIGURES(x)                   TINY(x, 166, 8, "10"), TINY(x, 202, 8, "5"), TINY(x, 238, 8, "0")
#define DIAL(x, y, w, id, plain)     {eSynthLibFrontKnob, id, x, y, w, 0, NULL, NULL, WHITE, ORANGE, eSynthLibFrontNothing, plain, 0}
#define TURN(x, y, id, from, sweep)  {eSynthLibFrontSelector, id, x, y, 27, 0, NULL, NULL, WHITE, ORANGE, eSynthLibFrontNothing, 180 + (from), sweep}
#define PUSH(x, id, name)            {eSynthLibFrontButton, id, x, 313, 17.5, 8.2, name, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define FLIP(x, param)               {eSynthLibFrontButton, 0, x, 313, 17.5, 8.2, NULL, NULL, 0, 0, eSynthLibFrontToggle, param, 0}
#define LED(x, y, id)                {eSynthLibFrontLed, id, x, y, 7.5, 2.8, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define LEDOF(x, y, param)           {eSynthLibFrontLed, 0, x, y, 7.5, 2.8, NULL, NULL, 0, 0, eSynthLibFrontToggle, param, 0}
#define JACK(x, size)                ROUND((x) - (size), 29 - (size), 2 * (size), 2 * (size), 0xA9A79C, size), ROUND((x) - (size) + 3, 32 - (size), 2 * (size) - 6, 2 * (size) - 6, 0x111111, (size) - 3)
#define SMALLDIAL(x, y, id, text)    DIAL(x, y, 21, id, 0), NAME(x, (y) - 32, 36, text)
#define PARTED(x)                    LINE(x, 82, x, 283, DARK)

static const tSynthLibFrontPart kParts[] = {
    ROUND(5, 5, 1450, 687, DARK, 5), ROUND(6, 6, 1448, 684, CASE, 5),
    PLATE(28, 8, 1420, 40, 0x45443D), LINE(28, 49, 1448, 49, DARK), LINE(1017, 8, 1017, 81, DARK),
    JACK(74, 7), JACK(106, 5), PLATE(1033, 19, 20, 22, 0x141414), JACK(1095, 13), JACK(1140, 13), JACK(1192, 7), JACK(1232, 7), JACK(1278, 7), JACK(1319, 7), JACK(1370, 13), JACK(1416, 12),
    NAME(87, 62, 60, "MODULATION GRIP"), NAME(1044, 62, 30, "DC IN"), TINY(1044, 74, 34, "9V-12V"), NAME(1097, 66, 34, "EXT CLK"), NAME(1097, 76, 14, "IN"), NAME(1143, 66, 24, "HOLD"),
    NAME(1192, 66, 14, "CV"), NAME(1237, 66, 22, "GATE"), NAME(1215, 76, 12, "IN"), RULE(1192, 74, 1192, 77), RULE(1192, 77, 1205, 77), RULE(1237, 74, 1237, 77), RULE(1225, 77, 1237, 77),
    NAME(1280, 66, 14, "CV"), NAME(1324, 66, 22, "GATE"), NAME(1302, 76, 14, "OUT"), RULE(1280, 74, 1280, 77), RULE(1280, 77, 1289, 77), RULE(1324, 74, 1324, 77), RULE(1315, 77, 1324, 77),
    NAME(1373, 66, 30, "PHONES"), NAME(1421, 66, 30, "OUTPUT"),

    // the sections, in the signal's order
    PLATE(28, 82, 1420, 27, STRIP), LINE(28, 81, 1448, 81, DARK), LINE(28, 110, 1448, 110, DARK), LINE(28, 283, 1448, 283, DARK), LINE(28, 285, 1448, 285, 0x77756B),
    PARTED(135), PARTED(269), PARTED(501), PARTED(731), PARTED(940), PARTED(1145), PARTED(1206),
    TITLE(203, "MODULATOR"), TITLE(386, "VCO"), TITLE(616, "SOURCE MIXER"), TITLE(835, "VCF"), TITLE(1042, "VCF ENV"), FIT(1176, 90, 34, 9.0, "VCA"), TITLE(1327, "ENV"),

    NAME(92, 132, 40, "TUNE"), DIAL(92, 199, 31, kTune, 1), DRAWN(69, 236, 3, 6, "001909595505"), DRAWN(114, 236, 4, 6, "2029 7079 0393 0696"),
    RULE(71, 224, 63, 216), RULE(63, 216, 60, 205), RULE(60, 205, 60, 193), RULE(60, 193, 63, 182), RULE(63, 182, 71, 174), RULE(71, 174, 81, 168), RULE(81, 168, 92, 166), RULE(92, 166, 103, 168), RULE(103, 168, 113, 174), RULE(113, 174, 121, 182), RULE(121, 182, 124, 193), RULE(124, 193, 124, 205), RULE(124, 205, 121, 216), RULE(121, 216, 113, 224),

    NAME(164, 122, 36, "LFO/CLK"), NAME(158, 133, 22, "RATE"), SLIDE(162, kModRate, GREEN, 3), FIGURES(139), FIGURES(185),
    NAME(226, 133, 44, "WAVE FORM"), TURN(225, 201, kModWave, -45, 100), SINE(196, 175), SQUARE(218, 167), TINY(247, 170, 24, "RANDOM"), TINY(256, 180, 18, "NOISE"),

    NAME(296, 135, 20, "MOD"), SLIDE(296, kVcoMod, ORANGE, 3), FIGURES(273), FIGURES(319),
    NAME(360, 135, 34, "RANGE"), TURN(360, 203, kRange, -42, 84), TINY(336, 179, 10, "16'"), TINY(351, 169, 10, "8'"), TINY(370, 169, 10, "4'"), TINY(385, 179, 10, "2'"),
    NAME(428, 135, 38, "PULSE WIDTH"), SQUARE(468, 135), SLIDE(422, kPulseWidth, ORANGE, 3), FIGURES(399), FIGURES(445), DOWNWARD(466, kPwmSource),
    TINY(488, 183, 12, "LFO"), SINE(488, 191), TINY(488, 205, 13, "MAN"), TINY(488, 222, 13, "ENV"), DRAWN(488, 230, 8, 5, "092060889099"),
    RULE(422, 266, 422, 272), RULE(422, 272, 466, 272), RULE(466, 266, 466, 272),

    SQUARE(528, 135), SLIDE(528, kMixPulse, GREEN, 3), DRAWN(562, 135, 7, 5, "099099"), SLIDE(562, kMixSaw, GREEN, 2), NAME(617, 135, 40, "SUB OSC"), SLIDE(596, kMixSub, GREEN, 2), FIGURES(506), FIGURES(619),
    DOWNWARD(640, kSubMode), TINY(664, 172, 16, "1 OCT"), DRAWN(664, 181, 8, 4, "090050599990"), TINY(664, 194, 16, "2 OCT"), DRAWN(664, 203, 8, 4, "090050599990"), TINY(664, 218, 16, "2 OCT"), DRAWN(664, 227, 8, 4, "090030399990"),
    RULE(596, 266, 596, 272), RULE(596, 272, 640, 272), RULE(640, 266, 640, 272),
    NAME(699, 135, 30, "NOISE"), SLIDE(699, kMixNoise, GREEN, 3), FIGURES(677), FIGURES(722),

    NAME(757, 135, 21, "FREQ"), SLIDE(757, kVcfFreq, ORANGE, 3), NAME(791, 135, 20, "RES"), SLIDE(791, kVcfRes, ORANGE, 2), FIGURES(735), FIGURES(817),
    NAME(842, 135, 20, "ENV"), SLIDE(842, kVcfEnv, ORANGE, 3), NAME(876, 135, 20, "MOD"), SLIDE(876, kVcfMod, ORANGE, 2), NAME(910, 135, 21, "KYBD"), SLIDE(910, kVcfKybd, ORANGE, 2), FIGURES(933),

    {eSynthLibFrontSlider, kVcfEnvMode, 991, 203, SLIDER_W, SLIDER_H, NULL, NULL, WHITE, ORANGE, eSynthLibFrontNothing, 0, 0}, TINY(963, 182, 20, "OWN"), TINY(963, 217, 22, "SHARED"),
    NAME(1024, 137, 12, "A"), SLIDE(1024, kFAttack, ORANGE, 3), NAME(1058, 137, 12, "D"), SLIDE(1058, kFDecay, ORANGE, 2), NAME(1092, 137, 12, "S"), SLIDE(1092, kFSustain, ORANGE, 2), NAME(1126, 137, 12, "R"),
    SLIDE(1126, kFRelease, ORANGE, 0), FIGURES(1003),

    {eSynthLibFrontSlider, kVcaMode, 1184, 203, SLIDER_W, SLIDER_H, NULL, NULL, WHITE, ORANGE, eSynthLibFrontNothing, 0, 0}, TINY(1160, 194, 14, "ENV"), DRAWN(1160, 202, 8, 5, "092060889099"), TINY(1160, 214, 16, "GATE"), SQUARE(1160, 223),

    DOWNWARD(1247, kEnvTrig), TINY(1220, 177, 16, "GATE"), TINY(1220, 184, 6, "+"), TINY(1220, 191, 16, "TRIG"), TINY(1220, 206, 16, "GATE"), TINY(1220, 227, 14, "LFO"),
    NAME(1286, 137, 12, "A"), SLIDE(1286, kAttack, ORANGE, 3), NAME(1320, 137, 12, "D"), SLIDE(1320, kDecay, ORANGE, 2), NAME(1354, 137, 12, "S"), SLIDE(1354, kSustain, ORANGE, 2), NAME(1388, 137, 12, "R"),
    SLIDE(1388, kRelease, ORANGE, 2), FIGURES(1264), FIGURES(1411),

    // the row of buttons
    LED(91, 291, kLedOn), {eSynthLibFrontButton, 0, 91, 310, 22, 13, "POWER", NULL, 0, BLACK, eSynthLibFrontNothing, 0, 0}, NAME(90, 342, 40, "POWER"),
    LED(237, 292, kPressLoad), PUSH(237, kPressLoad, "LOAD"), TINY(237, 328, 20, "LOAD"), LED(273, 292, kPressPlay), PUSH(273, kPressPlay, "PLAY"), TINY(273, 328, 20, "PLAY"),
    LED(323, 292, kPressDown), PUSH(323, kPressDown, "DOWN"), TINY(323, 328, 20, "DOWN"), LED(360, 292, kPressUpDown), PUSH(360, kPressUpDown, "U & D"), TINY(360, 328, 20, "U & D"), LED(396, 292, kPressUp), PUSH(396, kPressUp, "UP"), TINY(396, 328, 20, "UP"),
    LED(432, 292, kPressOctaves), PUSH(432, kPressOctaves, "2 OCT"), TINY(432, 328, 20, "2 OCT"),
    LEDOF(482, 292, kHold), FLIP(482, kHold), TINY(482, 328, 20, "HOLD"), LEDOF(532, 292, SEQ_KEYS), FLIP(532, SEQ_KEYS), TINY(532, 327, 12, "KEY"), TINY(532, 335, 32, "TRANSPOSE"),
    NAME(255, 344, 44, "SEQUENCER"), NAME(378, 344, 44, "ARPEGGIO"), TINY(482, 345, 22, "LEGATO"), TINY(532, 345, 16, "REST"),
    RULE(223, 322, 223, 353), RULE(223, 353, 532, 353), RULE(482, 351, 482, 353), RULE(532, 351, 532, 353),
    FIT(1300, 306, 180, 27, "101Alike"),

    // beside the keys
    NAME(50, 397, 40, "VOLUME"), DIAL(50, 437, 28, kVolume, 0), TINY(31, 466, 8, "0"), TINY(50, 407, 8, "5"), TINY(69, 466, 8, "10"),
    NAME(155, 397, 46, "PORTAMENTO"), DIAL(154, 437, 28, kPortamento, 0), TINY(135, 466, 8, "0"), TINY(154, 407, 8, "5"), TINY(173, 466, 8, "10"),
    NAME(33, 486, 18, "VCO"), NAME(66, 486, 18, "VCF"), NAME(92, 476, 16, "LFO"), SINE(112, 475), NAME(99, 486, 18, "MOD"),
    SHORT(32, kBendVco), SHORT(66, kBendVcf), SHORT(100, kLfoMod), TINY(121, 520, 6, "10"), TINY(121, 542, 6, "5"), TINY(121, 564, 6, "0"),
    RULE(32, 591, 32, 597), RULE(66, 591, 66, 597), RULE(32, 597, 66, 597), NAME(48, 607, 34, "BENDER"),
    TINY(135, 499, 12, "AUTO"), TINY(155, 499, 10, "OFF"), TINY(173, 499, 8, "ON"), ACROSS(154, 513, 30, kPortaMode, 2), NAME(156, 530, 36, "PORTAMENTO"), RULE(154, 472, 154, 485), RULE(138, 485, 171, 485), RULE(138, 485, 138, 493), RULE(171, 485, 171, 493),
    TINY(138, 555, 6, "L"), TINY(154, 555, 6, "M"), TINY(170, 555, 6, "H"), ACROSS(154, 569, 30, kTranspose, 0), NAME(154, 586, 44, "TRANSPOSE"),
    RULE(100, 592, 100, 632), {eSynthLibFrontWheel, kStick, 98, 650, 60, 13, NULL, NULL, 0, 0x2A2A2C, eSynthLibFrontNothing, 0, 2}, NAME(98, 678, 34, "BENDER"), RULE(50, 670, 145, 670),
    {eSynthLibFrontKeys, 0, 202, 378, 998, 311, NULL, NULL, 0, 0, eSynthLibFrontNothing, LOWEST, 19},

    // and ours, after them - notes §2
    TINY(1298, 390, 60, "VELOCITY"), RULE(1220, 390, 1262, 390), RULE(1220, 390, 1220, 396), RULE(1335, 390, 1376, 390), RULE(1376, 390, 1376, 396),
    SMALLDIAL(1238, 437, kVelVcf, "VCF"), SMALLDIAL(1298, 437, kVelEnv, "VCF ENV"), SMALLDIAL(1358, 437, kVelVca, "VCA"), SMALLDIAL(1418, 437, kAccent303, "ACCENT"),
    SMALLDIAL(1238, 512, kArpRate, "ARP STEP"), SMALLDIAL(1298, 512, kScatterType, "SCATTER"), SMALLDIAL(1358, 512, kScatterDepth, "DEPTH"), SMALLDIAL(1418, 512, kAmpTone, "TONE"),
    SMALLDIAL(1238, 587, kCrusher, "CRUSHER"), SMALLDIAL(1298, 587, kReverb, "REVERB"), SMALLDIAL(1358, 587, kDelayLevel, "DELAY"), SMALLDIAL(1418, 587, kDelayTime, "TIME"),
    TINY(1229, 636, 12, "OFF"), TINY(1259, 636, 10, "ON"), ACROSS(1244, 650, 26, kSlide303, 0), NAME(1244, 670, 40, "SLIDE"),
    TINY(1313, 636, 12, "OFF"), TINY(1343, 636, 10, "ON"), ACROSS(1328, 650, 26, kEffects, 0), NAME(1328, 670, 40, "EFFECTS"),
    TINY(1397, 636, 12, "OFF"), TINY(1427, 636, 10, "ON"), ACROSS(1412, 650, 26, kDelaySync, 0), NAME(1412, 670, 44, "DELAY SYNC"),
};
/* *INDENT-ON* */

// ---- The panel's hooks -----------------------------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;
    (void)values;
    return id;
}

static int arp_type(const double * values) {
    return (int)lround(values[kArpMode] * ((2 * eTypes) - 1));
}

static int type_of(uint32_t id) {
    return (id == kPressUp) ? eTypeUp : ((id == kPressUpDown) ? eTypeUpDown : eTypeDown);
}

static bool on(const double * values, uint32_t id) {
    return values[id] >= 0.5;
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    switch (id) {
        case kLedOn:
            return true;

        case kPressPlay:
            return on(values, kSeqOn);

        case kPressDown:
        case kPressUpDown:
        case kPressUp:
            return on(values, kArpOn) && !on(values, kSeqOn) && ((arp_type(values) % eTypes) == type_of(id));

        case kPressOctaves:
            return arp_type(values) >= eTypes;

        default:
            return false;
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {   // notes §3
    int type = arp_type(values);

    switch (id) {
        case kPressLoad:
            synthlib_panel_ui_show_page(A101_SEQ_PAGE);
            break;

        case kPressPlay:
            a101_run(user, !on(values, kSeqOn));
            synthlib_front_panel_edit(user, kSeqOn, on(values, kSeqOn) ? 0.0 : 1.0);
            break;

        case kPressOctaves:
            synthlib_front_panel_set_step(user, kArpMode, (type + eTypes) % (2 * eTypes));
            break;

        default:

            if (lit(user, id, group, values)) {
                synthlib_front_panel_edit(user, kArpOn, 0.0);
                break;
            }

            if (on(values, kSeqOn)) {
                synthlib_front_panel_edit(user, kSeqOn, 0.0);
            }
            synthlib_front_panel_set_step(user, kArpMode, type_of(id) + ((type >= eTypes) ? eTypes : 0));
            synthlib_front_panel_edit(user, kArpOn, 1.0);
            break;
    }
}

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {   // the bender springs back
    (void)id;
    (void)y;
    synthlib_front_panel_edit(user, kBend, (phase == eSynthLibFrontUp) ? 0.5 : x);
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;
    (void)id;
    (void)y;
    *x = values[kBend];
    return true;
}

const tSynthLibFrontPanel gA101FrontPanel = {
    .x             = PANEL_X,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .knobSize      =                    28.0,
    .buttonW       =                    17.5,
    .buttonH       =                     8.2,
    .ledSize       =                     6.0,
    .textH         =                     6.0,
    .textMinH      =                     3.2,
    .knobStyle     = eSynthLibFrontKnobsLine,
    .metalButtons  = true,
    .valueTags     = true,
    .buttonColour  = BEIGE,
    .litColour     =                0xFF2A20,
    .dimInk        =                0x8A8880,
    .shiftInk      = WHITE,
    .displayValues =                       1,
    .shiftGroup    =                      -1,
    .knob          = knob,
    .press         = press,
    .lit           = lit,
    .move          = move,
    .spot          = spot,
    .key           = a101_panel_key,
};
