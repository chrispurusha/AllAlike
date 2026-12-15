/*
 * ProphAlike - the editor panel.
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
// Notes: Docs/code-notes/prophDraw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "prophDraw.h"
#include "synthlibPanelUi.h"
#include "prophHardware.h"
#include "prophParams.h"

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
#include "presetBanks.h"
#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"

#include "prophMenu.h"
#include "prophPatch.h"
#include "prophPrefs.h"

#define gValue                    synthlib_panel_ui_values() // the panel holds the host's values

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH            alike_font_path()        // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#else
#define FONT_PATH            "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MARGIN_X             (16.0)
#define TITLE_Y              (30.0)          // below the menu bar
#define TAB_Y                (58.0)
#define PAGE_Y               (90.0)
#define PATCH_BAR_X          (300.0)
#define PATCH_BUTTON_H       (14.0)
#define PATCH_BUTTON_GAP     (6.0)
#define NAME_FIELD_SIZING    "WWWWWWWWWW"        // PROPH_SINGLE_NAME_LENGTH of the widest capital
#define PRESET_COUNT_TEXT    "1536"

// notes §9: the patch bar
static const tProphPatchHost * gHost;
static void *                  gUser;
static char                    gPatchPath[1024];
static int                     gPatchIndex;
static int                     gPreset;
static bool                    gPresetEdited;
static tRectangle              gPrevRect, gNextRect, gLoadRect, gNameRect;

// notes §1 (SynthLib buttonPress.h): lit while held, acts on the release
static tRectangle draw_held_button(const tRectangle * rect, const char * text, tRgb colour) {
    return draw_button(mainArea, *rect, text, synthlib_button_held(rect) ? synthlib_button_held_colour(colour) : colour);
}
static bool                    gLinkBusy;

// notes §9: the Singles of the file the sound came from, read again only when the file changes
static uint8_t                 gSingles[PROPH_MAX_SINGLES][PROPH_SINGLE_LENGTH];
static int                     gSingleCount;
static char                    gSinglesPath[1024];

// notes §10: the sound's name, edited in place as Pulse2Alike's is
static struct {
    bool     active;
    char     buffer[PROPH_SINGLE_NAME_LENGTH + 1];
    uint32_t cursor;
}                              gNameEdit;

static bool                    gClip;

// notes §18: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap *    gTapVoices;
static const tSynthLibTap *    gTapOutput;
static tSynthLibMeter          gMeterVoices, gMeterLeft, gMeterRight;

void proph_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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

// notes §18
static void draw_levels(void) {
    struct timespec now;
    double          x          = PROPH_CANVAS_W - MARGIN_X - LEVELS_W;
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

void proph_draw_set_clip(bool on) {
    gClip = on;
}

void proph_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

// ---- Singles - notes §9 -----------------------------------------------------------------------------------

static const char * browser_start(void);
static void banks_changed(int bank, int to);

void proph_draw_set_host(const tProphPatchHost * host) {
    gHost = host;
    proph_presets_set_hooks(browser_start, banks_changed);
}

void proph_draw_set_user(void * user) {
    gUser = user;
}

static void read_singles(const char * path) {
    if (strcmp(path, gSinglesPath) != 0) {
        snprintf(gSinglesPath, sizeof(gSinglesPath), "%s", path);
        gSingleCount = (path[0] != '\0') ? proph_patch_read_file(path, gSingles, PROPH_MAX_SINGLES) : 0;
    }
}

// notes §9: no reading here - it runs every frame, while the bank browser may be choosing from another file
void proph_draw_set_patch(const char * path, int index) {
    snprintf(gPatchPath, sizeof(gPatchPath), "%s", (path != NULL) ? path : "");
    gPatchIndex = index;
}

static const char * host_name(void) {
    return ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";
}

static void load_single(int index) {
    if ((gHost != NULL) && (gUser != NULL) && (index >= 0) && (index < gSingleCount)) {
        gHost->load(gUser, gSingles[index], gSinglesPath, index, 0);
        snprintf(gPatchPath, sizeof(gPatchPath), "%s", gSinglesPath);
        gPatchIndex = index;
        gPreset     = 0;   // a file is not a preset until it is stored to one
    }
}

static tBankBrowserItem gSingleItems[PROPH_MAX_SINGLES];
static char             gSingleNames[PROPH_MAX_SINGLES][PROPH_SINGLE_NAME_LENGTH + 8];

static void on_single_chosen(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_single((int)(((bank1Indexed - 1) * PROPH_BANK_SIZE) + (location1Indexed - 1)));
    }
}

// notes §9: a file of several Singles opens SynthLib's bank browser, in banks of 128
static void choose_single(void) {
    char name[PROPH_SINGLE_NAME_LENGTH + 1];

    for (int i = 0; i < gSingleCount; i++) {
        proph_patch_name(gSingles[i], name);
        snprintf(gSingleNames[i], sizeof(gSingleNames[0]), "%03d %s", (i % PROPH_BANK_SIZE) + 1, name);
        gSingleItems[i] = (tBankBrowserItem){
            gSingleNames[i], 0, (uint32_t)((i / PROPH_BANK_SIZE) + 1), (uint32_t)((i % PROPH_BANK_SIZE) + 1)
        };
    }

    open_bank_browser("Load Single", strrchr(gSinglesPath, '/') + 1, "Load", gSingleItems, (uint32_t)gSingleCount, NULL, 0, on_single_chosen);
}

static void open_file(const char * path) {
    static char message[1200];

    read_singles(path);

    if (gSingleCount == 0) {
        snprintf(message, sizeof(message), "No Singles found in %s", path);
        show_alert("Open Patch", message);
        gSinglesPath[0] = '\0';
    } else if (gSingleCount == 1) {
        load_single(0);
    } else {
        choose_single();
    }
}

static void on_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        open_file(path);
    }
}

static const char * browser_start(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s", gPatchPath);
    char *      slash = strrchr(folder, '/');

    if (slash != NULL) {
        *slash = '\0';
        return folder;
    }
    return proph_patch_sounds_folder();
}

void proph_draw_open_patch(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_read(on_file_chosen);
}

bool proph_draw_has_patch_file(void) {
    read_singles(gPatchPath);
    return (strchr(gPatchPath, '/') != NULL) && (gSingleCount == 1);
}

static void save_to(const char * path) {
    char failed[1400];

    if ((gHost != NULL) && gHost->save(gUser, path)) {
        gSinglesPath[0] = '\0';   // its bytes changed
        proph_draw_set_patch(path, 0);
        gPreset         = 0;
        return;
    }
    snprintf(failed, sizeof(failed), "Could not write %s", path);
    show_alert("Save Patch", failed);
}

static void on_save_chosen(const char * path) {
    char   full[1100];
    size_t n;

    if ((path == NULL) || (path[0] == '\0')) {
        return;
    }
    snprintf(full, sizeof(full), "%s", path);
    n = strlen(full);

    if (((n < 4) || (strcasecmp(full + n - 4, ".syx") != 0)) && (n + 4 < sizeof(full))) {
        strcat(full, ".syx");
    }
    save_to(full);
}

static void on_overwrite_confirmed(bool confirmed) {
    if (confirmed) {
        save_to(gPatchPath);
    }
}

void proph_draw_save_patch(bool chooseFile) {
    static char message[1200];
    static char suggested[64];

    if (!chooseFile && proph_draw_has_patch_file()) {
        snprintf(message, sizeof(message), "Overwrite \"%s\" with the sound as it is now?", strrchr(gPatchPath, '/') + 1);
        show_confirm("Save Patch", message, "Save", on_overwrite_confirmed);
        return;
    }
    snprintf(suggested, sizeof(suggested), "%s.syx", (host_name()[0] != '\0') ? host_name() : "Untitled");
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_write(on_save_chosen, suggested);
}

static void on_init_confirmed(bool confirmed) {
    if (confirmed && (gHost != NULL)) {
        gHost->init(gUser);
        proph_draw_set_patch("", 0);
    }
}

void proph_draw_init_patch(void) {
    show_confirm("Init Patch", "Set every sound parameter to its default? No file is changed.", "Init", on_init_confirmed);
}

// ---- the presets - notes §11 ------------------------------------------------------------------------------

void proph_draw_set_preset(int number, bool edited) {
    gPreset       = number;
    gPresetEdited = edited;
}

int proph_draw_preset(void) {
    return gPreset;
}

static void load_preset(int number) {
    if ((gHost != NULL) && (gUser != NULL) && (number >= 1) && (number <= proph_presets_count())) {
        (void)proph_presets_refresh();
        gHost->load(gUser, proph_presets_single(number), "", 0, number);
        gPreset       = number;
        gPresetEdited = false;
        proph_draw_set_patch("", 0);
    }
}

static tBankBrowserItem gSlotItems[PROPH_MAX_PRESETS];
static void fill_slot_items(void);

// notes §11: Prev/Next step through the presets in the order the browser lists them under the Sort menu, and wrap;
// from no preset, Next is the first and Prev the last
static void step_patch(int direction) {
    static uint32_t order[PROPH_MAX_PRESETS];
    int             at   = -1;

    fill_slot_items();
    bank_browser_sorted_order(gSlotItems, (uint32_t)proph_presets_count(), NULL, 0, bank_browser_sort_mode(), order);

    for (int i = 0; (i < proph_presets_count()) && (gPreset != 0); i++) {
        if ((int)order[i] == (gPreset - 1)) {
            at = i;
            break;
        }
    }

    int             next = (at < 0) ? ((direction > 0) ? 0 : (proph_presets_count() - 1)) : ((((at + direction) % proph_presets_count()) + proph_presets_count()) % proph_presets_count());

    load_preset((int)order[next] + 1);
}

static int gStoreTo;

static void on_store_confirmed(bool confirmed) {
    char failed[1200];

    if (!confirmed || (gHost == NULL) || (gUser == NULL)) {
        return;
    }

    if (gHost->storePreset(gUser, gStoreTo)) {
        gPreset       = gStoreTo;
        gPresetEdited = false;
        proph_draw_set_patch("", 0);
        return;
    }
    snprintf(failed, sizeof(failed), "Could not write %s", proph_presets_path());
    show_alert("Store Preset", failed);
}

// notes §11: always confirmed, naming what the slot holds now
void proph_draw_store_preset(int number) {
    static char message[160];
    char        label[8];

    gStoreTo = (number > 0) ? number : gPreset;

    if ((gStoreTo < 1) || (gStoreTo > proph_presets_count())) {
        return;
    }
    (void)proph_presets_refresh();
    proph_preset_label(gStoreTo, label, sizeof(label));
    snprintf(message, sizeof(message), "Store \"%s\" to %s, replacing \"%s\"?", host_name(), label, proph_presets_name(gStoreTo));
    show_confirm("Store Preset", message, "Store", on_store_confirmed);
}

static char gSlotNames[PROPH_MAX_PRESETS][PROPH_SINGLE_NAME_LENGTH + 8];

static void fill_slot_items(void) {
    (void)proph_presets_refresh();

    for (int n = 1; n <= proph_presets_count(); n++) {
        snprintf(gSlotNames[n - 1], sizeof(gSlotNames[0]), "%s", proph_presets_name(n));   // the browser shows the slot
        gSlotItems[n - 1] = (tBankBrowserItem){
            gSlotNames[n - 1], 0, (uint32_t)(((n - 1) / PROPH_BANK_SIZE) + 1), (uint32_t)(((n - 1) % PROPH_BANK_SIZE) + 1)
        };
    }
}

static int slot_number(uint32_t bank1Indexed, uint32_t location1Indexed) {
    return (int)(((bank1Indexed - 1) * PROPH_BANK_SIZE) + location1Indexed);
}

static void on_load_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

static void on_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        proph_draw_store_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

// "A001-W128, as banks A-W of 128."
static const char * browser_message(void) {
    static char message[80];
    char        first[12], last[12], letters[8];

    proph_preset_label(1, first, sizeof(first));
    proph_preset_label(proph_presets_count(), last, sizeof(last));
    preset_banks_letters(proph_presets_banks(), letters, sizeof(letters));
    snprintf(message, sizeof(message), "%s-%s, as banks A-%s of 128.", first, last, letters);
    return message;
}

// SynthLib's presetBanks moved or removed a bank (to 0), or stored a new set (-1): the preset this editor is on follows
static void banks_changed(int bank, int to) {
    if (bank > 0) {
        gPreset = preset_banks_follow(gPreset, PROPH_BANK_SIZE, bank, to);
    }
}

void proph_draw_load_preset_browser(void) {
    fill_slot_items();
    open_bank_browser_lettered("Load Preset", browser_message(), "Load", gSlotItems, (uint32_t)proph_presets_count(), NULL, 0, 0, on_load_slot);
}

void proph_draw_store_preset_browser(void) {
    fill_slot_items();
    open_bank_browser_lettered("Store Preset", "The slot to store the sound as it is now into.", "Store...", gSlotItems, (uint32_t)proph_presets_count(), NULL, 0, 0,
                               on_store_slot);
}

static void on_revert_confirmed(bool confirmed) {
    if (confirmed) {
        load_preset(gPreset);
    }
}

void proph_draw_revert_preset(void) {
    static char message[160];
    char        label[8];

    if (gPreset == 0) {
        return;
    }
    (void)proph_presets_refresh();
    proph_preset_label(gPreset, label, sizeof(label));
    snprintf(message, sizeof(message), "Discard the edits and go back to %s \"%s\"?", label, proph_presets_name(gPreset));
    show_confirm("Revert to Stored Preset", message, "Revert", on_revert_confirmed);
}

// ---- import and export - notes §12 ------------------------------------------------------------------------

static uint8_t gImport[PROPH_MAX_PRESETS][PROPH_SINGLE_LENGTH];
static int     gImportCount = PROPH_PRESETS;   // how many of gImport a confirm stores: Import fills the instrument's own banks

// a read from the instrument replaces its own banks; any added after them stay
static void keep_added_banks(void) {
    (void)proph_presets_refresh();

    for (int n = PROPH_PRESETS + 1; n <= proph_presets_count(); n++) {
        memcpy(gImport[n - 1], proph_presets_single(n), PROPH_SINGLE_LENGTH);
    }

    gImportCount = (proph_presets_count() > PROPH_PRESETS) ? proph_presets_count() : PROPH_PRESETS;
}

static void on_import_confirmed(bool confirmed) {
    char failed[1200];

    if (confirmed && !proph_presets_store_all((const uint8_t(*)[PROPH_SINGLE_LENGTH]) gImport, gImportCount)) {
        snprintf(failed, sizeof(failed), "Could not write %s", proph_presets_path());
        show_alert("Import Presets", failed);
    }
}

static void confirm_import(int count, const char * from) {
    static char message[1400];

    if (count == 0) {
        snprintf(message, sizeof(message), "No Singles found in %s", from);
        show_alert("Import Presets", message);
        return;
    }
    snprintf(message, sizeof(message), "Replace all " PRESET_COUNT_TEXT " presets with the %d Single%s in %s, from A001? Slots it has no Single for "
             "become Init.", count, (count == 1) ? "" : "s", from);
    show_confirm("Import Presets", message, "Replace", on_import_confirmed);
}

// notes §13: the instrument's whole backup, through the same confirm as a file
static bool gReading;
static char gReadStatus[64];
static int  gReadCount;

#define READ_EXPECTED    (1424)   // what the instrument holds

static void draw_read_progress(void);

static void draw_read_progress(void) {
    if (gReadStatus[0] == '\0') {
        return;
    }
    tRectangle box  = {{(PROPH_CANVAS_W - 360.0) / 2.0, (PROPH_CANVAS_H - 90.0) / 2.0}, {360.0, 90.0}};
    double     frac = fmin(1.0, (double)gReadCount / READ_EXPECTED);
    double     barY = box.coord.y + box.size.h - 18.0;
    double     barW = box.size.w - 20.0;

    draw_dialog_background_overlay();
    draw_panel_chrome(mainArea, box, 24.0, "Reading from Hardware");
    set_rgb_colour((tRgb)RGB_WHITE);
    render_text(mainArea, (tRectangle){{box.coord.x + 10.0, box.coord.y + 34.0}, {0.0, 14.0}}, gReadStatus);
    set_rgb_colour((tRgb){0.25, 0.25, 0.25});
    render_rectangle(mainArea, (tRectangle){{box.coord.x + 10.0, barY}, {barW, 8.0}});
    set_rgb_colour((tRgb)RGB_GREEN_ON);
    render_rectangle(mainArea, (tRectangle){{box.coord.x + 10.0, barY}, {barW * frac, 8.0}});
}

void proph_draw_read_hardware(void) {
    if (gReading) {
        return;
    }

    if (proph_hw_port()[0] == '\0') {
        show_alert("Read from Hardware", "Choose the instrument's output in the MIDI menu first.");
        return;
    }
    tProphHardwareResult r = proph_hardware_read_start(proph_hw_port(), (uint8_t)lround(gValue[kProphParamHwDevice] * 127.0));

    if (r != eProphHardwareSent) {
        proph_hardware_read_stop();
        show_alert("Read from Hardware", "Could not reach the instrument on that MIDI port.");
        return;
    }
    gReading   = true;
    gReadCount = 0;
    snprintf(gReadStatus, sizeof(gReadStatus), "Asking the instrument...");
}

void proph_draw_read_tick(void) {
    if (!gReading) {
        return;
    }
    tProphReadState state = proph_hardware_read_state();

    if ((state == eProphReadWaiting) || (state == eProphReadReceiving)) {
        if (state == eProphReadReceiving) {
            gReadCount = proph_hardware_read_programs();
            snprintf(gReadStatus, sizeof(gReadStatus), "%d of %d programs", gReadCount, READ_EXPECTED);
        }
        return;
    }
    gReading       = false;
    gReadStatus[0] = '\0';

    if (state == eProphReadTimedOut) {
        proph_hardware_read_stop();
        show_alert("Read from Hardware", "Nothing came back. Check the MIDI port, the Device number, and that MIDI runs both ways.");
        return;
    }
    char            path[1100];

    snprintf(path, sizeof(path), "%s", proph_presets_path());
    snprintf(strrchr(path, '/') + 1, 40, "From Hardware.syx");
    bool            saved = proph_hardware_read_save(path);

    proph_hardware_read_stop();

    if (!saved) {
        show_alert("Read from Hardware", "Could not write what came back.");
        return;
    }
    int             found = proph_presets_read_file(path, gImport);

    keep_added_banks();
    confirm_import(found, "the instrument");
}

static void on_import_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        gImportCount = PROPH_PRESETS;
        confirm_import(proph_presets_read_file(path, gImport), path);
    }
}

static void on_import_folder_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        gImportCount = PROPH_PRESETS;
        confirm_import(proph_presets_read_folder(path, gImport), path);
    }
}

static void on_export_chosen(const char * path) {
    char message[1200];

    if ((path != NULL) && (path[0] != '\0') && !proph_presets_write_file(path)) {
        snprintf(message, sizeof(message), "Could not write %s", path);
        show_alert("Export Presets", message);
    }
}

void proph_draw_import_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_import_folder_chosen, "Import Presets from Folder");
    } else {
        open_file_browser_read(on_import_file_chosen);
    }
}

void proph_draw_export_presets(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_write(on_export_chosen, "ProphAlike Presets.syx");
}

// ---- the name field - notes §10 ---------------------------------------------------------------------------

static void draw_name_field(double x) {
    const char * shown = gNameEdit.active ? gNameEdit.buffer : host_name();

    gNameRect = (tRectangle){{
                                 x, TITLE_Y + 2.0
                             }, {
                                 get_text_width(NAME_FIELD_SIZING, PATCH_BUTTON_H, eNoCache), PATCH_BUTTON_H
                             }
    };
    draw_button(mainArea, gNameRect, shown, gNameEdit.active ? (tRgb){0.88, 0.88, 0.88}
                                                                                        : (tRgb)RGB_GREY_7);

    if (gNameEdit.active) {
        char   before[PROPH_SINGLE_NAME_LENGTH + 1];
        double cursorX, top = gNameRect.coord.y + DRAW_BUTTON_MARGIN;

        snprintf(before, sizeof(before), "%.*s", (int)gNameEdit.cursor, gNameEdit.buffer);
        cursorX = gNameRect.coord.x + DRAW_BUTTON_MARGIN + get_text_width(before, PATCH_BUTTON_H, eNoCache);
        set_rgb_colour((tRgb)RGB_BLACK);
        render_line(mainArea, (tCoord){cursorX, top}, (tCoord){cursorX, top + PATCH_BUTTON_H}, 1.0);
    }
}

static void name_edit_begin(void) {
    snprintf(gNameEdit.buffer, sizeof(gNameEdit.buffer), "%s", host_name());
    gNameEdit.cursor = (uint32_t)strlen(gNameEdit.buffer);
    gNameEdit.active = true;
}

static void name_edit_commit(void) {
    gNameEdit.active = false;

    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->rename(gUser, gNameEdit.buffer);
    }
}

// Return keeps it, Escape drops it; a Single's name takes either case
static bool name_edit_key(int glfwKey, unsigned int codepoint) {
    size_t len = strlen(gNameEdit.buffer);

    switch (glfwKey) {
        case GLFW_KEY_ENTER:
        case GLFW_KEY_KP_ENTER: name_edit_commit();
            return true;

        case GLFW_KEY_ESCAPE: gNameEdit.active = false;
            return true;

        case GLFW_KEY_LEFT: gNameEdit.cursor  -= (gNameEdit.cursor > 0) ? 1 : 0;
            return true;

        case GLFW_KEY_RIGHT: gNameEdit.cursor += (gNameEdit.cursor < len) ? 1 : 0;
            return true;

        case GLFW_KEY_HOME: gNameEdit.cursor   = 0;
            return true;

        case GLFW_KEY_END: gNameEdit.cursor    = (uint32_t)len;
            return true;

        case GLFW_KEY_BACKSPACE:

            if (gNameEdit.cursor > 0) {
                memmove(&gNameEdit.buffer[gNameEdit.cursor - 1], &gNameEdit.buffer[gNameEdit.cursor], len - gNameEdit.cursor + 1);
                gNameEdit.cursor--;
            }
            return true;

        case GLFW_KEY_DELETE:

            if (gNameEdit.cursor < len) {
                memmove(&gNameEdit.buffer[gNameEdit.cursor], &gNameEdit.buffer[gNameEdit.cursor + 1], len - gNameEdit.cursor);
            }
            return true;

        default:
            break;
    }

    if ((glfwKey != GLFW_KEY_UNKNOWN) || (codepoint < 0x20u) || (codepoint > 0x7Eu) || (len >= PROPH_SINGLE_NAME_LENGTH)) {
        return glfwKey != GLFW_KEY_UNKNOWN;   // an editing key with no meaning here is still the field's
    }
    memmove(&gNameEdit.buffer[gNameEdit.cursor + 1], &gNameEdit.buffer[gNameEdit.cursor], len - gNameEdit.cursor + 1);
    gNameEdit.buffer[gNameEdit.cursor++] = (char)codepoint;
    return true;
}

static void draw_patch_bar(void) {
    char         label[160];
    const char * base = strrchr(gPatchPath, '/');
    double       x;

    x         = PATCH_BAR_X;
    gPrevRect = (tRectangle){{
                                 x, TITLE_Y + 2.0
                             }, {
                                 52.0, PATCH_BUTTON_H
                             }
    };
    gNextRect = (tRectangle){{
                                 x + 58.0, TITLE_Y + 2.0
                             }, {
                                 52.0, PATCH_BUTTON_H
                             }
    };
    gLoadRect = (tRectangle){{
                                 x + 116.0, TITLE_Y + 2.0
                             }, {
                                 56.0, PATCH_BUTTON_H
                             }
    };
    draw_held_button(&gPrevRect, "< Prev", (tRgb)RGB_GREY_7);
    draw_held_button(&gNextRect, "Next >", (tRgb)RGB_GREY_7);
    draw_held_button(&gLoadRect, "Load...", (tRgb)RGB_GREY_7);
    draw_name_field(gLoadRect.coord.x + draw_button_bounds(gLoadRect).size.w + 2.0 * PATCH_BUTTON_GAP);

    if (gPreset > 0) {
        proph_preset_label(gPreset, label, sizeof(label));
        strcat(label, gPresetEdited ? "*" : "");
        set_rgb_colour(gPresetEdited ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{gNameRect.coord.x + gNameRect.size.w + 8.0, TITLE_Y + 4.0}, {0.0, 11.0}}, label);
        return;
    }

    if (base == NULL) {
        return;
    }
    // the file without its extension, and the Single's place in it when it holds more than one
    snprintf(label, sizeof(label), "%s", base + 1);

    if ((strlen(label) > 4) && (label[strlen(label) - 4] == '.')) {
        label[strlen(label) - 4] = '\0';
    }
    // notes §9: the file's name is cut to fit before the panel's margin, keeping the Single's place after it
    char place[24] = "";

    if ((gSingleCount > 1) && (strcmp(gSinglesPath, gPatchPath) == 0)) {
        snprintf(place, sizeof(place), " %d/%d", gPatchIndex + 1, gSingleCount);
    }
    x = gNameRect.coord.x + gNameRect.size.w + 8.0;

    while ((label[0] != '\0') && (x + get_text_width(label, 11.0, eNoCache) + get_text_width(place, 11.0, eNoCache) > PROPH_CANVAS_W - MARGIN_X)) {
        label[strlen(label) - 1] = '\0';
    }
    strcat(label, place);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, label);
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is ProphAlike's own part

void proph_draw_set_mouse(double x, double y) {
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
    draw_patch_bar();
}

// notes §10: a press on the name edits it; anywhere else while editing keeps the edit, then acts as usual
static bool press(void * user, tCoord at) {
    (void)user;

    if (within_rectangle(at, draw_button_bounds(gNameRect))) {
        if (!gNameEdit.active) {
            name_edit_begin();
        }
        return true;
    }

    if (gNameEdit.active) {
        name_edit_commit();
    }
    const tRectangle * buttons[] = {&gPrevRect, &gNextRect, &gLoadRect};

    for (int i = 0; i < 3; i++) {
        if (within_rectangle(at, draw_button_bounds(*buttons[i]))) {
            synthlib_button_press(buttons[i]);
            return true;
        }
    }

    return false;
}

static bool release(void * user, const void * held, tCoord at) {
    (void)user;

    if (synthlib_button_clicked(held, &gPrevRect, draw_button_bounds(gPrevRect), at)) {
        step_patch(-1);
    } else if (synthlib_button_clicked(held, &gNextRect, draw_button_bounds(gNextRect), at)) {
        step_patch(1);
    } else if (synthlib_button_clicked(held, &gLoadRect, draw_button_bounds(gLoadRect), at)) {
        proph_draw_load_preset_browser();
    }
    return (held == &gPrevRect) || (held == &gNextRect) || (held == &gLoadRect);
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;
    return gNameEdit.active && name_edit_key(glfwKey, codepoint);
}

// notes §16: Link on but not working - amber, saying why
static const char * warning(void * user, uint32_t paramId) {
    (void)user;

    if (paramId != kProphParamHwLink) {
        return NULL;
    }

    if (proph_hw_port()[0] == '\0') {
        return "NO PORT";
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    draw_read_progress();
    SYNTHLIB_UPDATE_TICK("ProphAlike", "chrispurusha/AllAlike");
}

// prophParams notes §20: an oscillator model's sections only while the OSC Set puts that model in their slot
static bool shown(void * user, const tSynthLibSection * section, const double * values) {
    int oscSet = (int)lround(values[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount);

    (void)user;

    for (uint32_t i = 0; i < gProphModelSectionCount; i++) {
        if (gProphModelSections[i].section == section) {
            return proph_osc_set_model(oscSet, gProphModelSections[i].slot) == gProphModelSections[i].model;
        }
    }

    return true;
}

// prophParams notes §19: a Prophecy parameter the engine does not play yet is drawn dimmed; it still edits, loads and saves
static bool lit(void * user, uint32_t paramId, const double * values) {
    static const uint32_t kPlayed[] = {   // the controls the engine plays; the rest are drawn dim
        kProphPOsc1ReedOSCInstrumentType,                   kProphPOsc1ReedOSCPressureEG,                      kProphPOsc1ReedOSCPressureEGIntensity,             kProphPOsc1ReedOSCPressureEGIntModSource,           kProphPOsc1ReedOSCPressureEGIntModIntensity, kProphPOsc1ReedOSCPressureLFO, kProphPOsc1ReedOSCPressureLFOIntensity, kProphPOsc1ReedOSCPressureModSource, kProphPOsc1ReedOSCPressureModIntensity, kProphPOsc1ReedOSCReedModSource, kProphPOsc1ReedOSCReedModIntensity, kProphPOsc1ReedOSCNoiseLevel,
        kProphPOSCSet,                                      kProphPOsc1CombFilterOSCNoiseLevel,                kProphPOsc1CombFilterOSCInputWaveForm,             kProphPOsc1CombFilterOSCInputWaveLevel,
        kProphPOsc1CombFilterOSCInputGain,                  kProphPOsc1CombFilterOSCCombFilterFeedback,        kProphPOsc1CombFilterOSCLoopLPFFrequency,
        kProphPOsc1CombFilterOSCFeedbackModEG,              kProphPOsc1CombFilterOSCFeedbackModEGIntensity,    kProphPOsc1CombFilterOSCFeedbackModSource,
        kProphPOsc1CombFilterOSCFeedbackModIntensity,       kProphPOsc2CombFilterOSCNoiseLevel,                kProphPOsc2CombFilterOSCInputWaveForm,
        kProphPOsc2CombFilterOSCInputWaveLevel,             kProphPOsc2CombFilterOSCInputGain,                 kProphPOsc2CombFilterOSCCombFilterFeedback,
        kProphPOsc2CombFilterOSCLoopLPFFrequency,           kProphPOsc2CombFilterOSCFeedbackModEG,             kProphPOsc2CombFilterOSCFeedbackModEGIntensity,
        kProphPOsc2CombFilterOSCFeedbackModSource,          kProphPOsc2CombFilterOSCFeedbackModIntensity,      kProphPOsc1VPMOSCCarrierWave,
        kProphPOsc1VPMOSCCarrierLevel,                      kProphPOsc1VPMOSCCarrierLevelModEG,                kProphPOsc1VPMOSCCarrierLevelModEGIntensity,
        kProphPOsc1VPMOSCCarrierLevelModSource,             kProphPOsc1VPMOSCCarrierLevelModIntensity,         kProphPOsc1VPMOSCCarrierTableShape,
        kProphPOsc1VPMOSCCarrierTableShapeModLFO,           kProphPOsc1VPMOSCCarrierTableShapeModLFOIntensity,
        kProphPOsc1VPMOSCCarrierTableShapeModSource,        kProphPOsc1VPMOSCCarrierTableShapeModIntensity,    kProphPOsc1VPMOSCCarrierFeedbackGain,
        kProphPOsc1VPMOSCModulatorFrequencySemiTone,        kProphPOsc1VPMOSCModulatorFrequencyFineTune,
        kProphPOsc1VPMOSCModulatorPitchKeyboardTrack,       kProphPOsc1VPMOSCModulatorPitchModSource,          kProphPOsc1VPMOSCModulatorPitchModIntensity,
        kProphPOsc1VPMOSCModulatorWave,                     kProphPOsc1VPMOSCModulatorLevel,                   kProphPOsc1VPMOSCModulatorLevelModEG,
        kProphPOsc1VPMOSCModulatorLevelModEGInt,            kProphPOsc1VPMOSCModulatorLevelModSource,          kProphPOsc1VPMOSCModulatorLevelModIntensity,
        kProphPOsc2VPMOSCCarrierWave,                       kProphPOsc2VPMOSCCarrierLevel,                     kProphPOsc2VPMOSCCarrierLevelModEG,
        kProphPOsc2VPMOSCCarrierLevelModEGIntensity,        kProphPOsc2VPMOSCCarrierLevelModSource,            kProphPOsc2VPMOSCCarrierLevelModIntensity,
        kProphPOsc2VPMOSCCarrierTableShape,                 kProphPOsc2VPMOSCCarrierTableShapeModLFO,          kProphPOsc2VPMOSCCarrierTableShapeModLFOIntensity,
        kProphPOsc2VPMOSCCarrierTableShapeModSource,        kProphPOsc2VPMOSCCarrierTableShapeModIntensity,    kProphPOsc2VPMOSCCarrierFeedbackGain,
        kProphPOsc2VPMOSCModulatorFrequencySemiTone,        kProphPOsc2VPMOSCModulatorFrequencyFineTune,
        kProphPOsc2VPMOSCModulatorPitchKeyboardTrack,       kProphPOsc2VPMOSCModulatorPitchModSource,          kProphPOsc2VPMOSCModulatorPitchModIntensity,
        kProphPOsc2VPMOSCModulatorWave,                     kProphPOsc2VPMOSCModulatorLevel,                   kProphPOsc2VPMOSCModulatorLevelModEG,
        kProphPOsc2VPMOSCModulatorLevelModEGInt,            kProphPOsc2VPMOSCModulatorLevelModSource,          kProphPOsc2VPMOSCModulatorLevelModIntensity,
        kProphPOsc2ModOSCModulationType,                    kProphPOsc2ModOSCInputSelect,                      kProphPOsc2ModOSCRingCarrierSelect,                kProphPOsc2ModOSCCrossCarrierSelect,
        kProphPOsc2ModOSCCrossModulationDepth,              kProphPOsc2ModOSCCrossModDepthModEG,               kProphPOsc2ModOSCCrossModDepthModEGIntensity,
        kProphPOsc2ModOSCCrossModDepthModSource,            kProphPOsc2ModOSCCrossModDepthModIntensity,        kProphPOsc2ModOSCSyncSlaveWaveSelect,              kProphPOsc2ModOSCSyncModulatorShape,
        kProphPSubOSCPitchSource,                           kProphPSubOSCRelativeSemiTone,                     kProphPSubOSCRelativeFineTune,                     kProphPSubOSCWaveForm,
        kProphPOSC2MixerOutput1Level,                       kProphPSubOSCMixerOutput1Level,
        kProphPFilter1CutoffFrequencyKBDTRKLowKey,          kProphPFilter1CutoffFrequencyKBDTRKHighKey,        kProphPFilter1CutoffFrequencyKBDTRKLowerIntensity, kProphPFilter1CutoffFrequencyKBDTRKHigherIntensity,
        kProphPFilter1CutoffFrequencyModEG,                 kProphPFilter1CutoffFrequencyModEGInt,             kProphPFilter1CutoffFrequencyModLFO,               kProphPFilter1CutoffFrequencyModLFOInt,
        kProphPFilter1CutoffFrequencyModSource,             kProphPFilter1CutoffFrequencyModIntensity,         kProphPEG1VelocityControlLevel,                    kProphPEG2VelocityControlLevel,
        kProphPEG3VelocityControlLevel,                     kProphPEG4VelocityControlLevel,
        kProphPEG1VelocityControlAttackTime,                kProphPEG1VelocityControlDecayTime,                kProphPEG1VelocityControlSlopeTime,                kProphPEG1VelocityControlReleaseTime,
        kProphPEG2VelocityControlAttackTime,                kProphPEG2VelocityControlDecayTime,                kProphPEG2VelocityControlSlopeTime,                kProphPEG2VelocityControlReleaseTime,
        kProphPEG3VelocityControlAttackTime,                kProphPEG3VelocityControlDecayTime,                kProphPEG3VelocityControlSlopeTime,                kProphPEG3VelocityControlReleaseTime,
        kProphPEG4VelocityControlAttackTime,                kProphPEG4VelocityControlDecayTime,                kProphPEG4VelocityControlSlopeTime,                kProphPEG4VelocityControlReleaseTime,
        kProphPFilterRouting,                               kProphPFilter2FilterType,                          kProphPFilter2InputTrim,                           kProphPFilter2CutoffFrequency,
        kProphPFilter2Resonance,                            kProphPFilter2CutoffFrequencyKBDTRKLowKey,         kProphPFilter2CutoffFrequencyKBDTRKHighKey,        kProphPFilter2CutoffFrequencyKBDTRKLowerIntensity,
        kProphPFilter2CutoffFrequencyKBDTRKHigherIntensity, kProphPFilter2CutoffFrequencyModEG,                kProphPFilter2CutoffFrequencyModEGInt,             kProphPFilter2CutoffFrequencyModLFO,
        kProphPFilter2CutoffFrequencyModLFOInt,             kProphPFilter2CutoffFrequencyModSource,            kProphPFilter2CutoffFrequencyModIntensity,         kProphPOSC1MixerOutput2Level,
        kProphPOSC2MixerOutput2Level,                       kProphPSubOSCMixerOutput2Level,                    kProphPAmp1Amplitude,                              kProphPAmp1AmplitudeKBDTRKLowKey,
        kProphPAmp1AmplitudeKBDTRKHighKey,                  kProphPAmp1AmplitudeKBDTRKLowerIntensity,          kProphPAmp1AmplitudeKBDTRKHigherIntensity,         kProphPAmp1AmplitudeModEG,
        kProphPAmp1AmplitudeModEGIntensity,                 kProphPAmp1AmplitudeModSource,                     kProphPAmp1AmplitudeModIntensity,                  kProphPAmp2Amplitude,
        kProphPAmp2AmplitudeKBDTRKLowKey,                   kProphPAmp2AmplitudeKBDTRKHighKey,                 kProphPAmp2AmplitudeKBDTRKLowerIntensity,          kProphPAmp2AmplitudeKBDTRKHigherIntensity,
        kProphPAmp2AmplitudeModEG,                          kProphPAmp2AmplitudeModEGIntensity,                kProphPAmp2AmplitudeModSource,                     kProphPAmp2AmplitudeModIntensity,
        kProphPAmpEGVelocityControlLevel,                   kProphPAmpEGVelocityControlAttackTime,             kProphPAmpEGVelocityControlDecayTime,              kProphPAmpEGVelocityControlSlopeTime,
        kProphPAmpEGVelocityControlReleaseTime,
        kProphP2BandPEQHighFreq,                            kProphP2BandPEQHighQ,                              kProphP2BandPEQHighGain,                           kProphP2BandPEQLowFreq,
        kProphP2BandPEQLowQ,                                kProphP2BandPEQLowGain,                            kProphPOutputPanpot,                               kProphPOutputPanpotModSource,                       kProphPOutputPanpotModIntensity,
        kProphPWahResonance,                                kProphPWahLowFrequency,                            kProphPWahHighFrequency,                           kProphPWahSweepSource,
        kProphPWahSweepDirection,                           kProphPWahLevel,                                   kProphPWahEffectBalance,                           kProphPDelayReverbSelect,
        kProphPChorusFlangerDelayTime,                      kProphPChorusFlangerFeedback,                      kProphPChorusFlangerLFOSelect,                     kProphPChorusFlangerDepth,
        kProphPChorusFlangerEffectBalance,                  kProphPDelayTime,                                  kProphPDelayFeedback,                              kProphPDelayHighDump,
        kProphPDelayEffectBalance,
        kProphPEG1StartLevel,                               kProphPEG1AttackTime,                              kProphPEG1AttackLevel,                             kProphPEG1DecayTime,
        kProphPEG1BreakPoint,                               kProphPEG1SlopeTime,                               kProphPEG1SustainLevel,                            kProphPEG1ReleaseTime,
        kProphPEG1ReleaseLevel,                             kProphPEG2StartLevel,                              kProphPEG2AttackTime,                              kProphPEG2AttackLevel,
        kProphPEG2DecayTime,                                kProphPEG2BreakPoint,                              kProphPEG2SlopeTime,                               kProphPEG2SustainLevel,
        kProphPEG2ReleaseTime,                              kProphPEG2ReleaseLevel,                            kProphPEG3StartLevel,                              kProphPEG3AttackTime,
        kProphPEG3AttackLevel,                              kProphPEG3DecayTime,                               kProphPEG3BreakPoint,                              kProphPEG3SlopeTime,
        kProphPEG3SustainLevel,                             kProphPEG3ReleaseTime,                             kProphPEG3ReleaseLevel,                            kProphPEG4StartLevel,
        kProphPEG4AttackTime,                               kProphPEG4AttackLevel,                             kProphPEG4DecayTime,                               kProphPEG4BreakPoint,
        kProphPEG4SlopeTime,                                kProphPEG4SustainLevel,                            kProphPEG4ReleaseTime,                             kProphPEG4ReleaseLevel,
        kProphPLFO1WaveForm,                                kProphPLFO1KeySyncSW,                              kProphPLFO1Mode,                                   kProphPLFO1Frequency,
        kProphPLFO1Offset,                                  kProphPLFO1Delay,                                  kProphPLFO1FadeIn,                                 kProphPLFO2WaveForm,
        kProphPLFO2KeySyncSW,                               kProphPLFO2Mode,                                   kProphPLFO2Frequency,                              kProphPLFO2Offset,
        kProphPLFO2Delay,                                   kProphPLFO2FadeIn,                                 kProphPLFO3WaveForm,                               kProphPLFO3KeySyncSW,
        kProphPLFO3Mode,                                    kProphPLFO3Frequency,                              kProphPLFO3Offset,                                 kProphPLFO3Delay,
        kProphPLFO3FadeIn,                                  kProphPLFO4WaveForm,                               kProphPLFO4KeySyncSW,                              kProphPLFO4Mode,
        kProphPLFO4Frequency,                               kProphPLFO4Offset,                                 kProphPLFO4Delay,                                  kProphPLFO4FadeIn,
        kProphPOSC1PitchModLFO,                             kProphPOSC1PitchModLFOIntensity,                   kProphPOSC1PitchModLFOIntCCn1Control,              kProphPOSC1PitchModSrource,
        kProphPOSC1PitchModIntensity,                       kProphPOSC2PitchModLFO,                            kProphPOSC2PitchModLFOIntensity,                   kProphPOSC2PitchModLFOIntCCn1Control,
        kProphPOSC2PitchModSrource,                         kProphPOSC2PitchModIntensity,
    };

    (void)user;
    (void)values;

    for (size_t i = 0; i < sizeof(kPlayed) / sizeof(kPlayed[0]); i++) {
        if (paramId == kPlayed[i]) {
            return true;
        }
    }

    return paramId < kProphParamFirstProgram;
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "ProphAlike",
    .canvasWidth = PROPH_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .paramCount  = kProphParamCount,
    .envSeconds  = proph_env_view_seconds,
    .envLevel    = proph_env_view_level,
    .tick        = tick,
    .hooks       = {
        .drawBefore = draw_before, .press = press, .release = release, .key = key, .warning = warning, .shown = shown, .lit = lit,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void proph_draw_init(const tProphPage * pages, uint32_t pageCount, tProphUnitText units, tProphDialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = proph_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kProphParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gProphParams[i].stepCount);
    }
}
