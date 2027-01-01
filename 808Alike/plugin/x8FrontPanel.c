/*
 * 808Alike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/x8FrontPanel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "x8FrontPanel.h"
#include "x8Plugin.h"
#include "drumSeqGrid.h"
#include "synthlibPresetBar.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define OWN           SYNTHLIB_FRONT_OWN
#define SCALE         (0.978)              // notes §1
#define PANEL_X       (85.0)
#define PANEL_Y       (92.0)
#define PANEL_LEFT    (105.0)

#define PANEL         (0x232325)
#define SLATE         (0x858C92)
#define GREY          (0xA9ADB0)
#define CREAM         (0xF6F2C6)
#define YELLOW        (0xE4DE8A)
#define ORANGE        (0xF05A30)
#define RED           (0xFF3828)

enum {
    kPressClear = 0,
    kPressStart,
    kPressTap,
    kLedA,
    kLedB,
    kLedFirst,
    kLedSecond,
    kPressStep,
    kLedStep = kPressStep + DSEQ_STEPS
};
enum {
    kFirstKnob = 1000,
    kKnobMode  = kFirstKnob,
    kKnobInstrument,
    kKnobFill,
    kSwitchBasic,
    kSwitchFill,
    kSwitchScale
};
enum {
    eModeClear,
    eModeFirst,
    eModeSecond,
    eModeManual,
    eModePlay,
    eModeCompose,
    eModes
};

static const int8_t kTracks[] = {-1, 0, 1, 2, 3, 4, 5, 6, 10, 9, 8, 7};   // INSTRUMENT SELECT's, the way it goes round
static const int    kScales[] = {2, 3, 0, 1};                             // PRE-SCALE's 1 to 4: 1/8T, 1/16T, 1/16, 1/32

static int          gMode = eModeFirst, gInstrument = 1, gFill;           // the machine's own, notes §2
static bool         gLastStep;
static uint8_t      gBeforeFill;

// ---- What is on it - notes §1: every dial of a drum is its parameter ---------------------------------------------

/* *INDENT-OFF* */   // hand-aligned
#define PLATE(x, y, w, h, fill)      {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define ROUND(x, y, w, h, fill, b)   {eSynthLibFrontRound, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, b}
#define LINE(x, y, x2, y2, ink)      {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 1}
#define FIT(x, y, w, h, text, ink)   {eSynthLibFrontText, 0, x, (y) - ((h) / (2.0 * SCALE)), w, h, text, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define LED(x, y, size, id)          {eSynthLibFrontLed, id, x, y, size, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define PUSH(x, y, w, h, fill, id, name)  {eSynthLibFrontButton, id, x, y, w, h, name, NULL, 0, fill, eSynthLibFrontProduct, 0, 0}
#define DEAD(x, y, w, h, fill, name)  {eSynthLibFrontButton, 0, x, y, w, h, name, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define NOTE(x, y, ink)              ROUND((x) - 4, (y) + 2, 5, 4, ink, 2), LINE((x) + 0.6, (y) - 5, (x) + 0.6, (y) + 4, ink)
#define EIGHTH(x, y, ink)            NOTE(x, y, ink), LINE((x) + 0.6, (y) - 5, (x) + 4, (y) - 1, ink)
#define CAPPED(x, y, id, fill)       {eSynthLibFrontKnob, id, x, y, 27, 0, NULL, NULL, GREY, fill, eSynthLibFrontNothing, 0, 2}
#define DIAL(x, y, w, id, plain, fill, b)  {eSynthLibFrontKnob, id, x, y, w, 0, NULL, NULL, GREY, fill, eSynthLibFrontNothing, plain, b}
#define TURN(x, y, w, id, from, sweep)     {eSynthLibFrontSelector, id, x, y, w, 0, NULL, NULL, GREY, RED, eSynthLibFrontNothing, 180 + (from), sweep}
#define FLIP(x, y, w, h, id)         {eSynthLibFrontSlider, id, x, y, w, h, NULL, NULL, GREY, 0x6A6A6E, eSynthLibFrontNothing, 0, 0}
#define OWNFLIP(x, y, w, h, id, b)   {eSynthLibFrontSlider, id, x, y, w, h, NULL, NULL, GREY, 0xC8CCD0, eSynthLibFrontNothing, 0, b}
#define SCREW(x, y)                  ROUND((x) - 5, (y) - 5, 10, 10, 0x0E0E0F, 5), ROUND((x) - 4, (y) - 4, 8, 8, 0x55524C, 4), LINE((x) - 2, (y) - 2, (x) + 2, (y) + 2, 0x1A1A1A)

static const tSynthLibFrontPart kParts[] = {
    PLATE(105, 0, 1073, 629, 0x0A0A0B), PLATE(163, 2, 959, 625, PANEL), ROUND(107, 2, 54, 625, 0x1A1A1C, 6), ROUND(1124, 2, 52, 625, 0x1A1A1C, 6),
    SCREW(179, 24),
    SCREW(328, 27),
    SCREW(646, 27),
    SCREW(1019, 29),
    SCREW(1111, 25),
    SCREW(178, 196),
    SCREW(1110, 197),
    SCREW(1110, 320),
    SCREW(951, 320),
    SCREW(645, 319),
    SCREW(343, 295),
    SCREW(272, 577),
    SCREW(644, 577),
    SCREW(1017, 577),
    FIT(232, 17, 40, 6.0, "POWER", GREY), DEAD(233, 50, 34, 20, 0x161618, "POWER"), FIT(266, 44, 12, 5.0, "ON", GREY), FIT(268, 61, 14, 5.0, "OFF", GREY), LINE(195, 85, 1092, 85, GREY),
    LINE(195, 93, 283, 93, YELLOW), LINE(195, 93, 195, 208, YELLOW), LINE(195, 208, 228, 208, YELLOW), ROUND(208, 88, 58, 10, YELLOW, 1), ROUND(209, 89, 56, 8, PANEL, 1), FIT(237, 93, 54, 5.0, "PATTERN WRITE", YELLOW),
    LINE(212, 97, 212, 103, YELLOW), LINE(212, 103, 226, 103, YELLOW), FIT(222, 108, 14, 4.6, "2nd", YELLOW), FIT(222, 114, 16, 4.6, "PART", YELLOW), FIT(209, 126, 14, 4.6, "1st", YELLOW), FIT(209, 132, 16, 4.6, "PART", YELLOW),
    ROUND(253, 104, 28, 16, GREY, 1), ROUND(254, 105, 26, 14, PANEL, 1), FIT(267, 109, 25, 4.6, "MANUAL", GREY), FIT(267, 115, 18, 4.6, "PLAY", GREY), FIT(270, 127, 18, 5.0, "PLAY", ORANGE), FIT(279, 137, 18, 4.6, "COM-", ORANGE), FIT(279, 143, 20, 4.6, "POSE", ORANGE),
    LINE(279, 126, 287, 126, ORANGE), LINE(287, 102, 287, 126, ORANGE), LINE(287, 102, 302, 102, ORANGE), LINE(277, 148, 277, 208, ORANGE), LINE(250, 208, 277, 208, ORANGE), LINE(202, 137, 208, 137, YELLOW), LINE(202, 137, 202, 185, YELLOW), LINE(202, 185, 215, 185, YELLOW),
    ROUND(215, 180, 57, 10, YELLOW, 1), ROUND(216, 181, 55, 8, PANEL, 1), FIT(243.5, 185, 53, 5.0, "PATTERN CLEAR", YELLOW), FIT(217, 197, 18, 4.6, "STEP", YELLOW), FIT(217, 203, 26, 4.6, "NUMBER", YELLOW), FIT(219, 213, 16, 4.6, "PRE-", YELLOW), FIT(219, 219, 22, 4.6, "SCALE", YELLOW), FIT(262, 197, 22, 4.6, "TRACK", ORANGE), FIT(262, 203, 22, 4.6, "CLEAR", ORANGE),
    TURN(240, 140, 40, kKnobMode, -90, 180), PUSH(240, 203, 12, 17, 0xD02020, kPressClear, "CLEAR"),
    FIT(335, 93, 66, 5.0, "INSTRUMENT SELECT", YELLOW), LINE(283, 93, 299, 93, YELLOW), ROUND(302, 97, 66, 10, ORANGE, 1), ROUND(303, 98, 64, 8, PANEL, 1), FIT(335, 102, 60, 5.0, "RHYTHM TRACK", ORANGE),
    ROUND(313, 177, 18, 10, CREAM, 2), FIT(322, 182, 16, 5.6, "AC", PANEL),
    ROUND(295, 164, 18, 10, CREAM, 2), FIT(304, 169, 16, 5.6, "BD", PANEL),
    ROUND(288, 150, 18, 10, CREAM, 2), FIT(297, 155, 16, 5.6, "SD", PANEL),
    ROUND(288, 135, 18, 10, CREAM, 2), FIT(297, 140, 16, 5.6, "LT", PANEL),
    ROUND(295, 122, 18, 10, CREAM, 2), FIT(304, 127, 16, 5.6, "MT", PANEL),
    ROUND(312, 109, 18, 10, CREAM, 2), FIT(321, 114, 16, 5.6, "HT", PANEL),
    ROUND(339, 109, 18, 10, CREAM, 2), FIT(348, 114, 16, 5.6, "RS", PANEL),
    ROUND(360, 122, 18, 10, CREAM, 2), FIT(369, 127, 16, 5.6, "CP", PANEL),
    ROUND(364, 135, 18, 10, CREAM, 2), FIT(373, 140, 16, 5.6, "CB", PANEL),
    ROUND(364, 150, 18, 10, CREAM, 2), FIT(373, 155, 16, 5.6, "CY", PANEL),
    ROUND(360, 164, 18, 10, CREAM, 2), FIT(369, 169, 16, 5.6, "OH", PANEL),
    ROUND(339, 177, 18, 10, CREAM, 2), FIT(348, 182, 16, 5.6, "CH", PANEL),
    TURN(335, 148, 38, kKnobInstrument, -165, 330), LINE(280, 192, 379, 192, GREY), LINE(280, 192, 280, 234, GREY), LINE(195, 234, 280, 234, GREY), LINE(383, 88, 383, 386, GREY),
    TURN(334, 230, 38, kKnobFill, -75, 150), FIT(294, 226, 30, 5.0, "MANUAL", GREY), FIT(313, 207, 10, 5.0, "16", GREY), FIT(326, 200, 10, 5.0, "12", GREY), FIT(343, 200, 6, 5.0, "8", GREY), FIT(356, 207, 6, 5.0, "4", GREY), FIT(364, 225, 6, 5.0, "2", GREY), FIT(334, 264, 40, 4.6, "MEASURES", GREY), FIT(334, 272, 54, 6.0, "AUTO FILL IN", GREY),
    FIT(252, 254, 32, 6.0, "TEMPO", GREY), ROUND(190.5, 262.5, 121, 121, 0x85898C, 60), ROUND(203, 275, 96, 96, 0x141415, 48), DIAL(251, 323, 78, OWN, 1, RED, 0),
    FIT(224.0, 369.8, 12, 7.0, "0", PANEL),
    FIT(204.2, 350.0, 12, 7.0, "1", PANEL),
    FIT(197.0, 323.0, 12, 7.0, "2", PANEL),
    FIT(204.2, 296.0, 12, 7.0, "3", PANEL),
    FIT(224.0, 276.2, 12, 7.0, "4", PANEL),
    FIT(251.0, 269.0, 12, 7.0, "5", PANEL),
    FIT(278.0, 276.2, 12, 7.0, "6", PANEL),
    FIT(297.8, 296.0, 12, 7.0, "7", PANEL),
    FIT(305.0, 323.0, 12, 7.0, "8", PANEL),
    FIT(297.8, 350.0, 12, 7.0, "9", PANEL),
    FIT(278.0, 369.8, 12, 7.0, "10", PANEL),
    DIAL(344, 340, 30, OWN, 0, RED, 0), FIT(326, 366, 20, 5.0, "SLOW", GREY), FIT(362, 366, 18, 5.0, "FAST", GREY),
    FIT(413, 95, 40, 5.6, "LEVEL", GREY), CAPPED(413, 119, kAccent, 0xFF5A1E),
    ROUND(386, 290, 54, 20, CREAM, 2), FIT(413, 300, 50, 7.0, "ACCENT", PANEL),
    LINE(442, 88, 442, 289, GREY),
    FIT(472, 95, 40, 5.6, "LEVEL", GREY), CAPPED(472, 119, kBdLevel, 0xFF5A1E),
    FIT(472, 160, 40, 5.6, "TONE", GREY), CAPPED(472, 185, kBdTone, 0xEDEDE8),
    FIT(472, 227, 40, 5.6, "DECAY", GREY), CAPPED(472, 251, kBdDecay, 0xEDEDE8),
    ROUND(445, 290, 54, 20, CREAM, 2), FIT(472, 300, 50, 7.0, "BASS DRUM", PANEL),
    LINE(501, 88, 501, 289, GREY),
    FIT(531, 95, 40, 5.6, "LEVEL", GREY), CAPPED(531, 119, kSdLevel, 0xFF5A1E),
    FIT(531, 160, 40, 5.6, "TONE", GREY), CAPPED(531, 185, kSdTone, 0xEDEDE8),
    FIT(531, 227, 40, 5.6, "SNAPPY", GREY), CAPPED(531, 251, kSdSnappy, 0xEDEDE8),
    ROUND(504, 290, 54, 20, CREAM, 2), FIT(531, 300, 50, 7.0, "SNARE DRUM", PANEL),
    LINE(560, 88, 560, 289, GREY),
    FIT(591, 95, 40, 5.6, "LEVEL", GREY), CAPPED(591, 119, kLtLevel, 0xFF5A1E),
    FIT(591, 160, 40, 5.6, "TUNING", GREY), CAPPED(591, 185, kLtTuning, 0xEDEDE8),
    ROUND(564, 237, 54, 20, CREAM, 2), FIT(591, 247, 50, 7.0, "LOW CONGA", PANEL), FLIP(591, 273, 11, 25, kLtConga),
    ROUND(564, 290, 54, 20, CREAM, 2), FIT(591, 300, 50, 7.0, "LOW TOM", PANEL),
    LINE(619, 88, 619, 289, GREY),
    FIT(650, 95, 40, 5.6, "LEVEL", GREY), CAPPED(650, 119, kMtLevel, 0xFF5A1E),
    FIT(650, 160, 40, 5.6, "TUNING", GREY), CAPPED(650, 185, kMtTuning, 0xEDEDE8),
    ROUND(623, 237, 54, 20, CREAM, 2), FIT(650, 247, 50, 7.0, "MID CONGA", PANEL), FLIP(650, 273, 11, 25, kMtConga),
    ROUND(623, 290, 54, 20, CREAM, 2), FIT(650, 300, 50, 7.0, "MID TOM", PANEL),
    LINE(679, 88, 679, 289, GREY),
    FIT(709, 95, 40, 5.6, "LEVEL", GREY), CAPPED(709, 119, kHtLevel, 0xFF5A1E),
    FIT(709, 160, 40, 5.6, "TUNING", GREY), CAPPED(709, 185, kHtTuning, 0xEDEDE8),
    ROUND(682, 237, 54, 20, CREAM, 2), FIT(709, 247, 50, 7.0, "HI CONGA", PANEL), FLIP(709, 273, 11, 25, kHtConga),
    ROUND(682, 290, 54, 20, CREAM, 2), FIT(709, 300, 50, 7.0, "HI TOM", PANEL),
    LINE(739, 88, 739, 289, GREY),
    FIT(768, 95, 40, 5.6, "LEVEL", GREY), CAPPED(768, 119, kRsLevel, 0xFF5A1E),
    ROUND(741, 237, 54, 20, CREAM, 2), FIT(768, 247, 50, 7.0, "CLAVES", PANEL), FLIP(768, 273, 11, 25, kRsClaves),
    ROUND(741, 290, 54, 20, CREAM, 2), FIT(768, 300, 50, 7.0, "RIM SHOT", PANEL),
    LINE(798, 88, 798, 289, GREY),
    FIT(828, 95, 40, 5.6, "LEVEL", GREY), CAPPED(828, 119, kCpLevel, 0xFF5A1E),
    ROUND(801, 237, 54, 20, CREAM, 2), FIT(828, 247, 50, 7.0, "MARACAS", PANEL), FLIP(828, 273, 11, 25, kCpMaracas),
    ROUND(801, 290, 54, 20, CREAM, 2), FIT(828, 300, 50, 7.0, "HAND CLAP", PANEL),
    LINE(857, 88, 857, 289, GREY),
    FIT(887, 95, 40, 5.6, "LEVEL", GREY), CAPPED(887, 119, kCbLevel, 0xFF5A1E),
    ROUND(860, 290, 54, 20, CREAM, 2), FIT(887, 300, 50, 7.0, "COWBELL", PANEL),
    LINE(916, 88, 916, 289, GREY),
    FIT(946, 95, 40, 5.6, "LEVEL", GREY), CAPPED(946, 119, kCyLevel, 0xFF5A1E),
    FIT(946, 160, 40, 5.6, "TONE", GREY), CAPPED(946, 185, kCyTone, 0xEDEDE8),
    FIT(946, 227, 40, 5.6, "DECAY", GREY), CAPPED(946, 251, kCyDecay, 0xEDEDE8),
    ROUND(919, 290, 54, 20, CREAM, 2), FIT(946, 300, 50, 7.0, "CYMBAL", PANEL),
    LINE(976, 88, 976, 289, GREY),
    FIT(1006, 95, 40, 5.6, "LEVEL", GREY), CAPPED(1006, 119, kOhLevel, 0xFF5A1E),
    FIT(1006, 227, 40, 5.6, "DECAY", GREY), CAPPED(1006, 251, kOhDecay, 0xEDEDE8),
    ROUND(979, 290, 54, 20, CREAM, 2), FIT(1006, 300, 50, 7.0, "OPEN HIHAT", PANEL),
    LINE(1036, 88, 1036, 289, GREY),
    FIT(1065, 95, 40, 5.6, "LEVEL", GREY), CAPPED(1065, 119, kChLevel, 0xFF5A1E),
    ROUND(1038, 290, 54, 20, CREAM, 2), FIT(1065, 300, 50, 7.0, "CLS'D HIHAT", PANEL),
    LINE(1092, 88, 1092, 386, GREY), LINE(388, 359, 1010, 359, 0xE84A24), FIT(836, 345, 240, 21, "808Alike", 0xE84A24), FIT(910, 371, 130, 9.0, "Circuit Modelled", GREY), LINE(195, 393, 1092, 393, GREY),
    DIAL(1056, 349, 44, kVolume, 0, RED, 0), FIT(1033, 377, 14, 5.0, "MIN", GREY), FIT(1074, 377, 16, 5.0, "MAX", GREY), FIT(1053, 386, 64, 5.6, "MASTER VOLUME", GREY),
    ROUND(195, 403, 122, 165, SLATE, 3), PLATE(300, 545, 545, 23, SLATE), ROUND(853, 545, 238, 23, SLATE, 3), ROUND(1013, 403, 78, 165, SLATE, 3),
    FIT(258, 411, 70, 6.0, "BASIC VARIATION", PANEL), OWNFLIP(258, 428, 44, 13, kSwitchBasic, 0), FIT(243, 446, 8, 6.0, "A", PANEL), FIT(258, 446, 12, 6.0, "AB", PANEL), FIT(274, 446, 8, 6.0, "B", PANEL), ROUND(236, 453, 45, 14, 0x141415, 1), LED(243, 460, 7, kLedA), LED(274, 460, 7, kLedB), LINE(200, 475, 313, 475, PANEL),
    PUSH(259, 510, 76, 42, 0xF4D05A, kPressStart, "START/STOP"), FIT(259, 498, 40, 6.6, "START", PANEL), LINE(224, 505, 294, 505, 0x9A7A20), FIT(259, 511, 36, 6.6, "STOP", PANEL),
    PLATE(260, 550, 86, 11, PANEL), FIT(303, 555.5, 80, 7.0, "BASIC RHYTHM", SLATE), LINE(346, 555.5, 354, 555.5, PANEL), LINE(350, 552, 354, 555.5, PANEL), LINE(350, 559, 354, 555.5, PANEL),
    FIT(345, 411, 46, 6.0, "PRE-SCALE", GREY), OWNFLIP(344, 439, 11, 40, kSwitchScale, 2),
    FIT(355, 423.0, 6, 4.6, "1", GREY), LINE(359, 423.0, 368, 423.0, GREY), LINE(368, 423.0, 380, 411, GREY),
    FIT(355, 433.6, 6, 4.6, "2", GREY), LINE(359, 433.6, 368, 433.6, GREY), LINE(368, 433.6, 380, 428.5, GREY),
    FIT(355, 444.2, 6, 4.6, "3", GREY), LINE(359, 444.2, 368, 444.2, GREY), LINE(368, 444.2, 380, 445.5, GREY),
    FIT(355, 454.8, 6, 4.6, "4", GREY), LINE(359, 454.8, 368, 454.8, GREY), LINE(368, 454.8, 380, 463, GREY),
    ROUND(381, 403, 110, 16, SLATE, 3),
    ROUND(499, 403, 110, 16, SLATE, 3),
    ROUND(617, 403, 110, 16, SLATE, 3),
    ROUND(735, 403, 110, 16, SLATE, 3),
    ROUND(853, 403, 110, 16, SLATE, 3),
    ROUND(971, 403, 32, 16, SLATE, 3),
    ROUND(381, 421, 228, 15, SLATE, 3),
    ROUND(617, 421, 228, 15, SLATE, 3),
    ROUND(853, 421, 150, 15, SLATE, 3),
    ROUND(381, 438, 149, 15, SLATE, 3),
    ROUND(538, 438, 150, 15, SLATE, 3),
    ROUND(696, 438, 149, 15, SLATE, 3),
    ROUND(853, 438, 150, 15, SLATE, 3),
    ROUND(381, 455.5, 307, 15.5, SLATE, 3),
    ROUND(696, 455.5, 307, 15.5, SLATE, 3),
    EIGHTH(396.4, 411, PANEL),
    EIGHTH(435.8, 411, PANEL),
    EIGHTH(475.2, 411, PANEL),
    EIGHTH(514.6, 411, PANEL),
    EIGHTH(554.0, 411, PANEL),
    EIGHTH(593.4, 411, PANEL),
    EIGHTH(632.8, 411, PANEL),
    EIGHTH(672.2, 411, PANEL),
    EIGHTH(711.6, 411, PANEL),
    EIGHTH(751.0, 411, PANEL),
    EIGHTH(790.4, 411, PANEL),
    EIGHTH(829.8, 411, PANEL),
    EIGHTH(869.2, 411, PANEL),
    EIGHTH(908.6, 411, PANEL),
    EIGHTH(948.0, 411, PANEL),
    EIGHTH(987.4, 411, PANEL),
    LINE(388, 408, 394, 405, PANEL), LINE(394, 405, 477, 405, PANEL), LINE(477, 405, 483, 408, PANEL),
    LINE(507, 408, 513, 405, PANEL), LINE(513, 405, 595, 405, PANEL), LINE(595, 405, 601, 408, PANEL),
    LINE(625, 408, 631, 405, PANEL), LINE(631, 405, 714, 405, PANEL), LINE(714, 405, 720, 408, PANEL),
    LINE(743, 408, 749, 405, PANEL), LINE(749, 405, 832, 405, PANEL), LINE(832, 405, 838, 408, PANEL),
    LINE(861, 408, 867, 405, PANEL), LINE(867, 405, 950, 405, PANEL), LINE(950, 405, 956, 408, PANEL),
    EIGHTH(396.4, 429, PANEL),
    EIGHTH(475.2, 429, PANEL),
    EIGHTH(554.0, 429, PANEL),
    EIGHTH(632.8, 429, PANEL),
    EIGHTH(711.6, 429, PANEL),
    EIGHTH(790.4, 429, PANEL),
    EIGHTH(869.2, 429, PANEL),
    EIGHTH(948.0, 429, PANEL),
    LINE(388, 425, 394, 422, PANEL), LINE(394, 422, 560, 422, PANEL), LINE(560, 422, 566, 425, PANEL),
    LINE(625, 425, 631, 422, PANEL), LINE(631, 422, 796, 422, PANEL), LINE(796, 422, 802, 425, PANEL),
    NOTE(396.4, 446, PANEL),
    NOTE(554.0, 446, PANEL),
    NOTE(711.6, 446, PANEL),
    NOTE(869.2, 446, PANEL),
    NOTE(396.4, 463, PANEL),
    NOTE(711.6, 463, PANEL),
    ROUND(322, 473, 49, 11, SLATE, 1), FIT(346, 478.5, 44, 7.0, "STEP NO", PANEL), LINE(371, 478.5, 379, 478.5, GREY), LINE(375, 475, 379, 478.5, GREY), LINE(375, 482, 379, 478.5, GREY),
    LED(344, 494, 8, kLedFirst), FIT(345, 507, 36, 6.0, "1st PART", GREY), LED(344, 526, 8, kLedSecond), FIT(345, 538, 36, 6.0, "2nd PART", GREY),
    FIT(396.4, 479, 14, 6.6, "1", 0xF4F0C8), PUSH(396.4, 513, 28, 50, 0xDC1C1C, kPressStep + 0, "STEP KEY"), LED(396.4, 495, 7, kLedStep + 0), FIT(396.4, 556, 26, 14, "1", PANEL),
    FIT(435.8, 479, 14, 6.6, "2", 0xF4F0C8), PUSH(435.8, 513, 28, 50, 0xDC1C1C, kPressStep + 1, "STEP KEY"), LED(435.8, 495, 7, kLedStep + 1), FIT(435.8, 556, 26, 14, "2", PANEL),
    FIT(475.2, 479, 14, 6.6, "3", 0xF4F0C8), PUSH(475.2, 513, 28, 50, 0xDC1C1C, kPressStep + 2, "STEP KEY"), LED(475.2, 495, 7, kLedStep + 2), FIT(475.2, 556, 26, 14, "3", PANEL),
    FIT(514.6, 479, 14, 6.6, "4", 0xF4F0C8), PUSH(514.6, 513, 28, 50, 0xDC1C1C, kPressStep + 3, "STEP KEY"), LED(514.6, 495, 7, kLedStep + 3), FIT(514.6, 556, 26, 14, "4", PANEL),
    FIT(554.0, 479, 14, 6.6, "5", 0xF4F0C8), PUSH(554.0, 513, 28, 50, 0xFF6A20, kPressStep + 4, "STEP KEY"), LED(554.0, 495, 7, kLedStep + 4), FIT(554.0, 556, 26, 14, "5", PANEL),
    FIT(593.4, 479, 14, 6.6, "6", 0xF4F0C8), PUSH(593.4, 513, 28, 50, 0xFF6A20, kPressStep + 5, "STEP KEY"), LED(593.4, 495, 7, kLedStep + 5), FIT(593.4, 556, 26, 14, "6", PANEL),
    FIT(632.8, 479, 14, 6.6, "7", 0xF4F0C8), PUSH(632.8, 513, 28, 50, 0xFF6A20, kPressStep + 6, "STEP KEY"), LED(632.8, 495, 7, kLedStep + 6), FIT(632.8, 556, 26, 14, "7", PANEL),
    FIT(672.2, 479, 14, 6.6, "8", 0xF4F0C8), PUSH(672.2, 513, 28, 50, 0xFF6A20, kPressStep + 7, "STEP KEY"), LED(672.2, 495, 7, kLedStep + 7), FIT(672.2, 556, 26, 14, "8", PANEL),
    FIT(711.6, 479, 14, 6.6, "9", 0xF4F0C8), PUSH(711.6, 513, 28, 50, 0xE4DE34, kPressStep + 8, "STEP KEY"), LED(711.6, 495, 7, kLedStep + 8), FIT(711.6, 556, 26, 14, "9", PANEL),
    FIT(751.0, 479, 14, 6.6, "10", 0xF4F0C8), PUSH(751.0, 513, 28, 50, 0xE4DE34, kPressStep + 9, "STEP KEY"), LED(751.0, 495, 7, kLedStep + 9), FIT(751.0, 556, 26, 14, "10", PANEL),
    FIT(790.4, 479, 14, 6.6, "11", 0xF4F0C8), PUSH(790.4, 513, 28, 50, 0xE4DE34, kPressStep + 10, "STEP KEY"), LED(790.4, 495, 7, kLedStep + 10), FIT(790.4, 556, 26, 14, "11", PANEL),
    FIT(829.8, 479, 14, 6.6, "12", 0xF4F0C8), PUSH(829.8, 513, 28, 50, 0xE4DE34, kPressStep + 11, "STEP KEY"), LED(829.8, 495, 7, kLedStep + 11), FIT(829.8, 556, 26, 14, "12", PANEL),
    FIT(869.2, 479, 14, 6.6, "13", 0xF4F0C8), PUSH(869.2, 513, 28, 50, 0xF0EEE2, kPressStep + 12, "STEP KEY"), LED(869.2, 495, 7, kLedStep + 12), FIT(869.2, 556, 26, 14, "1", PANEL),
    FIT(908.6, 479, 14, 6.6, "14", 0xF4F0C8), PUSH(908.6, 513, 28, 50, 0xF0EEE2, kPressStep + 13, "STEP KEY"), LED(908.6, 495, 7, kLedStep + 13), FIT(908.6, 556, 26, 14, "2", PANEL),
    FIT(948.0, 479, 14, 6.6, "15", 0xF4F0C8), PUSH(948.0, 513, 28, 50, 0xF0EEE2, kPressStep + 14, "STEP KEY"), LED(948.0, 495, 7, kLedStep + 14), FIT(948.0, 556, 26, 14, "3", PANEL),
    FIT(987.4, 479, 14, 6.6, "16", 0xF4F0C8), PUSH(987.4, 513, 28, 50, 0xF0EEE2, kPressStep + 15, "STEP KEY"), LED(987.4, 495, 7, kLedStep + 15), FIT(987.4, 556, 26, 14, "4", PANEL),
    FIT(1052, 411, 58, 6.0, "I/F VARIATION", PANEL), OWNFLIP(1052, 428, 30, 13, kSwitchFill, 0), FIT(1045, 443, 8, 6.0, "A", PANEL), FIT(1060, 443, 8, 6.0, "B", PANEL), LINE(1019, 455, 1086, 455, PANEL), FIT(1053, 473, 48, 6.0, "INTRO SET", PANEL), LINE(1026, 478, 1080, 478, PANEL), FIT(1053, 484, 64, 6.0, "FILL IN TRIGGER", PANEL),
    PUSH(1053, 511, 36, 38, 0xF4D05A, kPressTap, "TAP"), FIT(1053, 502, 24, 7.0, "TAP", PANEL), PLATE(1022, 550, 64, 11, PANEL), FIT(1054, 555.5, 58, 7.0, "INTRO/FILL IN", SLATE), LINE(1011, 555.5, 1022, 555.5, PANEL), LINE(1011, 555.5, 1015, 552, PANEL), LINE(1011, 555.5, 1015, 559, PANEL),
};
/* *INDENT-ON* */

// ---- The panel's hooks -----------------------------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;
    (void)values;
    return ((id >= kFirstKnob) && (id != OWN)) ? OWN : id;
}

static int half(void) {   // the first of the two variations the part in hand is
    return (dsg_variation() < 4) ? (dsg_variation() & 2) : 0;
}

static bool writes(void) {
    return gMode <= eModeSecond;
}

static int scale_place(const double * values) {
    int scale = (int)lround(values[kSeqScale] * 3.0);

    for (int i = 0; i < (int)COUNT(kScales); i++) {
        if (kScales[i] == scale) {
            return i;
        }
    }

    return 0;
}

static int basic_place(void * user) {   // 0 A, 1 AB, 2 B
    int both = (dsg_chain(x8_seq(user)) >> half()) & 3;

    return (both == 3) ? 1 : (((both == 2) || ((both == 0) && (dsg_variation() & 1))) ? 2 : 0);
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    static const char *const kModes[]       = {"PATTERN CLEAR", "WRITE 1ST PART", "WRITE 2ND PART", "PLAY: KEYS PICK A PATTERN", "PLAY: KEYS PICK A PATTERN", "NO RHYTHM TRACKS HERE"};
    static const char *const kInstruments[] = {"TOTAL ACCENT", "BASS DRUM", "SNARE DRUM", "LOW TOM", "MID TOM", "HI TOM", "RIM SHOT", "HAND CLAP", "COWBELL", "CYMBAL", "OPEN HIHAT", "CLOSED HIHAT"};
    static const char *const kBasic[]       = {"A", "A AND B", "B"};
    static const char *const kPreScale[]    = {"1/8 TRIPLETS", "1/16 TRIPLETS", "1/16", "1/32"};

    switch (id) {
        case kKnobMode:
            out->steps = eModes - 1;
            out->at    = (double)gMode / (eModes - 1);
            out->reset = (double)eModeFirst / (eModes - 1);
            snprintf(out->text, sizeof(out->text), "%s", kModes[gMode]);
            break;

        case kKnobInstrument:
            out->steps = COUNT(kTracks) - 1;
            out->at    = (double)gInstrument / out->steps;
            out->reset = 1.0 / out->steps;
            snprintf(out->text, sizeof(out->text), "%s", kInstruments[gInstrument]);
            break;

        case kSwitchBasic:
            out->steps = 2;
            out->at    = basic_place(user) / 2.0;
            snprintf(out->text, sizeof(out->text), "%s", kBasic[basic_place(user)]);
            break;

        case kSwitchFill:
            out->steps = 1;
            out->at    = gFill;
            snprintf(out->text, sizeof(out->text), "TAP PLAYS VARIATION %c", 'E' + gFill);
            break;

        case kSwitchScale:
            out->steps = 3;
            out->at    = scale_place(values) / 3.0;
            snprintf(out->text, sizeof(out->text), "%s", kPreScale[scale_place(values)]);
            break;

        case kKnobFill:
            out->steps = 5;
            snprintf(out->text, sizeof(out->text), "NOT IN THIS PLUG-IN");
            break;

        default:
            out->steps = 1;
            out->at    = 0.5;
            snprintf(out->text, sizeof(out->text), "HOST TEMPO");
            break;
    }
}

static void set_mode(void * user, int mode) {
    int part = (mode == eModeSecond) ? 2 : 0;

    if (mode != eModeClear) {   // the part's own two variations, A and B or C and D; the first's in the play modes
        int basic = basic_place(user);

        if (part != half() || (dsg_variation() >= 4)) {
            dsg_edit_variation(x8_seq(user), part + ((basic == 2) ? 1 : 0));
            dsg_set_chain(x8_seq(user), (uint8_t)(((basic == 1) ? 3u : (1u << (basic / 2))) << part));
        }
    }
    gMode     = mode;
    gLastStep = false;
}

static void turn(void * user, uint32_t id, double at) {
    switch (id) {
        case kKnobMode:

            if ((int)lround(at * (eModes - 1)) != gMode) {
                set_mode(user, (int)lround(at * (eModes - 1)));
            }
            break;

        case kKnobInstrument:
            gInstrument = (int)lround(at * (COUNT(kTracks) - 1));
            break;

        case kSwitchBasic:
        {
            int place = (int)lround(at * 2.0), part = half();

            if (place != 1) {
                dsg_edit_variation(x8_seq(user), part + (place / 2));
            }
            dsg_set_chain(x8_seq(user), (uint8_t)(((place == 1) ? 3u : (1u << (place / 2))) << part));
            break;
        }
        case kSwitchFill:
            gFill       = (at >= 0.5) ? 1 : 0;
            break;

        case kSwitchScale:
            synthlib_front_panel_edit(user, kSeqScale, kScales[(int)lround(at * 3.0) & 3] / 3.0);
            break;

        default:
            break;
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {   // notes §2
    tDsPlug * seq   = x8_seq(user);
    int       track = kTracks[gInstrument];

    (void)group;
    (void)values;

    if (id == kPressStart) {
        dsq_play(seq, !atomic_load(&seq->seq.running));
    } else if (id == kPressClear) {
        if (gMode == eModeClear) {
            dsg_clear(seq, x8_rand(user), -2);
        } else {
            gLastStep = writes() && !gLastStep;
        }
    } else if ((id >= kPressStep) && (id < kPressStep + DSEQ_STEPS)) {
        int step = (int)(id - kPressStep);

        if (!writes()) {
            slpb_load_second(user, step + 1);
        } else if (gLastStep) {
            dsg_set_last_step(seq, step);
            gLastStep = false;
        } else {
            dsg_set_step(seq, track, step, (dsg_step(seq, track, step) == eDsOff) ? eDsOn : eDsOff);
        }
    }
}

static void hold(void * user, uint32_t id, const int32_t * group, bool down) {   // the fill plays while TAP is held
    (void)group;

    if (id == kPressTap) {
        gBeforeFill = down ? dsg_chain(x8_seq(user)) : gBeforeFill;
        dsg_set_chain(x8_seq(user), down ? (uint8_t)(1u << (4 + gFill)) : gBeforeFill);
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    tDsPlug * seq     = x8_seq(user);
    bool      running = atomic_load(&seq->seq.running);
    int       track   = kTracks[gInstrument];
    int       playing = running ? atomic_load(&seq->seq.shownVar[(track < 0) ? 0 : track]) : dsg_variation();

    (void)group;
    (void)values;

    switch (id) {
        case kPressClear:
            return gLastStep;

        case kLedA:
        case kLedB:
            return (playing >= 0) && ((playing & 1) == (int)(id - kLedA));

        case kLedFirst:
        case kLedSecond:
            return (playing >= 0) && (((playing >> 1) & 1) == (int)(id - kLedFirst));

        default:

            if ((id >= kLedStep) && (id < kLedStep + DSEQ_STEPS)) {
                int  step = (int)(id - kLedStep);
                bool now  = running && (atomic_load(&seq->seq.shownStep[(track < 0) ? 0 : track]) == step);

                if (gLastStep) {
                    return dsg_last_step(seq) == step;
                }
                return (writes() ? (dsg_step(seq, track, step) != eDsOff) : (x8_preset_slot(user, 1) == step + 1)) != now;
            }
            return false;
    }
}

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {   // what has no parameter and no legend of its own
    {eSynthLibFrontSelector, kKnobMode, kKnobMode, "MODE\nWhat the step keys do. The two WRITE places write the pattern's first and second part; MANUAL PLAY and PLAY make the keys pick patterns; PATTERN CLEAR lets the red button empty the pattern."},
    {eSynthLibFrontSelector, kKnobInstrument, kKnobInstrument, "INSTRUMENT SELECT\nThe drum the step keys write. AC is the accent, which makes every drum on that step louder."},
    {eSynthLibFrontSelector, kKnobFill, kKnobFill, "AUTO FILL IN\nOnly on the instrument itself. Here a fill plays while TAP is held."},
    {eSynthLibFrontSlider, kSwitchBasic, kSwitchBasic, "BASIC VARIATION\nPlays the pattern's A version, its B version, or the two in turn."},
    {eSynthLibFrontSlider, kSwitchFill, kSwitchFill, "I/F VARIATION\nWhich of the two fills TAP plays."},
    {eSynthLibFrontSlider, kSwitchScale, kSwitchScale, "PRE-SCALE\nThe length of each step: 1/8 triplets, 1/16 triplets, 1/16 or 1/32."},
    {eSynthLibFrontKnob, OWN, OWN, "TEMPO\nThe tempo is the host's, and is set there."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gX8FrontPanel = {
    .x             = PANEL_X,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .knobSize      =                    27.0,
    .buttonW       =                    28.0,
    .buttonH       =                    50.0,
    .ledSize       =                     7.0,
    .textH         =                     6.0,
    .textMinH      =                     3.6,
    .knobStyle     = eSynthLibFrontKnobsLine,
    .metalButtons  = true,
    .valueTags     = true,
    .buttonColour  = CREAM,
    .litColour     =                0xFF2A20,
    .dimInk        =                0x808488,
    .shiftInk      = GREY,
    .displayValues =                       1,
    .shiftGroup    =                      -1,
    .knob          = knob,
    .press         = press,
    .hold          = hold,
    .lit           = lit,
    .own           = own,
    .turn          = turn,
    .tips          = kTips,
    .tipCount      = COUNT(kTips),
};
