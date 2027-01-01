/*
 * 303Alike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/a303FrontPanel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "a303FrontPanel.h"
#include "a303Params.h"
#include "synthlibPanelUi.h"
#include "synthlibPresetBar.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE          SYNTHLIB_FRONT_NONE
#define OWN           SYNTHLIB_FRONT_OWN
#define SCALE         (0.69)              // notes §1
#define PANEL_X       (16.0)
#define PANEL_Y       (83.0)
#define PANEL_LEFT    (10.0)

#define SILVER        (0xCBCAC6)
#define FACE          (0xD9D8D4)
#define GROOVE        (0x8E8D8A)
#define INK           (0x17171A)
#define PALE          (0xF0F0EE)
#define RED           (0xF05030)
#define METAL         (0xB4ACA2)
#define LOWEST        (36)                // notes §3: the keys' C
#define WHITES        (8)
#define SECTIONS      (2)
#define TEMPO_SIZE    (54.0)
#define TRANSPOSE     (kSeqFirst + eMseqPTranspose)

enum {
    kTempo,
    kGroup,
    kMode,
    kWave,
    kFirstKnob
};
enum {
    kClear,
    kRun,
    kPitch,
    kFunction,
    kBack,
    kNext,
    kDown,
    kUp,
    kKeyAccent,
    kKeySlide,
    kKeyWhite,
    kKeyBlack = kKeyWhite + WHITES,
    kLedRun   = kKeyBlack + 5,
    kLedPitch,
    kLedNormal,
    kLedTime,
    kLedDown,
    kLedUp,
    kLedA,
    kLedB,
    kLedWhite,
    kLedBlack = kLedWhite + WHITES
};
enum {
    eTrackWrite,
    eTrackPlay,
    ePatternPlay,
    ePatternWrite,
    eModes
};

static const uint32_t kKnobs[]     = {kTuning, kCutoff, kResonance, kEnvMod, kDecay, kAccent, kVolume};
static const uint8_t  kWhiteNote[] = {0, 2, 4, 5, 7, 9, 11, 12};
static const uint8_t  kBlackNote[] = {1, 3, 6, 8, 10};

// ---- What is on it - notes §1 ----------------------------------------------------------------------------------

/* *INDENT-OFF* */   // hand-aligned
#define PLATE(x, y, w, h, fill)      {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define ROUND(x, y, w, h, fill, b)   {eSynthLibFrontRound, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, b}
#define RULE(x, y, x2, y2, ink)      {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 1}
#define THICK(x, y, x2, y2, ink)     {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, 2}
#define FIT(x, y, w, h, text, ink)   {eSynthLibFrontText, 0, x, y, w, h, text, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define NAME(x, y, w, text)          FIT(x, (y) - 5, w, 6.4, text, INK)
#define INVERSE(x, y, w, text)       PLATE((x) - ((w) / 2.0), (y) - 7, w, 14, INK), FIT(x, (y) - 5, (w) * SCALE, 6.6, text, PALE)
#define FRAMED(x, y, w, text)        BOX((x) - ((w) / 2.0), (y) - 8, w, 16), NAME(x, y, (w) * SCALE, text)
#define BOX(x, y, w, h)              RULE(x, y, (x) + (w), y, INK), RULE(x, (y) + (h), (x) + (w), (y) + (h), INK), RULE(x, y, x, (y) + (h), INK), RULE((x) + (w), y, (x) + (w), (y) + (h), INK)
#define DOT(x, y)                    ROUND((x) - 2, (y) - 2, 4, 4, INK, 2)
#define DIAL(x, id)                  {eSynthLibFrontKnob, id, x, 82, 0, 0, NULL, NULL, INK, 0, eSynthLibFrontNothing, 0, 0}
#define BIG(x, id)                   {eSynthLibFrontKnob, id, x, 231, TEMPO_SIZE, 0, NULL, NULL, INK, 0, eSynthLibFrontNothing, 0, 0}
#define TURN(x, id, from, sweep)     {eSynthLibFrontSelector, id, x, 231, TEMPO_SIZE, 0, NULL, NULL, INK, 0, eSynthLibFrontNothing, 180 + (from), sweep}
#define PUSH(x, y, w, h, id, name)   {eSynthLibFrontButton, id, x, y, w, h, name, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define DEAD(x, y, w, h, name)       {eSynthLibFrontButton, 0, x, y, w, h, name, NULL, 0, 0, eSynthLibFrontNothing, 0, 0}
#define KEY(x, y, id, name)          PUSH(x, y, 17.5, 35, id, name)
#define LED(x, y, id)                {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define DRAWN(x, y, w, h, points)    {eSynthLibFrontStroke, 0, x, y, w, h, points, NULL, INK, 0, eSynthLibFrontNothing, 0, 1}
#define QUAVER(x, y)                 ROUND((x) - 5, (y) + 3, 8, 7, INK, 3), RULE((x) + 2, (y) - 9, (x) + 2, (y) + 6, INK), RULE((x) + 2, (y) - 9, (x) + 7, (y) - 2, INK), RULE((x) + 2, (y) - 5, (x) + 7, (y) + 2, INK)

static const tSynthLibFrontPart kParts[] = {
    ROUND(10, 15, 1258, 603, GROOVE, 5), ROUND(11, 16, 1256, 600, SILVER, 5),
    THICK(14, 127, 1264, 127, GROOVE), RULE(14, 129, 1264, 129, PALE), THICK(14, 310, 1264, 310, GROOVE),
    PLATE(17, 314, 1245, 269, GROOVE), PLATE(19, 316, 1241, 265, 0xBAB9B5), PLATE(29, 323, 1222, 250, FACE), BOX(33, 330, 1217, 240),
    THICK(12, 585, 1266, 585, PALE),

    // the back's names and its switch
    NAME(70, 41, 40, "MIX IN"), NAME(156, 41, 46, "WAVEFORM"), NAME(259, 41, 40, "SYNC IN"),
    DRAWN(121, 25, 16, 7, "0950599099"), DRAWN(191, 25, 14, 7, "090050599990"),
    {eSynthLibFrontSlider, kWave, 156, 25, 24, 9, NULL, NULL, INK, METAL, eSynthLibFrontNothing, 0, 0},
    NAME(930, 41, 20, "CV"), NAME(985, 41, 28, "GATE"), NAME(1051, 41, 54, "HEADPHONE"), NAME(1125, 41, 40, "OUTPUT"), NAME(1196, 41, 34, "DC 9V"),
    THICK(327, 25, 327, 116, INK), THICK(909, 25, 909, 116, INK),
    FIT(1080, 72, 190, 23, "Bass Line", INK),

    NAME(383, 30, 60, "TUNING"), NAME(477, 30, 62, "CUT OFF FREQ"), NAME(571, 30, 60, "RESONANCE"), NAME(665, 30, 60, "ENV MOD"), NAME(759, 30, 60, "DECAY"), NAME(853, 30, 60, "ACCENT"),
    DIAL(383, kFirstKnob), DIAL(477, kFirstKnob + 1), DIAL(570, kFirstKnob + 2), DIAL(664, kFirstKnob + 3), DIAL(758, kFirstKnob + 4), DIAL(851, kFirstKnob + 5),

    // the middle
    FIT(194, 142, 60, 7.4, "TEMPO", INK), NAME(143, 283, 26, "SLOW"), NAME(242, 283, 26, "FAST"), BIG(192, kTempo),
    PLATE(306, 141, 51, 14, INK), FIT(332, 142, 34, 7.4, "TRACK", PALE), FIT(412, 142, 70, 7.4, "PATT.GROUP", INK),
    TURN(381, kGroup, -104, 180),
    DOT(327, 244), DOT(327, 217), DOT(341, 190), DOT(366, 175), DOT(398, 175), DOT(423, 190), DOT(437, 216),
    INVERSE(313, 244, 14, "1"), INVERSE(313, 217, 14, "2"), INVERSE(326, 190, 14, "3"), INVERSE(353, 170, 14, "4"), INVERSE(411, 170, 14, "5"), INVERSE(437, 190, 14, "6"), INVERSE(451, 216, 14, "7"),
    NAME(298, 231, 8, "I"), RULE(298, 224, 298, 217, INK), RULE(298, 217, 305, 217, INK), RULE(298, 239, 298, 244, INK), RULE(298, 244, 305, 244, INK),
    NAME(332, 170, 10, "II"), RULE(325, 170, 314, 170, INK), RULE(314, 170, 314, 190, INK), RULE(314, 190, 318, 190, INK), RULE(339, 170, 345, 170, INK),
    NAME(434, 170, 12, "III"), RULE(419, 170, 425, 170, INK), RULE(443, 170, 450, 170, INK), RULE(450, 170, 450, 190, INK), RULE(450, 190, 445, 190, INK),
    NAME(466, 232, 12, "IV"), RULE(459, 216, 466, 216, INK), RULE(466, 216, 466, 225, INK),
    FIT(570, 142, 60, 7.4, "MODE", INK), TURN(570, kMode, 45, 90),
    DOT(611, 190), DOT(625, 215), DOT(625, 245), DOT(611, 270),
    INVERSE(637, 190, 40, "WRITE"), INVERSE(649, 216, 32, "PLAY"), NAME(649, 246, 24, "PLAY"), NAME(638, 271, 28, "WRITE"),
    RULE(658, 190, 673, 190, INK), RULE(666, 216, 673, 216, INK), RULE(673, 190, 673, 216, INK), RULE(673, 203, 680, 203, INK), INVERSE(701, 203, 42, "TRACK"),
    RULE(666, 246, 673, 246, INK), RULE(659, 271, 673, 271, INK), RULE(673, 246, 673, 271, INK), RULE(673, 259, 679, 259, INK), NAME(706, 259, 36, "PATTERN"),
    FIT(884, 192, 170, 26, "303Alike", INK), THICK(762, 232, 1002, 232, INK), FIT(882, 238, 160, 11, "Circuit Modelled", INK),
    FIT(1109, 142, 60, 7.4, "VOLUME", INK), BIG(1108, kFirstKnob + 6), NAME(1030, 282, 60, "POWER SW OFF"), NAME(1157, 282, 22, "MAX"),

    // the lower panel: its ends
    THICK(159, 330, 159, 570, INK), RULE(33, 422, 159, 422, INK), THICK(1118, 330, 1118, 570, INK), RULE(1118, 422, 1250, 422, INK),
    FRAMED(55, 345, 28, "D.C."), FRAMED(113, 345, 78, "BAR RESET"), NAME(97, 369, 80, "PATTERN CLEAR"), DEAD(97, 396, 36, 17, "PATTERN CLEAR"),
    NAME(74, 438, 18, "RUN"), LED(97, 438, kLedRun), NAME(130, 438, 34, "BATTERY"), PUSH(96, 481, 54, 34, kRun, "RUN/STOP"), NAME(94, 527, 60, "RUN/STOP"),
    FRAMED(1179, 345, 28, "S."), NAME(1179, 369, 60, "BACK"), DEAD(1179, 396, 36, 17, "BACK"),
    FRAMED(1179, 439, 28, "D.S."), DEAD(1180, 481, 54, 34, "TAP"), FRAMED(1179, 527, 86, "WRITE/NEXT"), NAME(1180, 555, 60, "TAP"),

    // the keys
    PLATE(159, 330, 124, 92, INK), FIT(221, 336, 74, 7.4, "PITCH MODE", PALE), LED(221, 361, kLedPitch), PUSH(221, 396, 34, 17, kPitch, "PITCH MODE"),
    NAME(206, 438, 54, "FUNCTION"), LED(260, 438, kLedNormal), PUSH(194, 481, 17.5, 35, kFunction, "NORMAL MODE"), INVERSE(194, 528, 34, "BAR"),
    FIT(252, 456, 34, 5.6, "NORMAL", INK), FIT(252, 467, 34, 5.6, "MODE", INK),
    ROUND(232, 481, 609, 60, INK, 8), PLATE(283, 330, 568, 18, INK), PLATE(285, 348, 548, 167, 0xE9E8E4), PLATE(833, 348, 8, 180, INK), PLATE(841, 348, 10, 74, INK),
    FIT(262, 522, 36, 6.8, "PATTERN", RED), NAME(261, 557, 52, "SELECTOR"), INVERSE(354, 551, 30, "DEL"), INVERSE(423, 551, 30, "INS"),
    INVERSE(319, 557, 26, "1"), FIT(319, 522, 20, 7.4, "1", RED), INVERSE(388, 557, 26, "2"), FIT(388, 522, 20, 7.4, "2", RED), INVERSE(457, 557, 26, "3"), FIT(457, 522, 20, 7.4, "3", RED), INVERSE(526, 557, 26, "4"), FIT(526, 522, 20, 7.4, "4", RED), INVERSE(595, 557, 26, "5"), FIT(595, 522, 20, 7.4, "5", RED), INVERSE(664, 557, 26, "6"), FIT(664, 522, 20, 7.4, "6", RED), INVERSE(733, 557, 26, "7"), FIT(733, 522, 20, 7.4, "7", RED), INVERSE(801, 557, 26, "8"), FIT(801, 522, 20, 7.4, "8", RED),
    FIT(319, 335, 14, 6.4, "C", PALE), FIT(355, 335, 14, 6.4, "C#", PALE), FIT(389, 335, 14, 6.4, "D", PALE), FIT(423, 335, 14, 6.4, "D#", PALE), FIT(456, 335, 14, 6.4, "E", PALE), FIT(525, 335, 14, 6.4, "F", PALE), FIT(561, 335, 14, 6.4, "F#", PALE), FIT(594, 335, 14, 6.4, "G", PALE), FIT(629, 335, 14, 6.4, "G#", PALE), FIT(663, 335, 14, 6.4, "A", PALE), FIT(697, 335, 14, 6.4, "A#", PALE), FIT(732, 335, 14, 6.4, "B", PALE), FIT(800, 335, 14, 6.4, "C", PALE),
    RULE(354, 446, 354, 515, INK), RULE(423, 446, 423, 515, INK), RULE(491, 348, 491, 515, INK), RULE(560, 446, 560, 515, INK), RULE(629, 446, 629, 515, INK), RULE(698, 446, 698, 515, INK), RULE(767, 348, 767, 515, INK),
    PLATE(336, 348, 36, 98, INK), PLATE(405, 348, 36, 98, INK), PLATE(543, 348, 36, 98, INK), PLATE(611, 348, 36, 98, INK), PLATE(680, 348, 36, 98, INK),
    LED(354, 357, kLedBlack + 0), KEY(354, 399, kKeyBlack + 0, "BLACK KEY"), LED(423, 357, kLedBlack + 1), KEY(423, 399, kKeyBlack + 1, "BLACK KEY"), LED(561, 357, kLedBlack + 2), KEY(561, 399, kKeyBlack + 2, "BLACK KEY"), LED(629, 357, kLedBlack + 3), KEY(629, 399, kKeyBlack + 3, "BLACK KEY"), LED(698, 357, kLedBlack + 4), KEY(698, 399, kKeyBlack + 4, "BLACK KEY"),
    LED(319, 438, kLedWhite + 0), KEY(319, 481, kKeyWhite + 0, "WHITE KEY 1"), LED(388, 438, kLedWhite + 1), KEY(388, 481, kKeyWhite + 1, "WHITE KEY 2"), LED(457, 438, kLedWhite + 2), KEY(457, 481, kKeyWhite + 2, "WHITE KEY 3"), LED(526, 438, kLedWhite + 3), KEY(526, 481, kKeyWhite + 3, "WHITE KEY 4"), LED(595, 438, kLedWhite + 4), KEY(595, 481, kKeyWhite + 4, "WHITE KEY 5"), LED(664, 438, kLedWhite + 5), KEY(664, 481, kKeyWhite + 5, "WHITE KEY 6"), LED(733, 438, kLedWhite + 6), KEY(733, 481, kKeyWhite + 6, "WHITE KEY 7"), LED(801, 438, kLedWhite + 7), KEY(801, 481, kKeyWhite + 7, "WHITE KEY 8"),
    FIT(354, 433, 22, 6.4, "DEL", PALE), FIT(423, 433, 22, 6.4, "INS", PALE),

    // the time mode's end
    NAME(977, 341, 60, "TIME MODE"), LED(977, 359, kLedTime),
    ROUND(860, 376, 9, 9, INK, 4), QUAVER(884, 378), ROUND(925, 376, 9, 9, INK, 4), ROUND(927, 378, 5, 5, FACE, 2), QUAVER(951, 378), RULE(992, 380, 1005, 380, INK), DRAWN(1020, 379, 5, 11, "10808039"),
    RULE(908, 364, 908, 396, INK), RULE(977, 368, 977, 396, INK), RULE(1045, 364, 1045, 396, INK), DEAD(1077, 377, 34, 17, "SLIDE"),
    PLATE(841, 396, 272, 26, INK), FIT(908, 397, 80, 5.8, "TRANSPOSE", PALE), FIT(874, 411, 40, 5.8, "DOWN", PALE), FIT(943, 411, 40, 5.8, "UP", PALE),
    RULE(850, 409, 975, 409, FACE), RULE(977, 398, 977, 420, FACE), RULE(1045, 398, 1045, 420, FACE), FIT(1012, 404, 40, 6.8, "ACCENT", PALE), FIT(1079, 404, 40, 6.8, "SLIDE", PALE),
    RULE(908, 422, 908, 545, INK), RULE(977, 422, 977, 515, INK), RULE(1045, 422, 1045, 515, INK),
    LED(874, 438, kLedDown), KEY(874, 481, kDown, "TRANSPOSE DOWN"), LED(943, 438, kLedUp), KEY(943, 481, kUp, "TRANSPOSE UP"), LED(1012, 438, kLedA), KEY(1012, 481, kKeyAccent, "SECTION A"), LED(1080, 438, kLedB), KEY(1080, 481, kKeySlide, "SECTION B"),
    NAME(874, 528, 30, "STEP"), QUAVER(930, 526), QUAVER(943, 526), QUAVER(956, 526), NAME(944, 545, 8, "3"),
    ROUND(977, 513, 137, 28, INK, 5), FIT(1011, 514, 12, 6.0, "A", RED), FIT(1080, 514, 12, 6.0, "B", RED), RULE(982, 527, 1109, 527, RED), FIT(1045, 530, 80, 6.0, "PATT. SECTION", RED),
    INVERSE(874, 557, 26, "9"), INVERSE(943, 557, 26, "0"), INVERSE(1012, 557, 34, "100"), INVERSE(1080, 557, 34, "200"),
};
/* *INDENT-ON* */

static int  gPlace;              // PATT.GROUP's, 0 to 6
static int  gSection;            // A or B
static int  gSeen = -1;          // the pattern they were last set from
static bool gPitchMode;          // notes §3: the keys play

// ---- Patterns - notes §2 ---------------------------------------------------------------------------------------

static void follow_pattern(void * user) {   // however it was chosen
    int slot = a303_pattern(user);

    if (slot == gSeen) {
        return;
    }
    gSeen = slot;

    if ((slot >= 1) && (slot <= 4 * SECTIONS * WHITES)) {
        int group = (slot - 1) / (SECTIONS * WHITES);

        gSection = ((slot - 1) / WHITES) % SECTIONS;
        gPlace   = ((gPlace / 2) == group) ? gPlace : (group * 2);
    }
}

static int first_pattern(void) {   // of the group and section chosen
    return ((((gPlace / 2) * SECTIONS) + gSection) * WHITES) + 1;
}

// ---- The panel's hooks -----------------------------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;
    (void)values;

    if (id == kWave) {
        return kWaveform;
    }
    return ((id >= kFirstKnob) && (id < kFirstKnob + COUNT(kKnobs))) ? kKnobs[id - kFirstKnob] : OWN;
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    static const char *const kGroups[] = {"I", "II", "III", "IV"};

    (void)values;

    if (id == kGroup) {
        follow_pattern(user);
        out->steps = 6;
        out->at    = gPlace / 6.0;
        snprintf(out->text, sizeof(out->text), "GROUP %s", kGroups[gPlace / 2]);
    } else if (id == kMode) {   // a pattern is written on the SEQ tab
        out->steps = eModes - 1;
        out->at    = (double)ePatternPlay / (eModes - 1);
        out->reset = out->at;
        snprintf(out->text, sizeof(out->text), "PLAY PATTERN");
    } else {
        out->steps = 1;
        out->at    = 0.5;
        snprintf(out->text, sizeof(out->text), "HOST TEMPO");
    }
}

static void turn(void * user, uint32_t id, double at) {
    (void)user;

    if (id == kGroup) {
        gPlace = (int)lround(at * 6.0);
    } else if ((id == kMode) && (lround(at * (eModes - 1)) == ePatternWrite)) {
        synthlib_panel_ui_show_page(A303_SEQ_PAGE);
    }
}

static int note_of(uint32_t id) {   // -1 for a button that is no key
    if ((id >= kKeyWhite) && (id < kKeyWhite + WHITES)) {
        return LOWEST + kWhiteNote[id - kKeyWhite];
    }

    if ((id >= kKeyBlack) && (id < kKeyBlack + COUNT(kBlackNote))) {
        return LOWEST + kBlackNote[id - kKeyBlack];
    }
    return -1;
}

static void hold(void * user, uint32_t id, const int32_t * group, bool down) {
    (void)group;

    if (gPitchMode && (note_of(id) >= 0)) {
        a303_panel_key(user, note_of(id), down ? 0.7 : 0.0);
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;

    switch (id) {
        case kRun:
            a303_run(user, !a303_running(user));
            break;

        case kPitch:
            gPitchMode = true;
            break;

        case kFunction:
            gPitchMode = false;
            break;

        case kDown:
        case kUp:
        {
            int step = (int)lround(values[TRANSPOSE] * 48.0) + ((id == kUp) ? 1 : -1);

            synthlib_front_panel_set_step(user, TRANSPOSE, step);
            break;
        }
        case kKeyAccent:
        case kKeySlide:
            gSection   = (id == kKeySlide) ? 1 : 0;
            break;

        default:

            if (!gPitchMode && (id >= kKeyWhite) && (id < kKeyWhite + WHITES)) {
                slpb_load_second(user, first_pattern() + (int)(id - kKeyWhite));
            }
            break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;
    follow_pattern(user);

    switch (id) {
        case kLedRun:
            return a303_running(user);

        case kLedPitch:
            return gPitchMode;

        case kLedNormal:
            return !gPitchMode;

        case kLedDown:
            return lround(values[TRANSPOSE] * 48.0) < 24;

        case kLedUp:
            return lround(values[TRANSPOSE] * 48.0) > 24;

        case kLedA:
        case kLedB:
            return !gPitchMode && (gSection == (int)(id - kLedA));

        default:
            return !gPitchMode && (id >= kLedWhite) && (id < kLedWhite + WHITES) && (a303_pattern(user) == first_pattern() + (int)(id - kLedWhite));
    }
}

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {   // what has no parameter and no legend of its own
    {eSynthLibFrontKnob, kTempo, kTempo, "TEMPO\nThe tempo is the host's, and is set there."},
    {eSynthLibFrontSelector, kGroup, kGroup, "PATT.GROUP\nWhich sixteen patterns the white keys pick from; sections A and B are the two halves of them."},
    {eSynthLibFrontSelector, kMode, kMode, "MODE\nPATTERN PLAY plays the patterns. PATTERN WRITE opens the SEQ page, where they are written."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gA303FrontPanel = {
    .x             = PANEL_X,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .knobSize      =                      36.0,
    .buttonW       =                      17.5,
    .buttonH       =                      35.0,
    .ledSize       =                       6.0,
    .textH         =                       6.4,
    .textMinH      =                       3.4,
    .knobStyle     = eSynthLibFrontKnobsChrome,
    .metalButtons  = true,
    .valueTags     = true,
    .buttonColour  = METAL,
    .litColour     =                  0xFF2A20,
    .dimInk        = GROOVE,
    .shiftInk      = INK,
    .displayValues =                         1,
    .shiftGroup    =                        -1,
    .knob          = knob,
    .press         = press,
    .hold          = hold,
    .lit           = lit,
    .own           = own,
    .turn          = turn,
    .tips          = kTips,
    .tipCount      = COUNT(kTips),
};
