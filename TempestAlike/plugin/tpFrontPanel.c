/*
 * TempestAlike - the instrument's front panel, as a page of the editor.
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
// Notes: Docs/code-notes/tpFrontPanel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "synthlibPanelUi.h"
#include "synthlibUndo.h"
#include "tpEditor.h"
#include "tpFrontPanel.h"
#include "tpListPage.h"
#include "tpSeqPage.h"
#include "tpSynth.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE        SYNTHLIB_FRONT_NONE
#define SCALE       (1.19)                 // notes §1: the table is in units of 1/765 of the instrument's width
#define LEFT        (85.0)
#define TOP         (501.0)

#define BODY        (0x222123)
#define PLATE       (0x454447)
#define WOOD        (0x5B4030)
#define GRAIN       (0x4A3325)
#define WHITE       (0xF0EFEC)
#define SOFT        (0xC9C6C0)             // the shifted legends
#define FAINT       (0x86838A)
#define KEYCAP      (0x18181A)
#define PADS        (0xE4E2DD)
#define RED         (0xFF4A3A)
#define GLOW        (0x8FB4FF)             // the pads' light
#define GLOW_DIM    (0.5)
#define GLOW_S      (0.08)                 // a hit's flash, seconds

#define CATEGORY    SYNTHLIB_FRONT_OWN_ITEM(0)
#define LOAD        SYNTHLIB_FRONT_OWN_ITEM(1)

enum {     // the panel's own groups
    kGroupShift,
    kGroupOsc,
    kGroupEnv,
    kGroupLfo
};

enum {     // knobs
    kDialShape,
    kDialMix,
    kDialPitch,
    kDialAttack,
    kDialDecay,
    kDialAmount,
    kDialRate,
    kDialLfoAmount,
    kDialCutoff,
    kDialResonance,
    kDialAudioMod,
    kDialHighpass,
    kDialFeedback,
    kDialLevel,
    kDialVolume,
    kDialPan,
    kDialSend,
    kDialTempo,
    kDialDistort,
    kDialCompress,
    kDialNone
};

enum {     // buttons, and what is lit beside them
    kPressOsc   = 100,
    kPressAd,
    kPressEnv,
    kPressPoles = kPressEnv + TP_ENVELOPES,
    kPressLfo,
    kPressMix,
    kPressBeats,
    kPressSteps,
    kPressSixteen,
    kPressLevels,
    kPressDelay,
    kPressRoll,
    kPressEvents,
    kPressErase,
    kPressCopy,
    kPressUndo,
    kPressRecord,
    kPressStop,
    kPressPlay,
    kPressReverse,
    kPressFixed,
    kPressPads,
    kPressSounds,
    kPressPrevious,
    kPressNext,
    kPressLeft,
    kPressRight,
    kPressUp,
    kPressDown,
    kPressMod,
    kPressSystem,
    kPressPlayback,
    kPressLatch1,
    kPressLatch2,
    kPressList,
    kPressClick,
    kPressSolo,
    kPressBank,
    kPressFiles,
    kPressSoft,
    kPressPageUp,
    kPressPageDown,
    kRibbon1,
    kRibbon2,
    kLedShift,
    kLedThird1,
    kLedThird2,
    kPrinted,                              // an arrowhead that is only a legend
    kPad1,
    kLedOsc = kPad1 + 16
};

enum {     // the display's menus: a group's stand in a row
    kMenuOsc,
    kMenuEnv    = kMenuOsc + 4,
    kMenuLfo    = kMenuEnv + TP_ENVELOPES,
    kMenuFilter = kMenuLfo + 2,
    kMenuMix,
    kMenuMod,
    kMenuSystem,
    kMenuDelay,
    kMenuFx,
    kMenuClick,
    kMenuPads
};

// ---- What is on it - notes §1 ----------------------------------------------------------------------------------

/* *INDENT-OFF* */   // hand-aligned: a row is a section of the panel
#define PART(kind, id, x, y, w, h, text, second, ink, fill, does, a, b)    {eSynthLibFront ## kind, id, x, y, w, h, text, second, ink, fill, eSynthLibFront ## does, a, b}
#define BOX(x, y, x2, y2, fill)       PART(Plate, 0, x, y, (x2) - (x), (y2) - (y), NULL, NULL, 0, fill, Nothing, 0, 0)
#define RULE(x, y, x2, y2)            PART(Line, 0, x, y, x2, y2, NULL, NULL, SOFT, 0, Nothing, 0, 0)
#define TEXT(x, y, w, h, text, ink)   PART(Text, 0, x, y, w, h, text, NULL, ink, 0, Nothing, 0, 0)
#define NAME(x, y, w, text)           TEXT(x, y, w, 5.6, text, WHITE)
#define UNDER(x, y, w, text)          TEXT(x, y, w, 5.2, text, SOFT)
#define SIDE(x, y, text)              TEXT(x, y, 10, 6.4, text, WHITE)
#define DIAL(id, x, y)                PART(Knob, id, x, y, 17, 0, NULL, NULL, WHITE, BODY, Nothing, 0, 0)
#define SOFTKNOB(n, x)                PART(Encoder, 0, x, 596, 17, 0, NULL, NULL, WHITE, BODY, Nothing, n, 0)
#define PUSH(x, y, does, id, a, b, name)    PART(Button, id, x, y, 19, 9, name, NULL, WHITE, KEYCAP, does, a, b)
#define LED(x, y, id)                 PART(Led, id, x, y, 0, 0, NULL, NULL, 0, RED, Product, 0, 0)
#define ARROW(x, y, way)              PART(Arrow, kPrinted, x, y, 5, 0, NULL, NULL, 0, WHITE, Product, 0, way)
#define ENV(n, x, text)               NAME(x, 687.6, 36, text), PUSH(x, 699, Product, kPressEnv + (n), 0, 0, "ENV " text), LED((x) + 14.6, 699, kPressEnv + (n))
#define KEY(x, y, w, text, id)        NAME(x, (y) - 11.4, w, text), PUSH(x, y, Product, id, 0, 0, text), LED((x) + 14.6, y, id)
#define PAD(n, x, y)                  TEXT((x) + 28, (y) - 6.6, 20, 5.4, #n, WHITE), PART(Pad, kPad1 + (n) - 1, x, y, 55.8, 54.8, NULL, NULL, RED, PADS, Product, 0, 0)
#define PADROW(a, b, c, d, e, f, g, h, y)    PAD(a, 253.6, y), PAD(b, 322.4, y), PAD(c, 391.2, y), PAD(d, 460.0, y), PAD(e, 528.8, y), PAD(f, 597.6, y), PAD(g, 666.4, y), PAD(h, 735.2, y)

static const tSynthLibFrontPart kParts[] = {
    BOX(113, 506, 822, 943, BODY),
    BOX(85, 501, 113, 947, WOOD), BOX(822, 501, 850, 947, WOOD),
    BOX(91, 501, 92.4, 947, GRAIN), BOX(99, 501, 101, 947, GRAIN), BOX(107, 501, 108, 947, GRAIN), BOX(828, 501, 829.4, 947, GRAIN), BOX(836, 501, 838, 947, GRAIN), BOX(844, 501, 845, 947, GRAIN),

    BOX(126, 533, 174.6, 570, PLATE), UNDER(150.4, 543.6, 40, "Shift"), PUSH(150, 555.6, Next, 0, kGroupShift, 2, "SHIFT"), LED(164.6, 555.6, kLedShift),
    TEXT(380, 531, 300, 25, "TEMPEST ALIKE", WHITE), TEXT(380, 560, 240, 6.6, "A N A L O G   D R U M   V O I C E", WHITE),

    // oscillators
    BOX(126, 580.5, 339, 640, PLATE), SIDE(131.6, 594, "O\nS\nC"),
    NAME(155, 588, 36, "Select"), PUSH(155, 599.8, Product, kPressOsc, 0, 0, "OSC SELECT"), UNDER(155, 606.8, 36, "Show"),
    LED(145, 617, kLedOsc), NAME(159.6, 614.8, 22, "1 Ana 2"), LED(174.6, 617, kLedOsc + 1), LED(145, 629, kLedOsc + 2), NAME(159.6, 626.8, 22, "3 Digi 4"), LED(174.6, 629, kLedOsc + 3),
    RULE(179, 617, 194, 617), RULE(179, 629, 194, 629), RULE(222, 617, 248, 617), RULE(222, 629, 248, 629),
    DIAL(kDialShape, 208, 597.5), NAME(208, 614.8, 26, "Shape"), NAME(208, 626.8, 26, "Sample"),
    DIAL(kDialMix, 263.5, 597.5), NAME(263.5, 614.8, 30, "1/2 Mix"), NAME(263.5, 626.8, 30, "Level"), UNDER(263.5, 633.2, 44, "Pre/Post Filter"),
    DIAL(kDialPitch, 316, 597.5), NAME(316, 614.8, 30, "Pitch"), UNDER(316, 621.2, 30, "Fine"),

    // the filters, the amplifier
    BOX(341.8, 580.5, 501.6, 640, PLATE), SIDE(347, 600, "L\nP"),
    DIAL(kDialCutoff, 372, 597.5), NAME(372, 613.6, 44, "Frequency"), DIAL(kDialResonance, 426, 597.5), NAME(426, 613.6, 44, "Resonance"), DIAL(kDialAudioMod, 478.6, 597.5), NAME(478.6, 613.6, 40, "Audio Mod"),
    NAME(401.5, 625.4, 26, "4 Pole"), UNDER(401.5, 632, 26, "Show"), PUSH(425, 629, Product, kPressPoles, 0, 0, "4 POLE"), LED(439.6, 629, kPressPoles),
    BOX(504, 580.5, 557, 640, PLATE), SIDE(509.4, 600, "H\nP"), DIAL(kDialHighpass, 533.3, 597.5), NAME(533.3, 613.6, 42, "Frequency"),
    BOX(559.6, 580.5, 612.6, 640, PLATE), SIDE(565, 595, "A\nM\nP"), DIAL(kDialFeedback, 587.6, 597.5), NAME(587.6, 613.6, 42, "Feedback"),

    // envelopes
    BOX(126, 643.5, 339, 710.6, PLATE), SIDE(131.6, 663, "E\nN\nV"),
    NAME(155, 646.8, 36, "AD Mode"), UNDER(155, 652.8, 36, "(Off=ADSR)"), PUSH(155, 664.6, Product, kPressAd, 0, 0, "AD MODE"), LED(169.6, 664.6, kPressAd),
    DIAL(kDialAttack, 208, 659), NAME(208, 673.4, 44, "Attack"), UNDER(208, 679.4, 48, "Sustain Level"), DIAL(kDialDecay, 263.5, 659), NAME(263.5, 673.4, 44, "Decay"), UNDER(263.5, 679.4, 44, "Release"),
    DIAL(kDialAmount, 316, 659), NAME(316, 673.4, 40, "Amount"), UNDER(316, 679.4, 42, "Velocity Amt"), RULE(145, 685.8, 334, 685.8),
    ENV(0, 155, "Pitch"), ENV(1, 195.6, "Lowpass"), ENV(2, 236, "Amp"), ENV(3, 276.4, "Aux1"), ENV(4, 316.6, "Aux2"),

    // LFOs, mixer
    BOX(341.8, 643.5, 447.3, 710.6, PLATE), SIDE(347, 663, "L\nF\nO"),
    DIAL(kDialRate, 371, 659), NAME(371, 673.4, 40, "Rate"), UNDER(371, 679.4, 40, "Shape"), DIAL(kDialLfoAmount, 424.5, 659), NAME(424.5, 673.4, 40, "Amount"), UNDER(424.5, 679.4, 44, "Destination"),
    RULE(359.5, 685.8, 382, 685.8), NAME(371, 687.6, 30, "LFO2"), PUSH(371, 699, Product, kPressLfo, 0, 0, "LFO2"), LED(385.6, 699, kPressLfo), UNDER(371, 705.2, 30, "Show"),
    RULE(400, 685.8, 447, 685.8), RULE(400, 685.8, 400, 710.6), NAME(424.5, 687.6, 40, "Mod Paths"), PUSH(424.5, 699, Product, kPressMod, 0, 0, "MOD PATHS"), LED(439.1, 699, kPressMod),
    BOX(452, 643.5, 612.6, 710.6, PLATE), SIDE(457.4, 663, "M\nI\nX"),
    DIAL(kDialLevel, 479, 659), NAME(479, 673.4, 40, "Level"), DIAL(kDialPan, 533.3, 659), NAME(533.3, 673.4, 40, "Pan"), UNDER(533.3, 679.4, 48, "Delay Repeats"), DIAL(kDialSend, 587.5, 659), NAME(587.5, 673.4, 42, "Delay Send"), UNDER(587.5, 679.4, 42, "Delay Time"),
    NAME(479, 687.6, 30, "Mute"), PUSH(479, 699, Product, kPressMix, 0, 0, "MUTE"), LED(493.6, 699, kPressMix), UNDER(479, 705.2, 30, "Show"), KEY(533.3, 699, 30, "Solo", kPressSolo), NAME(587.5, 687.6, 36, "Delay On"), PUSH(587.5, 699, Product, kPressDelay, 0, 0, "DELAY ON"), LED(602.1, 699, kPressDelay),

    // tempo, main out
    BOX(620.4, 519.3, 659.8, 568.6, PLATE), DIAL(kDialTempo, 640, 538), NAME(640, 555.6, 34, "BPM"), UNDER(640, 561.8, 34, "Swing"),
    BOX(665, 519.3, 808, 568.6, PLATE), SIDE(670.6, 534, "O\nU\nT"),
    DIAL(kDialDistort, 689.6, 538), NAME(689.6, 557, 40, "Distort"), DIAL(kDialCompress, 739, 538), NAME(739, 557, 40, "Compress"), DIAL(kDialVolume, 788, 538), NAME(788, 557, 34, "Volume"),

    // the display and its keys
    BOX(620.4, 580.5, 807.6, 774.7, PLATE),
    SOFTKNOB(0, 640), SOFTKNOB(1, 689), SOFTKNOB(2, 739), SOFTKNOB(3, 788),
    RULE(648.6, 609, 658, 619), RULE(692.8, 610.4, 695, 619), RULE(735, 610.4, 732.6, 619), RULE(779.6, 609, 770, 619),
    RULE(642.4, 619.4, 674.6, 619.4), RULE(679.6, 619.4, 711.6, 619.4), RULE(716.4, 619.4, 748.6, 619.4), RULE(753.8, 619.4, 785.6, 619.4),
    PART(Display, 0, 636.2, 621.7, 155.2, 43, NULL, NULL, 0, 0, Nothing, 0, 0),
    RULE(642.4, 667.4, 674.6, 667.4), RULE(660, 667.4, 647.6, 682),
    PUSH(647, 690.5, Product, kPressSoft, 0, 0, "EXIT"), NAME(691.6, 678.8, 36, "Page Up"), PUSH(691.6, 690.5, Product, kPressPageUp, 0, SYNTHLIB_FRONT_REPEATS, "PAGE UP"), ARROW(735.8, 681, -2), PUSH(735.8, 690.5, Product, kPressUp, 0, SYNTHLIB_FRONT_REPEATS, "VALUE UP"), NAME(780, 678.8, 40, "Page Down"), PUSH(780, 690.5, Product, kPressPageDown, 0, SYNTHLIB_FRONT_REPEATS, "PAGE DOWN"),
    UNDER(647, 703.4, 30, "Shift"), PUSH(647, 715, Next, 0, kGroupShift, 2, "SHIFT"), LED(661.6, 715, kLedShift), ARROW(691.6, 706, -1), PUSH(691.6, 715, Product, kPressLeft, 0, 0, "LEFT"), ARROW(735.8, 706, 2), PUSH(735.8, 715, Product, kPressDown, 0, SYNTHLIB_FRONT_REPEATS, "VALUE DOWN"), ARROW(780, 706, 1), PUSH(780, 715, Product, kPressRight, 0, 0, "RIGHT"),
    RULE(632, 729, 792.6, 729),
    NAME(637, 738, 16, "<<"), NAME(656.6, 738, 16, ">>"), PART(Button, kPressPrevious, 637, 756, 9.5, 19, "PREVIOUS SOUND", NULL, WHITE, KEYCAP, Product, 0, 0), PART(Button, kPressNext, 656.6, 756, 9.5, 19, "NEXT SOUND", NULL, WHITE, KEYCAP, Product, 0, 0), UNDER(647, 767.4, 34, "Sound"),
    NAME(691.6, 738, 30, "REC"), PART(Button, kPressRecord, 691.6, 756, 24, 16, "REC", NULL, WHITE, 0x7A2622, Product, 0, 0), LED(709, 756, kPressRecord), NAME(735.8, 738, 30, "STOP"), PART(Button, kPressStop, 735.8, 756, 24, 16, "STOP", NULL, WHITE, KEYCAP, Product, 0, 0), NAME(780, 738, 30, "PLAY"), PART(Button, kPressPlay, 780, 756, 24, 16, "PLAY", NULL, WHITE, KEYCAP, Product, 0, 0), LED(797.4, 756, kPressPlay), UNDER(780, 767.4, 40, "Tap Tempo"),

    // the ribbons
    BOX(126, 717.7, 233.5, 930, PLATE), SIDE(131, 740, "F\nX"),
    KEY(155, 736, 40, "Playback", kPressPlayback), UNDER(155, 742.8, 36, "Assign"), KEY(203.5, 736, 40, "Playback", kPressPlayback), UNDER(203.5, 742.8, 36, "Assign"),
    KEY(155, 763, 40, "Latch On", kPressLatch1), UNDER(155, 770, 30, "FX3"), LED(169.6, 772.4, kLedThird1), KEY(203.5, 763, 40, "Latch On", kPressLatch2), UNDER(203.5, 770, 30, "FX4"), LED(218.1, 772.4, kLedThird2),
    NAME(155, 787, 40, "FX1"), NAME(203.5, 787, 40, "FX2"),
    PART(Pad, kRibbon1, 135.3, 796.8, 39.2, 126.2, NULL, NULL, RED, 0x121213, Product, 0, 0), PART(Pad, kRibbon2, 184, 796.8, 39.2, 126.2, NULL, NULL, RED, 0x121213, Product, 0, 0),

    // the row of keys
    BOX(243, 717.7, 327.6, 774.7, PLATE), BOX(330, 717.7, 409, 774.7, PLATE), BOX(411.5, 717.7, 491, 774.7, PLATE), BOX(492.8, 717.7, 572, 774.7, PLATE), BOX(574, 717.7, 612.6, 774.7, PLATE),
    UNDER(285, 718.6, 40, "16 Tunings"), NAME(264.8, 724.6, 36, "16 Beats"), NAME(305.4, 724.6, 42, "16 Time Steps"), PUSH(264.8, 736, Product, kPressBeats, 0, 0, "16 BEATS"), LED(279.4, 736, kPressBeats), PUSH(305.4, 736, Product, kPressSteps, 0, 0, "16 TIME STEPS"), LED(320, 736, kPressSteps),
    TEXT(285, 743.6, 80, 5, "Pad Function", WHITE), NAME(264.8, 751.4, 38, "16 Sounds"), NAME(305.4, 751.4, 38, "16 Mutes"), PUSH(264.8, 762.8, Product, kPressSixteen, 0, 0, "16 SOUNDS"), LED(279.4, 762.8, kPressSixteen), PUSH(305.4, 762.8, Product, kPressLevels, 0, 0, "16 LEVELS"), LED(320, 762.8, kPressLevels), UNDER(285, 768.8, 40, "16 Levels"),
    NAME(346, 718.6, 36, "Sound"), KEY(346, 736, 36, "Bank B", kPressBank), NAME(386.4, 724.6, 36, "Reverse"), PUSH(386.4, 736, Product, kPressReverse, 0, 0, "REVERSE"), LED(401, 736, kPressReverse),
    TEXT(369, 743.6, 74, 5, "Pad Options", WHITE), NAME(346, 751.4, 36, "Roll"), PUSH(346, 762.8, Product, kPressRoll, 0, 0, "ROLL"), LED(360.6, 762.8, kPressRoll), NAME(386.4, 751.4, 40, "Fixed Level"), PUSH(386.4, 762.8, Product, kPressFixed, 0, 0, "FIXED LEVEL"), LED(401, 762.8, kPressFixed),
    KEY(427.4, 736, 36, "Play List", kPressList), NAME(468, 724.6, 36, "Events"), PUSH(468, 736, Product, kPressEvents, 0, 0, "EVENTS"), TEXT(451, 743.6, 74, 5, "Screens", WHITE),
    NAME(427.4, 751.4, 36, "Pads"), PUSH(427.4, 762.8, Product, kPressPads, 0, 0, "PADS"), LED(442, 762.8, kPressPads), NAME(468, 751.4, 36, "Sounds"), PUSH(468, 762.8, Product, kPressSounds, 0, 0, "SOUNDS"), LED(482.6, 762.8, kPressSounds),
    KEY(508.8, 736, 36, "Click", kPressClick), NAME(549.6, 724.6, 36, "Undo Rec"), PUSH(549.6, 736, Product, kPressUndo, 0, 0, "UNDO REC"), UNDER(549.6, 742.8, 36, "Undo Snd"), TEXT(519, 743.6, 30, 5, "Rec/Edit", WHITE), NAME(508.8, 751.4, 36, "Erase"), PUSH(508.8, 762.8, Product, kPressErase, 0, 0, "ERASE"), LED(523.4, 762.8, kPressErase), NAME(549.6, 751.4, 36, "Copy"), PUSH(549.6, 762.8, Product, kPressCopy, 0, 0, "COPY"), LED(564.2, 762.8, kPressCopy),
    NAME(590, 724.6, 32, "System"), PUSH(590, 736, Product, kPressSystem, 0, 0, "SYSTEM"), LED(604.6, 736, kPressSystem), NAME(590, 751.4, 34, "Save/Load"), PUSH(590, 762.8, Product, kPressFiles, 0, 0, "SAVE/LOAD"),

    BOX(243.5, 785, 808, 930, PLATE),
    PADROW(1, 2, 3, 4, 5, 6, 7, 8, 799.3), PADROW(9, 10, 11, 12, 13, 14, 15, 16, 865),
};

// ---- The display's pages - notes §2 ----------------------------------------------------------------------------

#define ROW(title, a, an, b, bn, c, cn, d, dn)    {a, an, title}, {b, bn, NULL}, {c, cn, NULL}, {d, dn, NULL}
#define PITCH      ROW("Pitch", eTpGlideMode, "Glide", eTpBendRange, "Bend", eTpSlop, "Slop", eTpKeyAssign, "Keys")
#define ENVELOPE(first, peak, amount)    ROW(NULL, first, "Delay", (first) + 1, "Attack", peak, "Peak", (first) + 2, "Decay"), ROW(NULL, (first) + 3, "Sustain", (first) + 4, "Release", amount, "Amount", (amount) + 1, "Velocity")
#define DELAY      ROW("Delay", kDelayOn, "Delay", kDelaySend, "Send", kDelayTime, "Time", kDelayRepeats, "Repeats")
#define SLOT(n, title)    ROW(title, eTpSlots + (3 * (n)), "Source", eTpSlots + (3 * (n)) + 1, "Amount", eTpSlots + (3 * (n)) + 2, "Destination", NONE, NULL)

static const tSynthLibFrontItem kOsc1[] = {
    ROW(NULL, eTpShape1, "Shape", eTpFreq1, "Pitch", eTpFine1, "Fine", eTpGlide1, "Glide"), ROW(NULL, eTpKey1, "Key Follow", eTpReset1, "Wave Reset", eTpSync, "Sync 2>1", eTpSub, "Sub Osc"), PITCH
};
static const tSynthLibFrontItem kOsc2[] = {
    ROW(NULL, eTpShape2, "Shape", eTpFreq2, "Pitch", eTpFine2, "Fine", eTpGlide2, "Glide"), ROW(NULL, eTpKey2, "Key Follow", eTpReset2, "Wave Reset", eTpMix, "1/2 Mix", NONE, NULL), PITCH
};
static const tSynthLibFrontItem kOsc3[] = {
    ROW(NULL, kSample3, "Sample", eTpFreq3, "Pitch", eTpFine3, "Fine", eTpGlide3, "Glide"), ROW(NULL, eTpKey3, "Key Follow", eTpReverse3, "Reverse", eTpLevel3, "Level", eTpPrePost, "Pre/Post"), PITCH
};
static const tSynthLibFrontItem kOsc4[] = {
    ROW(NULL, kSample4, "Sample", eTpFreq4, "Pitch", eTpFine4, "Fine", eTpGlide4, "Glide"), ROW(NULL, eTpKey4, "Key Follow", eTpReverse4, "Reverse", eTpLevel4, "Level", eTpPrePost, "Pre/Post"), PITCH
};
static const tSynthLibFrontItem kEnvPitch[] = {ENVELOPE(eTpPitchEnv, eTpPeaks, eTpPitchAmount), ROW(NULL, eTpPitchDest, "Destination", eTpEnvMode, "Mode", NONE, NULL, NONE, NULL)};
static const tSynthLibFrontItem kEnvFilter[] = {ENVELOPE(eTpFilterEnv, eTpPeaks + 1, eTpFilterAmount), ROW(NULL, eTpEnvMode, "Mode", NONE, NULL, NONE, NULL, NONE, NULL)};
static const tSynthLibFrontItem kEnvAmp[] = {ENVELOPE(eTpAmpEnv, eTpPeaks + 2, eTpAmpAmount), ROW(NULL, eTpVcaLevel, "VCA Level", eTpVolume, "Volume", eTpEnvMode, "Mode", NONE, NULL)};
static const tSynthLibFrontItem kEnvAux1[] = {ENVELOPE(eTpAux1Env, eTpPeaks + 3, eTpAux1Dest + 1), ROW(NULL, eTpAux1Dest, "Destination", eTpEnvMode, "Mode", NONE, NULL, NONE, NULL)};
static const tSynthLibFrontItem kEnvAux2[] = {ENVELOPE(eTpAux2Env, eTpPeaks + 4, eTpAux2Dest + 1), ROW(NULL, eTpAux2Dest, "Destination", eTpEnvMode, "Mode", NONE, NULL, NONE, NULL)};
static const tSynthLibFrontItem kLfo1[] = {ROW(NULL, eTpLfo1, "Rate", eTpLfo1 + 1, "Shape", eTpLfo1 + 2, "Amount", eTpLfo1 + 3, "Destination"), ROW(NULL, eTpRestart1, "Restart", NONE, NULL, NONE, NULL, NONE, NULL)};
static const tSynthLibFrontItem kLfo2[] = {ROW(NULL, eTpLfo2, "Rate", eTpLfo2 + 1, "Shape", eTpLfo2 + 2, "Amount", eTpLfo2 + 3, "Destination"), ROW(NULL, eTpRestart2, "Restart", NONE, NULL, NONE, NULL, NONE, NULL)};
static const tSynthLibFrontItem kFilter[] = {
    ROW("Lowpass", eTpCutoff, "Frequency", eTpResonance, "Resonance", eTpAudioMod, "Audio Mod", eTpFourPole, "Poles"), ROW("Lowpass", eTpKeyCutoff, "Key Amount", eTpFilterAmount, "Env Amount", eTpFilterVelocity, "Velocity", NONE, NULL),
    ROW("Highpass", eTpHighpass, "Frequency", eTpKeyHighpass, "Key Amount", NONE, NULL, NONE, NULL)
};
static const tSynthLibFrontItem kMixItems[] = {ROW(NULL, eTpMix, "1/2 Mix", eTpSub, "Sub Osc", eTpLevel3, "Osc 3", eTpLevel4, "Osc 4"), ROW(NULL, eTpPrePost, "Pre/Post", eTpFeedback, "Feedback", eTpVcaLevel, "VCA Level", eTpVolume, "Volume"), ROW(NULL, kPan, "Pan", kDistort, "Distort", kCompress, "Compress", kOutput, "Output"), ROW("Compressor", kCompAttack, "Attack", kCompHold, "Peak Hold", kCompDecay, "Decay", kCompAmount, "Amount"), DELAY};
static const tSynthLibFrontItem kDelayItems[] = {DELAY, ROW("Beat", kQuantize, "Quantize", kSwing, "Swing", kRoll, "Roll", kSeqSync, "Follow Host"), ROW("Beat", kBeatAt, "Change At", kBeatRoll, "Beat Roll", kBeatRollSize, "Roll Size", kMuteBeat, "Mute")};
#define FROM_TO(n, title)    ROW("Note FX " title, kFx1From + (n), "Source", kFx1To + (2 * (n)), "Destination", kFx1Amount + (2 * (n)), "Amount", NONE, NULL)
#define BEAT_TO(n, title)    ROW("Beat FX " title, kBeatFx1From + (3 * (n)), "Source", kBeatFx1To + (3 * (n)), "Destination", kBeatFx1Amount + (3 * (n)), "Amount", NONE, NULL)
static const tSynthLibFrontItem kFxItems[] = {FROM_TO(0, "1"), FROM_TO(1, "2"), FROM_TO(2, "3"), FROM_TO(3, "4"), BEAT_TO(0, "1"), BEAT_TO(1, "2"), BEAT_TO(2, "3"), BEAT_TO(3, "4")};
static const tSynthLibFrontItem kClickItems[] = {ROW(NULL, kClick, "Click", kClickLevel, "Level", kCountIn, "Count In", NONE, NULL)};
static const tSynthLibFrontItem kPadItems[] = {ROW(NULL, kQuantize, "Quantize", kSwing, "Swing", CATEGORY, "Category", LOAD, "Load Sound")};
static const tSynthLibFrontItem kMod[] = {
    SLOT(0, "Mod Path 1"), SLOT(1, "Mod Path 2"), SLOT(2, "Mod Path 3"), SLOT(3, "Mod Path 4"), SLOT(4, "Mod Path 5"), SLOT(5, "Mod Path 6"), SLOT(6, "Mod Path 7"), SLOT(7, "Mod Path 8"),
};
static const tSynthLibFrontItem kSystem[] = {ROW(NULL, kVoices, "Voices", kTune, "Tune", kOversample, "Oversample", kAntiAlias, "Anti-alias"), ROW(NULL, kHeadroom, "Headroom", kPolarity, "Polarity", kChokeNote, "Choke Note", NONE, NULL), ROW("Keys and Pads", kVelCurve, "Curve", kFixedLevel, "Fixed Level", kFixedVelocity, "Velocity", kMuteWhat, "Silences")};

static const tSynthLibFrontMenu kMenus[] = {
    [kMenuOsc]    = {"Osc 1", kOsc1, COUNT(kOsc1), 4, kGroupOsc}, {"Osc 2", kOsc2, COUNT(kOsc2), 4, kGroupOsc}, {"Osc 3", kOsc3, COUNT(kOsc3), 4, kGroupOsc}, {"Osc 4", kOsc4, COUNT(kOsc4), 4, kGroupOsc},
    [kMenuEnv]    = {"Pitch Envelope", kEnvPitch, COUNT(kEnvPitch), 5, kGroupEnv}, {"Lowpass Envelope", kEnvFilter, COUNT(kEnvFilter), 5, kGroupEnv}, {"Amp Envelope", kEnvAmp, COUNT(kEnvAmp), 5, kGroupEnv}, {"Aux 1 Envelope", kEnvAux1, COUNT(kEnvAux1), 5, kGroupEnv}, {"Aux 2 Envelope", kEnvAux2, COUNT(kEnvAux2), 5, kGroupEnv},
    [kMenuLfo]    = {"LFO 1", kLfo1, COUNT(kLfo1), 2, kGroupLfo}, {"LFO 2", kLfo2, COUNT(kLfo2), 2, kGroupLfo},
    [kMenuFilter] = {"Filters", kFilter, COUNT(kFilter), 0, 0},
    [kMenuMix]    = {"Mixer", kMixItems, COUNT(kMixItems), 0, 0},
    [kMenuMod]    = {"Mod Paths", kMod, COUNT(kMod), 0, 0},
    [kMenuSystem] = {"System", kSystem, COUNT(kSystem), 0, 0},
    [kMenuDelay]  = {"Delay", kDelayItems, COUNT(kDelayItems), 0, 0},
    [kMenuFx]     = {"Real Time FX", kFxItems, COUNT(kFxItems), 0, 0},
    [kMenuClick]  = {"Click", kClickItems, COUNT(kClickItems), 0, 0},
    [kMenuPads]   = {"Pads", kPadItems, COUNT(kPadItems), 0, 0},
};
/* *INDENT-ON* */

static const tTpFrontHost * gHost;
static enum {                                   // what the pads do - notes §4
    ePadsTunings,
    ePadsLevels,
    ePadsBeats,
    ePadsSteps
}                           gPads;
static bool                 gBankB;             // the lower sixteen tunings
static int                  gPressed = -1;      // and one that is not played
static bool                 gThird[2];          // the strip is slider 3, or 4
static int                  gHeld    = -1;      // the pad down

void tp_front_panel_init(const tTpFrontHost * host) {
    gHost = host;
}

static int32_t step_at(uint32_t id, const double * values) {
    return (int32_t)lround(values[id] * tp_params()[id].stepCount);
}

// ---- The knobs - notes §3 --------------------------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    static const uint32_t kEnvelope[TP_ENVELOPES] = {eTpPitchEnv, eTpFilterEnv, eTpAmpEnv, eTpAux1Env, eTpAux2Env};
    static const uint32_t kAmount[TP_ENVELOPES]   = {eTpPitchAmount, eTpFilterAmount, eTpAmpAmount, eTpAux1Dest + 1, eTpAux2Dest + 1};
    static const uint32_t kOsc[4][5]              = {
        {eTpShape1, eTpMix,    eTpFreq1, eTpFine1, eTpMix    },
        {eTpShape2, eTpMix,    eTpFreq2, eTpFine2, eTpMix    },
        {kSample3,  eTpLevel3, eTpFreq3, eTpFine3, eTpPrePost},
        {kSample4,  eTpLevel4, eTpFreq4, eTpFine4, eTpPrePost},
    };
    bool                  shift                   = group[kGroupShift] != 0;
    int32_t               osc                     = group[kGroupOsc];
    int32_t               env                     = group[kGroupEnv];
    uint32_t              lfo                     = (group[kGroupLfo] != 0) ? eTpLfo2 : eTpLfo1;

    (void)user;

    if ((gPads == ePadsBeats) && !shift) {   // on the beats, the whole beat's
        switch (id) {
            case kDialPitch:     return kWidePitch;

            case kDialAttack:    return kWideAttack;

            case kDialDecay:     return kWideDecay;

            case kDialCutoff:    return kWideCutoff;

            case kDialResonance: return kWideResonance;

            case kDialAudioMod:  return kWideAudioMod;

            case kDialHighpass:  return kWideHighpass;

            case kDialFeedback:  return kWideFeedback;

            default:             break;
        }
    }

    switch (id) {
        case kDialShape:     return kOsc[osc][0];

        case kDialMix:       return kOsc[osc][shift ? 4 : 1];

        case kDialPitch:     return kOsc[osc][shift ? 3 : 2];

        case kDialAttack:    return shift ? ((step_at(eTpEnvMode, values) == 0) ? eTpPeaks + (uint32_t)env : kEnvelope[env] + 3) : kEnvelope[env] + 1;

        case kDialDecay:     return kEnvelope[env] + (shift ? 4 : 2);

        case kDialAmount:    return kAmount[env] + (shift ? 1 : 0);

        case kDialRate:      return lfo + (shift ? 1 : 0);

        case kDialLfoAmount: return lfo + (shift ? 3 : 2);

        case kDialCutoff:    return eTpCutoff;

        case kDialResonance: return eTpResonance;

        case kDialAudioMod:  return eTpAudioMod;

        case kDialHighpass:  return eTpHighpass;

        case kDialFeedback:  return eTpFeedback;

        case kDialLevel:
        case kDialVolume:    return eTpVolume;

        case kDialPan:       return shift ? kDelayRepeats : kPan;

        case kDialSend:      return shift ? kDelayTime : kDelaySend;

        case kDialTempo:     return shift ? kSwing : SYNTHLIB_FRONT_OWN;

        case kDialDistort:   return kDistort;

        case kDialCompress:  return kCompress;

        default:             return NONE;
    }
}

// The tempo: the host's, shown; the application's own, turned or tapped - notes §3

#define BPM_LOW     (20.0)
#define BPM_HIGH    (300.0)
#define TAPS        (4)

static void own_sound(void * user, uint32_t id, tSynthLibFrontOwn * out) {   // notes §5
    int count = 0;
    int at    = (id == CATEGORY) ? gHost->category(user, &count, out->text, sizeof(out->text)) : gHost->place(user, &count);

    out->steps = (id == CATEGORY) ? count - 1 : count;
    out->at    = (out->steps > 0) ? (double)at / out->steps : 0.0;
    out->reset = out->at;

    if (id == CATEGORY) {
        return;
    }

    if (at > 0) {
        snprintf(out->text, sizeof(out->text), "%d of %d", at, count);
    } else {
        snprintf(out->text, sizeof(out->text), "- of %d", count);
    }
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    (void)values;

    if ((id == CATEGORY) || (id == LOAD)) {
        own_sound(user, id, out);
        return;
    }
    double bpm = tp_tempo(user);

    out->at    = fmin(1.0, fmax(0.0, (bpm - BPM_LOW) / (BPM_HIGH - BPM_LOW)));
    out->reset = (120.0 - BPM_LOW) / (BPM_HIGH - BPM_LOW);
    out->steps = (int32_t)(BPM_HIGH - BPM_LOW);
    snprintf(out->name, sizeof(out->name), synthlib_plugin_owns_tempo() ? "Tempo" : "The Host's Tempo");
    snprintf(out->text, sizeof(out->text), "%.1f BPM", bpm);
}

static void turn(void * user, uint32_t id, double at) {
    if ((id == CATEGORY) || (id == LOAD)) {
        int count = 0;
        int now   = (id == CATEGORY) ? gHost->category(user, &count, NULL, 0) : gHost->place(user, &count);
        int to    = (int)lround(at * ((id == CATEGORY) ? count - 1 : count));

        if (to == now) {
            return;
        }

        if (id == CATEGORY) {
            gHost->chooseCategory(user, to);
        } else if (to > 0) {
            gHost->load(user, to);
        }
        return;
    }
    (void)synthlib_plugin_set_tempo(round(BPM_LOW + (at * (BPM_HIGH - BPM_LOW))));
}

static void page(void * user, int direction) {   // notes §5: with nothing open, the next category
    if (synthlib_front_panel_menu_open()) {
        synthlib_front_panel_page(direction);
        return;
    }
    int count = 0;
    int now   = gHost->category(user, &count, NULL, 0);

    gHost->chooseCategory(user, (now + direction + count) % count);
}

static void tap(double now) {   // seconds; the mean of the last few
    static double when[TAPS + 1];
    static int    count;

    if ((count > 0) && (now - when[count - 1] > 60.0 / BPM_LOW)) {
        count = 0;
    }

    if (count == TAPS + 1) {
        memmove(when, when + 1, TAPS * sizeof(when[0]));
        count--;
    }
    when[count++] = now;

    if ((count > 1) && (when[count - 1] > when[0])) {
        (void)synthlib_plugin_set_tempo(round(600.0 * (count - 1) / (when[count - 1] - when[0])) / 10.0);
    }
}

static double seconds_now(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (t.tv_nsec * 1e-9);
}

// ---- The buttons -----------------------------------------------------------------------------------------------

static bool open_between(uint32_t first, uint32_t after) {
    for (uint32_t m = first; m < after; m++) {
        if (synthlib_front_panel_menu_is(m)) {
            return true;
        }
    }

    return false;
}

static uint32_t switched(uint32_t id) {   // the parameter a button turns on and off
    switch (id) {
        case kPressRoll:     return (gPads == ePadsBeats) ? kBeatRoll : kRoll;

        case kPressDelay:    return kDelayOn;

        case kPressMix:      return kMuteBeat;

        case kPressPlayback: return kPlayback;

        case kPressLatch1:   return kLatch1;

        case kPressLatch2:   return kLatch2;

        case kPressClick:    return kClick;

        case kPressSolo:     return kSolo;

        case kPressFixed:    return kFixedLevel;

        default:             return kReverse;
    }
}

static void press_mode(void * user, uint32_t id, const double * values) {   // an Off/On
    if (id == kPressAd) {
        synthlib_front_panel_set_step(user, eTpEnvMode, 1 - step_at(eTpEnvMode, values));
    } else if (id == kPressPoles) {
        synthlib_front_panel_set_step(user, eTpFourPole, 1 - step_at(eTpFourPole, values));
    } else {
        uint32_t what = switched(id);

        synthlib_front_panel_set_step(user, what, 1 - step_at(what, values));
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    bool shift = group[kGroupShift] != 0;

    if ((id >= kPressEnv) && (id < kPressEnv + TP_ENVELOPES)) {   // pressed again, its page
        int32_t env   = (int32_t)(id - kPressEnv);
        bool    again = group[kGroupEnv] == env;

        synthlib_front_panel_select(kGroupEnv, env);

        if (shift || (again && !open_between(kMenuEnv, kMenuLfo))) {
            synthlib_front_panel_open_menu(kMenuEnv + (uint32_t)env);
        }
        return;
    }

    switch (id) {
        case kPressOsc:

            if (shift) {
                synthlib_front_panel_toggle_menu(kMenuOsc + (uint32_t)group[kGroupOsc]);
            } else {
                synthlib_front_panel_select(kGroupOsc, (group[kGroupOsc] + 1) & 3);
            }
            break;

        case kPressLfo:

            if (shift) {
                synthlib_front_panel_toggle_menu(kMenuLfo + (uint32_t)group[kGroupLfo]);
            } else {
                synthlib_front_panel_select(kGroupLfo, 1 - group[kGroupLfo]);
            }
            break;

        case kPressPoles:

            if (shift) {
                synthlib_front_panel_toggle_menu(kMenuFilter);
                break;
            }
            press_mode(user, id, values);
            break;

        case kPressDelay:

            if (shift) {
                synthlib_front_panel_toggle_menu(kMenuDelay);
                break;
            }
            press_mode(user, id, values);
            break;

        case kPressAd:
        case kPressRoll:
        case kPressReverse:   press_mode(user, id, values);
            break;

        case kPressMix:
        case kPressPlayback:
        case kPressClick:

            if (shift) {
                synthlib_front_panel_toggle_menu((id == kPressMix) ? kMenuMix : (id == kPressClick) ? kMenuClick : kMenuFx);
                break;
            }
            press_mode(user, id, values);
            break;

        case kPressList:

            if (shift) {
                synthlib_panel_ui_show_page(TP_LIST_PAGE);
            } else {
                tplp_play(user);
            }
            break;

        case kPressLatch1:
        case kPressLatch2:

            if (shift) {
                bool * third = &gThird[id - kPressLatch1];

                *third = !*third;
                break;
            }
            press_mode(user, id, values);
            break;

        case kPressSolo:
        case kPressFixed:     press_mode(user, id, values);
            break;

        case kPressBank:      gBankB = !gBankB;
            break;

        case kPressFiles:     gHost->files(user, shift, (tCoord){gTpFrontPanel.x + ((590.0 - LEFT) * SCALE), gTpFrontPanel.y + (768.0 * SCALE)});
            break;

        case kPressMod:       synthlib_front_panel_toggle_menu(kMenuMod);
            break;

        case kPressSystem:    synthlib_front_panel_toggle_menu(kMenuSystem);
            break;

        case kPressSounds:    synthlib_front_panel_open_menu(kMenuOsc + (uint32_t)group[kGroupOsc]);
            break;

        case kPressPads:      synthlib_front_panel_close();
            break;

        case kPressSoft:

            if (synthlib_front_panel_menu_open()) {
                synthlib_front_panel_close();
            } else if (gHost->changed(user)) {
                gHost->revert(user);
            }
            break;

        case kPressBeats:     gPads = shift ? ePadsTunings : ePadsBeats;
            break;

        case kPressSteps:     gPads = shift ? ePadsTunings : ePadsSteps;
            break;

        case kPressSixteen:   gPads = shift ? ePadsLevels : ePadsTunings;
            break;

        case kPressLevels:    gPads = ePadsLevels;
            break;

        case kPressEvents:    synthlib_panel_ui_show_page(TP_SEQ_PAGE);
            break;

        case kPressErase:     tpsp_erase(user);
            break;

        case kPressCopy:      tpsp_copy(user);
            gPads                   = tpsp_copying() ? ePadsBeats : gPads;
            break;

        case kPressUndo:

            if (shift) {
                (void)synthlib_undo_step(user, false, synthlib_panel_ui_edit);
            } else {
                tsq_undo(tp_seq(user));
            }
            break;

        case kPressRecord:    tpsp_record(user);
            break;

        case kPressStop:      tpsp_play(user, false);
            break;

        case kPressPlay:

            if (shift) {
                tap(seconds_now());
            } else {
                tpsp_play(user, true);
            }
            break;

        case kPressPageUp:    page(user, -1);
            break;

        case kPressPageDown:  page(user, 1);
            break;

        case kPressPrevious:  gHost->step(user, -1);
            break;

        case kPressNext:      gHost->step(user, 1);
            break;

        case kPressLeft:      synthlib_front_panel_move(-1);
            break;

        case kPressRight:     synthlib_front_panel_move(1);
            break;

        case kPressUp:        synthlib_front_panel_step(user, 1);
            break;

        case kPressDown:      synthlib_front_panel_step(user, -1);
            break;

        default:              break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    if ((id >= kPressEnv) && (id < kPressEnv + TP_ENVELOPES)) {
        return group[kGroupEnv] == (int32_t)(id - kPressEnv);
    }

    if ((id >= kLedOsc) && (id < kLedOsc + 4)) {
        return group[kGroupOsc] == (int32_t)(id - kLedOsc);
    }

    switch (id) {
        case kPrinted:       return true;

        case kLedShift:      return group[kGroupShift] != 0;

        case kPressAd:       return step_at(eTpEnvMode, values) == 0;

        case kPressPoles:    return step_at(eTpFourPole, values) > 0;

        case kPressReverse:
        case kPressRoll:
        case kPressDelay:
        case kPressPlayback:
        case kPressLatch1:
        case kPressLatch2:
        case kPressSolo:
        case kPressFixed:
        case kPressClick:    return step_at(switched(id), values) > 0;

        case kPressMix:      return (step_at(kMuteBeat, values) > 0) || tp_silenced(user);

        case kLedThird1:
        case kLedThird2:     return gThird[id - kLedThird1];

        case kPressBank:     return gBankB;

        case kPressList:     return step_at(kPlayList, values) > 0;

        case kPressErase:    return atomic_load(&tp_seq(user)->erase);

        case kPressRecord:   return atomic_load(&tp_seq(user)->record);

        case kPressPlay:     return atomic_load(&tp_seq(user)->running);

        case kPressCopy:     return tpsp_copying();

        case kPressLfo:      return group[kGroupLfo] != 0;

        case kPressMod:      return synthlib_front_panel_menu_is(kMenuMod);

        case kPressSystem:   return synthlib_front_panel_menu_is(kMenuSystem);

        case kPressSounds:   return open_between(kMenuOsc, kMenuMix);

        case kPressPads:     return !synthlib_front_panel_menu_open();

        case kPressBeats:    return gPads == ePadsBeats;

        case kPressSteps:    return gPads == ePadsSteps;

        case kPressSixteen:  return gPads == ePadsTunings;

        case kPressLevels:   return gPads == ePadsLevels;

        default:             return false;
    }
}

// ---- The pads and the ribbons - notes §4 -----------------------------------------------------------------------

static int pad_note(int pad) {                                                         // a major scale from the sound's own pitch, up from pad 9 and on along the top row
    static const int kScale[7] = {0, 2, 4, 5, 7, 9, 11};
    int              step      = ((pad >= 8) ? pad - 8 : pad + 8) + (gBankB ? 5 : 21); // from three octaves down

    return (gPads == ePadsLevels) ? 60 : 24 + (12 * (step / 7)) + kScale[step % 7];
}

static double pad_velocity(int pad, double y) {
    int            step   = (pad >= 8) ? pad - 8 : pad + 8;

    if (gPads == ePadsLevels) {
        return (step + 1) / 16.0;
    }
    const double * values = synthlib_panel_ui_values();
    int            curve  = step_at(kVelCurve, values);

    if (step_at(kFixedLevel, values) > 0) {
        return (step_at(kFixedVelocity, values) + 1) / 127.0;
    }
    return (curve > 0) ? tp_curved(curve, (int)lround(127.0 * y)) / 127.0 : 0.25 + (0.75 * y);   // harder towards the top
}

static uint32_t slider_of(uint32_t strip) {
    static const uint32_t kSlider[2][2] = {{kSlider1, kSlider3}, {kSlider2, kSlider4}};

    return kSlider[strip - kRibbon1][gThird[strip - kRibbon1] ? 1 : 0];
}

static uint32_t press_of(uint32_t strip) {
    static const uint32_t kPress[2][2] = {{kPress1, kPress3}, {kPress2, kPress4}};

    return kPress[strip - kRibbon1][gThird[strip - kRibbon1] ? 1 : 0];
}

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {
    if ((id == kRibbon1) || (id == kRibbon2)) {
        int  side    = (int)(id - kRibbon1);
        bool latched = step_at((side == 0) ? kLatch1 : kLatch2, synthlib_panel_ui_values()) > 0;

        synthlib_front_panel_edit(user, slider_of(id), ((phase == eSynthLibFrontUp) && !latched) ? 0.0 : fmin(1.0, fmax(1.0 / 127.0, y)));   // 0: not touched
        synthlib_front_panel_edit(user, press_of(id), (phase == eSynthLibFrontUp) ? 0.0 : fmin(1.0, fmax(0.0, x)));
        return;
    }
    static int note = -1;                      // as struck, whatever the keys say when it is let go
    int        pad  = (int)(id - kPad1);

    if (((gPads == ePadsBeats) || (gPads == ePadsSteps)) && (gHeld < 0)) {   // chosen, not played
        gPressed = (phase == eSynthLibFrontUp) ? -1 : pad;

        if ((phase == eSynthLibFrontDown) && (gPads == ePadsBeats)) {
            tpsp_choose_beat(user, pad);
        } else if (phase == eSynthLibFrontDown) {
            tpsp_step_press(user, pad);
        }
        return;
    }

    if (phase == eSynthLibFrontDown) {
        gHeld = pad;
        note  = pad_note(pad);
        gHost->key(user, note, pad_velocity(pad, fmin(1.0, fmax(0.0, y))));
    } else if (phase == eSynthLibFrontUp) {
        gHeld = -1;
        gHost->key(user, note, 0.0);
    }
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;

    if ((id == kRibbon1) || (id == kRibbon2)) {
        *x = 0.5;
        *y = values[slider_of(id)];
        return *y > 0.0;
    }
    return false;
}

static bool struck(void * user, int note, int * velocity) {   // a moment ago
    static const void * whose;
    static unsigned     seen[128];
    static double       when[128];
    unsigned            count = tp_struck(user, note, velocity);

    if (whose != user) {
        whose = user;

        for (int n = 0; n < 128; n++) {
            seen[n] = tp_struck(user, n, NULL);
            when[n] = -1.0;
        }
    }

    if (seen[note] != count) {
        seen[note] = count;
        when[note] = synthlib_front_panel_time();
    }
    return synthlib_front_panel_time() - when[note] < GLOW_S;
}

static double glow(void * user, uint32_t id, const double * values) {   // notes §4
    int  pad = (int)(id - kPad1), velocity = 0;
    bool dim = false, full = (pad == gHeld) || (pad == gPressed);

    if ((id < kPad1) || (id >= kPad1 + 16)) {
        return 0.0;
    }

    switch (gPads) {
        case ePadsBeats:
            dim  = step_at(kBeat, values) == pad;
            full = full || (atomic_load(&tp_seq(user)->running) && (atomic_load(&tp_seq(user)->shownBeat) == pad));
            break;

        case ePadsSteps:
            dim  = tpsp_step_on(user, pad);
            full = full || (tpsp_step_playing(user) == pad);
            break;

        case ePadsLevels:
            full = full || (struck(user, pad_note(pad), &velocity) && (((velocity * 16 + 126) / 127) - 1 == ((pad >= 8) ? pad - 8 : pad + 8)));
            break;

        default:
            full = full || struck(user, pad_note(pad), NULL);
            break;
    }
    return full ? 1.0 : dim ? GLOW_DIM : 0.0;
}

static bool soft_key(void * user, char * out, size_t len) {
    bool open = synthlib_front_panel_menu_open();

    snprintf(out, len, open ? "Exit" : "Revert Snd");
    return open || gHost->changed(user);
}

static void rest(void * user, char * upper, char * lower, size_t len) {
    snprintf(upper, len, "%s", gHost->sound(user));
    static const char *const kNames[] = {"16 Tunings", "16 Levels", "16 Beats", "16 Time Steps"};

    snprintf(lower, len, "%s", ((gPads == ePadsBeats) && tpsp_copying()) ? "Copy To" : ((gPads == ePadsTunings) && gBankB) ? "16 Tunings B" : kNames[gPads]);
}

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {   // what has no parameter and no legend of its own
    {eSynthLibFrontPad, kRibbon1, kRibbon2, "FX STRIP\nUp and down is one movement, across another. What they move is set in NOTE FX, BEAT FX and the mod paths."},
    {eSynthLibFrontPad, kPad1, kPad1 + 15, "PAD\nPlays the sound, at the notes of a scale or from soft to hard, and lights as the beat plays it. With 16 BEATS lit it chooses a beat, with 16 TIME STEPS lit it turns a step on or off."},
    {eSynthLibFrontEncoder, 0, 0, "DISPLAY KNOB\nTurns the value shown above it on the display. With no page open the last two choose a category of sounds and load them one after another."},
    {eSynthLibFrontKnob, kDialTempo, kDialTempo, "BPM\nThe tempo: the host's in a plug-in, its own in the application. With Shift it is the swing."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gTpFrontPanel = {
    .x              = (TP_CANVAS_W - (765.0 * SCALE)) / 2.0,
    .y              =                  90.0 - (TOP * SCALE),
    .originX        = LEFT,
    .scaleX         = SCALE,
    .scaleY         = SCALE,
    .parts          = kParts,
    .count          = COUNT(kParts),
    .menus          = kMenus,
    .knobSize       =                                  17.0,
    .buttonW        =                                  19.0,
    .buttonH        =                                   9.0,
    .ledSize        =                                   4.0,
    .textH          =                                   5.4,
    .textMinH       =                                   3.6,
    .metalButtons   = true,
    .knobStyle      = eSynthLibFrontKnobsPointer,
    .knobColour     =                              0xD8D6D2,
    .buttonColour   = KEYCAP,
    .litColour      = RED,
    .dimInk         = FAINT,
    .shiftInk       = SOFT,
    .displayColour  =                              0x05070C,
    .displayInk     =                              0xBFE3FF,
    .displayValues  =                                     4,
    .displayColumns = true,
    .shiftGroup     = kGroupShift,
    .knob           = knob,
    .own            = own,
    .turn           = turn,
    .press          = press,
    .lit            = lit,
    .rest           = rest,
    .move           = move,
    .spot           = spot,
    .tips           = kTips,
    .tipCount       = COUNT(kTips),
    .homeMenu       = kMenuPads + 1,
    .softKey        = soft_key,
    .glow           = glow,
    .glowColour     = GLOW,
};
