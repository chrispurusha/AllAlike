/*
 * Nl3Alike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/nl3FrontPanel.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "nl3FrontPanel.h"
#include "nl3Draw.h"
#include "nl3Params.h"
#include "nl3Patch.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE             SYNTHLIB_FRONT_NONE
#define OWN              SYNTHLIB_FRONT_OWN
#define RINGS            (26)                 // the knobs a morph may move
#define MORPHS           (4)
#define MASK_STEPS       (16)
#define MORPH_NOTHING    (128.0 / 255.0)      // a range of 0
#define NOTE_TRIG        (60)
#define NOTE_TRIG_VEL    (0.8)
#define LOWEST_KEY       (36)
#define WHITE_KEYS       (18)
#define BLINK_HZ         (2.5)
#define LFO_SEEN_HZ      (12.0)

#define SCALE            (0.1668)             // notes §1: the table's units, 0.128 mm each, to the canvas
#define PANEL_X          (8.0)
#define PANEL_Y          (147.0)
#define PANEL_LEFT       (-80.0)

#define BODY             (0xDB2A31)
#define BODY_LIGHT       (0xE8474B)
#define BODY_DARK        (0xA91D25)
#define DARK             (0x34354A)
#define DARKER           (0x26273A)
#define LIGHT            (0x87919D)
#define ORANGE           (0xEBA94F)
#define PALE             (0xF4F4F2)
#define SECOND           (0x2B2D45)           // the second functions, on the light parts
#define SECOND_DARK      (0x8E97AF)           // and on the dark
#define GREEN            (0x8FE04A)
#define RED              (0xFF4A36)
#define SLOT             (0x2A2A2D)

enum {                                        // 0 to 25: as kMorphed
    kKnobMaster = RINGS,
    kKnobArpRate,
    kKnobGlide,
    kKnobDetune,
    kKnobDial
};
enum {
    kBlockLfo1Wave = 0,
    kBlockLfo1Dest,
    kBlockLfo2Wave,
    kBlockLfo2Dest,
    kBlockMEnvDest,
    kBlockOsc1Wave,
    kBlockOsc2Wave,
    kBlockOscMod,
    kBlockSingle,
    kBlockMulti,
    kBlocks
};
enum {
    kPressBlock   = 0,                         // a block's own button
    kPressMorph   = kBlocks,                   // velocity, keyboard, touch, wheel
    kPressMonitor = kPressMorph + MORPHS,
    kPressShift,
    kPressArp,
    kPressVibrato,
    kPressGlide,
    kPressMono,
    kPressClock,                               // the four menus
    kPressMidi,
    kPressSynth,
    kPressSound,
    kPressStore,
    kPressUp,
    kPressLeft,
    kPressRight,
    kPressDown,
    kPressOctaveDown,
    kPressOctaveUp,
    kPressChord,
    kPressHold,
    kPressPartial,
    kPressSlope,
    kPressTrack,
    kLedShifted,                               // and one for each of kShifted
    kLedMorph   = kLedShifted + 32,
    kLedMenu    = kLedMorph + MORPHS,
    kLedOctave  = kLedMenu + 4,
    kLedVibrato = kLedOctave + 5,              // wheel, touch
    kLedGlide   = kLedVibrato + 2,             // auto, on
    kLedMono    = kLedGlide + 2,               // on, lo, hi
    kLedEnvKbs  = kLedMono + 3,                // env and kbs, twice
    kLedDest    = kLedEnvKbs + 4,              // 1 and 2, three times
    kLedSlope   = kLedDest + 6,
    kLedLfo     = kLedSlope + 3,
    kLedSlotA   = kLedLfo + 2,
    kLedStore,
    kArrow                                     // six for each block
};
enum {
    kMoveStick = 0,
    kMoveWheel
};
typedef enum {
    ePageValues = 0,
    ePageMask,
    ePageName,
    ePageCategory,
    ePageClock
} tPageKind;

typedef struct {
    tPageKind          kind;
    const char *       title;
    tSynthLibFrontItem item[3];
} tMenuPage;

typedef struct {
    const tMenuPage * pages;
    uint32_t          count;
} tMenu;

/* *INDENT-OFF* */   // hand-aligned
static const uint32_t kMorphed[RINGS] = {     // in the order each group's ranges stand
    kNl3ParamLfo1Rate,   kNl3ParamLfo1Amount,  kNl3ParamLfo2Rate,    kNl3ParamLfo2Amount,   kNl3ParamMEnvAttack, kNl3ParamMEnvDecay,
    kNl3ParamMEnvAmount, kNl3ParamOsc2Fine,    kNl3ParamOsc2Coarse,  kNl3ParamOscModAmount, kNl3ParamOscMix,     kNl3ParamOsc1Shape,
    kNl3ParamOsc2Shape,  kNl3ParamAmpAttack,   kNl3ParamAmpDecay,    kNl3ParamAmpSustain,   kNl3ParamAmpRelease, kNl3ParamFEnvAttack,
    kNl3ParamFEnvDecay,  kNl3ParamFEnvSustain, kNl3ParamFEnvRelease, kNl3ParamFEnvAmount,   kNl3ParamCutoff,     kNl3ParamCutoff2,
    kNl3ParamResonance,  kNl3ParamLevel,
};
static const uint32_t kGroups[MORPHS] = {kNl3ParamMorphVelocity_Lfo1Rate, kNl3ParamMorphKbd_Lfo1Rate, kNl3ParamMorphTouch_Lfo1Rate, kNl3ParamMorphWheel_Lfo1Rate};

// notes §2: what SHIFT turns or presses instead, each with an LED of its own
static const struct { uint32_t knob, param; } kShifted[] = {
    {kNl3ParamLfo1Rate, kNl3ParamLfo1ClockSync},    {kNl3ParamLfo1Amount, kNl3ParamLfo1Invert},     {kNl3ParamLfo2Rate, kNl3ParamLfo2ClockSync},
    {kNl3ParamLfo2Amount, kNl3ParamLfo2Invert},     {kNl3ParamMEnvAttack, kNl3ParamMEnvExpAttack},  {kNl3ParamMEnvDecay, kNl3ParamMEnvRelease},
    {kNl3ParamMEnvAmount, kNl3ParamMEnvInvert},     {kNl3ParamOscMix, kNl3ParamOscMixNoise},        {kNl3ParamAmpAttack, kNl3ParamAmpExpAttack},
    {kNl3ParamFEnvAttack, kNl3ParamFEnvExpAttack},  {kNl3ParamFEnvAmount, kNl3ParamFEnvInvert},     {kNl3ParamArpRate, kNl3ParamArpClockSync},
    // the rest are buttons'
    {NONE, kNl3ParamLfo1Mono},   {NONE, kNl3ParamLfo2Mono},   {NONE, kNl3ParamMEnvRepeat},  {NONE, kNl3ParamOsc1Sync}, {NONE, kNl3ParamOsc2Sync},
    {NONE, kNl3ParamOsc2Kbt},    {NONE, kNl3ParamFilterBypass}, {NONE, kNl3ParamFilter2Env}, {NONE, kNl3ParamOsc2Partial}, {NONE, kNl3ParamFilterTrack},
    {NONE, kNl3ParamChordMemory}, {NONE, kNl3ParamKbHold}, {NONE, kNl3ParamArpRun},
};
enum {                                        // their places in it
    kSClock1 = 0, kSInvert1, kSClock2, kSInvert2, kSExpM, kSRelease, kSInvertM, kSNoise, kSExpA, kSExpF, kSInvertF, kSClockArp,
    kSMono1, kSMono2, kSRepeat, kSSync1, kSSync2, kSKbtOff, kSBypass, kSFiltEnv, kSPartial, kSTrack, kSChord, kSHold, kSRun
};

// notes §3: a block's parameter, and what SHIFT and its button step instead
static const struct { uint32_t param, shifted; } kBlockOf[kBlocks] = {
    {kNl3ParamLfo1Waveform, kNl3ParamLfo1EnvKbs}, {kNl3ParamLfo1Dest, kNl3ParamLfo1Mono}, {kNl3ParamLfo2Waveform, kNl3ParamLfo2EnvKbs},
    {kNl3ParamLfo2Dest, kNl3ParamLfo2Mono},       {kNl3ParamMEnvDest, kNl3ParamMEnvRepeat}, {kNl3ParamOsc1Waveform, kNl3ParamOsc1Sync},
    {kNl3ParamOsc2Waveform, kNl3ParamOsc2Sync},   {kNl3ParamOscModType, NONE},            {kNl3ParamFilterType, NONE},
    {kNl3ParamFilter2Type, kNl3ParamFilter2Env},
};

#define GAP    {NONE, NULL, NULL}
static const tMenuPage kClockPages[] = {
    {ePageClock, "Clock", {GAP, GAP, GAP}},
    {ePageValues, "Clock Key Sync", {{kNl3ParamArpKbdSync, "", NULL}, GAP, GAP}},
};
static const tMenuPage kMidiPages[] = {
    {ePageValues, "MIDI Global", {{kNl3ParamHwChannel, "Channel", NULL}, GAP, {kNl3ParamHwLink, "Link", NULL}}},
    {ePageValues, "MIDICtrl", {{kNl3ParamReceiveCc, "", NULL}, GAP, GAP}},
    {ePageValues, "Instr. SysEx ID", {{kNl3ParamHwDevice, "", NULL}, GAP, GAP}},
};
static const tMenuPage kSynthPages[] = {
    {ePageValues, "Master Tune", {{kNl3ParamMasterTune, "", NULL}, GAP, GAP}},
};
static const tMenuPage kSoundPages[] = {
    {ePageValues, "ARP  Range Mode", {{kNl3ParamArpMode, "", NULL}, {kNl3ParamArpRange, "Oct", NULL}, {kNl3ParamArpVariation, "", NULL}}},
    {ePageValues, "ARP SubMode", {{kNl3ParamArpSubDirection, "", NULL}, {kNl3ParamArpSubRange, "Range", NULL}, GAP}},
    {ePageMask, "ARP Mask", {GAP, GAP, GAP}},
    {ePageValues, "Vibrato Amt Freq", {{kNl3ParamVibratoAmount, "", NULL}, {kNl3ParamVibratoRate, "", NULL}, GAP}},
    {ePageName, "Program Name", {GAP, GAP, GAP}},
    {ePageCategory, "Program Category", {GAP, GAP, GAP}},
};
#define VIBRATO_PAGE    (3)
static const tMenu kMenus[] = {{kClockPages, COUNT(kClockPages)}, {kMidiPages, COUNT(kMidiPages)}, {kSynthPages, COUNT(kSynthPages)}, {kSoundPages, COUNT(kSoundPages)}};

#define PART(kind, id, x, y, w, h, text, second, ink, fill, does, a, b)    {eSynthLibFront ## kind, id, x, y, w, h, text, second, ink, fill, eSynthLibFront ## does, a, b}
#define FILL(x, y, w, h, colour)          PART(Plate, 0, x, y, w, h, NULL, NULL, 0, colour, Nothing, 0, 0)
#define ROUND(x, y, w, h, r, colour)      PART(Round, 0, x, y, w, h, NULL, NULL, 0, colour, Nothing, 0, r)
#define CURVED(x, y, w, h, r, first, colour)  PART(Round, 0, x, y, w, h, NULL, NULL, 0, colour, Nothing, first, r)
#define WEDGE(x, y, w, h, colour)         PART(Corner, 0, x, y, w, h, NULL, NULL, 0, colour, Nothing, 0, 0)
#define RULE(x1, y1, x2, y2, ink)         PART(Line, 0, x1, y1, x2, y2, NULL, NULL, ink, 0, Nothing, 0, 0)
#define FIT(x, y, w, h, label, ink)       PART(Text, 0, x, y, w, h, label, NULL, ink, 0, Nothing, 0, 0)
#define LEFT(x, y, h, label, ink)         PART(TextLeft, 0, x, y, 0, h, label, NULL, ink, 0, Nothing, 0, 0)
#define RIGHT(x, y, h, label, ink)        PART(TextRight, 0, x, y, 0, h, label, NULL, ink, 0, Nothing, 0, 0)
#define STROKE(x, y, w, h, points, ink)   PART(Stroke, 0, x, y, w, h, points, NULL, ink, 0, Nothing, 0, 0)
#define PUSH(id, x, y)                    PART(Button, id, x, y, 0, 0, NULL, NULL, PALE, 0, Product, 0, 0)
#define TALL(id, x, y)                    PART(Button, id, x, y, 9.7, 19.6, NULL, NULL, PALE, 0, Product, 0, 0)
#define FLIP(x, y, param)                 PART(Button, 0, x, y, 0, 0, NULL, NULL, PALE, 0, Toggle, param, 0)
#define DEAD(x, y, label)                 PART(Button, 0, x, y, 0, 0, label, NULL, PALE, 0, Nothing, 0, 0)
#define LED(id, x, y, colour)             PART(Led, id, x, y, 0, 0, NULL, NULL, 0, colour, Product, 0, 0)
#define LEDP(x, y, param, colour)         PART(Led, 0, x, y, 0, 0, NULL, NULL, 0, colour, Toggle, param, 0)
#define LEDX(x, y)                        PART(Led, 0, x, y, 0, 0, NULL, NULL, 0, GREEN, Nothing, 0, 0)
#define RING(id, x, y, scale)             PART(Knob, id, x, (y) + 11, 32.2, 0, NULL, scale, PALE, 0, Nothing, eSynthLibFrontLedRing, 0)
#define RINGC(id, x, y, scale, colour)    PART(Knob, id, x, (y) + 11, 32.2, 0, NULL, scale, PALE, colour, Nothing, eSynthLibFrontLedRing, 0)
#define POT(id, x, y)                     PART(Knob, id, x, y, 16.5, 0, NULL, NULL, PALE, 0, Nothing, eSynthLibFrontLedPot, 0)
#define NAME(x, y, w, label)              FIT(x, (y) + 86, w, 4.7, label, PALE)
#define SUB(x, y, w, label)               FIT(x, (y) + 91, w, 4.3, label, SECOND)
#define ARROWS(block, x, y) \
    FILL((x) - 29, (y) - 57, 58, 114, SLOT), \
    PART(Arrow, kArrow + ((block) * 6) + 0, (x) - 13, (y) + 40, 0, 0, NULL, NULL, 0, GREEN, Product, 0, -1), PART(Arrow, kArrow + ((block) * 6) + 1, (x) - 13, y, 0, 0, NULL, NULL, 0, GREEN, Product, 0, -1), \
    PART(Arrow, kArrow + ((block) * 6) + 2, (x) - 13, (y) - 40, 0, 0, NULL, NULL, 0, GREEN, Product, 0, -1), PART(Arrow, kArrow + ((block) * 6) + 3, (x) + 13, (y) - 40, 0, 0, NULL, NULL, 0, GREEN, Product, 0, 1), \
    PART(Arrow, kArrow + ((block) * 6) + 4, (x) + 13, y, 0, 0, NULL, NULL, 0, GREEN, Product, 0, 1), PART(Arrow, kArrow + ((block) * 6) + 5, (x) + 13, (y) + 40, 0, 0, NULL, NULL, 0, GREEN, Product, 0, 1)
#define SIDEL(x, y, wide, label)          PART(TextLeft, 0, x, y, wide, 4.2, label, NULL, PALE, 0, Nothing, 0, 0)
#define SIDER(x, y, wide, label)          PART(TextRight, 0, x, y, wide, 4.2, label, NULL, PALE, 0, Nothing, 0, 0)
#define SIDES(x, y, wl, wr, l1, l2, l3, r1, r2, r3) \
    SIDER((x) - 34, (y) - 53, wl, l1), SIDER((x) - 34, (y) - 13, wl, l2), SIDER((x) - 34, (y) + 27, wl, l3), \
    SIDEL((x) + 34, (y) - 53, wr, r1), SIDEL((x) + 34, (y) - 13, wr, r2), SIDEL((x) + 34, (y) + 27, wr, r3)
#define W_SQUARE    "0900505999"
#define W_SAW       "090099"
#define W_ROOF      "095199"
#define W_WAVE      "05112132435567788796"
#define W_STEPS     "0905252030345459596696"
#define W_SMOOTH    "0918213243566176899"
#define W_NOISE     "0514263147505963728195"
#define GLYPHS(x, y, l1, l2, l3, r1, r2, r3) \
    STROKE((x) - 53, (y) - 40, 4.4, 2.8, l1, PALE), STROKE((x) - 53, y, 4.4, 2.8, l2, PALE), STROKE((x) - 53, (y) + 40, 4.4, 2.8, l3, PALE), \
    STROKE((x) + 53, (y) - 40, 4.4, 2.8, r1, PALE), STROKE((x) + 53, y, 4.4, 2.8, r2, PALE), STROKE((x) + 53, (y) + 40, 4.4, 2.8, r3, PALE)
#define FRAME(x, y, w, h, title) \
    ROUND(x, y, w, h, 40, ORANGE), CURVED((x) + 6, (y) + 6, (w) - 12, (h) - 12, 34, 120, LIGHT), \
    FILL((x) + 20, y, 200, 24, ORANGE), LEFT((x) + 38, (y) - 1, 4.4, title, SECOND)
#define TAB(x, y, w, title)               FILL((x) - ((w) / 2), y, w, 25, ORANGE), FIT(x, (y) - 1, (w) * SCALE, 4.4, title, SECOND)
#define HEAD(x, w, title)                 FILL(x, 94, w, 29, ORANGE), FIT((x) + ((w) / 2), 95, ((w) - 6) * SCALE, 4.4, title, SECOND)
#define CHIP(x, y, w, title)              FILL((x) - ((w) / 2), y, w, 27, SECOND), FIT(x, (y), (w) * SCALE, 4.2, title, PALE)
#define TIMES    "0\n5m\n50m\n0.3s\n1.5s\n5s\n15s\n45s"
#define TENTHS   "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10"
#define PERIODS  "34s\n6s\n2s\n2Hz\n8Hz\n30Hz\n100Hz\n540Hz"
#define PITCHES  "12Hz\n45\n120\n300\n800\n2k\n6k\n20k"

// notes §1: from the panel's top left corner, a unit 0.128 mm
static const tSynthLibFrontPart kParts[] = {
    FILL(-80, 0, 4580, 2164, BODY),       FILL(-80, 0, 4580, 12, BODY_LIGHT),   FILL(-80, 2136, 4580, 28, 0x17171A),
    ROUND(-32, 75, 1138, 1952, 60, DARK), WEDGE(-36, 1715, 1090, 300, BODY),    FILL(-36, 2014, 1100, 20, BODY),
    FILL(1106, 12, 30, 2124, BODY_DARK),
    ROUND(1080, 75, 3400, 900, 40, DARK), FILL(1106, 1030, 3394, 28, BODY_DARK),

    // the left block
    ROUND(-22, 83, 1102, 1130, 50, LIGHT),
    FILL(700, 1180, 380, 128, LIGHT),     WEDGE(700, 1205, 380, 104, DARK),
    ROUND(-2, 358, 230, 662, 34, DARK),   WEDGE(190, 366, 330, 96, DARK),       ROUND(-2, 458, 1068, 562, 34, DARK),
    FIT(80, 98, 26, 5.4, "MASTER\nLEVEL", PALE),                                 POT(kKnobMaster, 79, 219),
    LEDX(219, 205),                       FIT(219, 224, 16, 4.3, "MIDI In", PALE),
    HEAD(276, 154, "ARPEGGIO"),           HEAD(437, 154, "VIBRATO"),            HEAD(596, 154, "GLIDE"),
    HEAD(757, 153, "VOICE MODE"),         HEAD(916, 154, "UNISON"),
    RULE(437, 94, 437, 424, SECOND),      RULE(596, 94, 596, 424, SECOND),      RULE(756, 94, 756, 424, SECOND),  RULE(916, 94, 916, 424, SECOND),
    FIT(357, 128, 22, 4.7, "Rate", PALE), POT(kKnobArpRate, 354, 219),          LED(kLedShifted + kSClockArp, 310, 289, RED), LEFT(328, 276, 4.3, "Clock", SECOND),
    RIGHT(382, 314, 4.7, "Run", PALE),    LED(kLedShifted + kSRun, 404, 330, GREEN), PUSH(kPressArp, 352, 388),
    RIGHT(542, 279, 4.7, "Wheel", PALE),  LED(kLedVibrato, 564, 295, GREEN),    PART(TextRight, 0, 542, 314, 14.5, 4.7, "A.Touch", NULL, PALE, 0, Nothing, 0, 0), LED(kLedVibrato + 1, 564, 330, GREEN),
    PUSH(kPressVibrato, 513, 388),
    FIT(676, 128, 22, 4.7, "Rate", PALE), POT(kKnobGlide, 675, 219),            RIGHT(701, 279, 4.7, "Auto", PALE), LED(kLedGlide, 723, 295, GREEN),
    RIGHT(701, 314, 4.7, "On", PALE),     LED(kLedGlide + 1, 723, 331, GREEN),  PUSH(kPressGlide, 674, 388),
    RIGHT(860, 137, 4.7, "Mono", PALE),   LED(kLedMono, 882, 154, GREEN),       PUSH(kPressMono, 833, 221),
    RIGHT(786, 257, 4.3, "Lo", SECOND),   LED(kLedMono + 1, 808, 273, GREEN),   RIGHT(862, 257, 4.3, "Hi", SECOND), LED(kLedMono + 2, 882, 273, GREEN),
    RIGHT(860, 314, 4.7, "Legato", PALE), LEDP(882, 330, kNl3ParamLegato, GREEN), FLIP(833, 388, kNl3ParamLegato),
    FIT(996, 128, 24, 4.7, "Detune", PALE), POT(kKnobDetune, 993, 219),         RIGHT(1020, 314, 4.7, "On", PALE), LEDP(1041, 330, kNl3ParamUnison, GREEN),
    FLIP(995, 388, kNl3ParamUnison),
    RULE(354, 436, 648, 436, SECOND),     RULE(704, 436, 995, 436, SECOND),     FIT(676, 421, 20, 4.3, "Edit", SECOND),

    FIT(156, 402, 24, 4.7, "Navigator", PALE),
    FILL(150, 535, 9, 48, BODY),          PUSH(kPressUp, 154, 467),             PUSH(kPressLeft, 91, 554),         PUSH(kPressRight, 219, 554),      PUSH(kPressDown, 154, 645),
    PART(Knob, kKnobDial, 154, 866, 31.4, 0, NULL, NULL, PALE, 0, Nothing, eSynthLibFrontLedPlain, 1),
    FIT(420, 464, 13, 4.9, "Master\nClock", PALE), LED(kLedMenu, 469, 497, RED), PUSH(kPressClock, 417, 554),
    RIGHT(568, 480, 4.7, "MIDI", PALE),   LED(kLedMenu + 1, 590, 497, RED),     PUSH(kPressMidi, 543, 554),        FIT(549, 590, 20, 4.3, "Dump One", SECOND_DARK),
    RIGHT(696, 480, 4.7, "Synth", PALE),  LED(kLedMenu + 2, 717, 497, RED),     PUSH(kPressSynth, 669, 554),       FIT(674, 590, 20, 4.3, "FM Init", SECOND_DARK),
    RIGHT(823, 480, 4.7, "Sound", PALE),  LED(kLedMenu + 3, 844, 497, RED),     PUSH(kPressSound, 794, 554),       FIT(796, 590, 20, 4.3, "Sound Init", SECOND_DARK),
    FILL(476, 530, 8, 48, BODY),          FILL(602, 530, 8, 48, BODY),          FILL(727, 530, 8, 48, BODY),
    RIGHT(1018, 482, 4.7, "Store", PALE), LED(kLedStore, 1042, 499, RED),       PART(Button, kPressStore, 992, 554, 0, 0, NULL, NULL, PALE, 0xE8501C, Product, 0, 0),
    FIT(996, 590, 22, 4.3, "Store as...", SECOND_DARK),
    FILL(310, 642, 592, 220, BODY),       FILL(325, 653, 571, 199, BODY_DARK),
    PART(Display, 0, 357, 684, 508, 137, NULL, NULL, 0, 0, Nothing, 0, 0),
    FIT(992, 659, 21, 4.9, "Performance\nMode", SECOND_DARK), LEDX(1042, 699),  DEAD(992, 757, "Performance"),
    RIGHT(400, 881, 4.7, "A", PALE),      LED(kLedSlotA, 422, 898, GREEN),      RIGHT(525, 881, 4.7, "B", SECOND_DARK), LEDX(547, 898),
    RIGHT(648, 881, 4.7, "C", SECOND_DARK), LEDX(670, 898),                     RIGHT(772, 881, 4.7, "D", SECOND_DARK), LEDX(794, 898),
    DEAD(417, 957, "Slot A"),             DEAD(543, 957, "Slot B"),             DEAD(669, 957, "Slot C"),          DEAD(794, 957, "Slot D"),
    FILL(476, 934, 8, 48, BODY),          FILL(602, 934, 8, 48, BODY),          FILL(727, 934, 8, 48, BODY),
    PART(TextRight, 0, 1020, 883, 19, 4.3, "KB Split", NULL, SECOND_DARK, 0, Nothing, 0, 0), LEDX(1042, 900),            DEAD(992, 954, "KB Split"),        FIT(996, 988, 20, 4.6, "Set Split", SECOND_DARK),

    LED(kLedOctave, 72, 1070, GREEN),     LED(kLedOctave + 1, 111, 1070, GREEN), LED(kLedOctave + 2, 149, 1070, GREEN), LED(kLedOctave + 3, 188, 1070, GREEN), LED(kLedOctave + 4, 226, 1070, GREEN),
    FIT(150, 1084, 28, 4.7, "Octave Shift", PALE), PUSH(kPressOctaveDown, 88, 1156), PUSH(kPressOctaveUp, 211, 1156), FILL(146, 1132, 8, 48, BODY),
    ROUND(302, 1030, 184, 298, 22, DARK), ROUND(308, 1036, 172, 286, 20, LIGHT),
    PART(TextRight, 0, 420, 1044, 17, 4.7, "Chord Mem", NULL, PALE, 0, Nothing, 0, 0), LED(kLedShifted + kSChord, 441, 1061, RED), PUSH(kPressChord, 391, 1117),
    PART(TextRight, 0, 420, 1174, 17, 4.7, "KB Hold", NULL, PALE, 0, Nothing, 0, 0), LED(kLedShifted + kSHold, 441, 1190, RED), PUSH(kPressHold, 391, 1249), FIT(394, 1284, 20, 4.3, "Panic", SECOND),
    FILL(514, 1100, 244, 102, DARKER),    PART(Wheel, kMoveStick, 636, 1151, 39.4, 15.7, NULL, NULL, 0, 0xD9822B, Nothing, 0, 2),
    ROUND(837, 1033, 230, 180, 22, DARK), FIT(942, 1038, 34, 4.3, "ACTIVE DEVICE", ORANGE),
    LEDX(863, 1080), LEFT(886, 1064, 4.3, "P-Stick", SECOND_DARK), LEDX(863, 1125), PART(TextLeft, 0, 886, 1109, 13, 4.3, "S-Pedal", NULL, SECOND_DARK, 0, Nothing, 0, 0), LEDX(863, 1169), LEFT(886, 1153, 4.3, "Wheel", SECOND_DARK),
    PART(Button, 0, 1000, 1125, 9.7, 19.6, "Active Device", NULL, PALE, 0, Nothing, 0, 0),
    ROUND(786, 1270, 80, 420, 14, 0x1B1B24), PART(Wheel, kMoveWheel, 826, 1480, 9.4, 64, NULL, NULL, 0, 0xB9BDC2, Nothing, 0, 1),

    // the morphs
    FIT(1230, 62, 32, 4.3, "MORPH ASSIGN", ORANGE), ROUND(1130, 90, 196, 516, 30, LIGHT),
    FIT(1238, 118, 26, 4.7, "Velocity", PALE),      LED(kLedMorph, 1151, 178, GREEN),     PUSH(kPressMorph, 1230, 179),     FIT(1234, 209, 20, 4.8, "Clear", SECOND),
    FIT(1238, 236, 26, 4.7, "Keyboard", PALE),      LED(kLedMorph + 1, 1151, 296, GREEN), PUSH(kPressMorph + 1, 1230, 298), FIT(1234, 328, 20, 4.8, "Clear", SECOND),
    FIT(1230, 355, 30, 4.7, "A.Touch/C.Pedal", PALE), LED(kLedMorph + 2, 1151, 415, GREEN), PUSH(kPressMorph + 2, 1230, 416), FIT(1234, 446, 20, 4.8, "Clear", SECOND),
    FIT(1238, 474, 26, 4.7, "Wheel", PALE),         LED(kLedMorph + 3, 1151, 534, GREEN), PUSH(kPressMorph + 3, 1230, 537), FIT(1234, 566, 20, 4.8, "Clear", SECOND),
    FIT(1230, 611, 31, 4.7, "Monitor/Copy", PALE),  PUSH(kPressMonitor, 1230, 673),       FIT(1230, 705, 20, 4.8, "Paste", SECOND_DARK),
    FIT(1230, 764, 20, 4.7, "Shift", SECOND_DARK),  TALL(kPressShift, 1230, 862),

    // the LFOs and the mod envelope
    FRAME(1335, 90, 970, 291, "LFO 1"),
    RING(0, 1472, 248, PERIODS),          NAME(1456, 248, 20, "Rate"),          SUB(1512, 248, 10, "Clock"),       LED(kLedShifted + kSClock1, 1563, 355, RED), LED(kLedLfo, 1589, 170, RED),
    FIT(1706, 108, 26, 4.7, "Waveform", PALE), ARROWS(kBlockLfo1Wave, 1704, 202), GLYPHS(1704, 202, W_SQUARE, W_SAW, W_ROOF, W_STEPS, W_SMOOTH, W_WAVE),
    PUSH(kPressBlock + kBlockLfo1Wave, 1703, 303), RIGHT(1662, 342, 3.6, "Env", SECOND), LED(kLedEnvKbs, 1680, 359, RED), RIGHT(1734, 342, 3.6, "KBS", SECOND), LED(kLedEnvKbs + 1, 1752, 359, RED),
    RIGHT(1818, 113, 4.1, "1", PALE),     LED(kLedDest, 1838, 127, GREEN),      RIGHT(1857, 113, 4.1, "2", PALE),  LED(kLedDest + 1, 1877, 127, GREEN), FIT(1950, 108, 20, 4.7, "Dest", PALE),
    ARROWS(kBlockLfo1Dest, 1944, 202),    SIDES(1944, 202, 13.5, 12.5, "SHAPE", "FILTER", "OSC", "OSCMOD", "OSCMIX", "AMP"), PUSH(kPressBlock + kBlockLfo1Dest, 1942, 303),
    RIGHT(1970, 342, 4.3, "Mono", SECOND), LED(kLedShifted + kSMono1, 1988, 359, RED),
    RING(1, 2179, 248, TENTHS),           NAME(2147, 248, 14, "Amount"),        SUB(2218, 248, 10, "Invert"),      LED(kLedShifted + kSInvert1, 2264, 355, RED),
    FRAME(1335, 375, 970, 283, "LFO 2"),
    RING(2, 1472, 524, PERIODS),          NAME(1456, 524, 20, "Rate"),          SUB(1512, 524, 10, "Clock"),       LED(kLedShifted + kSClock2, 1563, 631, RED), LED(kLedLfo + 1, 1591, 442, RED),
    FIT(1706, 384, 26, 4.7, "Waveform", PALE), ARROWS(kBlockLfo2Wave, 1703, 479), GLYPHS(1703, 479, W_SQUARE, W_SAW, W_ROOF, W_STEPS, W_SMOOTH, W_WAVE),
    PUSH(kPressBlock + kBlockLfo2Wave, 1703, 578), RIGHT(1662, 619, 3.6, "Env", SECOND), LED(kLedEnvKbs + 2, 1681, 636, RED), RIGHT(1734, 619, 3.6, "KBS", SECOND), LED(kLedEnvKbs + 3, 1753, 636, RED),
    RIGHT(1818, 390, 4.1, "1", PALE),     LED(kLedDest + 2, 1838, 405, GREEN),  RIGHT(1857, 390, 4.1, "2", PALE),  LED(kLedDest + 3, 1877, 405, GREEN), FIT(1950, 384, 20, 4.7, "Dest", PALE),
    ARROWS(kBlockLfo2Dest, 1944, 479),    SIDES(1944, 479, 13.5, 12.5, "SHAPE", "FILTER", "OSC", "OSCMOD", "RES", "PAN"), PUSH(kPressBlock + kBlockLfo2Dest, 1942, 578),
    RIGHT(1970, 619, 4.3, "Mono", SECOND), LED(kLedShifted + kSMono2, 1990, 636, RED),
    RING(3, 2179, 528, TENTHS),           NAME(2147, 526, 14, "Amount"),        SUB(2218, 526, 10, "Invert"),      LED(kLedShifted + kSInvert2, 2264, 631, RED),
    FRAME(1335, 652, 970, 288, "MOD ENV"),
    RING(4, 1472, 796, TIMES),            NAME(1472, 796, 20, "Attack"),        STROKE(1520, 906, 3.6, 2.6, "096897 989190", SECOND), LED(kLedShifted + kSExpM, 1562, 903, RED), LEDX(1591, 715),
    RING(5, 1727, 796, TIMES),            NAME(1682, 796, 12.5, "Decay"),         SUB(1760, 796, 11, "Release"),     LED(kLedShifted + kSRelease, 1808, 905, RED),
    RIGHT(1849, 663, 4.1, "1", PALE),     LED(kLedDest + 4, 1869, 678, GREEN),  RIGHT(1888, 663, 4.1, "2", PALE),  LED(kLedDest + 5, 1908, 678, GREEN), FIT(1980, 658, 20, 4.7, "Dest", PALE),
    ARROWS(kBlockMEnvDest, 1974, 753),    SIDES(1974, 753, 13.5, 12.5, "SHAPE", "FILTER", "OSC", "OSCMOD", "OSCMIX", "LFO1"), PUSH(kPressBlock + kBlockMEnvDest, 1974, 854),
    RIGHT(2008, 890, 4.3, "Repeat", SECOND), LED(kLedShifted + kSRepeat, 2027, 907, RED),
    RING(6, 2179, 796, TENTHS),           NAME(2147, 796, 14, "Amount"),        SUB(2218, 796, 10, "Invert"),      LED(kLedShifted + kSInvertM, 2264, 905, RED),

    // the oscillators
    FRAME(2310, 87, 755, 855, "OSC 1"),   FILL(2560, 87, 210, 24, ORANGE),      LEFT(2572, 85, 4.3, "OSC 2", SECOND),
    FILL(2553, 87, 6, 688, ORANGE),       FILL(2553, 769, 278, 6, ORANGE),      FILL(2825, 672, 6, 103, ORANGE),   FILL(2825, 672, 234, 6, ORANGE),  FILL(2316, 672, 240, 6, ORANGE),
    FIT(2436, 125, 26, 4.7, "Waveform", PALE), ARROWS(kBlockOsc1Wave, 2435, 224), GLYPHS(2435, 224, W_ROOF, W_SQUARE, W_SAW, W_WAVE, W_NOISE, W_WAVE "  08142846678798"),
    PUSH(kPressBlock + kBlockOsc1Wave, 2437, 324), RIGHT(2418, 369, 4.3, "Sync", SECOND), LED(kLedShifted + kSSync1, 2437, 386, RED), CHIP(2483, 372, 38, "FM"),
    RING(11, 2436, 524, NULL),            NAME(2396, 524, 14, "Shape1"),        CHIP(2482, 608, 78, "FM Amt"),
    TAB(2436, 678, 160, "Osc Mod"),       RING(9, 2436, 796, NULL),           NAME(2436, 796, 26, "Modulation"),
    FIT(2628, 792, 20, 4.7, "Mode", PALE), PUSH(kPressBlock + kBlockOscMod, 2628, 844), ARROWS(kBlockOscMod, 2767, 839),
    SIDES(2767, 839, 7.5, 8, "FILT", "DIST", "DM", "FM", "DFM", "RM"),
    PART(TextRight, 0, 2660, 135, 15.5, 4.3, "Partial No.", NULL, PALE, 0, Nothing, 0, 0), LED(kLedShifted + kSPartial, 2678, 152, GREEN), PUSH(kPressPartial, 2625, 210), PART(TextRight, 0, 2660, 252, 15.5, 4.3, "KBT off Hz", NULL, SECOND, 0, Nothing, 0, 0), LED(kLedShifted + kSKbtOff, 2678, 268, RED),
    FIT(2801, 121, 20, 4.7, "Pitch", PALE), PART(Digits, 0, 2706, 154, 190, 98, NULL, NULL, 0xFF3B28, 0x3A0508, Nothing, 3, 0),
    CHIP(2752, 260, 88, "Carrier"),       CHIP(2850, 260, 104, "Modulator"),
    RINGC(8, 2691, 414, NULL, GREEN),     NAME(2691, 414, 20, "Coarse"),        RING(7, 2691, 642, NULL),          NAME(2664, 642, 12, "Fine"),      SUB(2738, 636, 17, "NoiseSel"),
    FIT(2970, 125, 26, 4.7, "Waveform", PALE), ARROWS(kBlockOsc2Wave, 2970, 224), GLYPHS(2970, 224, W_ROOF, W_SQUARE, W_SAW, W_WAVE, W_NOISE, W_WAVE "  08142846678798"),
    PUSH(kPressBlock + kBlockOsc2Wave, 2972, 322), RIGHT(2956, 369, 4.3, "Sync", SECOND), LED(kLedShifted + kSSync2, 2975, 386, RED), CHIP(3021, 372, 38, "FM"),
    RING(12, 2938, 524, NULL),            NAME(2898, 524, 14, "Shape2"),        CHIP(2984, 608, 78, "FM Amt"),
    TAB(2945, 678, 160, "Osc Mix"),       RING(10, 2938, 800, NULL),            NAME(2872, 796, 12, "Osc1"),       NAME(2972, 796, 12, "Osc2"),      LED(kLedShifted + kSNoise, 3026, 908, RED),
    FIT(2968, 905, 16, 4.6, "Noise", SECOND),

    // the envelopes, the output and the filter
    FRAME(3070, 87, 1049, 287, "AMP ENV"),
    RING(13, 3210, 250, TIMES),           NAME(3210, 250, 20, "Attack"),        STROKE(3258, 357, 3.6, 2.6, "096897 989190", SECOND), LED(kLedShifted + kSExpA, 3287, 354, RED),
    RING(14, 3460, 250, TIMES),           NAME(3460, 250, 20, "Decay"),         RING(15, 3716, 250, TENTHS),       NAME(3716, 250, 20, "Sustain"),
    RING(16, 3971, 250, TIMES),           NAME(3971, 250, 20, "Release"),
    FRAME(4146, 87, 325, 287, "OUTPUT"),  RING(25, 4312, 250, TENTHS),          NAME(4312, 250, 20, "Level"),
    FRAME(3070, 376, 1401, 566, "FILTER"),
    RING(17, 3208, 535, TIMES),           NAME(3208, 535, 20, "Attack"),        STROKE(3256, 641, 3.6, 2.6, "096897 989190", SECOND), LED(kLedShifted + kSExpF, 3285, 637, RED),
    RING(18, 3462, 535, TIMES),           NAME(3462, 535, 20, "Decay"),         RING(19, 3717, 535, TENTHS),       NAME(3717, 535, 20, "Sustain"),
    RING(20, 3972, 535, TIMES),           NAME(3972, 535, 20, "Release"),
    FIT(4139, 424, 20, 4.3, "Velocity", PALE), LEDP(4139, 465, kNl3ParamFEnvVelocity, GREEN), PART(Button, 0, 4141, 545, 9.7, 19.6, NULL, NULL, PALE, 0, Toggle, kNl3ParamFEnvVelocity, 0),
    RING(21, 4312, 535, TENTHS),          NAME(4286, 535, 13, "EnvAmt"),        SUB(4358, 535, 8.5, "Invert"),      LED(kLedShifted + kSInvertF, 4393, 647, RED),
    TAB(3480, 658, 240, "Single Filter"), TAB(4222, 658, 437, "Multi Filter"),
    RING(22, 3208, 795, PITCHES),         NAME(3208, 795, 26, "Frequency1"),
    RIGHT(3390, 703, 4.0, "24dB", PALE),  LED(kLedSlope, 3412, 716, GREEN),     RIGHT(3390, 740, 4.0, "12dB", PALE), LED(kLedSlope + 1, 3412, 753, GREEN), RIGHT(3390, 777, 4.0, "6dB", PALE), LED(kLedSlope + 2, 3412, 790, GREEN),
    ARROWS(kBlockSingle, 3538, 753),      SIDES(3538, 753, 8, 10, "BP", "HP", "LP", "BR", "CLASSIC", "DIST\nLP"),
    PUSH(kPressSlope, 3409, 853),         PUSH(kPressBlock + kBlockSingle, 3533, 853), FILL(3467, 829, 8, 48, BODY),
    RING(24, 3739, 795, TENTHS),          NAME(3739, 795, 26, "Resonance"),
    RIGHT(3946, 715, 4.3, "KBT", PALE),   LED(kLedShifted + kSTrack, 3966, 731, GREEN), TALL(kPressTrack, 3925, 808),
    RIGHT(3948, 866, 4.4, "Osc\nBypass", SECOND), LED(kLedShifted + kSBypass, 3968, 896, RED),
    RING(23, 4114, 795, PITCHES),         NAME(4114, 795, 24, "Freq2/Dist"),
    ARROWS(kBlockMulti, 4354, 753),       SIDES(4354, 753, 8, 8, "3", "2", "1", "4", "5", "6"), PUSH(kPressBlock + kBlockMulti, 4351, 853),
    RIGHT(4378, 896, 4.3, "Filt.Env", SECOND), LED(kLedShifted + kSFiltEnv, 4396, 913, RED),

    FIT(4320, 976, 60, 8.6, "Nl3Alike", 0x3A0A10),
    PART(Keys, 0, 1136, 1058, 3364, 1078, NULL, NULL, 0, 0, Nothing, LOWEST_KEY, WHITE_KEYS),
};
/* *INDENT-ON* */

// ---- What the panel is on - notes §2 -------------------------------------------------------------------------

static bool     gShift;
static bool     gMonitor;
static int      gMorph  = -1;                 // the group its knobs set now
static int      gMenu   = -1;
static uint32_t gPage;
static int      gMaskAt = -1;                 // -1 on its length
static bool     gTrig;                        // Note Trig is down

static double now_s(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC,&t);
    return fmod((double)t.tv_sec,1.0e6) + ((double)t.tv_nsec * 1e-9);
}

static bool blink(double hz) {
    double at = now_s() * hz;

    return (at - floor(at)) < 0.5;
}

static int chosen(const double * values, uint32_t id) {
    return (int)lround(values[id] * gNl3Params[id].stepCount);
}

static bool on(const double * values, uint32_t id) {
    return values[id] >= 0.5;
}

static void step_on(void * user, const double * values, uint32_t id) {
    synthlib_front_panel_set_step(user,id,(chosen(values,id) + 1) % ((int)gNl3Params[id].stepCount + 1));
}

static const tMenuPage * page(void) {
    return (gMenu >= 0) ? &kMenus[gMenu].pages[gPage] : NULL;
}

static bool on_page(tPageKind kind) {
    return (page() != NULL) && (page()->kind == kind);
}

static void show(void) {
    gMaskAt = -1;

    if (on_page(ePageValues)) {
        synthlib_front_panel_show(page()->title,page()->item,3);
    } else {
        synthlib_front_panel_close();
    }
}

static void open_menu(int menu,uint32_t at) {
    gMenu = ((gMenu == menu) && (at == 0)) ? -1 : menu;
    gPage = at;
    show();
}

// ---- The knobs - notes §2 -----------------------------------------------------------------------------------

static uint32_t shifted_param(uint32_t knob) {
    for (uint32_t k = 0; k < COUNT(kShifted); k++) {
        if (kShifted[k].knob == knob) {
            return kShifted[k].param;
        }
    }

    return NONE;
}

// what a ring's knob edits as the sound stands
static uint32_t ring_param(const double * values, uint32_t id) {
    uint32_t param = kMorphed[id];

    if ((param == kNl3ParamLfo1Rate) && on(values,kNl3ParamLfo1ClockSync)) {
        return kNl3ParamLfo1Divisor;
    }

    if ((param == kNl3ParamLfo2Rate) && on(values,kNl3ParamLfo2ClockSync)) {
        return kNl3ParamLfo2Divisor;
    }

    if ((param == kNl3ParamCutoff2) && !on(values,kNl3ParamFilterMode)) {
        return kNl3ParamFilterDist;
    }
    return nl3_param_knob_target(values,param);
}

static uint32_t knob_edits(uint32_t id,const double* values) {
    uint32_t shifted;

    switch (id) {
        case kKnobMaster: return kNl3ParamMaster;

        case kKnobArpRate: return gShift ? kNl3ParamArpClockSync : (on(values,kNl3ParamArpClockSync) ? kNl3ParamArpDivisor : kNl3ParamArpRate);

        case kKnobGlide: return kNl3ParamGlideRate;

        case kKnobDetune: return kNl3ParamUnisonDetune;

        default: break;
    }

    if (id >= RINGS) {
        return NONE;
    }

    if (gMorph >= 0) {
        return kGroups[gMorph] + id;
    }
    shifted = gShift ? shifted_param(kMorphed[id]) : NONE;
    return (shifted != NONE) ? shifted : ring_param(values,id);
}

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    if (id == kKnobDial) {
        return on_page(ePageValues) ? synthlib_front_panel_current() : ((on_page(ePageName) || on_page(ePageCategory) || on_page(ePageClock)) ? NONE : OWN);
    }
    return gMonitor ? OWN : knob_edits(id,values);
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    (void)user;

    if (id != kKnobDial) {   // the monitor: shown, not turned
        uint32_t param = knob_edits(id,values);
        int32_t  step  = synthlib_front_panel_text(param, out->text, sizeof(out->text));

        out->steps = (gNl3Params[param].stepCount > 0) ? (int32_t)gNl3Params[param].stepCount : 1;
        out->at    = (double)step / out->steps;
        out->reset = out->at;
        snprintf(out->name,sizeof(out->name),"%s",gNl3Params[param].title);
        return;
    }

    if (on_page(ePageMask)) {
        uint32_t param = (gMaskAt < 0) ? kNl3ParamArpMaskLength : (kNl3ParamArpMask1 + (uint32_t)gMaskAt);

        out->steps = (int32_t)gNl3Params[param].stepCount;
        out->at    = values[param];
        return;
    }
    out->steps = (preset_banks_count(nl3_presets()) > 1) ? (preset_banks_count(nl3_presets()) - 1) : 1;
    out->at    = (double)((preset_panel_preset() > 0) ? (preset_panel_preset() - 1) : 0) / out->steps;
    out->reset = out->at;
}

static void turn(void * user, uint32_t id, double at) {
    if (id != kKnobDial) {
        return;
    }

    if (on_page(ePageMask)) {
        synthlib_front_panel_edit(user,(gMaskAt < 0) ? kNl3ParamArpMaskLength : (kNl3ParamArpMask1 + (uint32_t)gMaskAt),at);
    } else if (gMenu < 0) {
        int number = (int)lround(at * (preset_banks_count(nl3_presets()) - 1)) + 1;

        if (number != preset_panel_preset()) {
            preset_panel_load(number);
        }
    }
}

// notes §2: a morph's two ends, else where the knob stands, the wheel's and the pressure's morphs in it
static int ring(void * user, uint32_t id, const double * values, double * at) {
    static double moved[kNl3ParamCount];

    (void)user;

    if (id >= RINGS) {
        return -1;
    }

    if (id == 0) {   // the first drawn: once a frame, from the key where the keyboard's morph is nothing
        (void)nl3_morph_values(values,0.0f,LOWEST_KEY - (12 * (chosen(values,kNl3ParamOctaveShift) - 2)),moved);
    }
    uint32_t      param = ring_param(values, id);

    if (gMorph >= 0) {
        double range = (values[kGroups[gMorph] + id] - MORPH_NOTHING) * 255.0 / gNl3Params[param].stepCount;

        at[0] = values[param];
        at[1] = fmin(1.0,fmax(0.0,at[0] + range));
        return (fabs(range) < 0.002) ? 0 : 2;
    }
    at[0] = moved[param];
    return 1;
}

// ---- The buttons - notes §2, §3 -----------------------------------------------------------------------------

static void press_block(void * user, int block, const double * values) {
    uint32_t param = kBlockOf[block].param;

    if (gShift && (kBlockOf[block].shifted != NONE)) {
        step_on(user,values,kBlockOf[block].shifted);
        return;
    }

    if ((block == kBlockSingle) || (block == kBlockMulti)) {   // the other mode's button only changes over
        int mode = (block == kBlockMulti) ? 1 : 0;

        if (chosen(values,kNl3ParamFilterMode) != mode) {
            synthlib_front_panel_set_step(user,kNl3ParamFilterMode,mode);
            return;
        }
    }
    step_on(user,values,param);
}

static void press_mono(void * user, const double * values) {
    int priority = chosen(values,kNl3ParamMonoPriority);

    if (!gShift) {
        synthlib_front_panel_edit(user,kNl3ParamMonoPriority,0.0);
        synthlib_front_panel_set_step(user,kNl3ParamMono,on(values,kNl3ParamMono) ? 0 : 1);
        return;
    }
    synthlib_front_panel_edit(user,kNl3ParamMono,1.0);
    synthlib_front_panel_set_step(user,kNl3ParamMonoPriority,(priority == 1) ? 2 : 1);
}

static void go_down(int way) {
    if (gMenu >= 0) {
        int to = (int)gPage + way;

        gPage = (uint32_t)((to < 0) ? 0 : ((to >= (int)kMenus[gMenu].count) ? ((int)kMenus[gMenu].count - 1) : to));
        show();
    } else if (gShift && (way > 0)) {
        nl3_draw_step_sort();
    } else {
        preset_panel_step_bank(-way);
    }
}

static void go_across(const double * values, int way) {
    if (on_page(ePageValues)) {
        synthlib_front_panel_move(way);
    } else if (on_page(ePageMask)) {
        int last = chosen(values,kNl3ParamArpMaskLength);

        gMaskAt = (gMaskAt + way < -1) ? -1 : ((gMaskAt + way > last) ? last : (gMaskAt + way));
    } else if (on_page(ePageName)) {
        preset_panel_rename();
    } else if (gMenu < 0) {
        preset_panel_step(way);
    }
}

static void press_morph(void * user, int group) {
    if (gShift) {   // Clear
        for (uint32_t k = 0; k < RINGS; k++) {
            synthlib_front_panel_edit(user,kGroups[group] + k,MORPH_NOTHING);
        }

        return;
    }
    gMorph = (gMorph == group) ? -1 : group;
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;

    if (id < kPressMorph) {
        press_block(user,(int)id,values);
        return;
    }

    if (id < kPressMonitor) {
        press_morph(user,(int)(id - kPressMorph));
        return;
    }

    switch (id) {
        case kPressMonitor: gMonitor = !gMonitor;
            break;

        case kPressShift: gShift     = !gShift;
            break;

        case kPressArp:

            if (gShift) {
                open_menu(kPressSound - kPressClock,0);
            } else {
                step_on(user,values,kNl3ParamArpRun);
            }
            break;

        case kPressVibrato:

            if (gShift) {
                open_menu(kPressSound - kPressClock,VIBRATO_PAGE);
            } else {
                step_on(user,values,kNl3ParamVibratoSource);
            }
            break;

        case kPressGlide: step_on(user,values,kNl3ParamGlideMode);
            break;

        case kPressMono: press_mono(user,values);
            break;

        case kPressClock: case kPressMidi: case kPressSynth: case kPressSound:

            if (gShift && (id == kPressSound)) {
                preset_panel_init_sound();
            } else {
                open_menu((int)(id - kPressClock),0);
            }
            break;

        case kPressStore: preset_panel_store_browser();
            break;

        case kPressUp: go_down(-1);
            break;

        case kPressDown: go_down(1);
            break;

        case kPressLeft: go_across(values,-1);
            break;

        case kPressRight: go_across(values,1);
            break;

        case kPressOctaveDown: case kPressOctaveUp:

            if (!gShift) {
                int to = chosen(values,kNl3ParamOctaveShift) + ((id == kPressOctaveUp) ? 1 : -1);

                synthlib_front_panel_set_step(user,kNl3ParamOctaveShift,to);
            }
            break;

        case kPressChord: step_on(user,values,kNl3ParamChordMemory);
            break;

        case kPressHold:

            if (gShift) {
                synthlib_front_panel_edit(user,kNl3ParamKbHold,0.0);
                nl3_draw_panic(user);
            } else {
                synthlib_front_panel_edit(user,kNl3ParamKbHold,on(values,kNl3ParamKbHold) ? 0.0 : 1.0);
            }
            break;

        case kPressPartial: step_on(user,values,gShift ? kNl3ParamOsc2Kbt : kNl3ParamOsc2Partial);
            break;

        case kPressTrack: step_on(user,values,gShift ? kNl3ParamFilterBypass : kNl3ParamFilterTrack);
            break;

        case kPressSlope: step_on(user,values,kNl3ParamFilterSlope);
            break;

        default:
            break;
    }
}

// SHIFT and the right Octave Shift sound a note while they are down
static void hold(void * user, uint32_t id, const int32_t * group, bool down) {
    (void)group;

    if (down && gShift && (id == kPressOctaveUp)) {
        nl3_draw_play_key(user,NOTE_TRIG,NOTE_TRIG_VEL);
        gTrig = true;
    } else if (!down && gTrig) {
        nl3_draw_play_key(user,NOTE_TRIG,0.0);
        gTrig = false;
    }
}

// ---- The lights ---------------------------------------------------------------------------------------------

// a block's arrow, from the bottom of the left column up and on down the right
static int block_place(const double * values, int block) {
    int at = chosen(values,kBlockOf[block].param);

    if ((block == kBlockLfo1Dest) || (block == kBlockLfo2Dest) || (block == kBlockMEnvDest)) {   // three of each on the left: one oscillator, the other, both
        return (at < 9) ? (at / 3) : (at - 6);
    }

    if ((block == kBlockSingle) || (block == kBlockMulti)) {
        return (chosen(values,kNl3ParamFilterMode) == (block == kBlockMulti)) ? at : -1;
    }
    return at;
}

static bool morph_used(const double * values, int group) {
    for (uint32_t k = 0; k < RINGS; k++) {
        if (fabs(values[kGroups[group] + k] - MORPH_NOTHING) > 0.002) {
            return true;
        }
    }

    return false;
}

static bool lfo_lamp(const double * values, int lfo) {
    char text[24] = "";

    if (  on(values,(lfo == 0) ? kNl3ParamLfo1ClockSync : kNl3ParamLfo2ClockSync)
       || !nl3_param_units((lfo == 0) ? kNl3ParamLfo1Rate : kNl3ParamLfo2Rate,values,text,sizeof(text))) {
        return blink(nl3_draw_tempo() / 60.0);
    }
    return blink((strstr(text,"kHz") != NULL) ? LFO_SEEN_HZ : fmin(LFO_SEEN_HZ,atof(text)));
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    if (id >= kArrow) {
        return block_place(values, (int)(id - kArrow) / 6) == (int)(id - kArrow) % 6;
    }

    if (id >= kLedSlotA) {
        return id == kLedSlotA;
    }

    if (id >= kLedLfo) {
        return lfo_lamp(values, (int)(id - kLedLfo));
    }

    if (id >= kLedSlope) {
        return (chosen(values, kNl3ParamFilterMode) == 0) && (chosen(values, kNl3ParamFilterSlope) == (2 - (int)(id - kLedSlope)));
    }

    if (id >= kLedDest) {
        static const uint32_t kDest[3] = {kNl3ParamLfo1Dest, kNl3ParamLfo2Dest, kNl3ParamMEnvDest};
        int                   at       = chosen(values, kDest[(id - kLedDest) / 2]);

        return (at < 9) && ((at % 3) != (((id - kLedDest) & 1) ? 0 : 1));
    }

    if (id >= kLedEnvKbs) {
        return chosen(values, (id < (kLedEnvKbs + 2)) ? kNl3ParamLfo1EnvKbs : kNl3ParamLfo2EnvKbs) == (int)((id - kLedEnvKbs) & 1) + 1;
    }

    if (id >= kLedMono) {
        return on(values, kNl3ParamMono) && ((id == kLedMono) ? true : (chosen(values, kNl3ParamMonoPriority) == (int)(id - kLedMono)));
    }

    if (id >= kLedGlide) {
        return chosen(values, kNl3ParamGlideMode) == (2 - (int)(id - kLedGlide));
    }

    if (id >= kLedVibrato) {
        return chosen(values, kNl3ParamVibratoSource) == (2 - (int)(id - kLedVibrato));
    }

    if (id >= kLedOctave) {
        return chosen(values, kNl3ParamOctaveShift) == (int)(id - kLedOctave);
    }

    if (id >= kLedMenu) {
        return gMenu == (int)(id - kLedMenu);
    }

    if (id >= kLedMorph) {
        int g = (int)(id - kLedMorph);

        return (g == gMorph) ? blink(BLINK_HZ) : morph_used(values, g);
    }

    if (id >= kLedShifted) {
        return on(values, kShifted[id - kLedShifted].param);
    }
    return ((id == kPressShift) && gShift) || ((id == kPressMonitor) && gMonitor) || ((gMorph >= 0) && (id == (kPressMorph + (uint32_t)gMorph)));
}

// ---- The displays - notes §4 --------------------------------------------------------------------------------

static void rest(void * user, char * upper, char * lower, size_t len) {
    const double * values = synthlib_panel_ui_values();
    char           label[16];

    (void)user;

    if (on_page(ePageMask)) {
        int length = chosen(values, kNl3ParamArpMaskLength) + 1;

        snprintf(upper, len, "ARP Mask  Len:%d%s", length, ((gMaskAt < 0) && blink(BLINK_HZ)) ? " <" : "");

        for (int k = 0; k < length; k++) {
            lower[k] = ((k == gMaskAt) && blink(BLINK_HZ)) ? '_' : (on(values, kNl3ParamArpMask1 + (uint32_t)k) ? 'o' : '-');
        }

        lower[length] = '\0';
        return;
    }

    if (gMenu >= 0) {
        snprintf(upper, len, "%s", page()->title);

        if (on_page(ePageName)) {
            preset_panel_rest(label, len, lower, len);
        } else if (on_page(ePageCategory)) {
            snprintf(lower, len, "%s", nl3_draw_category());
        } else {
            snprintf(lower, len, "Ext %3.0f BPM", nl3_draw_tempo());
        }
        return;
    }
    preset_panel_rest(label, len, lower, len);
    snprintf(upper, len, "Prg %s", label);
}

// a partial as the figures give it: 0.5 steps to ten, and an octave under as -2
static void partial_text(double ratio, char * out, size_t len) {
    double at = (ratio >= 1.0) ? ratio : (-1.0 / ratio);

    snprintf(out, len, ((fabs(at) < 10.0) && (fabs(at - round(at)) > 0.01)) ? "%.1f" : "%.0f", at);
}

static double pitch_of(uint32_t id, const double * values) {
    char text[24] = "";

    (void)nl3_param_units(id, values, text, sizeof(text));
    return atof((text[0] == 'x') ? (text + 1) : text);
}

static void digits(void * user, uint32_t id, const double * values, char * out, size_t len) {
    bool partial = on(values, kNl3ParamOsc2Partial);
    int  wave    = chosen(values, kNl3ParamOsc2Waveform);

    (void)user;
    (void)id;

    if (on(values, kNl3ParamOsc2Kbt)) {
        double hz = 440.0 * exp2((chosen(values, kNl3ParamOsc2Coarse) - 69.0) / 12.0);

        hz = (hz >= 1000.0) ? (hz / 1000.0) : hz;
        snprintf(out, len, (hz < 10.0) ? "%.2f" : ((hz < 100.0) ? "%.1f" : "%.0f"), hz);
    } else if (wave == 5) {
        char second[12];

        if (partial) {
            partial_text(pitch_of(kNl3ParamOsc2Modulator, values), second, sizeof(second));
        } else {
            snprintf(second, sizeof(second), "%.0f", pitch_of(kNl3ParamOsc2Modulator, values));
        }
        snprintf(out, len, "%.0f.%s", pitch_of(kNl3ParamOsc2Carrier, values), second);
    } else if (wave == 4) {
        snprintf(out, len, "%d", chosen(values, kNl3ParamOsc2NoiseFreq));
    } else if (partial) {
        partial_text(pitch_of(kNl3ParamOsc2Coarse, values), out, len);
    } else {
        snprintf(out, len, "%.0f", pitch_of(kNl3ParamOsc2Coarse, values));
    }
}

// ---- The stick, the wheel and the keys ----------------------------------------------------------------------

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {
    if (id == kMoveStick) {
        synthlib_front_panel_edit(user, kNl3ParamPitchBend, (phase == eSynthLibFrontUp) ? 0.5 : x);
    } else {
        synthlib_front_panel_edit(user, kNl3ParamModWheel, y);
    }
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;

    if (id == kMoveStick) {
        *x = values[kNl3ParamPitchBend];
    } else {
        *y = values[kNl3ParamModWheel];
    }
    return true;
}

static void key(void * user, int note, double velocity) {
    nl3_draw_play_key(user, note, velocity);
}

// ---- Tooltips: the buttons and the dial, whose legends are printed apart from them ------------------------------

/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kPressBlock + kBlockLfo1Wave, kPressBlock + kBlockLfo1Wave, "LFO 1 Waveform\nSteps through the path the LFO takes. With Shift: single cycle or restarted by each key."},
    {eSynthLibFrontButton, kPressBlock + kBlockLfo1Dest, kPressBlock + kBlockLfo1Dest, "LFO 1 Destination\nSteps through what the LFO moves. With Shift: one LFO for every voice."},
    {eSynthLibFrontButton, kPressBlock + kBlockLfo2Wave, kPressBlock + kBlockLfo2Wave, "LFO 2 Waveform\nSteps through the path the LFO takes. With Shift: single cycle or restarted by each key."},
    {eSynthLibFrontButton, kPressBlock + kBlockLfo2Dest, kPressBlock + kBlockLfo2Dest, "LFO 2 Destination\nSteps through what the LFO moves. With Shift: one LFO for every voice."},
    {eSynthLibFrontButton, kPressBlock + kBlockMEnvDest, kPressBlock + kBlockMEnvDest, "Mod Envelope Destination\nSteps through what the envelope moves. With Shift: runs it over and over while a key is held."},
    {eSynthLibFrontButton, kPressBlock + kBlockOsc1Wave, kPressBlock + kBlockOsc1Wave, "Oscillator 1 Waveform\nSteps through its waveforms: its basic tone before the filter. With Shift: Sync."},
    {eSynthLibFrontButton, kPressBlock + kBlockOsc2Wave, kPressBlock + kBlockOsc2Wave, "Oscillator 2 Waveform\nSteps through its waveforms: its basic tone before the filter. With Shift: Sync."},
    {eSynthLibFrontButton, kPressBlock + kBlockOscMod, kPressBlock + kBlockOscMod, "Oscillator Modulation\nSteps through the ways the two oscillators act on one another."},
    {eSynthLibFrontButton, kPressBlock + kBlockSingle, kPressBlock + kBlockSingle, "Single Filter\nChooses one filter, then steps through its types."},
    {eSynthLibFrontButton, kPressBlock + kBlockMulti, kPressBlock + kBlockMulti, "Multi Filter\nChooses two filters together, then steps through their pairings. With Shift: the envelope moves the second cutoff too."},
    {eSynthLibFrontButton, kPressMorph, kPressMorph, "Morph: Velocity\nWhile lit, the knobs set how far playing harder moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressMorph + 1, kPressMorph + 1, "Morph: Keyboard\nWhile lit, the knobs set how far playing higher moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressMorph + 2, kPressMorph + 2, "Morph: Aftertouch\nWhile lit, the knobs set how far pressing the keys moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressMorph + 3, kPressMorph + 3, "Morph: Wheel\nWhile lit, the knobs set how far the mod wheel moves each of them. With Shift: clears them all."},
    {eSynthLibFrontButton, kPressMonitor, kPressMonitor, "Monitor\nWhile lit, the knobs show their values on the display and change nothing."},
    {eSynthLibFrontButton, kPressShift, kPressShift, "Shift\nGives the buttons and knobs their second legends until it is pressed again."},
    {eSynthLibFrontButton, kPressArp, kPressArp, "Arpeggio Run\nPlays the keys you hold one after another. With Shift: opens the arpeggio's settings on the display."},
    {eSynthLibFrontButton, kPressVibrato, kPressVibrato, "Vibrato\nSteps through what brings vibrato in: wheel, pressure or nothing. With Shift: opens its amount and rate."},
    {eSynthLibFrontButton, kPressGlide, kPressGlide, "Glide\nSteps through off, on, and Auto, which slides only between notes that overlap."},
    {eSynthLibFrontButton, kPressMono, kPressMono, "Mono\nPlays one note at a time. With Shift: whether the lowest or the highest held key sounds."},
    {eSynthLibFrontButton, kPressClock, kPressClock, "Master Clock\nShows the tempo, which is the host's, and the clock settings on the display."},
    {eSynthLibFrontButton, kPressMidi, kPressMidi, "MIDI\nOpens the settings for working with a real instrument on the display."},
    {eSynthLibFrontButton, kPressSynth, kPressSynth, "Synth\nOpens the tuning of the whole plug-in on the display."},
    {eSynthLibFrontButton, kPressSound, kPressSound, "Sound\nOpens the arpeggio, vibrato and name settings of this sound on the display. With Shift: starts again from a plain sound."},
    {eSynthLibFrontButton, kPressStore, kPressStore, "Store\nKeeps the sound as it is now, in a place you choose."},
    {eSynthLibFrontButton, kPressUp, kPressUp, "Up\nThe next bank of sounds, or the page before in an open menu."},
    {eSynthLibFrontButton, kPressLeft, kPressLeft, "Left\nThe sound before this one, or the setting to the left in an open menu."},
    {eSynthLibFrontButton, kPressRight, kPressRight, "Right\nThe sound after this one, or the setting to the right in an open menu."},
    {eSynthLibFrontButton, kPressDown, kPressDown, "Down\nThe bank of sounds before, or the next page in an open menu. With Shift: changes how the sounds are sorted."},
    {eSynthLibFrontButton, kPressOctaveDown, kPressOctaveDown, "Octave Shift down\nMoves the keyboard down an octave."},
    {eSynthLibFrontButton, kPressOctaveUp, kPressOctaveUp, "Octave Shift up\nMoves the keyboard up an octave. With Shift: plays a note while it is held, to hear the sound."},
    {eSynthLibFrontButton, kPressChord, kPressChord, "Chord Memory\nPlays the chord stored in the sound from every single key."},
    {eSynthLibFrontButton, kPressHold, kPressHold, "KB Hold\nKeeps what you play sounding until the next keys. With Shift: Panic, which silences every note."},
    {eSynthLibFrontButton, kPressPartial, kPressPartial, "Partial\nTunes oscillator 2 by the note's overtones instead of semitones. With Shift: holds it at one pitch for every key."},
    {eSynthLibFrontButton, kPressSlope, kPressSlope, "Filter Slope\nSteps through how steeply the single filter cuts beyond its cutoff."},
    {eSynthLibFrontButton, kPressTrack, kPressTrack, "Keyboard Track\nMoves the cutoff with the keyboard, so high notes stay bright. With Shift: sends oscillator 2 round the filter."},
    {eSynthLibFrontKnob, kKnobDial, kKnobDial, "Dial\nGoes through the sounds, or turns the setting marked on the display."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gNl3FrontPanel = {
    .x                = PANEL_X,
    .y                = PANEL_Y,
    .originX          = PANEL_LEFT,
    .scaleX           = SCALE,
    .scaleY           = SCALE,
    .parts            = kParts,
    .count            = COUNT(kParts),
    .fillTop          =                   103.0,
    .fillBottom       =                   552.0,
    .knobSize         =                    32.2,
    .buttonW          =                    19.7,
    .buttonH          =                     9.7,
    .ledSize          =                     3.3,
    .textH            =                     5.2,
    .slotButtons      = true,
    .knobStyle        = eSynthLibFrontKnobsLeds,
    .placeH           =                     3.6,
    .textMinH         =                     2.3,
    .knobColour       =                0x1E1F22,
    .buttonColour     = SLOT,
    .litColour        = RED,
    .dimInk           = SECOND_DARK,
    .shiftInk         = SECOND,
    .displayColour    =                0x92CC14,
    .displayInk       =                0x14240A,
    .displayValues    =                       3,
    .displayColumns   = true,
    .displayTwoLines  = true,
    .displayTitleOnly = true,
    .displayPad       =                     4.0,
    .shiftGroup       =                      -1,
    .knob             = knob,
    .press            = press,
    .lit              = lit,
    .rest             = rest,
    .own              = own,
    .turn             = turn,
    .move             = move,
    .spot             = spot,
    .key              = key,
    .ring             = ring,
    .digits           = digits,
    .hold             = hold,
    .tips             = kTips,                  .tipCount= COUNT(kTips),
};
