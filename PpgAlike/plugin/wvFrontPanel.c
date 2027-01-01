/*
 * PpgAlike - the instrument's front panel, as the PANEL tab.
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
// Notes: Docs/code-notes/wvFrontPanel.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wvFrontPanel.h"
#include "wvPlugin.h"

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))
#define NONE          SYNTHLIB_FRONT_NONE
#define SCALE         (0.31)                  // notes §1
#define PANEL_Y       (103.5)
#define PANEL_LEFT    (-10.0)
#define LOWEST_KEY    (36)
#define WHITE_KEYS    (36)
#define ENTRY_LEN     (4)

#define BLUE          (0x1F59C2)
#define BLACK         (0x17181A)
#define WHITE         (0xF2F4F8)
#define SOFT          (0xC9D6EE)
#define KNOB          (0x2B2D32)
#define IVORY         (0xDAD8CE)
#define RED           (0xFF3440)
#define INK           (0x202020)

enum {   // knobs
    kDelay,
    kShape,
    kRate,
    kAttack1,
    kDecay1,
    kSustain1,
    kRelease1,
    kCutoff,
    kEmphasis,
    kWavesOsc,
    kWavesSub,
    kAttack3,
    kDecay3,
    kAmount3,
    kAttack2,
    kDecay2,
    kSustain2,
    kRelease2,
    kEnv1Vcf,
    kEnv2Loud,
    kEnv1Waves,
    kMaster,
    kBasis,
    kContrast,
    kKnobs
};

enum {
    kMovePitch,
    kMoveMod
};

enum {   // buttons
    kPressDigit = 0,
    kPressLeft  = 10,
    kPressRight,
    kPressProgram,
    kPressDigital,
    kPressTuning,
    kPressAnalog,
    kPressData,
    kPressKeyboard,
    kLedGroupA,
    kLedGroupB,
    kLedSecond
};

enum {
    kProgramDisplay,
    kDigitalDisplay,
    kTuningDisplay,
    kAnalogDisplay
};

enum {   // fields that are not a parameter
    kFieldProgram = 1000,
    kFieldBank,
    kFieldData,
    kFieldText
};

typedef struct {
    uint8_t      line;
    const char * label;
    uint32_t     param;
    uint8_t      width;
} tField;

// ---- The displays - notes §3 -----------------------------------------------------------------------------------

/* *INDENT-OFF* */   // hand-aligned
static const tField kProgramFields[] = {
    {0, "PROG:", kFieldProgram, 3}, {0, " WAVETB:", kTable, 2}, {0, " BK:", kFieldBank, 1}, {0, " DTF:", kFieldData, 1},
    {1, "KEYB:", kKeyb, 1},         {1, " TTUNE:", kTune, 3},   {1, "       PPG-ALIKE", kFieldText, 0},
};
static const tField kDigitalFields[] = {
    {0, "PROG:", kFieldProgram, 3}, {0, " UW", eWvUw, 1}, {0, " SW", eWvSw, 1}, {0, " KW", eWvKw, 1}, {0, " KF", eWvKf, 1}, {0, " KL", eWvKl, 1},
    {0, " MW", eWvMw, 1},           {0, " MF", eWvMf, 1}, {0, " ML", eWvMl, 1},
    {1, "GROUP:A ", kFieldText, 0}, {1, " BD", eWvBd, 1}, {1, " BI", eWvBi, 1}, {1, " TW", eWvTw, 1}, {1, " TF", eWvTf, 1}, {1, " TL", eWvTl, 1},
    {1, " TM", eWvTm, 1},           {1, " VF", eWvVf, 1}, {1, " VL", eWvVl, 1},
};
static const tField kTuningFields[] = {
    {0, "PROG:", kFieldProgram, 3}, {0, " DETU:", eWvDetune, 1}, {0, " MO:", eWvMo, 1}, {0, " MS:", eWvMs, 1}, {0, " EO:", eWvEo, 1}, {0, " ES:", eWvEs, 1}, {0, " BI:", eWvBi, 1},
    {1, "GROUP:A SEMIT:", kFieldText, 0}, {1, "", kSemi1, 2}, {1, " ", kSemi1 + 1, 2}, {1, " ", kSemi1 + 2, 2}, {1, " ", kSemi1 + 3, 2},
    {1, " ", kSemi1 + 4, 2}, {1, " ", kSemi1 + 5, 2}, {1, " ", kSemi1 + 6, 2}, {1, " ", kSemi8, 2},
};
static const tField kAnalogFields[] = {   // as the knobs stand
    {0, "P:", kFieldProgram, 3},  {0, " ", eWvLfoDelay, 2},   {0, " ", eWvLfoShape, 2},  {0, " ", eWvLfoRate, 2},
    {0, " ", eWvAttack1, 2},      {0, " ", eWvDecay1, 2},     {0, " ", eWvSustain1, 2},  {0, " ", eWvRelease1, 2},
    {0, " ", eWvCutoff, 2},       {0, " ", eWvEmphasis, 2},   {0, " ", eWvWavesOsc, 2},  {0, " ", eWvWavesSub, 2},
    {1, "GR:A ", kFieldText, 0},  {1, " ", eWvEnv3Attack, 2}, {1, " ", eWvEnv3Decay, 2}, {1, " ", eWvEnv3Amount, 2},
    {1, " ", eWvAttack2, 2},      {1, " ", eWvDecay2, 2},     {1, " ", eWvSustain2, 2},  {1, " ", eWvRelease2, 2},
    {1, " ", eWvEnv1Vcf, 2},      {1, " ", eWvEnv2Loud, 2},   {1, " ", eWvEnv1Waves, 2},
};
static const struct {
    const tField * field;
    uint32_t       count;
} kDisplays[] = {{kProgramFields, COUNT(kProgramFields)}, {kDigitalFields, COUNT(kDigitalFields)}, {kTuningFields, COUNT(kTuningFields)}, {kAnalogFields, COUNT(kAnalogFields)}};

// ---- What is on it - notes §1 ----------------------------------------------------------------------------------

#define PLATE(x, y, w, h, fill)           {eSynthLibFrontPlate, 0, x, y, w, h, NULL, NULL, 0, fill, eSynthLibFrontNothing, 0, 0}
#define LINE(x, y, x2, y2)                {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 2}
#define THIN(x, y, x2, y2)                {eSynthLibFrontLine, 0, x, y, x2, y2, NULL, NULL, SOFT, 0, eSynthLibFrontNothing, 0, 1}
#define BOX(x, y, x2, y2)                 THIN(x, y, x2, y), THIN(x2, y, x2, y2), THIN(x2, y2, x, y2), THIN(x, y2, x, y)
#define FIT(x, y, w, h, text)             {eSynthLibFrontText, 0, x, y, w, h, text, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define LIST(x, y, text)                  {eSynthLibFrontTextLeft, 0, x, y, 0, 3.7, text, NULL, WHITE, 0, eSynthLibFrontNothing, 0, 0}
#define TITLE(x, y, half, text)           PLATE((x) - (half), (y) - 10, 2 * (half), 20, BLUE), FIT(x, (y) - 10, 0, 6.2, text)
#define DIAL(x, y, text, id)              {eSynthLibFrontKnob, id, x, y, 0, 0, text, NULL, WHITE, KNOB, eSynthLibFrontNothing, 0, 0}, FIT(x, (y) - 98, 46, 4.6, text)
#define CHANNEL(x, y, text, id, ch)       {eSynthLibFrontKnob, id, x, y, 0, 0, text, NULL, WHITE, KNOB, eSynthLibFrontNothing, 0, 0}, \
    FIT((x) - 23, (y) - 98, 0, 4.6, text), FIT((x) + 15, (y) - 97, 0, 4.0, ch), BOX((x) - 6, (y) - 101, (x) + 36, (y) - 79)
#define CAP(x, y, name, on, does, id)     {eSynthLibFrontButton, id, x, y, 0, 0, name, on, INK, IVORY, does, 0, 0}
#define DIGIT(x, y, n)                    CAP(x, y, NULL, #n, eSynthLibFrontProduct, kPressDigit + (n))
#define ABOVE(x, name, does, id)          FIT(x, 183, 27, 4.6, name), CAP(x, 292, name, NULL, does, id)
#define BELOW(x, name, does, id)          FIT(x, 434, 27, 4.6, name), CAP(x, 376, name, NULL, does, id)
#define LED(x, y, id)                     {eSynthLibFrontLed, id, x, y, 0, 0, NULL, NULL, 0, RED, eSynthLibFrontProduct, 0, 0}
#define TOP       221
#define LOW       444

static const tSynthLibFrontPart kParts[] = {
    PLATE(-10, -50, 4019, 1340, BLACK), PLATE(34, 13, 3931, 587, BLUE), PLATE(-10, 1234, 4019, 4, 0x303236),

    // the lines between the sections, and the titles in them
    LINE(55, 88, 3952, 88),    LINE(55, 555, 3952, 555),   LINE(256, 326, 2014, 326),  LINE(3379, 485, 3952, 485),
    LINE(55, 88, 55, 555),     LINE(256, 88, 256, 555),    LINE(738, 88, 738, 555),    LINE(1352, 88, 1352, 555),   LINE(1540, 326, 1540, 555),
    LINE(2014, 88, 2014, 555), LINE(3012, 88, 3012, 555),  LINE(3379, 88, 3379, 555),  LINE(3952, 88, 3952, 555),
    LINE(2436, 88, 2436, 133), LINE(2611, 511, 2611, 555),
    FIT(1031, 34, 0, 8.4, "MULTIPLE   FUNCTION   ANALOG   CONTROL   PANEL"), FIT(2976, 34, 0, 8.4, "MULTIPLE   FUNCTION   DIGITAL   CONTROL   PANEL"),
    TITLE(495, 88, 144, "LOW FREQ. OSCILLATOR"), TITLE(1054, 88, 112, "ADSR-ENVELOPE 1"), TITLE(1682, 88, 72, "MODIFIERS"),
    TITLE(2226, 88, 112, "KEYBOARD-MODES"),      TITLE(2723, 88, 114, "SEQUENCE-MODES"),  TITLE(3665, 88, 100, "DISPLAY-SELECT"),
    TITLE(495, 555, 101, "AD-ENVELOPE 3"),       TITLE(1054, 555, 112, "ADSR-ENVELOPE 2"), TITLE(1777, 555, 126, "MODIFIERS CONTROL"),
    TITLE(2315, 555, 146, "DIGITAL-PARAMETER-LIST"), TITLE(2811, 555, 146, "DATA-TRANSFER-MODES"),

    // the analog half
    DIAL(161, TOP, "BASIS", kBasis), FIT(98, 296, 0, 4.4, "MONO"), FIT(212, 296, 0, 4.4, "STEREO"),
    DIAL(161, LOW, "MASTER VOLUME", kMaster),
    DIAL(351, TOP, "DELAY", kDelay),       DIAL(495, TOP, "WAVESHAPE", kShape),  DIAL(640, TOP, "RATE", kRate),
    DIAL(351, LOW, "ATTACK 3", kAttack3),  DIAL(495, LOW, "DECAY 3", kDecay3),   DIAL(640, LOW, "ENV. 3 ATT.", kAmount3),
    CHANNEL(826, TOP, "A1", kAttack1, "CH1"), CHANNEL(971, TOP, "D1", kDecay1, "CH3"), CHANNEL(1117, TOP, "S1", kSustain1, "CH5"), CHANNEL(1261, TOP, "R1", kRelease1, "CH7"),
    CHANNEL(826, LOW, "A2", kAttack2, "CH2"), CHANNEL(971, LOW, "D2", kDecay2, "CH4"), CHANNEL(1117, LOW, "S2", kSustain2, "CH6"), CHANNEL(1261, LOW, "R2", kRelease2, "CH8"),
    DIAL(1443, TOP, "VCF-CUTOFF", kCutoff), DIAL(1631, TOP, "VCF-EMPHASIS", kEmphasis), DIAL(1778, TOP, "WAVES-OSC.", kWavesOsc), DIAL(1921, TOP, "WAVES-SUB", kWavesSub),
    DIAL(1631, LOW, "ENV. 1 > VCF", kEnv1Vcf), DIAL(1778, LOW, "ENV. 2 > LOUDN.", kEnv2Loud), DIAL(1921, LOW, "ENV. 1 > WAVES", kEnv1Waves),
    PLATE(1384, 306, 124, 46, BLUE), FIT(1445, 305, 0, 6.2, "PANEL\nFUNCTION"),
    FIT(1400, 396, 0, 4.4, "GROUP"), LED(1447, 404, kLedGroupA), FIT(1478, 396, 0, 4.4, "A"),
    FIT(1400, 438, 0, 4.4, "GROUP"), LED(1447, 446, kLedGroupB), FIT(1478, 438, 0, 4.4, "B"),
    FIT(1396, 480, 0, 4.4, "SECOND"), LED(1447, 488, kLedSecond), FIT(1494, 480, 0, 4.4, "PANEL"), BOX(1361, 474, 1529, 503),

    // the digital half
    LIST(2171, 125, "0 = POLY 8 x 1\n1 = QUAD 4 x 2\n2 = DUO 2 x 4\n3 = MONO 1 x 8\n4 = A-QUAD, B-QUAD\n5 = A-MONO, B-QUAD\n6 = A-MONO, B-POLY\n7 = A-POLY, B-MONO\n8 = A-MONO, B-MONO"),
    LIST(2474, 125, "SEQUENCES\nARPEGGIO\nARPEGGIO"), LIST(2553, 125, "0\n1\n2"), THIN(2569, 125, 2569, 212), LIST(2579, 139, "1 UP\n2 DOWN\n3 UP/DOWN\n4 RANDOM\n5 MOVING"),
    LIST(2680, 125, "0 = NORMAL\n1 = RECORD\n2 = EDIT\n3 = OFF\n4 = PITCH -\n5 = PITCH +\n6 = LOUDNESS\n7 = FILTER\n8 = WAVES\n9 = FILT.-ATTEN"),
    LIST(2171, 440, "SOURCE"), LIST(2385, 440, "DESTINATION"),
    LIST(2171, 466, "K = KEYBOARD\nM = MODULATION\nT = TOUCH-SENSOR\nV = VELOCITY-SENSOR"), LIST(2385, 466, "W = WAVES\nF = FILTER\nL = LOUDNESS\nP = PITCH"),
    LIST(2751, 394, "0 = PROGRAM\n1 = A > A, B > B\n2 = A > A\n3 = B > B\n4 = A > B\n5 = B > A\n6 = A > A + B\n7 = B > A + B\n9 = STORE"),
    {eSynthLibFrontKnob, kContrast, 2901, 156, 17, 0, "CONTRAST", NULL, WHITE, KNOB, eSynthLibFrontNothing, 1, 0},
    PLATE(2137, 287, 658, 95, 0xB4AFAE),
    {eSynthLibFrontDisplay, 0, 2150, 299, 632, 71, NULL, NULL, 0, 0, eSynthLibFrontNothing, 0, 0},

    PLATE(3070, 165, 247, 337, 0x0C0D0E),
    DIGIT(3112, 208, 7), DIGIT(3193, 208, 8), DIGIT(3274, 208, 9), DIGIT(3112, 292, 4), DIGIT(3193, 292, 5), DIGIT(3274, 292, 6),
    DIGIT(3112, 376, 1), DIGIT(3193, 376, 2), DIGIT(3274, 376, 3), CAP(3112, 459, NULL, "<", eSynthLibFrontProduct, kPressLeft), DIGIT(3193, 459, 0), CAP(3274, 459, NULL, ">", eSynthLibFrontProduct, kPressRight),
    PLATE(3441, 249, 416, 170, 0x0C0D0E),
    ABOVE(3483, "PROGRAM", eSynthLibFrontProduct, kPressProgram), ABOVE(3566, "DIGITAL", eSynthLibFrontProduct, kPressDigital), ABOVE(3649, "TUNING", eSynthLibFrontProduct, kPressTuning),
    ABOVE(3732, "ANALOG", eSynthLibFrontProduct, kPressAnalog),   ABOVE(3815, "SEQUENCE", eSynthLibFrontNothing, 0),
    BELOW(3483, "GROUP", eSynthLibFrontNothing, 0),               BELOW(3566, "DATAT.", eSynthLibFrontProduct, kPressData),   BELOW(3649, "KEYB.", eSynthLibFrontProduct, kPressKeyboard),
    BELOW(3732, "PANEL", eSynthLibFrontNothing, 0),               BELOW(3815, "RUN/STOP", eSynthLibFrontNothing, 0),
    FIT(3665, 494, 0, 15, "PpgAlike"),

    // the hands
    PLATE(34, 604, 3931, 34, 0x0E0F10), PLATE(60, 640, 474, 590, 0x1E1F22),
    {eSynthLibFrontWheel, kMovePitch, 217, 850, 20, 88, NULL, NULL, WHITE, 0x4A4346, eSynthLibFrontNothing, 0, 1},
    {eSynthLibFrontWheel, kMoveMod, 416, 850, 20, 88, NULL, NULL, WHITE, 0x4A4346, eSynthLibFrontNothing, 0, 1},
    {eSynthLibFrontKeys, 0, 545, 640, 3390, 590, NULL, NULL, 0, 0, eSynthLibFrontNothing, LOWEST_KEY, WHITE_KEYS},
};
/* *INDENT-ON* */

static const tWvFrontHost * gHost;
static int                  gDisplay;            // the one Display-Select has chosen
static uint32_t             gField;              // the cursor's, in it
static char                 gEntry[ENTRY_LEN];   // figures typed into it so far

void wv_front_panel_init(const tWvFrontHost * host) {
    gHost = host;
}

static int step_of(const double * values, uint32_t id) {
    return (int)lround(values[id] * wv_param_steps(id));
}

// ---- The fields - notes §3 -------------------------------------------------------------------------------------

static const tField * field_now(void) {
    return &kDisplays[gDisplay].field[gField];
}

static bool analog(uint32_t id) {   // read in 0..63, as the instrument has them
    return id <= eWvWavesSub;
}

static double tune_hz(int step) {
    return 440.0 * pow(2.0, (step - 40) * 1.25 / 32.0 / 12.0);
}

static void field_text(void * user, const tField * f, const double * values, char * out, size_t len) {
    int slot;

    switch (f->param) {
        case kFieldProgram:
            slot   = gHost->slot(user);

            if (slot > 0) {
                snprintf(out, len, "%03d", slot);
            } else {
                snprintf(out, len, "---");
            }
            break;

        case kFieldBank:
            snprintf(out, len, "%c", 'A' + (gHost->bank(user) % 26));
            break;

        case kFieldData:
            snprintf(out, len, "0");
            break;

        case kFieldText:
            out[0] = '\0';
            break;

        case kTune:
            snprintf(out, len, "%.0f", tune_hz(step_of(values, kTune)));
            break;

        default:
            snprintf(out, len, "%0*d", f->width, step_of(values, f->param) >> (analog(f->param) ? 1 : 0));
            break;
    }
}

static bool screen(void * user, const double * values, tSynthLibFrontScreen * out) {
    size_t at[2] = {0, 0};

    for (uint32_t i = 0; i < kDisplays[gDisplay].count; i++) {
        const tField * f    = &kDisplays[gDisplay].field[i];
        char *         line = out->line[f->line];
        char           text[8];

        field_text(user, f, values, text, sizeof(text));

        if ((i == gField) && (gEntry[0] != '\0')) {
            snprintf(text, sizeof(text), "%-*s", f->width, gEntry);
        }
        at[f->line] += (size_t)snprintf(line + at[f->line], sizeof(out->line[0]) - at[f->line], "%s", f->label);
        at[f->line]  = (at[f->line] < SYNTHLIB_FRONT_CHARS) ? at[f->line] : SYNTHLIB_FRONT_CHARS;

        if (i == gField) {
            out->cursorLine = f->line;
            out->cursorAt   = (int)at[f->line] + (int)strlen(gEntry);
        }
        at[f->line] += (size_t)snprintf(line + at[f->line], sizeof(out->line[0]) - at[f->line], "%s", text);
        at[f->line]  = (at[f->line] < SYNTHLIB_FRONT_CHARS) ? at[f->line] : SYNTHLIB_FRONT_CHARS;
    }

    return gDisplay == kAnalogDisplay;
}

static void show_display(int display, uint32_t param) {
    gDisplay  = display;
    gField    = 0;
    gEntry[0] = '\0';

    for (uint32_t i = 0; i < kDisplays[display].count; i++) {
        if (kDisplays[display].field[i].param == param) {
            gField = i;
        }
    }
}

static void move_cursor(int way) {
    uint32_t count = kDisplays[gDisplay].count;

    gEntry[0] = '\0';

    do {
        gField = (gField + count + (uint32_t)way) % count;
    } while (field_now()->param == kFieldText);
}

static void set_step(void * user, uint32_t id, int step) {   // out of range changes nothing
    if ((step >= 0) && (step <= wv_param_steps(id))) {
        synthlib_front_panel_edit(user, id, (double)step / wv_param_steps(id));
    }
}

static void enter(void * user) {
    uint32_t id    = field_now()->param;
    int      typed = atoi(gEntry);

    if (gEntry[0] == '\0') {
        return;
    }

    switch (id) {
        case kFieldProgram:
            gHost->load(user, gHost->bank(user), typed);
            break;

        case kFieldBank:
            gHost->load(user, typed, (gHost->slot(user) > 0) ? gHost->slot(user) : 1);
            break;

        case kFieldData:

            if (typed == 9) {
                gHost->store(user);
            }
            break;

        case kTune:

            if ((typed >= 400) && (typed <= 485)) {
                set_step(user, id, (int)fmin(80.0, fmax(0.0, 40.0 + round(log2(typed / 440.0) * 12.0 * 32.0 / 1.25))));
            }
            break;

        default:
            set_step(user, id, analog(id) ? (typed * 2) : typed);
            break;
    }
}

static void press_digit(void * user, char figure) {
    size_t n = strlen(gEntry);

    gEntry[n]     = figure;
    gEntry[n + 1] = '\0';

    if ((n + 1) >= field_now()->width) {   // full: taken, and on to the next
        bool stays = (field_now()->param == kFieldProgram) || (field_now()->param == kFieldData);

        enter(user);
        gEntry[0] = '\0';

        if (!stays) {
            move_cursor(1);
        }
    }
}

// ---- The controls - notes §2 -----------------------------------------------------------------------------------

static uint32_t knob(void * user, uint32_t id, const int32_t * group, const double * values) {
    static const uint32_t kOf[kKnobs] = {
        [kDelay]    = eWvLfoDelay, [kShape]    = eWvLfoShape,   [kRate]      = eWvLfoRate,   [kAttack1]  = eWvAttack1,    [kDecay1]   = eWvDecay1,
        [kSustain1] = eWvSustain1, [kRelease1] = eWvRelease1,   [kCutoff]    = eWvCutoff,    [kEmphasis] = eWvEmphasis,   [kWavesOsc] = eWvWavesOsc,
        [kWavesSub] = eWvWavesSub, [kAttack3]  = eWvEnv3Attack, [kDecay3]    = eWvEnv3Decay, [kAmount3]  = eWvEnv3Amount,
        [kAttack2]  = eWvAttack2,  [kDecay2]   = eWvDecay2,     [kSustain2]  = eWvSustain2,  [kRelease2] = eWvRelease2,
        [kEnv1Vcf]  = eWvEnv1Vcf,  [kEnv2Loud] = eWvEnv2Loud,   [kEnv1Waves] = eWvEnv1Waves, [kMaster]   = kVolume,
        [kBasis]    = NONE,        [kContrast] = NONE,
    };

    (void)user;
    (void)group;
    (void)values;
    return kOf[id];
}

static void press(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)group;
    (void)values;

    if (id < kPressLeft) {
        press_digit(user, (char)('0' + id));
        return;
    }

    switch (id) {
        case kPressLeft:
        case kPressRight:
            enter(user);
            move_cursor((id == kPressRight) ? 1 : -1);
            break;

        case kPressProgram:
            show_display(kProgramDisplay, kFieldProgram);
            break;

        case kPressDigital:
            show_display(kDigitalDisplay, kFieldProgram);
            break;

        case kPressTuning:
            show_display(kTuningDisplay, kFieldProgram);
            break;

        case kPressAnalog:
            show_display(kAnalogDisplay, kFieldProgram);
            break;

        case kPressData:
            show_display(kProgramDisplay, kFieldData);
            break;

        case kPressKeyboard:
            show_display(kProgramDisplay, kKeyb);
            break;

        default:
            break;
    }
}

static bool lit(void * user, uint32_t id, const int32_t * group, const double * values) {
    (void)user;
    (void)group;
    (void)values;
    return id == kLedGroupA;   // there is the one
}

static void move(void * user, uint32_t id, double x, double y, tSynthLibFrontPhase phase) {
    (void)x;
    synthlib_front_panel_edit(user, (id == kMovePitch) ? kPitchBend : eWvModWheel, ((id == kMovePitch) && (phase == eSynthLibFrontUp)) ? (8192.0 / 16383.0) : y);
}

static bool spot(void * user, uint32_t id, const double * values, double * x, double * y) {
    (void)user;
    (void)x;
    *y = values[(id == kMovePitch) ? kPitchBend : eWvModWheel];
    return true;
}

static void key(void * user, int note, double velocity) {
    uint32_t id = field_now()->param;

    if ((velocity > 0.0) && (id >= kSemi1) && (id <= kSemi8)) {   // a voice's tuning, off the keyboard
        set_step(user, id, note - LOWEST_KEY);
        move_cursor(1);
    }
    gHost->key(user, note, velocity);
}

static const tSynthLibFrontTip kTips[]       = { // the keys with no legend of their own
    {eSynthLibFrontButton, kPressDigit, kPressDigit + 9, "Number Pad\nTypes figures into the setting the cursor stands at on the display."},
    {eSynthLibFrontButton, kPressLeft,  kPressLeft,      "Cursor <\nGoes back to the setting before, and keeps what was typed."           },
    {eSynthLibFrontButton, kPressRight, kPressRight,     "Cursor >\nGoes on to the next setting, and keeps what was typed."               },
};

const tSynthLibFrontPanel      gWvFrontPanel = {
    .x             =                    0.0,
    .y             = PANEL_Y,
    .originX       = PANEL_LEFT,
    .scaleX        = SCALE,
    .scaleY        = SCALE,
    .parts         = kParts,
    .count         = COUNT(kParts),
    .viewWidth     = WV_CANVAS_W,
    .mapHeight     =                   52.0,
    .fillTop       =                   84.0,
    .fillBottom    = WV_CANVAS_H - 4.0,
    .knobSize      =                   24.0,
    .buttonW       =                   23.6,
    .buttonH       =                   23.6,
    .ledSize       =                    6.0,
    .textH         =                    4.6,
    .textMinH      =                    2.6,
    .knobStyle     = eSynthLibFrontKnobsCap,
    .knobFigures   = true,
    .dishButtons   = true,
    .knobColour    = KNOB,
    .buttonColour  = IVORY,
    .litColour     = RED,
    .dimInk        =               0x8A9BC4,
    .shiftInk      = WHITE,
    .displayColour =               0xA7AE48,
    .displayInk    =               0x20280C,
    .displayValues =                      1,
    .displayPad    =                    4.0,
    .shiftGroup    =                     -1,
    .knob          = knob,
    .press         = press,
    .lit           = lit,
    .move          = move,
    .spot          = spot,
    .key           = key,
    .screen        = screen,
    .tips          = kTips,                 .tipCount= COUNT(kTips),
};
