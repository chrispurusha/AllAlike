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
#include "presetBanks.h"
#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"

#include "tiHardware.h"
#include "tiMenu.h"
#include "tiPatch.h"
#include "tiPrefs.h"

#define gValue                    synthlib_panel_ui_values() // the panel holds the host's values

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH                 alike_font_path()   // tools/windows/alikeWin.c: Arial from the Windows fonts folder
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
#define PATCH_BUTTON_H            (14.0)
#define PATCH_BUTTON_GAP          (6.0)
#define NAME_FIELD_SIZING         "WWWWWWWWWW"   // TI_SINGLE_NAME_LENGTH of the widest capital
#define MODEL_STEPS               (7)
#define FIRST_TABLE_MODEL         (2)
#define TABLE_STEP_GAP            (6.0)   // notes §16: between Prev and Next
#define TI_WAVETABLE_USER_STEP    (100)   // notes §16: the Wave entry that is the oscillator's user table

// notes §9: the patch bar
static const tTiPatchHost * gHost;
static void *               gUser;
static char                 gPatchPath[1024];
static int                  gPatchIndex;
static int                  gPreset;
static bool                 gPresetEdited;
static tRectangle           gPrevRect, gNextRect, gLoadRect, gNameRect;

// notes §1 (SynthLib buttonPress.h): lit while held, acts on the release
static tRectangle draw_held_button(const tRectangle * rect, const char * text, tRgb colour) {
    return draw_button(mainArea, *rect, text, synthlib_button_held(rect) ? synthlib_button_held_colour(colour) : colour);
}

// notes §9: the Singles of the file the sound came from, read again only when the file changes
static uint8_t              gSingles[TI_MAX_SINGLES][TI_SINGLE_LENGTH];
static int                  gSingleCount;
static char                 gSinglesPath[1024];

// notes §10: the sound's name, edited in place as Pulse2Alike's is
static struct {
    bool     active;
    char     buffer[TI_SINGLE_NAME_LENGTH + 1];
    uint32_t cursor;
}                           gNameEdit;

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

// ---- Singles - notes §9 -----------------------------------------------------------------------------------

static const char * browser_start(void);
static void banks_changed(int bank, int to);

void ti_draw_set_host(const tTiPatchHost * host) {
    gHost = host;
    ti_presets_set_hooks(browser_start, banks_changed);
}

void ti_draw_set_user(void * user) {
    gUser = user;
}

static void read_singles(const char * path) {
    if (strcmp(path, gSinglesPath) != 0) {
        snprintf(gSinglesPath, sizeof(gSinglesPath), "%s", path);
        gSingleCount = (path[0] != '\0') ? ti_patch_read_file(path, gSingles, TI_MAX_SINGLES) : 0;
    }
}

// notes §9: no reading here - it runs every frame, while the bank browser may be choosing from another file
void ti_draw_set_patch(const char * path, int index) {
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

static tBankBrowserItem gSingleItems[TI_MAX_SINGLES];
static char             gSingleNames[TI_MAX_SINGLES][TI_SINGLE_NAME_LENGTH + 8];

static void on_single_chosen(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_single((int)(((bank1Indexed - 1) * TI_BANK_SIZE) + (location1Indexed - 1)));
    }
}

// notes §9: a file of several Singles opens SynthLib's bank browser, in banks of 128
static void choose_single(void) {
    char name[TI_SINGLE_NAME_LENGTH + 1];

    for (int i = 0; i < gSingleCount; i++) {
        ti_patch_name(gSingles[i], name);
        snprintf(gSingleNames[i], sizeof(gSingleNames[0]), "%03d %s", (i % TI_BANK_SIZE) + 1, name);
        gSingleItems[i] = (tBankBrowserItem){
            gSingleNames[i], 0, (uint32_t)((i / TI_BANK_SIZE) + 1), (uint32_t)((i % TI_BANK_SIZE) + 1)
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
    return ti_patch_sounds_folder();
}

void ti_draw_open_patch(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_read(on_file_chosen);
}

bool ti_draw_has_patch_file(void) {
    read_singles(gPatchPath);
    return (strchr(gPatchPath, '/') != NULL) && (gSingleCount == 1);
}

static void save_to(const char * path) {
    char failed[1400];

    if ((gHost != NULL) && gHost->save(gUser, path)) {
        gSinglesPath[0] = '\0';   // its bytes changed
        ti_draw_set_patch(path, 0);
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

void ti_draw_save_patch(bool chooseFile) {
    static char message[1200];
    static char suggested[64];

    if (!chooseFile && ti_draw_has_patch_file()) {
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
        ti_draw_set_patch("", 0);
    }
}

void ti_draw_init_patch(void) {
    show_confirm("Init Patch", "Set every sound parameter to its default? No file is changed.", "Init", on_init_confirmed);
}

// ---- the presets - notes §11 ------------------------------------------------------------------------------

void ti_draw_set_preset(int number, bool edited) {
    gPreset       = number;
    gPresetEdited = edited;
}

int ti_draw_preset(void) {
    return gPreset;
}

static void load_preset(int number) {
    if ((gHost != NULL) && (gUser != NULL) && (number >= 1) && (number <= ti_presets_count())) {
        (void)ti_presets_refresh();
        gHost->load(gUser, ti_presets_single(number), "", 0, number);
        gPreset       = number;
        gPresetEdited = false;
        ti_draw_set_patch("", 0);
    }
}

static tBankBrowserItem  gSlotItems[TI_MAX_PRESETS];
static char              gSlotNames[TI_MAX_PRESETS][TI_SINGLE_NAME_LENGTH + 8];

// notes §15: a single's Category 1 (page B, byte 123), as the instrument names it
static const char *const kCategoryNames[] = {
    "Off",         "Lead",        "Bass",        "Pad",        "Decay", "Pluck",   "Acid", "Classic",
    "Arpeggiator", "Effects",     "Drums",       "Percussion", "Input", "Vocoder",
    "Favourite 1", "Favourite 2", "Favourite 3", "Organ",      "Piano", "String",
    "FM",          "Digital"
};
#define CATEGORY_COUNT    ((uint32_t)(sizeof(kCategoryNames) / sizeof(kCategoryNames[0])))
#define CATEGORY_AT       (9 + 128 + 123)   // the dump's header, page A, then page B's byte 123

static uint8_t slot_category(int n) {
    const uint8_t * single = ti_presets_single(n);
    uint8_t         c      = (single != NULL) ? single[CATEGORY_AT] : 0;

    return (c < CATEGORY_COUNT) ? c : 0;   // out of range is shown as Off
}

static void fill_slot_items(void);

// notes §11: Prev/Next step through the presets in the order the browser lists them under the Sort menu, and wrap;
// from no preset, Next is the first and Prev the last
static void step_patch(int direction) {
    static uint32_t order[TI_MAX_PRESETS];
    int             at   = -1;

    fill_slot_items();
    bank_browser_sorted_order(gSlotItems, (uint32_t)ti_presets_count(), kCategoryNames, CATEGORY_COUNT, bank_browser_sort_mode(), order);

    for (int i = 0; (i < ti_presets_count()) && (gPreset != 0); i++) {
        if ((int)order[i] == (gPreset - 1)) {
            at = i;
            break;
        }
    }

    int             next = (at < 0) ? ((direction > 0) ? 0 : (ti_presets_count() - 1)) : ((((at + direction) % ti_presets_count()) + ti_presets_count()) % ti_presets_count());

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
        ti_draw_set_patch("", 0);
        return;
    }
    snprintf(failed, sizeof(failed), "Could not write %s", ti_presets_path());
    show_alert("Store Preset", failed);
}

// notes §11: always confirmed, naming what the slot holds now
void ti_draw_store_preset(int number) {
    static char message[160];
    char        label[8];

    gStoreTo = (number > 0) ? number : gPreset;

    if ((gStoreTo < 1) || (gStoreTo > ti_presets_count())) {
        return;
    }
    (void)ti_presets_refresh();
    ti_preset_label(gStoreTo, label, sizeof(label));
    snprintf(message, sizeof(message), "Store \"%s\" to %s, replacing \"%s\"?", host_name(), label, ti_presets_name(gStoreTo));
    show_confirm("Store Preset", message, "Store", on_store_confirmed);
}

static void fill_slot_items(void) {
    (void)ti_presets_refresh();

    for (int n = 1; n <= ti_presets_count(); n++) {
        snprintf(gSlotNames[n - 1], sizeof(gSlotNames[0]), "%s", ti_presets_name(n));   // the browser shows the slot
        gSlotItems[n - 1] = (tBankBrowserItem){
            gSlotNames[n - 1], slot_category(n), (uint32_t)(((n - 1) / TI_BANK_SIZE) + 1), (uint32_t)(((n - 1) % TI_BANK_SIZE) + 1)
        };
    }
}

static int slot_number(uint32_t bank1Indexed, uint32_t location1Indexed) {
    return (int)(((bank1Indexed - 1) * TI_BANK_SIZE) + location1Indexed);
}

static void on_load_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

static void on_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        ti_draw_store_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

// "A001-W128, as banks A-W of 128."
static const char * browser_message(void) {
    static char message[80];
    char        first[12], last[12], letters[8];

    ti_preset_label(1, first, sizeof(first));
    ti_preset_label(ti_presets_count(), last, sizeof(last));
    preset_banks_letters(ti_presets_banks(), letters, sizeof(letters));
    snprintf(message, sizeof(message), "%s-%s, as banks A-%s of 128.", first, last, letters);
    return message;
}

// SynthLib's presetBanks moved or removed a bank (to 0), or stored a new set (-1): the preset this editor is on follows
static void banks_changed(int bank, int to) {
    if (bank > 0) {
        gPreset = preset_banks_follow(gPreset, TI_BANK_SIZE, bank, to);
    }
}

void ti_draw_load_preset_browser(void) {
    fill_slot_items();
    open_bank_browser_lettered("Load Preset", browser_message(), "Load", gSlotItems, (uint32_t)ti_presets_count(), kCategoryNames, CATEGORY_COUNT, 1, on_load_slot);
}

void ti_draw_store_preset_browser(void) {
    fill_slot_items();
    open_bank_browser_lettered("Store Preset", "The slot to store the sound as it is now into.", "Store...", gSlotItems, (uint32_t)ti_presets_count(), kCategoryNames, CATEGORY_COUNT, 1,
                               on_store_slot);
}

static void on_revert_confirmed(bool confirmed) {
    if (confirmed) {
        load_preset(gPreset);
    }
}

void ti_draw_revert_preset(void) {
    static char message[160];
    char        label[8];

    if (gPreset == 0) {
        return;
    }
    (void)ti_presets_refresh();
    ti_preset_label(gPreset, label, sizeof(label));
    snprintf(message, sizeof(message), "Discard the edits and go back to %s \"%s\"?", label, ti_presets_name(gPreset));
    show_confirm("Revert to Stored Preset", message, "Revert", on_revert_confirmed);
}

// ---- import and export - notes §12 ------------------------------------------------------------------------

static uint8_t gImport[TI_MAX_PRESETS][TI_SINGLE_LENGTH];
static int     gImportCount = TI_PRESETS;   // how many of gImport a confirm stores: Import fills the instrument's own banks

static void on_import_confirmed(bool confirmed) {
    char failed[1200];

    if (confirmed && !ti_presets_store_all((const uint8_t(*)[TI_SINGLE_LENGTH]) gImport, gImportCount)) {
        snprintf(failed, sizeof(failed), "Could not write %s", ti_presets_path());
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
    snprintf(message, sizeof(message), "Replace all 2944 presets with the %d Single%s in %s, from A001? Slots it has no Single for "
             "become Init.", count, (count == 1) ? "" : "s", from);
    show_confirm("Import Presets", message, "Replace", on_import_confirmed);
}

static void on_import_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        gImportCount = TI_PRESETS;
        confirm_import(ti_presets_read_file(path, gImport), path);
    }
}

static void on_import_folder_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        gImportCount = TI_PRESETS;
        confirm_import(ti_presets_read_folder(path, gImport), path);
    }
}

static void on_export_chosen(const char * path) {
    char message[1200];

    if ((path != NULL) && (path[0] != '\0') && !ti_presets_write_file(path)) {
        snprintf(message, sizeof(message), "Could not write %s", path);
        show_alert("Export Presets", message);
    }
}

// ---- the instrument's banks - notes §14 -------------------------------------------------------------------

static int  gReadFirst, gReadLast;   // what the read now running is for
static int  gWriteBank;              // the bank a write is going to, 0 none
static bool gTransferring;

static void on_read_confirmed(bool confirmed) {
    char failed[1200];

    if (confirmed && !ti_presets_store_all((const uint8_t(*)[TI_SINGLE_LENGTH]) gImport, gImportCount)) {
        snprintf(failed, sizeof(failed), "Could not write %s", ti_presets_path());
        show_alert("Read from Virus TI", failed);
    }
}

// the presets as they are, with the banks that came back in their places
static void read_finished(void) {
    static char message[600];

    (void)ti_presets_refresh();
    gImportCount = ti_presets_count();   // the banks added after the instrument's stay

    for (int n = 1; n <= ti_presets_count(); n++) {
        const uint8_t * s = ti_presets_single(n);

        if (s != NULL) {
            memcpy(gImport[n - 1], s, TI_SINGLE_LENGTH);
        } else {
            ti_patch_init_single(gImport[n - 1]);
        }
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
             (gReadLast < ti_presets_banks()) ? " The other banks stay as they are." : "");
    show_confirm("Read from Virus TI", message, "Replace", on_read_confirmed);
}

static void transfer_refused(tTiHardwareResult r, const char * title) {
    show_alert(title, (r == eTiHardwareBusy) ? "Another TiAlike is using the Virus TI, or Link is on in this one. Turn Link off and try again."
               : "No Virus TI found. Connect it over USB and check that \"Virus TI USB Plugin\" is in Audio MIDI Setup.");
}

void ti_draw_read_hardware(bool all) {
    tTiHardwareResult r;

    if (gTransferring) {
        return;
    }
    gReadFirst    = 1;
    gReadLast     = all ? 23 : TI_HW_RAM_BANKS;
    gWriteBank    = 0;
    r             = ti_hardware_read_start(gReadFirst, gReadLast);

    if (r != eTiHardwareSent) {
        transfer_refused(r, "Read from Virus TI");
        return;
    }
    gTransferring = true;
}

static void on_write_confirmed(bool confirmed) {
    static uint8_t    bank[TI_BANK_SIZE][TI_SINGLE_LENGTH];
    tTiHardwareResult r;

    if (!confirmed) {
        return;
    }
    (void)ti_presets_refresh();

    for (int p = 0; p < TI_BANK_SIZE; p++) {
        const uint8_t * s = ti_presets_single(((gWriteBank - 1) * TI_BANK_SIZE) + p + 1);

        if (s != NULL) {
            memcpy(bank[p], s, TI_SINGLE_LENGTH);
        } else {
            ti_patch_init_single(bank[p]);
        }
    }

    r             = ti_hardware_write_start(gWriteBank, (const uint8_t(*)[TI_SINGLE_LENGTH]) bank);

    if (r != eTiHardwareSent) {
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

void ti_draw_import_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_import_folder_chosen, "Import Presets from Folder");
    } else {
        open_file_browser_read(on_import_file_chosen);
    }
}

void ti_draw_export_presets(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_write(on_export_chosen, "TiAlike Presets.syx");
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
        char   before[TI_SINGLE_NAME_LENGTH + 1];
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

    if ((glfwKey != GLFW_KEY_UNKNOWN) || (codepoint < 0x20u) || (codepoint > 0x7Eu) || (len >= TI_SINGLE_NAME_LENGTH)) {
        return glfwKey != GLFW_KEY_UNKNOWN;   // an editing key with no meaning here is still the field's
    }
    memmove(&gNameEdit.buffer[gNameEdit.cursor + 1], &gNameEdit.buffer[gNameEdit.cursor], len - gNameEdit.cursor + 1);
    gNameEdit.buffer[gNameEdit.cursor++] = (char)codepoint;
    return true;
}

// notes §16: user wavetables - a file browser to choose one, then Prev/Next through its folder
static int gTableOsc;

static void on_table_chosen(const char * path) {
    char failed[1200];

    if ((path == NULL) || (path[0] == '\0') || (gHost == NULL) || (gUser == NULL)) {
        return;
    }

    if (!gHost->loadTable(gUser, gTableOsc, path)) {
        snprintf(failed, sizeof(failed), "Could not read a wavetable from %s", path);
        show_alert("Load Wavetable", failed);
    }
}

static const char * table_start(void) {
    static char  folder[1024];
    const char * path  = ((gHost != NULL) && (gUser != NULL)) ? gHost->tablePath(gUser, gTableOsc) : "";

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
    const char *    path  = ((gHost != NULL) && (gUser != NULL)) ? gHost->tablePath(gUser, osc) : "";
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

        if (gHost->loadTable(gUser, osc, next)) {
            break;
        }
    }

    for (int i = 0; i < count; i++) {
        free(names[i]);
    }
}

static void draw_patch_bar(void) {
    char         label[160];
    const char * base = strrchr(gPatchPath, '/');
    double       x;

    gPrevRect = (tRectangle){{
                                 PATCH_BAR_X, TITLE_Y + 2.0
                             }, {
                                 52.0, PATCH_BUTTON_H
                             }
    };
    gNextRect = (tRectangle){{
                                 PATCH_BAR_X + 58.0, TITLE_Y + 2.0
                             }, {
                                 52.0, PATCH_BUTTON_H
                             }
    };
    gLoadRect = (tRectangle){{
                                 PATCH_BAR_X + 116.0, TITLE_Y + 2.0
                             }, {
                                 56.0, PATCH_BUTTON_H
                             }
    };
    draw_held_button(&gPrevRect, "< Prev", (tRgb)RGB_GREY_7);
    draw_held_button(&gNextRect, "Next >", (tRgb)RGB_GREY_7);
    draw_held_button(&gLoadRect, "Load...", (tRgb)RGB_GREY_7);
    draw_name_field(gLoadRect.coord.x + draw_button_bounds(gLoadRect).size.w + 2.0 * PATCH_BUTTON_GAP);

    if (gPreset > 0) {
        ti_preset_label(gPreset, label, sizeof(label));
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

    while ((label[0] != '\0') && (x + get_text_width(label, 11.0, eNoCache) + get_text_width(place, 11.0, eNoCache) > TI_CANVAS_W - MARGIN_X)) {
        label[strlen(label) - 1] = '\0';
    }
    strcat(label, place);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, label);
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
        synthlib_button_press(&gTableStepKey[osc][(at.y < gTableStepRect[osc][1].coord.y) ? 0 : 1]);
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
        ti_draw_load_preset_browser();
    }

    for (int osc = 0; osc < 2; osc++) {   // notes §16: a table's Prev or Next steps if the release lands on it
        for (int which = 0; which < 2; which++) {
            if (synthlib_button_clicked(held, &gTableStepKey[osc][which], draw_button_bounds(gTableStepRect[osc][which]), at)) {
                ti_draw_step_table(osc, (which == 0) ? -1 : 1);
            }
        }
    }

    return (held == &gPrevRect) || (held == &gNextRect) || (held == &gLoadRect) || ((held >= (const void *)gTableStepKey) && (held < (const void *)(gTableStepKey + 2)));
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;
    return gNameEdit.active && name_edit_key(glfwKey, codepoint);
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
    .paramCount  = kTiParamCount,
    .fitChoices  = true,   // notes §21
    .envSeconds  = ti_env_view_seconds,
    .envLevel    = ti_env_view_level,
    .tick        = tick,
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
