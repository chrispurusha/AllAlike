/*
 * TiAlike - the editor panel.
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
// Notes: Docs/code-notes/tiDraw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "tiDraw.h"
#include "synthlibPanelUi.h"
#include "tiFrontPanel.h"
#include "tiParams.h"
#include "tiUserTable.h"

#include "synthlibUpdate.h"
#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "geometry.h"
#include "synthlibHost.h"
#include "synthlibTypes.h"
#include "utilsGraphics.h"
#include "meterView.h"
#include "renderBackend.h"
#include "contextMenu.h"
#include "buttonPress.h"
#include "inputState.h"
#include "fileBrowser.h"
#include "bankBrowser.h"
#include "presetPanel.h"
#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"

#include "tiHardware.h"
#include "tiMenu.h"
#include "tiPatch.h"

#define gValue                    synthlib_panel_ui_values() // the panel holds the host's values

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH                 alike_font_path()   // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#elif defined (__linux__)
#define FONT_PATH                 alike_font_path()   // tools/linux/alikeLinux.c: Arial, or Liberation Sans
#else
#define FONT_PATH                 "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MARGIN_X                  (16.0)
#define TITLE_Y                   (30.0)     // below the menu bar
#define TAB_Y                     (58.0)
#define PAGE_Y                    (90.0)
#define CONTROL_W                 (58.0)
#define OSC_DRIVE_FROM            (64)    // notes §20: Osc Volume's step where the drive begins
#define DIAL_SIZE                 (40.0)
#define BUTTON_H                  (12.0)
#define PATCH_BAR_X               (300.0)
#define MODEL_STEPS               (7)
#define FIRST_TABLE_MODEL         (2)
#define TABLE_STEP_GAP            (6.0)   // notes §16: between Prev and Next
#define TI_WAVETABLE_USER_STEP    (100)   // notes §16: the Wave entry that is the oscillator's user table

static const tTiPatchHost * gHost;
static bool                 gClip;

// notes §23: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;
static tSynthLibMeter       gMeterVoices, gMeterLeft, gMeterRight;

void ti_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
    gTapVoices = voices;
    gTapOutput = output;
}

#define LEVELS_W        (102.0)
#define SCOPE_W         (74.0)
#define LEVELS_Y        (23.0)
#define LEVELS_H        (32.0)
#define METER_W         (6.0)
#define METER_GAP       (2.0)
#define SCOPE_COLOUR    {0.40, 0.95, 0.60}

// notes §23
static void draw_levels(void) {
    struct timespec now;
    double          x          = TI_CANVAS_W - MARGIN_X - LEVELS_W;
    float           l, r;

    if ((gTapVoices == NULL) || (gTapOutput == NULL)) {
        return;
    }
    clock_gettime(CLOCK_MONOTONIC, &now);
    double          seconds    = (double)now.tv_sec + ((double)now.tv_nsec * 1e-9);

    bool            voiceMeter = (gTapVoices != gTapOutput); // one tap where there are no effects to come after the voices

    if (voiceMeter) {
        synthlib_tap_take_peaks((tSynthLibTap *)gTapVoices, &l, &r);
        synthlib_meter_update(&gMeterVoices, fmaxf(l, r), seconds);
    } else {
        x += METER_W + (2.0 * METER_GAP);
    }
    synthlib_tap_take_peaks((tSynthLibTap *)gTapOutput, &l, &r);
    synthlib_meter_update(&gMeterLeft, l, seconds);
    synthlib_meter_update(&gMeterRight, r, seconds);

    synthlib_scope_draw((tRectangle){{x, LEVELS_Y}, {SCOPE_W, LEVELS_H}}, gTapVoices, (tRgb)SCOPE_COLOUR);
    x += SCOPE_W + (2.0 * METER_GAP);

    if (voiceMeter) {
        synthlib_meter_draw((tRectangle){{x, LEVELS_Y}, {METER_W, LEVELS_H}}, &gMeterVoices);
        x += METER_W + (2.0 * METER_GAP);
    }
    synthlib_meter_draw((tRectangle){{x, LEVELS_Y}, {METER_W, LEVELS_H}}, &gMeterLeft);
    synthlib_meter_draw((tRectangle){{x + METER_W + METER_GAP, LEVELS_Y}, {METER_W, LEVELS_H}}, &gMeterRight);
}

void ti_draw_set_clip(bool on) {
    gClip = on;
}

// ---- Presets - notes §9: SynthLib's presetPanel does the work, this says what a sound is here --------------

// notes §15: a single's Category 1 (page B, byte 123), as the instrument names it
static const char *const      kCategoryNames[] = {
    "Off",         "Lead",        "Bass",        "Pad",        "Decay", "Pluck",   "Acid", "Classic",
    "Arpeggiator", "Effects",     "Drums",       "Percussion", "Input", "Vocoder",
    "Favourite 1", "Favourite 2", "Favourite 3", "Organ",      "Piano", "String",
    "FM",          "Digital"
};
#define CATEGORY_COUNT    ((uint32_t)(sizeof(kCategoryNames) / sizeof(kCategoryNames[0])))
#define CATEGORY_AT       (9 + 128 + 123)   // the dump's header, page A, then page B's byte 123

static uint8_t slot_category(int n) {
    uint8_t c = preset_banks_single(ti_presets(), n)[CATEGORY_AT];

    return (c < CATEGORY_COUNT) ? c : 0;   // out of range is shown as Off
}

static const tPresetPanelDesc gPresetPanel     = {
    .banks         = ti_presets,
    .sound         = "Single",
    .categories    = kCategoryNames,
    .categoryCount = CATEGORY_COUNT,
    .category      = slot_category,
    .firstLocation =                      1,
    .place         = ", from A001",
    .soundsFolder  = ti_patch_sounds_folder,
    .canvasWidth   = TI_CANVAS_W,
    .canvasHeight  = TI_CANVAS_H,
    .top           = TITLE_Y,
};

void ti_draw_set_host(const tTiPatchHost * host) {
    gHost = host;
    preset_panel_init(&gPresetPanel, &host->sound);
}

void ti_draw_rest(void * user, char * upper, char * lower, size_t len) {
    (void)user;
    int  preset = preset_panel_preset();
    char label[12];

    preset_panel_label(label, sizeof(label));
    snprintf(upper, len, "%s", preset_panel_name());
    snprintf(lower, len, "%s%s%s", (preset > 0) ? label : "Single", (preset > 0) ? "  " : "", (preset > 0) ? kCategoryNames[slot_category(preset)] : "");
}

// ---- the instrument's banks - notes §14 -------------------------------------------------------------------

static uint8_t                gImport[TI_MAX_PRESETS][TI_SINGLE_LENGTH];
static int                    gImportCount;          // how many of gImport a confirm stores
static int                    gReadFirst, gReadLast; // what the read now running is for
static int                    gWriteBank;            // the bank a write is going to, 0 none
static bool                   gTransferring;

static void on_read_confirmed(bool confirmed) {
    char failed[1200];

    if (confirmed && !preset_banks_store_all(ti_presets(), gImport[0], gImportCount)) {
        snprintf(failed, sizeof(failed), "Could not write %s", ti_presets_path());
        show_alert("Read from Virus TI", failed);
    }
}

// the presets as they are, with the banks that came back in their places
static void read_finished(void) {
    static char message[600];

    (void)preset_banks_refresh(ti_presets());
    gImportCount = preset_banks_count(ti_presets());   // the banks added after the instrument's stay

    for (int n = 1; n <= preset_banks_count(ti_presets()); n++) {
        memcpy(gImport[n - 1], preset_banks_single(ti_presets(), n), TI_SINGLE_LENGTH);
    }

    for (int b = gReadFirst; b <= gReadLast; b++) {
        for (int p = 0; p < TI_BANK_SIZE; p++) {
            const uint8_t * s = ti_hardware_read_single(b, p);

            if (s != NULL) {
                memcpy(gImport[((b - 1) * TI_BANK_SIZE) + p], s, TI_SINGLE_LENGTH);
            }
        }
    }

    snprintf(message, sizeof(message), "Replace presets %c001-%c128 with the %d Singles read from the Virus TI?%s",
             'A' + gReadFirst - 1, 'A' + gReadLast - 1, (gReadLast - gReadFirst + 1) * TI_BANK_SIZE,
             (gReadLast < preset_banks_banks(ti_presets())) ? " The other banks stay as they are." : "");
    show_confirm("Read from Virus TI", message, "Replace", on_read_confirmed);
}

static void transfer_refused(tHardwareResult r, const char * title) {
    show_alert(title, (r == eHardwareBusy) ? "Another TiAlike is using the Virus TI, or Link is on in this one. Turn Link off and try again."
               : "No Virus TI found. Connect it over USB and check that \"Virus TI USB Plugin\" is in Audio MIDI Setup.");
}

void ti_draw_read_hardware(bool all) {
    tHardwareResult r;

    if (gTransferring) {
        return;
    }
    gReadFirst    = 1;
    gReadLast     = all ? 23 : TI_HW_RAM_BANKS;
    gWriteBank    = 0;
    r             = ti_hardware_read_start(gReadFirst, gReadLast);

    if (r != eHardwareSent) {
        transfer_refused(r, "Read from Virus TI");
        return;
    }
    gTransferring = true;
}

static void on_write_confirmed(bool confirmed) {
    static uint8_t  bank[TI_BANK_SIZE][TI_SINGLE_LENGTH];
    tHardwareResult r;

    if (!confirmed) {
        return;
    }
    (void)preset_banks_refresh(ti_presets());

    for (int p = 0; p < TI_BANK_SIZE; p++) {
        memcpy(bank[p], preset_banks_single(ti_presets(), ((gWriteBank - 1) * TI_BANK_SIZE) + p + 1), TI_SINGLE_LENGTH);
    }

    r             = ti_hardware_write_start(gWriteBank, (const uint8_t(*)[TI_SINGLE_LENGTH]) bank);

    if (r != eHardwareSent) {
        transfer_refused(r, "Write to Virus TI");
        return;
    }
    gTransferring = true;
}

// notes §14: RAM banks only, always confirmed
void ti_draw_write_hardware(int bank) {
    static char message[600];

    if (gTransferring || (bank < 1) || (bank > TI_HW_RAM_BANKS)) {
        return;
    }
    gWriteBank = bank;
    snprintf(message, sizeof(message), "Write presets %c001-%c128 into the Virus TI's bank %c, replacing the 128 Singles stored there? "
             "Read the banks from the Virus TI first if you want a copy of them. It takes about two and a half minutes, then the "
             "bank is read back to check it.", 'A' + bank - 1, 'A' + bank - 1, 'A' + bank - 1);
    show_confirm("Write to Virus TI", message, "Write", on_write_confirmed);
}

void ti_draw_transfer_tick(void) {
    static char      message[300];
    tTiTransferState state;

    if (!gTransferring) {
        return;
    }
    state         = ti_hardware_tick();

    if (state == eTiTransferRunning) {
        return;
    }
    gTransferring = false;

    if (state == eTiTransferFailed) {
        snprintf(message, sizeof(message), "%s", ti_hardware_transfer_status());
        ti_hardware_transfer_stop();
        show_alert((gWriteBank != 0) ? "Write to Virus TI" : "Read from Virus TI", message);
        return;
    }

    if (gWriteBank != 0) {
        int differ = ti_hardware_verify_mismatches();

        ti_hardware_transfer_stop();
        snprintf(message, sizeof(message), (differ == 0) ? "Bank %c written, and all 128 Singles read back the same."
                 : "Bank %c written, but %d of the 128 Singles read back different.", 'A' + gWriteBank - 1, differ);
        show_alert("Write to Virus TI", message);
        return;
    }
    read_finished();
    ti_hardware_transfer_stop();
}

static void draw_transfer_progress(void) {
    if (!gTransferring) {
        return;
    }
    tRectangle box  = {{(TI_CANVAS_W - 360.0) / 2.0, (TI_CANVAS_H - 90.0) / 2.0}, {360.0, 90.0}};
    double     barY = box.coord.y + box.size.h - 18.0;
    double     barW = box.size.w - 20.0;

    draw_dialog_background_overlay();
    draw_panel_chrome(mainArea, box, 24.0, (gWriteBank != 0) ? "Writing to Virus TI" : "Reading from Virus TI");
    set_rgb_colour((tRgb)RGB_WHITE);
    render_text(mainArea, (tRectangle){{box.coord.x + 10.0, box.coord.y + 34.0}, {0.0, 14.0}}, ti_hardware_transfer_status());
    set_rgb_colour((tRgb){0.25, 0.25, 0.25});
    render_rectangle(mainArea, (tRectangle){{box.coord.x + 10.0, barY}, {barW, 8.0}});
    set_rgb_colour((tRgb)RGB_GREEN_ON);
    render_rectangle(mainArea, (tRectangle){{box.coord.x + 10.0, barY}, {barW * fmin(1.0, ti_hardware_transfer_progress()), 8.0}});
}

// notes §16: user wavetables - a file browser to choose one, then Prev/Next through its folder
static int gTableOsc;

static void on_table_chosen(const char * path) {
    char failed[1200];

    if ((path == NULL) || (path[0] == '\0') || (gHost == NULL) || (preset_panel_user() == NULL)) {
        return;
    }

    if (!gHost->loadTable(preset_panel_user(), gTableOsc, path)) {
        snprintf(failed, sizeof(failed), "Could not read a wavetable from %s", path);
        show_alert("Load Wavetable", failed);
    }
}

static const char * table_start(void) {
    static char  folder[1024];
    const char * path  = ((gHost != NULL) && (preset_panel_user() != NULL)) ? gHost->tablePath(preset_panel_user(), gTableOsc) : "";

    snprintf(folder, sizeof(folder), "%s", path);
    char *       slash = strrchr(folder, '/');

    if (slash != NULL) {
        *slash = '\0';
        return folder;
    }
    return ti_patch_sounds_folder();
}

void ti_draw_load_table(int osc) {
    gTableOsc = osc;
    set_file_browser_start_directory_provider(table_start);
    open_file_browser_read(on_table_chosen);
}

static int compare_names(const void * a, const void * b) {
    return strcasecmp(*(const char *const *)a, *(const char *const *)b);
}

void ti_draw_step_table(int osc, int direction) {
    char            folder[1024];
    const char *    path  = ((gHost != NULL) && (preset_panel_user() != NULL)) ? gHost->tablePath(preset_panel_user(), osc) : "";
    const char *    slash = strrchr(path, '/');
    char *          names[4096];
    int             count = 0, at = -1;
    DIR *           dir;
    struct dirent * e;

    if (slash == NULL) {
        ti_draw_load_table(osc);   // nothing loaded yet: no folder to step through
        return;
    }
    snprintf(folder, sizeof(folder), "%.*s", (int)(slash - path), path);

    if ((dir = opendir(folder)) == NULL) {
        return;
    }

    while (((e = readdir(dir)) != NULL) && (count < 4096)) {
        if ((e->d_name[0] != '.') && ti_user_table_file(e->d_name)) {
            names[count++] = strdup(e->d_name);
        }
    }
    closedir(dir);
    qsort(names, (size_t)count, sizeof(names[0]), compare_names);

    for (int i = 0; i < count; i++) {
        at = (strcmp(names[i], slash + 1) == 0) ? i : at;
    }

    // a file that will not load is passed over, up to a whole lap of the folder
    for (int tries = 0; tries < count; tries++) {
        char next[1300];

        at = (at < 0) ? ((direction > 0) ? 0 : (count - 1)) : ((at + direction + count) % count);
        snprintf(next, sizeof(next), "%s/%s", folder, names[at]);

        if (gHost->loadTable(preset_panel_user(), osc, next)) {
            break;
        }
    }

    for (int i = 0; i < count; i++) {
        free(names[i]);
    }
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// notes §13: a Wave dial's names are the wavetables while its oscillator reads tables
static const char * const * table_names(uint32_t paramId) {
    for (size_t i = 0; i < sizeof(gTiTableNames) / sizeof(gTiTableNames[0]); i++) {
        const tTiTableNames * t = &gTiTableNames[i];

        if ((t->paramId == paramId) && (lround(gValue[t->modelParam] * MODEL_STEPS) >= FIRST_TABLE_MODEL)) {
            return t->tables;
        }
    }

    return NULL;
}

static int wave_step(uint32_t paramId) {
    return (int)lround(gValue[paramId] * gTiParams[paramId].stepCount);
}

static const char * const * names(void * user, uint32_t paramId, const double * values) {
    (void)user;
    (void)values;
    return table_names(paramId);
}

// notes §16: the user table's own name in place of "User"
static bool text(void * user, uint32_t paramId, const double * values, char * out, size_t len) {
    const char *const * tables = table_names(paramId);
    int                 step   = wave_step(paramId);

    (void)values;

    if (tables == NULL) {
        return false;
    }

    if ((step == TI_WAVETABLE_USER_STEP) && (gHost != NULL) && (user != NULL)) {
        const char * name = gHost->tableName(user, (paramId == kTiParamOsc1Wave) ? 0 : 1);

        if ((name != NULL) && (name[0] != '\0')) {
            snprintf(out, len, "%s", name);
            return true;
        }
    }

    if (tables[step] == NULL) {
        return false;
    }
    snprintf(out, len, "%s", tables[step]);
    return true;
}

// notes §16: the table buttons, Prev above Next, live only while the oscillator reads its user table
static int table_osc(uint32_t paramId) {
    return (paramId == kTiParamOsc1Wave) ? 0 : 1;
}

static bool table_steps_live(uint32_t paramId) {
    uint32_t model = (table_osc(paramId) == 0) ? kTiParamOsc1Model : kTiParamOsc2Model;

    return (lround(gValue[model] * MODEL_STEPS) >= FIRST_TABLE_MODEL) && (wave_step(paramId) == TI_WAVETABLE_USER_STEP);
}

static const char gTableStepKey[2][2];   // each button's identity for buttonPress.h, per oscillator and direction
static tRectangle gTableStepRect[2][2];  // where each was last drawn

static void draw_table_steps(void * user, const tTiControl * c, double x, double w, tRectangle dial, tRgb colour) {
    bool         live     = table_steps_live(c->paramId);
    tRgb         tint     = live ? colour : (tRgb)RGB_PANEL_UNAVAILABLE;
    const char * labels[] = {"< Prev", "Next >"};
    double       top      = dial.coord.y + ((DIAL_SIZE - (2.0 * BUTTON_H) - TABLE_STEP_GAP) / 2.0);

    (void)user;
    (void)w;

    for (int which = 0; which < 2; which++) {
        const void * key = &gTableStepKey[table_osc(c->paramId)][which];
        tRectangle   r   = {{x, top + (which * (BUTTON_H + TABLE_STEP_GAP))}, {CONTROL_W - 6.0, BUTTON_H}};

        gTableStepRect[table_osc(c->paramId)][which] = r;
        synthlib_panel_ui_fitted_button(r, labels[which], synthlib_button_held(key) ? synthlib_button_held_colour(tint) : tint, (tRgb)RGB_BLACK);
    }
}

// lit while held, steps on the release
static bool press_table_steps(void * user, const tTiControl * c, double x, double w, tRectangle dial, tCoord at) {
    int osc = table_osc(c->paramId);

    (void)user;
    (void)x;
    (void)w;
    (void)dial;

    if (table_steps_live(c->paramId)) {
        synthlib_button_press_repeating(&gTableStepKey[osc][(at.y < gTableStepRect[osc][1].coord.y) ? 0 : 1]);   // SynthLib buttonPress.h notes §4
    }
    return true;
}

// notes §20: past 64 Osc Volume drives the filter's saturation - an arc from 64, the dial keeps its colour
static void draw_dial(void * user, uint32_t paramId, tRectangle dial, int32_t shown, uint32_t range, tRgb colour) {
    (void)user;

    if ((paramId != kTiParamOscVolume) || (shown <= OSC_DRIVE_FROM)) {
        return;
    }
    double radius = dial.size.w / 2.0;
    tCoord centre = {dial.coord.x + radius, dial.coord.y + radius};
    double to     = value_to_angle((uint32_t)shown, range);
    double from   = value_to_angle(OSC_DRIVE_FROM, range);

    set_rgb_colour(synthlib_button_off_colour(colour));
    render_circle_part_angle(mainArea, centre, radius, fmin(from, to), fmax(from, to), 25);
    set_rgb_colour((tRgb)RGB_BLACK);
    render_radial_line(mainArea, centre, radius, to, 2.0);
    render_circle_line(mainArea, centre, radius, 25, 1.0);
}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is TiAlike's own part

void ti_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

static void draw_before(void * user) {
    (void)user;
    synthlib_panel_ui_fitted_button((tRectangle){{MARGIN_X + 92.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}}, "CLIP",
                                    gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_levels();
    preset_panel_draw(PATCH_BAR_X);
}

static bool press(void * user, tCoord at) {
    (void)user;
    return preset_panel_press(at);
}

static bool release(void * user, const void * held, tCoord at) {
    (void)user;

    for (int osc = 0; osc < 2; osc++) {   // notes §16: a table's Prev or Next steps if the release lands on it
        for (int which = 0; which < 2; which++) {
            if (synthlib_button_clicked(held, &gTableStepKey[osc][which], draw_button_bounds(gTableStepRect[osc][which]), at)) {
                ti_draw_step_table(osc, (which == 0) ? -1 : 1);
            }
        }
    }

    return preset_panel_release(held, at) || ((held >= (const void *)gTableStepKey) && (held < (const void *)(gTableStepKey + 2)));
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;
    return preset_panel_key(glfwKey, codepoint);
}

static void tick(void) {
    draw_transfer_progress();
    SYNTHLIB_UPDATE_TICK("TiAlike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "TiAlike",
    .canvasWidth = TI_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .paramCount  = kTiParamCount,
    .fitChoices  = true,   // notes §21
    .envSeconds  = ti_env_view_seconds,
    .envLevel    = ti_env_view_level,
    .tick        = tick,
    .front       = &gTiFrontPanel,
    .frontPage   = TI_FRONT_PAGE,
    .hooks       = {
        .drawBefore  = draw_before,      .press                = press,             .release              = release,   .key   = key, .names = names, .text = text,
        .drawControl = draw_table_steps, .pressControl         = press_table_steps, .drawDial             = draw_dial,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void ti_draw_init(const tTiPage * pages, uint32_t pageCount, tTiUnitText units, tTiDialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = ti_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kTiParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gTiParams[i].stepCount);
    }
}
