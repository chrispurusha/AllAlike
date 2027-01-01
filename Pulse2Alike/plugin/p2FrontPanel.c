/*
 * Pulse2Alike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/p2FrontPanel.md - "// notes §k" refers there.

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "p2FrontPanel.h"
#include "inputState.h"
#include "p2Draw.h"
#include "p2Params.h"
#include "p2Patch.h"
#include "presetPanel.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE           SYNTHLIB_FRONT_NONE
#define OWN            SYNTHLIB_FRONT_OWN
#define SCALE          (0.476)              // notes §1
#define PANEL_X        (113.5)
#define PANEL_Y        (-10.6)
#define PANEL_LEFT     (22.0)

#define CASE           (0x1B1B1C)
#define GREEN          (0x62A02F)
#define DARK_GREEN     (0x4F8527)
#define WHITE          (0xECECEA)
#define INK            (0x10140C)
#define DIALS          (6)
#define STEP_FIELDS    (3)                  // an arpeggio step's event, time and glide
#define STEPS          (16)
#define ALL            (-1)

enum {
    kSelect = DIALS,
    kVolume
};
enum {
    kRowOsc,
    kRowLfo,
    kRowEnv,
    kRowArp,
    kRowVcf,
    kRowVca,
    kRows
};
enum {
    kPressRow,
    kPressLeft = kRows,
    kPressRight,
    kLedOsc,
    kLedLfo    = kLedOsc + 3,
    kLedEnv,
    kLedArp    = kLedEnv + 2,
    kLedVcf,
    kLedVca,
    kLedMidi,
    kPrinted
};

// notes §3: what the Selection dial and its two buttons are for
typedef enum {
    eSound,
    eList,
    eSteps,
    eStore,
    eUtility
} tMode;

typedef struct {
    uint32_t     param;
    const char * label;
} tItem;

typedef struct {
    const char *  title;
    const tItem * item;
    int           count;
} tList;

/* *INDENT-OFF* */   // hand-aligned
static const tItem kModItems[] = {
    {kP2ParamMod1Source, "MOD1 SRC"}, {kP2ParamMod1Amount, "MOD1 AMT"}, {kP2ParamMod1Target, "MOD1 DST"},
    {kP2ParamMod2Source, "MOD2 SRC"}, {kP2ParamMod2Amount, "MOD2 AMT"}, {kP2ParamMod2Target, "MOD2 DST"},
    {kP2ParamMod3Source, "MOD3 SRC"}, {kP2ParamMod3Amount, "MOD3 AMT"}, {kP2ParamMod3Target, "MOD3 DST"},
    {kP2ParamMod4Source, "MOD4 SRC"}, {kP2ParamMod4Amount, "MOD4 AMT"}, {kP2ParamMod4Target, "MOD4 DST"},
    {kP2ParamMod5Source, "MOD5 SRC"}, {kP2ParamMod5Amount, "MOD5 AMT"}, {kP2ParamMod5Target, "MOD5 DST"},
    {kP2ParamMod6Source, "MOD6 SRC"}, {kP2ParamMod6Amount, "MOD6 AMT"}, {kP2ParamMod6Target, "MOD6 DST"},
    {kP2ParamMod7Source, "MOD7 SRC"}, {kP2ParamMod7Amount, "MOD7 AMT"}, {kP2ParamMod7Target, "MOD7 DST"},
    {kP2ParamMod8Source, "MOD8 SRC"}, {kP2ParamMod8Amount, "MOD8 AMT"}, {kP2ParamMod8Target, "MOD8 DST"},
};
static const tItem kSoundItems[] = {   // what the matrix has no place for
    {kP2ParamBendUp, "BEND UP"},        {kP2ParamBendDown, "BEND DOWN"},   {kP2ParamUnisonDetune, "UNISON DETUNE"},
    {kP2ParamOsc1Fade, "PARA FADE 1"},  {kP2ParamOsc2Fade, "PARA FADE 2"}, {kP2ParamLfo1Phase, "LFO1 PHASE"}, {kP2ParamLfo2Phase, "LFO2 PHASE"},
};
static const tItem kGlobalItems[] = {   // the instrument's first, then the plug-in's
    {kP2ParamMasterTune, "MASTERTUNE"}, {kP2ParamTranspose, "TRANSPOSE"},   {kP2ParamHwChannel, "MIDI CHANNEL"}, {kP2ParamReceiveCc, "RX CONTROLS"}, {kP2ParamControlX, "CONTROL X"},
    {kP2ParamHwLink, "LINK"},           {kP2ParamVoices, "VOICES"},         {kP2ParamSameNote, "SAME NOTE"},     {kP2ParamHeadroom, "HEADROOM"},     {kP2ParamAftertouch, "AFTERTOUCH"},
    {kP2ParamOscReset, "OSC RESET"},    {kP2ParamOversample, "OVERSAMPLE"}, {kP2ParamAnomalies, "ANOMALIES"},    {kP2ParamHiss, "HISS"},             {kP2ParamThump, "THUMP"},
    {kP2ParamDriveFade, "DRIVE FADE"},
};
static const tItem kArpItems[] = {
    {kP2ParamArpStep, "STEP LENGTH"}, {kP2ParamArpSwing, "SWING"}, {kP2ParamArpDelay, "DELAY"}, {kP2ParamArpLength, "PATTERN LEN"}, {kP2ParamArpAccent, "ACCENT"},
};
static const tList  kMod    = {"MOD", kModItems, COUNT(kModItems)};
static const tList  kSound  = {"SOUND MENU", kSoundItems, COUNT(kSoundItems)};
static const tList  kGlobal = {"GLOBAL", kGlobalItems, COUNT(kGlobalItems)};
static const tList  kArp    = {"ARP", kArpItems, COUNT(kArpItems)};

// notes §2: the dials' parameters, a row of the matrix each; OSC's three and ENV's two
static const tItem kMatrix[][DIALS] = {
    {{kP2ParamOsc1Shape, "SHAPE"},   {kP2ParamOsc1Width, "PULSEWIDTH"},  {kP2ParamOsc1Semitone, "SEMITONE"},     {kP2ParamOsc1Detune, "DETUNE"},   {kP2ParamOsc1Keytrack, "KEYTRACK"},  {kP2ParamOsc1Level, "LEVEL"}},
    {{kP2ParamOsc2Shape, "SHAPE"},   {kP2ParamOsc2Width, "PULSEWIDTH"},  {kP2ParamOsc2Semitone, "SEMITONE"},     {kP2ParamOsc2Detune, "DETUNE"},   {kP2ParamOsc2Keytrack, "KEYTRACK"},  {kP2ParamOsc2Level, "LEVEL"}},
    {{kP2ParamOsc3Shape, "SHAPE"},   {kP2ParamOsc3Routing, "ROUTING"},   {kP2ParamOsc3Semitone, "SEMITONE"},     {kP2ParamOsc3Detune, "DETUNE"},   {kP2ParamOsc3Sync, "SYNC"},          {kP2ParamOsc3Level, "LEVEL"}},
    {{kP2ParamLfo1Speed, "SPEED"},   {kP2ParamLfo1Shape, "SHAPE"},       {kP2ParamLfo2Speed, "SPEED"},           {kP2ParamLfo2Delay, "DELAY"},     {kP2ParamGlideRate, "RATE"},         {kP2ParamGlideMode, "MODE"}},
    {{kP2ParamEnvFAttack, "ATTACK"}, {kP2ParamEnvFDecay, "DECAY"},       {kP2ParamEnvFSustain, "SUSTAIN"},       {kP2ParamEnvFRelease, "RELEASE"}, {kP2ParamEnvFLoop, "LOOP"},          {kP2ParamEnvFTrigger, "TRIGGER"}},
    {{kP2ParamEnvAAttack, "ATTACK"}, {kP2ParamEnvADecay, "DECAY"},       {kP2ParamEnvASustain, "SUSTAIN"},       {kP2ParamEnvARelease, "RELEASE"}, {kP2ParamEnvALoop, "LOOP"},          {kP2ParamEnvATrigger, "TRIGGER"}},
    {{kP2ParamArpActive, "ACTIVE"},  {kP2ParamArpRange, "RANGE"},        {OWN, "TEMPO"},                         {kP2ParamArpClock, "CLOCK"},      {kP2ParamArpPattern, "PATTERN"},     {kP2ParamArpMode, "MODE"}},
    {{kP2ParamCutoff, "CUTOFF"},     {kP2ParamResonance, "RESONANCE"},   {kP2ParamFilterEnvAmount, "ENVF AMT"},  {kP2ParamFilterType, "TYPE"},     {kP2ParamFilterKeytrack, "KEYTRACK"},{kP2ParamFilterVelocity, "VELOCITY"}},
    {{kP2ParamDrive, "DRIVE"},       {kP2ParamDriveCurve, "DRIVE CURVE"},{kP2ParamPan, "PANNING"},               {kP2ParamNoiseLevel, "NOISE"},    {kP2ParamVolume, "VOLUME"},          {kP2ParamAmpVelocity, "VELOCITY"}},
};
static const char *const kSections[] = {"OSC 1", "OSC 2", "OSC 3", "LFO", "ENV F", "ENV A", "ARP", "VCF", "VCA"};

static const struct {
    const char * name;
    void (*run)(void);
} kUtilities[] = {{"DUMP SOUND", p2_draw_send_to_hardware}, {"RECALL SOUND", preset_panel_revert}, {"INIT SOUND", preset_panel_init_sound}, {"RECEIVE ALL SOUNDS", p2_draw_backup}};

// ---- What is on it - notes §1 ----------------------------------------------------------------------------------

#define PLATE(x, y, w, h, fill)      {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define RULE(x, y, x2, y2, ink, b)   {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, ink, 0, eSynthLibFrontNothing, 0, b}
#define THIN(x, y, x2, y2)           RULE(x, y, x2, y2, WHITE, 1)
#define ROW(y)                       RULE(466, y, 1136, y, GREEN, 1)
#define FIT(x, y, w, h, text, ink)   {eSynthLibFrontText, 0, x, y, w, h, text, NULL, ink, 0, eSynthLibFrontNothing, 0, 0}
#define NAME(x, y, text)             FIT(x, (y) - 7, 47, 5.9, text, WHITE)
#define TAG(x, y, w, text)           PLATE((x) - ((w) / 2.0), (y) - 7.5, w, 15, GREEN), FIT(x, (y) - 7, ((w) * SCALE) - 1.0, 5.9, text, INK)
#define SOCKET(x, w, text)           FIT(x, 205, w, 4.8, text, WHITE)
#define SHIFTED(y, text)             FIT(415, (y) - 9, 17, 5.7, text, GREEN)
#define PUSH(x, y, id, b)            {eSynthLibFrontButton, id, x, y, 0, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, b}
#define LED(x, y, id)                {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, 0, eSynthLibFrontProduct, 0, 0}
#define DIAL(x, y, w, id, mark)      {eSynthLibFrontKnob, id, x, y, w, 0, NULL, NULL, WHITE, 0, eSynthLibFrontNothing, mark, 0}

static const tSynthLibFrontPart kParts[] = {
    {eSynthLibFrontRound, 0, 22, 187, 1162, 501, NULL, NULL, 0, 0x38383A, eSynthLibFrontNothing, 0, 9},
    {eSynthLibFrontRound, 0, 24, 190, 1158, 495, NULL, NULL, 0, CASE, eSynthLibFrontNothing, 0, 8},
    PLATE(24, 648, 1158, 2, 0x111112),
    SOCKET(132, 30, "DC 12V"), SOCKET(349, 24, "USB"), SOCKET(550, 30, "MIDI In"), SOCKET(636, 34, "MIDI Out"), SOCKET(713, 32, "Gate Out"), SOCKET(790, 30, "CV Out"),
    SOCKET(867, 26, "Ext In"), SOCKET(931, 40, "Left / Stereo"), PLATE(972, 206, 22, 12, WHITE), FIT(983, 206, 9, 4.8, "OUT", INK), SOCKET(1034, 40, "Right / Mono"), SOCKET(1101, 26, "Phones"),
    THIN(524, 206, 524, 219), THIN(524, 219, 660, 219), THIN(660, 206, 660, 219), THIN(895, 206, 895, 219), THIN(895, 219, 1068, 219), THIN(1068, 206, 1068, 219),

    // the display and its controls
    PLATE(103, 228, 291, 201, GREEN), RULE(341, 429, 341, 446, GREEN, 1),
    {eSynthLibFrontDisplay, 0, 115, 242, 267, 148, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},
    THIN(104, 429, 104, 508), THIN(394, 429, 394, 565), THIN(146, 565, 235, 565),
    THIN(104, 508, 95, 510), THIN(95, 510, 88, 513), THIN(88, 513, 81, 519), THIN(81, 519, 75, 525), THIN(75, 525, 71, 532), THIN(71, 532, 68, 540), THIN(68, 540, 67, 549), THIN(67, 549, 68, 558),
    THIN(68, 558, 71, 566), THIN(71, 566, 75, 573), THIN(75, 573, 81, 579), THIN(81, 579, 88, 585), THIN(88, 585, 95, 588), THIN(95, 588, 104, 590), THIN(104, 590, 112, 590), THIN(112, 590, 121, 588),
    THIN(121, 588, 128, 585), THIN(128, 585, 135, 579), THIN(135, 579, 141, 573), THIN(141, 573, 146, 565),
    THIN(235, 565, 243, 563), THIN(243, 563, 248, 555), THIN(248, 555, 252, 541), THIN(252, 541, 255, 526), THIN(255, 526, 258, 518), THIN(258, 518, 261, 526), THIN(261, 526, 264, 541), THIN(264, 541, 268, 555),
    THIN(268, 555, 274, 566), THIN(274, 566, 281, 571), THIN(281, 571, 288, 569), THIN(288, 569, 294, 563), THIN(294, 563, 300, 560), THIN(300, 560, 306, 561), THIN(306, 561, 313, 565), THIN(313, 565, 320, 568),
    THIN(320, 568, 328, 567), THIN(328, 567, 336, 564), THIN(336, 564, 345, 564), THIN(345, 564, 354, 566), THIN(354, 566, 362, 565), THIN(362, 565, 394, 565),
    PUSH(143, 462, kPressLeft, SYNTHLIB_FRONT_REPEATS), PUSH(186, 494, kPressRight, SYNTHLIB_FRONT_REPEATS),
    {eSynthLibFrontArrow, kPrinted, 118, 462, 3, 0, NULL, NULL, 0, WHITE, eSynthLibFrontProduct, 0, -1}, {eSynthLibFrontArrow, kPrinted, 213, 494, 3, 0, NULL, NULL, 0, WHITE, eSynthLibFrontProduct, 0, 1},
    DIAL(339, 475, 29, kSelect, 0), DIAL(108, 549, 29, kVolume, 1), NAME(117, 596, "Volume"),
    LED(166, 547, kLedMidi), NAME(206, 547, "MIDI / USB"),
    FIT(284, 582, 108, 16, "Pulse2Alike", GREEN),

    // the matrix
    RULE(415, 281, 415, 311, GREEN, 1), RULE(415, 332, 415, 357, GREEN, 1), RULE(415, 377, 415, 402, GREEN, 1), RULE(415, 422, 415, 448, GREEN, 1), RULE(415, 467, 415, 504, GREEN, 1), RULE(415, 504, 436, 504, GREEN, 1),
    SHIFTED(270, "Utility"), SHIFTED(321, "Store"), SHIFTED(366, "Global"), SHIFTED(412, "Mod"), SHIFTED(457, "Sound"),
    ROW(229), ROW(306), ROW(390), ROW(435), ROW(480), RULE(466, 339, 1136, 339, DARK_GREEN, 1),
    PLATE(504, 335, 208, 5, GREEN), PLATE(717, 335, 202, 5, GREEN), PLATE(927, 335, 201, 5, GREEN),
    THIN(612, 229, 612, 545), THIN(717, 229, 717, 545), THIN(822, 229, 822, 545), THIN(926, 229, 926, 545), THIN(1031, 229, 1031, 545), THIN(1135, 229, 1135, 545),
    PUSH(455, 271, kRowOsc, 0), PUSH(455, 324, kRowLfo, 0), PUSH(455, 368, kRowEnv, 0), PUSH(455, 413, kRowArp, 0), PUSH(455, 459, kRowVcf, 0), PUSH(455, 504, kRowVca, 0),
    LED(496, 252, kLedOsc), LED(496, 272, kLedOsc + 1), LED(496, 291, kLedOsc + 2), LED(496, 323, kLedLfo), LED(496, 358, kLedEnv), LED(496, 378, kLedEnv + 1),
    LED(496, 414, kLedArp), LED(496, 459, kLedVcf), LED(496, 504, kLedVca),
    TAG(531, 252, 39, "OSC 1"), TAG(531, 272, 39, "OSC 2"), TAG(531, 291, 39, "OSC 3"), TAG(531, 323, 39, "LFO 1"), TAG(531, 358, 39, "ENV F"), TAG(531, 378, 39, "ENV A"),
    TAG(531, 414, 39, "ARP"), TAG(531, 459, 39, "VCF"), TAG(531, 504, 39, "VCA"), TAG(737, 323, 39, "LFO 2"), TAG(946, 323, 40, "GLIDE"),
    NAME(579, 272, "Shape"),  NAME(665, 252, "Pulsewidth"), NAME(665, 272, "Pulsewidth"), NAME(665, 291, "Routing"), NAME(769, 272, "Semitone"), NAME(874, 272, "Detune"),
    NAME(979, 252, "Keytrack"), NAME(979, 272, "Keytrack"), NAME(979, 291, "Sync"), NAME(1084, 272, "Level"),
    NAME(579, 323, "Speed"),  NAME(665, 323, "Shape"),       NAME(785, 323, "Speed"),        NAME(874, 323, "Delay"),   NAME(990, 323, "Rate"),     NAME(1084, 323, "Mode"),
    NAME(579, 368, "Attack"), NAME(665, 368, "Decay"),       NAME(769, 368, "Sustain"),      NAME(874, 368, "Release"), NAME(979, 368, "Loop"),     NAME(1084, 368, "Trigger"),
    NAME(579, 414, "Active"), NAME(665, 414, "Range"),       NAME(769, 414, "Tempo"),        NAME(874, 414, "Clock"),   NAME(979, 414, "Pattern"),  NAME(1084, 414, "Mode"),
    NAME(579, 459, "Cutoff"), NAME(665, 459, "Resonance"),   NAME(769, 459, "ENV F Amount"), NAME(874, 459, "Type"),    NAME(979, 459, "Keytrack"), NAME(1084, 459, "Velocity"),
    NAME(579, 504, "Drive"),  NAME(665, 504, "Drive Curve"), NAME(769, 504, "Panning"),      NAME(874, 504, "Noise"),   NAME(979, 504, "Volume"),   NAME(1084, 504, "Velocity"),
    DIAL(557, 549, 24, 0, 0), DIAL(663, 549, 24, 1, 0), DIAL(768, 549, 24, 2, 0), DIAL(874, 549, 24, 3, 0), DIAL(980, 549, 24, 4, 0), DIAL(1085, 549, 24, 5, 0),
};
/* *INDENT-ON* */

static tMode         gMode;
static const tList * gList;
static int           gAt[5];                // the place in each mode's list
static int           gRow, gOsc, gEnv;
static bool          gShift;                // latched - notes §4
static int           gClass = ALL;          // the sounds the Selection dial goes through

// ---- The values ------------------------------------------------------------------------------------------------

static int step_of(const double * values, uint32_t id) {
    return (int)lround(values[id] * gP2Params[id].stepCount);
}

static int section(void) {
    static const int kFirst[kRows] = {0, 3, 4, 6, 7, 8};

    return kFirst[gRow] + ((gRow == kRowOsc) ? gOsc : ((gRow == kRowEnv) ? gEnv : 0));
}

static bool shift_on(void) {
    return gShift || shift_modifier_held();
}

// notes §2: KEYTRACK is the detune of a unison shape and the fade of a paraphonic one
static tItem dial_item(int dial, const double * values) {
    int shape = step_of(values, kP2ParamOsc1Shape);

    if ((gRow == kRowOsc) && (dial == 4)) {
        if ((gOsc == 0) && (shape >= 4)) {
            return (shape >= 8) ? kSoundItems[3] : kSoundItems[2];
        }

        if ((gOsc == 1) && (shape == 9)) {
            return kSoundItems[4];
        }
    }
    return kMatrix[section()][dial];
}

static void both(char * out, const char * left, const char * right) {   // to either end of a line; the left gives way
    int room = SYNTHLIB_FRONT_COLUMNS - (int)strlen(right);

    snprintf(out, SYNTHLIB_FRONT_COLUMNS + 1, "%-*.*s%s", (room > 0) ? room : 0, (room > 1) ? (room - 1) : 0, left, right);
}

// as the tabs have it: a bipolar one about 0
static int plain(uint32_t id, const double * values) {
    for (uint32_t p = 0; p < gP2PageCount; p++) {
        for (uint32_t s = 0; s < gP2Pages[p].count; s++) {
            const tP2Section * section = &gP2Pages[p].sections[s];

            for (uint32_t k = 0; k < section->count; k++) {
                const tP2Control * c = &section->controls[k];

                if ((c->paramId == id) && (c->label != NULL)) {
                    return (int)lround(c->plainMin + (step_of(values, id) * c->plainStep));
                }
            }
        }
    }

    return step_of(values, id);
}

static void show_value(uint32_t id, const char * label, const char * title, const char * where, const double * values, tSynthLibFrontSegments * out) {
    char text[48];
    char value[20];

    (void)synthlib_front_panel_text(id, text, sizeof(text));
    snprintf(value, sizeof(value), "%.13s", text);

    if (p2_param_names(id) == NULL) {
        snprintf(out->figures, sizeof(out->figures), "%d", plain(id, values));

        if (strcmp(out->figures, (value[0] == '+') ? (value + 1) : value) == 0) {   // said once
            value[0] = '\0';
        }
    }
    both(out->line, label, value);
    both(out->bar, title, where);
}

// ---- The Selection dial - notes §3 -----------------------------------------------------------------------------

static const tList * list_now(void) {
    return ((gMode == eList) && (gList != NULL)) ? gList : NULL;
}

static int places(void) {   // of the dial's, or of what the two buttons go through
    switch (gMode) {
        case eList:
            return gList->count;

        case eSteps:
            return STEPS * STEP_FIELDS;

        case eUtility:
            return (int)COUNT(kUtilities);

        default:
            return P2_PATCH_SLOTS;
    }
}

static void open_mode(tMode mode, const tList * list) {
    if ((mode != gMode) || (list != gList)) {
        gAt[mode] = (mode == eStore) ? ((preset_panel_preset() > 0) ? (preset_panel_preset() - 1) : 0) : 0;
    }
    gMode = mode;
    gList = list;
}

static void step_field(const double * values, int * value, int * last) {
    static const int kLast[STEP_FIELDS] = {8, 3, 1};
    int              b                  = (int)lround(values[kP2ParamArpStep1 + (gAt[eSteps] / STEP_FIELDS)] * 127.0);
    int              field              = gAt[eSteps] % STEP_FIELDS;

    *last  = kLast[field];
    *value = (field == 0) ? (b & 0x0F) : ((field == 1) ? ((b >> 4) & 3) : ((b >> 6) & 1));
    *value = (*value > *last) ? *last : *value;
}

static void set_step_field(void * user, int value) {
    uint32_t id    = kP2ParamArpStep1 + (uint32_t)(gAt[eSteps] / STEP_FIELDS);
    int      b     = (int)lround(p2_draw_value(id) * 127.0);
    int      field = gAt[eSteps] % STEP_FIELDS;

    b = (field == 0) ? ((b & ~0x0F) | value) : ((field == 1) ? ((b & ~0x30) | (value << 4)) : ((b & ~0x40) | (value << 6)));
    synthlib_front_panel_edit(user, id, b / 127.0);
}

// the next sound of the class chosen, from number on; 0 for none
static int sound_from(int number, int way) {
    for (int k = 0; k < P2_PATCH_SLOTS; k++) {
        int n = ((((number - 1 + (k * way)) % P2_PATCH_SLOTS) + P2_PATCH_SLOTS) % P2_PATCH_SLOTS) + 1;

        if ((gClass == ALL) || (p2_draw_preset_class(n) == gClass)) {
            return n;
        }
    }

    return 0;
}

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    if (id == kVolume) {
        return kP2ParamMaster;
    }

    if (id < DIALS) {
        return dial_item((int)id, values).param;
    }
    return (list_now() != NULL) ? gList->item[gAt[eList]].param : OWN;
}

static void own(void * user, uint32_t id, const double * values, tSynthLibFrontOwn * out) {
    int at = 0, last = 1;

    (void)user;

    if (id != kSelect) {   // Tempo: the host's
        out->steps = 1;
        return;
    }

    if ((gMode == eSound) && shift_on()) {
        at   = gClass + 1;
        last = p2_draw_class_count();
    } else if (gMode == eSound) {
        at   = (preset_panel_preset() > 0) ? (preset_panel_preset() - 1) : 0;
        last = P2_PATCH_SLOTS - 1;
    } else if (gMode == eSteps) {
        step_field(values, &at, &last);
    } else {
        at   = gAt[gMode];
        last = places() - 1;
    }
    out->at    = (double)at / last;
    out->steps = last;
}

static void turn(void * user, uint32_t id, double at) {
    if (id != kSelect) {
        return;
    }

    if ((gMode == eSound) && shift_on()) {
        gClass = (int)lround(at * p2_draw_class_count()) - 1;
    } else if (gMode == eSound) {
        int want = (int)lround(at * (P2_PATCH_SLOTS - 1)) + 1;
        int next = sound_from(want, (want < preset_panel_preset()) ? -1 : 1);

        if ((next != 0) && (next != preset_panel_preset())) {
            preset_panel_load(next);
        }
    } else if (gMode == eSteps) {
        int value, last;

        step_field(synthlib_panel_ui_values(), &value, &last);
        set_step_field(user, (int)lround(at * last));
    } else {
        gAt[gMode] = (int)lround(at * (places() - 1));
    }
}

static void press_way(int way) {
    if (gMode == eSound) {
        int from = preset_panel_preset();
        int next = (from == 0) ? sound_from((way > 0) ? 1 : P2_PATCH_SLOTS, way) : sound_from(from + way, way);

        if (next != 0) {
            preset_panel_load(next);
        }
        return;
    }
    gAt[gMode] = (gAt[gMode] + way + places()) % places();
    synthlib_front_panel_close();
}

// ---- The buttons - notes §4 ------------------------------------------------------------------------------------

static void press_shifted(int row) {
    switch (row) {
        case kRowOsc:

            if (gMode == eUtility) {
                kUtilities[gAt[eUtility]].run();
                open_mode(eSound, NULL);
            } else {
                open_mode(eUtility, NULL);
            }
            break;

        case kRowLfo:

            if (gMode == eStore) {
                preset_panel_store(gAt[eStore] + 1);
                open_mode(eSound, NULL);
            } else {
                open_mode(eStore, NULL);
            }
            break;

        case kRowEnv:
            open_mode(eList, &kGlobal);
            break;

        case kRowArp:
            open_mode(eList, &kMod);
            break;

        default:
            open_mode(eList, &kSound);
            break;
    }
}

static void press_row(int row) {
    bool again = (row == gRow);

    gRow = row;

    if (row == kRowArp) {   // its display's own parameters, then its steps
        open_mode((again && (list_now() == &kArp)) ? eSteps : eList, (again && (list_now() == &kArp)) ? NULL : &kArp);
        return;
    }
    open_mode(eSound, NULL);

    if (again && (row == kRowOsc)) {
        gOsc = (gOsc + 1) % 3;
    } else if (again && (row == kRowEnv)) {
        gEnv = 1 - gEnv;
    }
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;
    (void)values;

    if ((id == kPressLeft) || (id == kPressRight)) {
        press_way((id == kPressRight) ? 1 : -1);
        return;
    }

    if (id != kRowVca) {
        if (shift_on()) {
            press_shifted((int)id);
        } else {
            press_row((int)id);
        }
        gShift = false;
    } else if (gShift) {
        gShift = false;
    } else {   // the row, and then Shift
        gShift = (gRow == kRowVca);

        if (!gShift) {
            press_row(kRowVca);
        }
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;

    switch (id) {
        case kRowVca:
            return shift_on();

        case kLedOsc:
        case kLedOsc + 1:
        case kLedOsc + 2:
            return (gRow == kRowOsc) && ((int)(id - kLedOsc) == gOsc);

        case kLedLfo:
            return gRow == kRowLfo;

        case kLedEnv:
        case kLedEnv + 1:
            return (gRow == kRowEnv) && ((int)(id - kLedEnv) == gEnv);

        case kLedArp:
            return gRow == kRowArp;

        case kLedVcf:
            return gRow == kRowVcf;

        case kLedVca:
            return gRow == kRowVca;

        case kPrinted:
            return true;

        case kLedMidi:
            return values[kP2ParamHwLink] >= 0.5;

        default:
            return false;
    }
}

// ---- The display - notes §3 ------------------------------------------------------------------------------------

static void show_sound(tSynthLibFrontSegments * out) {
    int          preset = preset_panel_preset();
    const char * kind   = (preset > 0) ? p2_draw_class_name(p2_draw_preset_class(preset)) : "";
    char         name[SYNTHLIB_FRONT_COLUMNS + 1];

    if (preset > 0) {
        snprintf(out->figures, sizeof(out->figures), "P.%03d", preset);
    } else {
        snprintf(out->figures, sizeof(out->figures), "----");
    }
    snprintf(name, sizeof(name), "%.14s%s", preset_panel_name(), preset_panel_edited() ? " E" : "");
    both(out->line, name, kind);
    both(out->bar, shift_on() ? "<CLASS>" : "<SOUND>", (gClass == ALL) ? "ALL" : p2_draw_class_name(gClass));
}

static void segments(void * user, uint32_t touched, uint32_t part, const double * values, tSynthLibFrontSegments * out) {
    static const char *const kFields[STEP_FIELDS] = {"EVENT", "TIME", "GLIDE"};
    char                     where[16];

    (void)user;

    if ((touched == OWN) && (part < DIALS)) {
        both(out->line, "TEMPO", "FROM HOST");
        both(out->bar, "ARP", "");
        return;
    }

    if ((touched != NONE) && (touched != OWN)) {   // a dial of the matrix, or the volume
        const char * label = (touched == kP2ParamMaster) ? "MASTER VOLUME" : "";
        const char * title = (touched == kP2ParamMaster) ? "GLOBAL" : kSections[section()];

        for (int k = 0; k < DIALS; k++) {
            tItem item = dial_item(k, values);

            if (item.param == touched) {
                label = item.label;
                title = (gRow != kRowLfo) ? title : ((k < 2) ? "LFO 1" : ((k < 4) ? "LFO 2" : "GLIDE"));
            }
        }

        if (label[0] != '\0') {
            show_value(touched, label, title, "", values, out);
            return;
        }
    }

    switch (gMode) {
        case eSound:
            show_sound(out);
            break;

        case eList:
            snprintf(where, sizeof(where), "%d/%d", gAt[eList] + 1, gList->count);
            show_value(gList->item[gAt[eList]].param, gList->item[gAt[eList]].label, gList->title, where, values, out);
            break;

        case eSteps:
        {
            int value, last;

            step_field(values, &value, &last);
            snprintf(out->figures, sizeof(out->figures), "%d", (gAt[eSteps] / STEP_FIELDS) + 1);
            both(out->line, kFields[gAt[eSteps] % STEP_FIELDS], p2_draw_step_text(gAt[eSteps] % STEP_FIELDS, value));
            both(out->bar, "ARP STEP EDIT", "");
            break;
        }
        case eStore:
            snprintf(out->figures, sizeof(out->figures), "P.%03d", gAt[eStore] + 1);
            both(out->line, preset_banks_name(p2_presets(), gAt[eStore] + 1), "");
            both(out->bar, "STORE TO", "SHIFT+STORE");
            break;

        case eUtility:
            snprintf(out->figures, sizeof(out->figures), "%d", gAt[eUtility] + 1);
            both(out->line, kUtilities[gAt[eUtility]].name, "");
            both(out->bar, "UTILITY", "SHIFT+UTIL");
            break;
    }
}

// ---- Tooltips ------------------------------------------------------------------------------------------------
/* *INDENT-OFF* */
static const tSynthLibFrontTip kTips[] = {
    {eSynthLibFrontButton, kRowOsc, kRowOsc, "Oscillators\nGives the six knobs to an oscillator; again for the next one. After Shift: a menu with Init and Random."},
    {eSynthLibFrontButton, kRowLfo, kRowLfo, "LFOs and Glide\nGives the six knobs to the LFOs and the glide. After Shift: keeps the sound in a place you choose."},
    {eSynthLibFrontButton, kRowEnv, kRowEnv, "Envelopes\nGives the six knobs to the filter envelope; again for the volume envelope. After Shift: the settings of the whole plug-in."},
    {eSynthLibFrontButton, kRowArp, kRowArp, "Arpeggiator\nGives the six knobs to the arpeggiator; again for its steps. After Shift: the modulations."},
    {eSynthLibFrontButton, kRowVcf, kRowVcf, "Filter\nGives the six knobs to the filter. After Shift: the other settings of the sound."},
    {eSynthLibFrontButton, kRowVca, kRowVca, "Amplifier / Shift\nGives the six knobs to the drive, pan, noise and volume. Again: Shift, for the green legends of the other buttons."},
    {eSynthLibFrontButton, kPressLeft, kPressLeft, "Left\nGoes to the setting before this one on the display."},
    {eSynthLibFrontButton, kPressRight, kPressRight, "Right\nGoes to the setting after this one on the display."},
    {eSynthLibFrontKnob, kSelect, kSelect, "Dial\nGoes through the sounds, or turns the setting shown on the display."},
};
/* *INDENT-ON* */

const tSynthLibFrontPanel gP2FrontPanel = {
    .x             = PANEL_X,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .knobSize      =                     24.0,
    .buttonW       =                     18.6,
    .buttonH       =                      9.2,
    .ledSize       =                      3.6,
    .textH         =                      5.9,
    .textMinH      =                      3.4,
    .knobStyle     = eSynthLibFrontKnobsSteel,
    .ovalButtons   = true,
    .buttonColour  =                 0x242426,
    .litColour     =                 0xFF3B30,
    .dimInk        =                 0x8A8C90,
    .shiftInk      = GREEN,
    .displayColour =                 0xBFD6D2,
    .displayInk    =                 0x33454C,
    .displayValues =                        1,
    .shiftGroup    =                       -1,
    .knob          = knob,
    .press         = press,
    .lit           = lit,
    .own           = own,
    .turn          = turn,
    .segments      = segments,
    .tips          = kTips,
    .tipCount      = COUNT(kTips),
};
