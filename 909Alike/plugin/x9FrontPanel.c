/*
 * 909Alike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/x9FrontPanel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "x9FrontPanel.h"
#include "x9Plugin.h"
#include "drumSeqGrid.h"
#include "synthlibPresetBar.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define OWN           SYNTHLIB_FRONT_OWN
#define SCALE         (0.885)              // notes §1
#define PANEL_X       (83.0)
#define PANEL_Y       (90.0)
#define PANEL_LEFT    (45.0)

#define BODY          (0xE2E0D9)
#define BLUE          (0x3C4766)
#define ORANGE        (0xF28A48)
#define INK           (0x2E3242)
#define KEY           (0xD6D4C8)
#define KNOB          (0x3E424E)
#define SHUFFLES      (7)                  // SHUFFLE/FLAM's keys: 1 to 7 the shuffle, 9 to 16 the flam
#define FLAMS         (8)
#define GROUP         (16)                 // patterns to a PATTERN PLAY button

enum {
    kPressStart = 0,
    kPressStop,
    kPressGroup,
    kPressTempo = kPressGroup + 3,
    kPressBack,
    kPressForward,
    kPressAccent,
    kPressLast,
    kPressScale,
    kPressShuffle,
    kPressClear,
    kPressSelect,
    kPressShift,
    kLedScale,
    kPressStep = kLedScale + 4,
    kLedStep   = kPressStep + DSEQ_STEPS
};
enum {kKnobHats = 1000};
enum {
    eKeysNone,
    eKeysLast,
    eKeysShuffle,
    eKeysSelect
};                                                                                           // what the main keys do next, notes §2

static const int8_t kTracks[DSEQ_STEPS] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 6, 7, 8, 9, 10}; // the main keys', under INSTRUMENT SELECT
static const int    kScales[]           = {3, 2, 1, 0};                                      // the rows from the top: 1/16T, 1/8T, 1/32, 1/16

static int          gTrack, gGroup, gKeys;                                                   // the machine's own; gTrack -1 the total accent
static bool         gWrite = true, gShift, gTempo;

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
#define DIAL(x, y, w, id, plain)     {eSynthLibFrontKnob, id, x, y, w, 0, NULL, NULL, INK, ORANGE, eSynthLibFrontNothing, plain, 0}
#define KEYCAP(x, y, w, fill, id, name)  ROUND((x) - 23, (y) - 23, 46, 46, 0x4A453E, 2), PUSH(x, y, (w) * SCALE, (w) * SCALE, fill, id, name)
#define WINDOW(x, y, w, h, id)       {eSynthLibFrontLed, id, x, y, w, h, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define SMALL(x, y, id, name)        PLATE((x) - 11, (y) - 11, 22, 22, 0x4A453E), PUSH(x, y, 16, 16, KEY, id, name), LED(x, y, 6, id)
#define SMALLDEAD(x, y, name)        PLATE((x) - 11, (y) - 11, 22, 22, 0x4A453E), DEAD(x, y, 16, 16, KEY, name), {eSynthLibFrontLed, 0, x, y, 6, 0, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0}

static const tSynthLibFrontPart kParts[] = {
    PLATE(45, 2, 1191, 694, 0x74766C), ROUND(60, 2, 1160, 694, BODY, 6), FIT(252, 208, 270, 42, "909Alike", BLUE), FIT(1012, 221, 230, 18, "CIRCUIT MODELLED", BLUE),
    PLATE(130, 245, 81, 14, BLUE),
    FIT(170.5, 252, 73, 8.0, "TOTAL ACCENT", ORANGE),
    PLATE(216, 245, 110, 14, BLUE),
    FIT(271.0, 252, 102, 8.0, "BASS DRUM", ORANGE),
    PLATE(330, 245, 110, 14, BLUE),
    FIT(385.0, 252, 102, 8.0, "SNARE DRUM", ORANGE),
    PLATE(443, 245, 109, 14, BLUE),
    FIT(497.5, 252, 101, 8.0, "LOW TOM", ORANGE),
    PLATE(556, 245, 110, 14, BLUE),
    FIT(611.0, 252, 102, 8.0, "MID TOM", ORANGE),
    PLATE(668, 245, 110, 14, BLUE),
    FIT(723.0, 252, 102, 8.0, "HI TOM", ORANGE),
    PLATE(781, 245, 110, 14, BLUE),
    PLATE(895, 245, 110, 14, BLUE),
    FIT(950.0, 252, 102, 8.0, "HI HAT", ORANGE),
    PLATE(1009, 245, 116, 14, BLUE),
    FIT(1067.0, 252, 108, 8.0, "CYMBAL", ORANGE),
    FIT(808, 252, 50, 8.0, "RIM SHOT", ORANGE), FIT(860, 252, 56, 8.0, "HAND CLAP", ORANGE),
    LINE(127, 244, 127, 380, INK),
    LINE(213.5, 244, 213.5, 380, INK),
    LINE(327.5, 244, 327.5, 380, INK),
    LINE(441, 244, 441, 380, INK),
    LINE(553.5, 244, 553.5, 380, INK),
    LINE(666.5, 244, 666.5, 380, INK),
    LINE(779.5, 244, 779.5, 380, INK),
    LINE(893, 244, 893, 380, INK),
    LINE(1006.5, 244, 1006.5, 380, INK),
    LINE(1126, 244, 1126, 380, INK),
    DIAL(167, 346, 31, kAccent, 0),
    FIT(243, 273, 50, 5.6, "TUNE", INK), DIAL(243, 297, 29, kBdTune, 0),
    FIT(295, 273, 50, 5.6, "LEVEL", INK), DIAL(295, 297, 29, kBdLevel, 0),
    FIT(243, 324, 50, 5.6, "ATTACK", INK), DIAL(243, 348, 29, kBdAttack, 0),
    FIT(295, 324, 50, 5.6, "DECAY", INK), DIAL(295, 348, 29, kBdDecay, 0),
    FIT(356, 273, 50, 5.6, "TUNE", INK), DIAL(356, 297, 29, kSdTune, 0),
    FIT(408, 273, 50, 5.6, "LEVEL", INK), DIAL(408, 297, 29, kSdLevel, 0),
    FIT(356, 324, 50, 5.6, "TONE", INK), DIAL(356, 348, 29, kSdTone, 0),
    FIT(408, 324, 50, 5.6, "SNAPPY", INK), DIAL(408, 348, 29, kSdSnappy, 0),
    FIT(469, 273, 50, 5.6, "TUNE", INK), DIAL(469, 297, 29, kLtTune, 0),
    FIT(520, 273, 50, 5.6, "LEVEL", INK), DIAL(520, 297, 29, kLtLevel, 0),
    FIT(469, 324, 50, 5.6, "DECAY", INK), DIAL(469, 348, 29, kLtDecay, 0),
    FIT(582, 273, 50, 5.6, "TUNE", INK), DIAL(582, 297, 29, kMtTune, 0),
    FIT(634, 273, 50, 5.6, "LEVEL", INK), DIAL(634, 297, 29, kMtLevel, 0),
    FIT(582, 324, 50, 5.6, "DECAY", INK), DIAL(582, 348, 29, kMtDecay, 0),
    FIT(695, 273, 50, 5.6, "TUNE", INK), DIAL(695, 297, 29, kHtTune, 0),
    FIT(747, 273, 50, 5.6, "LEVEL", INK), DIAL(747, 297, 29, kHtLevel, 0),
    FIT(695, 324, 50, 5.6, "DECAY", INK), DIAL(695, 348, 29, kHtDecay, 0),
    FIT(809, 273, 50, 5.6, "LEVEL", INK), DIAL(809, 297, 29, kRsLevel, 0),
    FIT(861, 273, 50, 5.6, "LEVEL", INK), DIAL(861, 297, 29, kCpLevel, 0),
    FIT(975, 273, 50, 5.6, "LEVEL", INK), DIAL(975, 297, 29, kKnobHats, 0),
    FIT(922, 324, 50, 5.6, "CH DECAY", INK), DIAL(922, 348, 29, kChDecay, 0),
    FIT(975, 324, 50, 5.6, "OH DECAY", INK), DIAL(975, 348, 29, kOhDecay, 0),
    FIT(1037, 273, 50, 5.6, "LEVEL", INK), DIAL(1037, 297, 29, kCrLevel, 0),
    FIT(1090, 273, 50, 5.6, "LEVEL", INK), DIAL(1090, 297, 29, kRdLevel, 0),
    FIT(1037, 324, 50, 5.6, "CRASH TUNE", INK), DIAL(1037, 348, 29, kCrTune, 0),
    FIT(1090, 324, 50, 5.6, "RIDE TUNE", INK), DIAL(1090, 348, 29, kRdTune, 0),
    FIT(162, 405, 40, 6.4, "START", INK), KEYCAP(163, 443, 40, 0xF4EEE0, kPressStart, "START"), FIT(224, 405, 54, 6.4, "STOP/CONT", INK), KEYCAP(224, 443, 40, 0xF4EEE0, kPressStop, "STOP/CONT"),
    FIT(323, 405, 70, 6.4, "MEAS/TEMPO", INK), PLATE(273, 419, 99, 49, 0x3A0A12), {eSynthLibFrontDigits, 0, 276, 422, 93, 43, NULL, NULL, 0xFF3A30, 0x5A1020, eSynthLibFrontNothing, 4, 0},
    FIT(433, 399, 36, 6.4, "TEMPO", INK), DIAL(430, 445, 48, OWN, 0), FIT(402, 480, 24, 5.6, "SLOW", INK), FIT(464, 480, 24, 5.6, "FAST", INK),
    FIT(559, 407, 60, 6.0, "TRACK PLAY", INK), FIT(676, 407, 64, 6.0, "PATTERN PLAY", INK),
    SMALLDEAD(514, 432, "TRACK PLAY 1"),
    FIT(514, 452, 26, 5.4, "1", INK),
    SMALLDEAD(543, 432, "TRACK PLAY 2"),
    FIT(543, 452, 26, 5.4, "2", INK),
    SMALLDEAD(572, 432, "TRACK PLAY 3"),
    FIT(572, 452, 26, 5.4, "3", INK),
    SMALLDEAD(602, 432, "TRACK PLAY 4"),
    FIT(602, 452, 26, 5.4, "4", INK),
    SMALL(646, 432, kPressGroup, "PATTERN PLAY 1"),
    FIT(646, 452, 26, 5.4, "1", INK),
    SMALL(675, 432, kPressGroup + 1, "PATTERN PLAY 2"),
    FIT(675, 452, 26, 5.4, "2", INK),
    SMALL(705, 432, kPressGroup + 2, "PATTERN PLAY 3"),
    FIT(705, 452, 26, 5.4, "3", INK),
    SMALLDEAD(735, 432, "EXT INST"),
    SMALL(778, 432, kPressTempo, "TEMPO"),
    FIT(778, 452, 26, 5.4, "STEP", INK),
    SMALL(808, 432, kPressBack, "BACK"),
    FIT(808, 452, 26, 5.4, "TAP", INK),
    SMALL(838, 432, kPressForward, "FWD"),
    FIT(838, 452, 26, 5.4, "I", INK),
    SMALLDEAD(867, 432, "AVAILABLE MEAS."),
    FIT(867, 452, 26, 5.4, "II", INK),
    SMALLDEAD(902, 432, "CYCLE/GUIDE"),
    SMALLDEAD(931, 432, "TAPE SYNC"),
    FIT(779, 408, 28, 5.0, "TEMPO", INK),
    FIT(808, 408, 28, 5.0, "BACK", INK),
    FIT(838, 408, 28, 5.0, "FWD", INK),
    FIT(867, 405, 28, 5.0, "AVAILABLE", INK),
    FIT(867, 412, 28, 5.0, "MEAS.", INK),
    FIT(902, 405, 28, 5.0, "CYCLE", INK),
    FIT(902, 412, 28, 5.0, "/GUIDE", INK),
    FIT(932, 405, 28, 5.0, "TAPE", INK),
    FIT(932, 412, 28, 5.0, "SYNC", INK),
    PLATE(503, 460, 112, 16, ORANGE),
    FIT(559.0, 468, 110, 6.4, "TRACK WRITE", BLUE),
    PLATE(636, 460, 82, 16, ORANGE),
    FIT(677.0, 468, 80, 6.4, "PATTERN WRITE", BLUE),
    PLATE(724, 460, 23, 16, ORANGE),
    FIT(735.5, 464.5, 21, 5.0, "EXT", BLUE),
    FIT(735.5, 471.5, 21, 5.0, "INST", BLUE),
    PLATE(767, 460, 54, 16, ORANGE),
    FIT(794.0, 464.5, 52, 5.0, "PATTERN WRITE", BLUE),
    FIT(794.0, 471.5, 52, 5.0, "MODE", BLUE),
    PLATE(827, 460, 53, 16, ORANGE),
    FIT(853.5, 468, 51, 6.4, "BANK", BLUE),
    PLATE(891, 460, 24, 16, ORANGE),
    FIT(903.0, 464.5, 22, 5.0, "LAST", BLUE),
    FIT(903.0, 471.5, 22, 5.0, "MEAS.", BLUE),
    PLATE(920, 460, 25, 16, ORANGE),
    FIT(932.5, 464.5, 23, 5.0, "TEMPO", BLUE),
    FIT(932.5, 471.5, 23, 5.0, "MODE", BLUE),
    FIT(989, 406, 48, 6.0, "CARTRIDGE", INK), FIT(989, 414, 34, 6.0, "/ENTER", INK), KEYCAP(989, 446, 38, KEY, kPressAccent, "TOTAL ACCENT"), WINDOW(989, 435, 13, 6, kPressAccent), FIT(989, 481, 58, 6.0, "TOTAL ACCENT", INK),
    FIT(1087, 403, 44, 6.4, "VOLUME", INK), DIAL(1089, 450, 48, kVolume, 0), FIT(1058, 484, 16, 5.6, "MIN", INK), FIT(1118, 484, 18, 5.6, "MAX", INK),
    LINE(124.5, 485, 205, 485, INK), LINE(124.5, 485, 124.5, 664, INK), LINE(124.5, 664, 205, 664, INK), LINE(205, 485, 205, 664, INK),
    SMALL(149, 511, kPressLast, "LAST STEP"),
    FIT(148.5, 529.0, 40, 5.0, "LAST STEP", INK),
    SMALL(186, 511, kPressScale, "SCALE"),
    FIT(185.5, 529.0, 32, 5.0, "SCALE", INK),
    SMALL(149, 556, kPressShuffle, "SHUFFLE/FLAM"),
    FIT(148.5, 574.0, 40, 5.0, "SHUFFLE", INK),
    FIT(148.5, 580.5, 40, 5.0, "/FLAM", INK),
    SMALL(186, 556, kPressClear, "CLEAR"),
    FIT(185.5, 574.0, 32, 5.0, "CLEAR", INK),
    SMALL(149, 600, kPressSelect, "INSTRUMENT SELECT"),
    FIT(148.5, 618.0, 40, 5.0, "INSTRUMENT", INK),
    FIT(148.5, 624.5, 40, 5.0, "SELECT", INK),
    SMALL(186, 600, kPressShift, "SHIFT"), PLATE(174, 616, 23, 11, ORANGE), FIT(185.5, 621.5, 21, 5.6, "SHIFT", BLUE),
    PLATE(206, 487, 346, 14, BLUE),
    PLATE(553.5, 487, 338.5, 14, BLUE),
    PLATE(893.5, 487, 228.5, 14, BLUE),
    LED(216, 494.0, 6, kLedScale + 0),
    PLATE(206, 505, 177, 14.5, BLUE),
    PLATE(384.5, 505, 167.5, 14.5, BLUE),
    PLATE(553.5, 505, 167.5, 14.5, BLUE),
    PLATE(722.5, 505, 169.5, 14.5, BLUE),
    PLATE(893.5, 505, 169.5, 14.5, BLUE),
    PLATE(1064.5, 505, 57.5, 14.5, BLUE),
    LED(216, 512.25, 6, kLedScale + 1),
    PLATE(206, 523, 458, 15, BLUE),
    PLATE(665.5, 523, 456.5, 15, BLUE),
    LED(216, 530.5, 6, kLedScale + 2),
    PLATE(206, 542, 232, 15, BLUE),
    PLATE(439.5, 542, 224.5, 15, BLUE),
    PLATE(665.5, 542, 226.5, 15, BLUE),
    PLATE(893.5, 542, 228.5, 15, BLUE),
    LED(216, 549.5, 6, kLedScale + 3),
    EIGHTH(240.0, 494, 0xF2F2EE),
    EIGHTH(353.5, 494, 0xF2F2EE),
    EIGHTH(467.0, 494, 0xF2F2EE),
    EIGHTH(580.5, 494, 0xF2F2EE),
    EIGHTH(694.0, 494, 0xF2F2EE),
    EIGHTH(807.5, 494, 0xF2F2EE),
    EIGHTH(921.0, 494, 0xF2F2EE),
    EIGHTH(1034.5, 494, 0xF2F2EE),
    LINE(234, 492, 240, 489, 0xF2F2EE), LINE(240, 489, 491, 489, 0xF2F2EE), LINE(491, 489, 497, 492, 0xF2F2EE),
    LINE(574, 492, 580, 489, 0xF2F2EE), LINE(580, 489, 832, 489, 0xF2F2EE), LINE(832, 489, 838, 492, 0xF2F2EE),
    EIGHTH(240.0, 513, 0xF2F2EE),
    EIGHTH(296.8, 513, 0xF2F2EE),
    EIGHTH(353.5, 513, 0xF2F2EE),
    EIGHTH(410.2, 513, 0xF2F2EE),
    EIGHTH(467.0, 513, 0xF2F2EE),
    EIGHTH(523.8, 513, 0xF2F2EE),
    EIGHTH(580.5, 513, 0xF2F2EE),
    EIGHTH(637.2, 513, 0xF2F2EE),
    EIGHTH(694.0, 513, 0xF2F2EE),
    EIGHTH(750.8, 513, 0xF2F2EE),
    EIGHTH(807.5, 513, 0xF2F2EE),
    EIGHTH(864.2, 513, 0xF2F2EE),
    EIGHTH(921.0, 513, 0xF2F2EE),
    EIGHTH(977.8, 513, 0xF2F2EE),
    EIGHTH(1034.5, 513, 0xF2F2EE),
    EIGHTH(1091.2, 513, 0xF2F2EE),
    LINE(234, 510, 240, 507, 0xF2F2EE), LINE(240, 507, 360, 507, 0xF2F2EE), LINE(360, 507, 366, 510, 0xF2F2EE),
    LINE(404, 510, 410, 507, 0xF2F2EE), LINE(410, 507, 530, 507, 0xF2F2EE), LINE(530, 507, 536, 510, 0xF2F2EE),
    LINE(574, 510, 580, 507, 0xF2F2EE), LINE(580, 507, 700, 507, 0xF2F2EE), LINE(700, 507, 706, 510, 0xF2F2EE),
    LINE(745, 510, 751, 507, 0xF2F2EE), LINE(751, 507, 870, 507, 0xF2F2EE), LINE(870, 507, 876, 510, 0xF2F2EE),
    LINE(915, 510, 921, 507, 0xF2F2EE), LINE(921, 507, 1040, 507, 0xF2F2EE), LINE(1040, 507, 1046, 510, 0xF2F2EE),
    NOTE(240.0, 530, 0xF2F2EE),
    NOTE(694.0, 530, 0xF2F2EE),
    NOTE(240.0, 549, 0xF2F2EE),
    NOTE(467.0, 549, 0xF2F2EE),
    NOTE(694.0, 549, 0xF2F2EE),
    NOTE(921.0, 549, 0xF2F2EE),
    LINE(240, 562, 1091, 562, INK), PLATE(215, 634, 902, 13, BLUE),
    FIT(240.0, 570, 20, 7.0, "1", INK), KEYCAP(240.0, 602, 40, KEY, kPressStep + 0, "STEP KEY"), WINDOW(240.0, 590, 14, 6, kLedStep + 0), FIT(240.0, 640.5, 46, 7.0, "1", 0xF2F2EE),
    FIT(296.8, 570, 20, 7.0, "2", INK), KEYCAP(296.8, 602, 40, KEY, kPressStep + 1, "STEP KEY"), WINDOW(296.8, 590, 14, 6, kLedStep + 1), FIT(296.8, 640.5, 46, 7.0, "2", 0xF2F2EE),
    LINE(325.1, 564, 325.1, 630, INK),
    FIT(353.5, 570, 20, 7.0, "3", INK), KEYCAP(353.5, 602, 40, KEY, kPressStep + 2, "STEP KEY"), WINDOW(353.5, 590, 14, 6, kLedStep + 2), FIT(353.5, 640.5, 46, 7.0, "3", 0xF2F2EE),
    FIT(410.2, 570, 20, 7.0, "4", INK), KEYCAP(410.2, 602, 40, KEY, kPressStep + 3, "STEP KEY"), WINDOW(410.2, 590, 14, 6, kLedStep + 3), FIT(410.2, 640.5, 46, 7.0, "4", 0xF2F2EE),
    LINE(438.6, 564, 438.6, 630, INK),
    FIT(467.0, 570, 20, 7.0, "5", INK), KEYCAP(467.0, 602, 40, KEY, kPressStep + 4, "STEP KEY"), WINDOW(467.0, 590, 14, 6, kLedStep + 4), FIT(467.0, 640.5, 46, 7.0, "5", 0xF2F2EE),
    FIT(523.8, 570, 20, 7.0, "6", INK), KEYCAP(523.8, 602, 40, KEY, kPressStep + 5, "STEP KEY"), WINDOW(523.8, 590, 14, 6, kLedStep + 5), FIT(523.8, 640.5, 46, 7.0, "6", 0xF2F2EE),
    LINE(552.1, 564, 552.1, 630, INK),
    FIT(580.5, 570, 20, 7.0, "7", INK), KEYCAP(580.5, 602, 40, KEY, kPressStep + 6, "STEP KEY"), WINDOW(580.5, 590, 14, 6, kLedStep + 6), FIT(580.5, 640.5, 46, 7.0, "7", 0xF2F2EE),
    FIT(637.2, 570, 20, 7.0, "8", INK), KEYCAP(637.2, 602, 40, KEY, kPressStep + 7, "STEP KEY"), WINDOW(637.2, 590, 14, 6, kLedStep + 7), FIT(637.2, 640.5, 46, 7.0, "8", 0xF2F2EE),
    LINE(665.6, 564, 665.6, 630, INK),
    FIT(694.0, 570, 20, 7.0, "9", INK), KEYCAP(694.0, 602, 40, KEY, kPressStep + 8, "STEP KEY"), WINDOW(694.0, 590, 14, 6, kLedStep + 8), FIT(694.0, 640.5, 46, 7.0, "9", 0xF2F2EE),
    FIT(750.8, 570, 20, 7.0, "10", INK), KEYCAP(750.8, 602, 40, KEY, kPressStep + 9, "STEP KEY"), WINDOW(750.8, 590, 14, 6, kLedStep + 9), FIT(750.8, 640.5, 46, 7.0, "0", 0xF2F2EE),
    LINE(779.1, 564, 779.1, 630, INK),
    FIT(807.5, 570, 20, 7.0, "11", INK), KEYCAP(807.5, 602, 40, KEY, kPressStep + 10, "STEP KEY"), WINDOW(807.5, 590, 14, 6, kLedStep + 10), FIT(807.5, 640.5, 46, 7.0, "COPY", 0xF2F2EE),
    FIT(864.2, 570, 20, 7.0, "12", INK), KEYCAP(864.2, 602, 40, KEY, kPressStep + 11, "STEP KEY"), WINDOW(864.2, 590, 14, 6, kLedStep + 11), FIT(864.2, 640.5, 46, 7.0, "INS", 0xF2F2EE),
    LINE(892.6, 564, 892.6, 630, INK),
    FIT(921.0, 570, 20, 7.0, "13", INK), KEYCAP(921.0, 602, 40, KEY, kPressStep + 12, "STEP KEY"), WINDOW(921.0, 590, 14, 6, kLedStep + 12), FIT(921.0, 640.5, 46, 7.0, "DEL", 0xF2F2EE),
    FIT(977.8, 570, 20, 7.0, "14", INK), KEYCAP(977.8, 602, 40, KEY, kPressStep + 13, "STEP KEY"), WINDOW(977.8, 590, 14, 6, kLedStep + 13), FIT(977.8, 640.5, 46, 7.0, "SAVE", 0xF2F2EE),
    LINE(1006.1, 564, 1006.1, 630, INK),
    FIT(1034.5, 570, 20, 7.0, "15", INK), KEYCAP(1034.5, 602, 40, KEY, kPressStep + 14, "STEP KEY"), WINDOW(1034.5, 590, 14, 6, kLedStep + 14), FIT(1034.5, 640.5, 46, 7.0, "VERIFY", 0xF2F2EE),
    FIT(1091.2, 570, 20, 7.0, "16", INK), KEYCAP(1091.2, 602, 40, KEY, kPressStep + 15, "STEP KEY"), WINDOW(1091.2, 590, 14, 6, kLedStep + 15), FIT(1091.2, 640.5, 46, 7.0, "LOAD", 0xF2F2EE),
    ROUND(215.0, 651, 105, 14, INK, 3), ROUND(215.9, 651.9, 103.2, 12.2, BODY, 3),
    FIT(267.5, 658, 90, 7.0, "BASS DRUM", INK),
    ROUND(328.5, 651, 105, 14, INK, 3), ROUND(329.4, 651.9, 103.2, 12.2, BODY, 3),
    FIT(381.0, 658, 90, 7.0, "SNARE DRUM", INK),
    ROUND(442.0, 651, 105, 14, INK, 3), ROUND(442.9, 651.9, 103.2, 12.2, BODY, 3),
    FIT(494.5, 658, 90, 7.0, "LOW TOM", INK),
    ROUND(555.5, 651, 105, 14, INK, 3), ROUND(556.4, 651.9, 103.2, 12.2, BODY, 3),
    FIT(608.0, 658, 90, 7.0, "MID TOM", INK),
    ROUND(669.0, 651, 105, 14, INK, 3), ROUND(669.9, 651.9, 103.2, 12.2, BODY, 3),
    FIT(721.5, 658, 90, 7.0, "HI TOM", INK),
    ROUND(782.5, 651, 105, 14, INK, 3), ROUND(783.4, 651.9, 103.2, 12.2, BODY, 3),
    ROUND(896.0, 651, 105, 14, INK, 3), ROUND(896.9, 651.9, 103.2, 12.2, BODY, 3),
    ROUND(1009.5, 651, 105, 14, INK, 3), ROUND(1010.4, 651.9, 103.2, 12.2, BODY, 3),
    FIT(807.5, 658, 44, 6.4, "RIM SHOT", INK),
    FIT(864.2, 658, 44, 6.4, "HAND CLAP", INK),
    FIT(921.0, 658, 44, 6.4, "CLOSED", INK),
    FIT(977.8, 658, 44, 6.4, "OPEN", INK),
    FIT(1034.5, 658, 44, 6.4, "CRASH", INK),
    FIT(1091.2, 658, 44, 6.4, "RIDE", INK),
    LINE(1126, 485, 1126, 668, INK),
};
/* *INDENT-ON* */

// ---- The panel's hooks -----------------------------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;
    (void)values;
    return (id == kKnobHats) ? OWN : id;
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    (void)user;

    if (id == kKnobHats) {   // one for the two hats, as the instrument has it
        out->steps = 255;
        out->at    = values[kOhLevel];
        out->reset = 180.0 / 255.0;
        synthlib_front_panel_text(kOhLevel, out->text, sizeof(out->text));
    } else {
        out->steps = 1;
        out->at    = 0.5;
        snprintf(out->text, sizeof(out->text), "HOST TEMPO");
    }
}

static void turn(void * user, uint32_t id, double at) {
    if (id == kKnobHats) {
        synthlib_front_panel_edit(user, kChLevel, at);
        synthlib_front_panel_edit(user, kOhLevel, at);
    }
}

static int scale_row(const double * values) {
    int scale = (int)lround(values[kSeqScale] * 3.0);

    for (int i = 0; i < (int)COUNT(kScales); i++) {
        if (kScales[i] == scale) {
            return i;
        }
    }

    return 0;
}

static int shuffle_key(const double * values) {
    return (int)lround(values[kSeqShuffle] * (SHUFFLES - 1));
}

static int flam_key(const double * values) {
    return (int)lround(values[kSeqFlam] * (FLAMS - 1));
}

static void press_key(void * user, int key) {   // a main key
    tDsPlug * seq = x9_seq(user);

    if (gKeys == eKeysSelect) {
        gTrack = kTracks[key];
        gKeys  = eKeysNone;
    } else if (gKeys == eKeysLast) {
        dsg_set_last_step(seq, key);
        gKeys = eKeysNone;
    } else if (gKeys == eKeysShuffle) {
        if (key < SHUFFLES) {
            synthlib_front_panel_edit(user, kSeqShuffle, round(25.0 * key / (SHUFFLES - 1)) / 25.0);
        } else if (key >= DSEQ_STEPS - FLAMS) {
            synthlib_front_panel_edit(user, kSeqFlam, round(45.0 * (key - (DSEQ_STEPS - FLAMS)) / (FLAMS - 1)) / 45.0);
        }
    } else if (gWrite) {   // off, on, soft
        static const uint8_t kNext[] = {eDsOn, eDsOff, eDsSoft};

        dsg_set_step(seq, gTrack, key, ((gTrack < 0) && (dsg_step(seq, gTrack, key) != eDsOff)) ? eDsOff : kNext[dsg_step(seq, gTrack, key) % 3]);
    } else {
        slpb_load_second(user, (gGroup * GROUP) + key + 1);
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {   // notes §2
    tDsPlug * seq   = x9_seq(user);
    bool      shift = gShift;

    (void)group;
    gShift = (id == kPressShift) && !shift;

    switch (id) {
        case kPressStart:
            dsq_play(seq, true);
            break;

        case kPressStop:
            dsq_play(seq, !atomic_load(&seq->seq.running));
            break;

        case kPressTempo:
            gTempo = !gTempo;
            break;

        case kPressBack:
        case kPressForward:
            dsg_edit_variation(seq, dsg_variation() + ((id == kPressForward) ? 1 : -1));
            break;

        case kPressAccent:
            gTrack = (gTrack < 0) ? 0 : -1;
            gKeys  = eKeysNone;
            break;

        case kPressScale:
            synthlib_front_panel_edit(user, kSeqScale, kScales[(scale_row(values) + 1) & 3] / 3.0);
            break;

        case kPressClear:
            dsg_clear(seq, x9_rand(user), shift ? -2 : gTrack);
            break;

        case kPressLast:
            gKeys  = (gKeys == eKeysLast) ? eKeysNone : eKeysLast;
            break;

        case kPressShuffle:
            gKeys  = (gKeys == eKeysShuffle) ? eKeysNone : eKeysShuffle;
            break;

        case kPressSelect:
            gKeys  = (gKeys == eKeysSelect) ? eKeysNone : eKeysSelect;
            break;

        default:

            if ((id >= kPressGroup) && (id < kPressGroup + 3)) {
                int chosen = (int)(id - kPressGroup);

                gWrite = shift || ((chosen == gGroup) && !gWrite);   // the lit one again goes back to writing
                gGroup = chosen;
                gKeys  = eKeysNone;
            } else if ((id >= kPressStep) && (id < kPressStep + DSEQ_STEPS)) {
                press_key(user, (int)(id - kPressStep));
            }
            break;
    }
}

static bool blink(double perSecond) {
    return fmod(synthlib_front_panel_time() * perSecond, 1.0) < 0.5;
}

static bool key_lit(void * user, int key, const double * values) {
    tDsPlug * seq   = x9_seq(user);
    int       shown = (gTrack < 0) ? 0 : gTrack;
    bool      now = atomic_load(&seq->seq.running) && (atomic_load(&seq->seq.shownStep[shown]) == key), on;

    if (gKeys == eKeysSelect) {
        return kTracks[key] == gTrack;
    }

    if (gKeys == eKeysLast) {
        return dsg_last_step(seq) == key;
    }

    if (gKeys == eKeysShuffle) {
        return (shuffle_key(values) == key) || (flam_key(values) == key - (DSEQ_STEPS - FLAMS));
    }

    if (gWrite) {   // a soft one flickers
        uint8_t level = dsg_step(seq, gTrack, key);

        on = (level == eDsOn) || ((level == eDsSoft) && blink(8.0));
    } else {
        on = x9_preset_slot(user, 1) == (gGroup * GROUP) + key + 1;
    }
    return on != now;
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;

    switch (id) {
        case kPressTempo:
            return gTempo;

        case kPressAccent:
            return gTrack < 0;

        case kPressLast:
            return gKeys == eKeysLast;

        case kPressShuffle:
            return gKeys == eKeysShuffle;

        case kPressSelect:
            return gKeys == eKeysSelect;

        case kPressShift:
            return gShift;

        default:

            if ((id >= kPressGroup) && (id < kPressGroup + 3)) {   // blinking while the keys write
                return ((int)(id - kPressGroup) == gGroup) && (!gWrite || blink(2.0));
            }

            if ((id >= kLedScale) && (id < kLedScale + 4)) {
                return scale_row(values) == (int)(id - kLedScale);
            }
            return (id >= kLedStep) && (id < kLedStep + DSEQ_STEPS) && key_lit(user, (int)(id - kLedStep), values);
    }
}

static void digits(void * user, uint32_t id, const double * values, char * out, size_t len) {   // the tempo, else the drum and its variation, else the pattern
    static const char *const kShort[] = {"bd", "Sd", "Lt", "nt", "Ht", "rS", "CP", "CH", "oH", "Cr", "rd"};

    (void)id;
    (void)values;

    if (gTempo) {
        snprintf(out, len, "%.0f", x9_seq(user)->seq.tempo);
    } else if (gWrite) {
        snprintf(out, len, "%s %c", (gTrack < 0) ? "AC" : kShort[gTrack], "AbCdEFGH"[dsg_variation()]);
    } else {
        snprintf(out, len, "P%3d", x9_preset_slot(user, 1));
    }
}

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {   // what has no parameter and no legend of its own
    {eSynthLibFrontKnob, kKnobHats, kKnobHats, "HI HAT LEVEL\nHow loud the closed and open hats are, the two together."},
    {eSynthLibFrontKnob, OWN, OWN, "TEMPO\nThe tempo is the host's, and is set there."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gX9FrontPanel = {
    .x             = PANEL_X,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .knobSize      =                    29.0,
    .buttonW       =                    16.0,
    .buttonH       =                    16.0,
    .ledSize       =                     6.0,
    .textH         =                     6.0,
    .textMinH      =                     3.6,
    .knobStyle     = eSynthLibFrontKnobsLine,
    .metalButtons  = true,
    .valueTags     = true,
    .buttonColour  = KEY,
    .knobColour    = KNOB,
    .litColour     =                0xFF2A20,
    .dimInk        =                0x8A8C94,
    .shiftInk      = INK,
    .displayValues =                       1,
    .shiftGroup    =                      -1,
    .knob          = knob,
    .press         = press,
    .lit           = lit,
    .own           = own,
    .turn          = turn,
    .digits        = digits,
    .tips          = kTips,
    .tipCount      = COUNT(kTips),
};
