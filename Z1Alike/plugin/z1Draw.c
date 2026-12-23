/*
 * Z1Alike - the editor panel.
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
// Notes: Docs/code-notes/z1Draw.md - "// notes §k" refers there. Pulse2Alike's panel, without its presets,
// hardware link and arpeggiator steps (notes §1).

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "z1Draw.h"
#include "z1FrontPanel.h"
#include "synthlibPanelUi.h"
#include "synthlibNameField.h"
#include "z1Hardware.h"
#include "z1Params.h"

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

#include "z1Menu.h"
#include "z1Patch.h"
#include "z1Prefs.h"

#define gValue                    synthlib_panel_ui_values() // the panel holds the host's values

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH            alike_font_path()        // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#elif defined (__linux__)
#define FONT_PATH            alike_font_path()        // tools/linux/alikeLinux.c: Arial, or Liberation Sans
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
#define NAME_FIELD_SIZING    "WWWWWWWWWW"        // Z1_SINGLE_NAME_LENGTH of the widest capital
#define PRESET_COUNT_TEXT    "1536"

// notes §9: the patch bar
static const tZ1PatchHost * gHost;
static void *               gUser;
static char                 gPatchPath[1024];
static int                  gPatchIndex;
static int                  gPreset;
static bool                 gPresetEdited;
static tRectangle           gPrevRect, gNextRect, gLoadRect;

// notes §1 (SynthLib buttonPress.h): lit while held, acts on the release
static tRectangle draw_held_button(const tRectangle * rect, const char * text, tRgb colour) {
    return draw_button(mainArea, *rect, text, synthlib_button_held(rect) ? synthlib_button_held_colour(colour) : colour);
}
static bool                 gLinkBusy;

// notes §9: the Singles of the file the sound came from, read again only when the file changes
static uint8_t              gSingles[Z1_MAX_SINGLES][Z1_SINGLE_LENGTH];
static int                  gSingleCount;
static char                 gSinglesPath[1024];

// notes §10: the sound's name, edited in place as Pulse2Alike's is
static tSynthLibNameField   gName;

static bool                 gClip;

// notes §18: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;
static tSynthLibMeter       gMeterVoices, gMeterLeft, gMeterRight;

void z1_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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
    double          x          = Z1_CANVAS_W - MARGIN_X - LEVELS_W;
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

void z1_draw_set_clip(bool on) {
    gClip = on;
}

void z1_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

// ---- Singles - notes §9 -----------------------------------------------------------------------------------

static const char * browser_start(void);
static void banks_changed(int bank, int to);

void z1_draw_set_host(const tZ1PatchHost * host) {
    gHost = host;
    z1_presets_set_hooks(browser_start, banks_changed);
}

void z1_draw_set_user(void * user) {
    gUser = user;
}

static void read_singles(const char * path) {
    if (strcmp(path, gSinglesPath) != 0) {
        snprintf(gSinglesPath, sizeof(gSinglesPath), "%s", path);
        gSingleCount = (path[0] != '\0') ? z1_patch_read_file(path, gSingles, Z1_MAX_SINGLES) : 0;
    }
}

// notes §9: no reading here - it runs every frame, while the bank browser may be choosing from another file
void z1_draw_set_patch(const char * path, int index) {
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

static tBankBrowserItem gSingleItems[Z1_MAX_SINGLES];
static char             gSingleNames[Z1_MAX_SINGLES][Z1_SINGLE_NAME_LENGTH + 8];

static void on_single_chosen(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_single((int)(((bank1Indexed - 1) * Z1_BANK_SIZE) + (location1Indexed - 1)));
    }
}

// notes §9: a file of several Singles opens SynthLib's bank browser, in banks of 128
static void choose_single(void) {
    char name[Z1_SINGLE_NAME_LENGTH + 1];

    for (int i = 0; i < gSingleCount; i++) {
        z1_patch_name(gSingles[i], name);
        snprintf(gSingleNames[i], sizeof(gSingleNames[0]), "%03d %s", (i % Z1_BANK_SIZE) + 1, name);
        gSingleItems[i] = (tBankBrowserItem){
            gSingleNames[i], 0, (uint32_t)((i / Z1_BANK_SIZE) + 1), (uint32_t)((i % Z1_BANK_SIZE) + 1)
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
    return z1_patch_sounds_folder();
}

void z1_draw_open_patch(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_read(on_file_chosen);
}

bool z1_draw_has_patch_file(void) {
    read_singles(gPatchPath);
    return (strchr(gPatchPath, '/') != NULL) && (gSingleCount == 1);
}

static void save_to(const char * path) {
    char failed[1400];

    if ((gHost != NULL) && gHost->save(gUser, path)) {
        gSinglesPath[0] = '\0';   // its bytes changed
        z1_draw_set_patch(path, 0);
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

void z1_draw_save_patch(bool chooseFile) {
    static char message[1200];
    static char suggested[64];

    if (!chooseFile && z1_draw_has_patch_file()) {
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
        z1_draw_set_patch("", 0);
    }
}

void z1_draw_init_patch(void) {
    show_confirm("Init Patch", "Set every sound parameter to its default? No file is changed.", "Init", on_init_confirmed);
}

// ---- the presets - notes §11 ------------------------------------------------------------------------------

void z1_draw_set_preset(int number, bool edited) {
    gPreset       = number;
    gPresetEdited = edited;
}

int z1_draw_preset(void) {
    return gPreset;
}

static void load_preset(int number) {
    if ((gHost != NULL) && (gUser != NULL) && (number >= 1) && (number <= z1_presets_count())) {
        (void)z1_presets_refresh();
        gHost->load(gUser, z1_presets_single(number), "", 0, number);
        gPreset       = number;
        gPresetEdited = false;
        z1_draw_set_patch("", 0);
    }
}

static tBankBrowserItem gSlotItems[Z1_MAX_PRESETS];
static void fill_slot_items(void);

// notes §11: Prev/Next step through the presets in the order the browser lists them under the Sort menu, and wrap;
// from no preset, Next is the first and Prev the last
static void step_patch(int direction) {
    static uint32_t order[Z1_MAX_PRESETS];
    int             at   = -1;

    fill_slot_items();
    bank_browser_sorted_order(gSlotItems, (uint32_t)z1_presets_count(), NULL, 0, bank_browser_sort_mode(), order);

    for (int i = 0; (i < z1_presets_count()) && (gPreset != 0); i++) {
        if ((int)order[i] == (gPreset - 1)) {
            at = i;
            break;
        }
    }

    int             next = (at < 0) ? ((direction > 0) ? 0 : (z1_presets_count() - 1)) : ((((at + direction) % z1_presets_count()) + z1_presets_count()) % z1_presets_count());

    load_preset((int)order[next] + 1);
}

void z1_draw_step_preset(int way) {
    step_patch(way);
}

void z1_draw_load_number(int number) {
    if (number != gPreset) {
        load_preset(number);
    }
}

void z1_draw_rest(char * label, char * name, size_t len) {
    label[0] = '\0';

    if (gPreset > 0) {
        z1_preset_label(gPreset, label, 8);
        strcat(label, gPresetEdited ? "*" : "");
    }
    snprintf(name, len, "%s", host_name());
}

void z1_draw_play_key(void * user, int note, double velocity) {
    if (gHost != NULL) {
        gHost->playKey(user, note, velocity);
    }
}

double z1_draw_tempo(void) {
    return ((gHost != NULL) && (gUser != NULL)) ? gHost->tempo(gUser) : 120.0;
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
        z1_draw_set_patch("", 0);
        return;
    }
    snprintf(failed, sizeof(failed), "Could not write %s", z1_presets_path());
    show_alert("Store Preset", failed);
}

// notes §11: always confirmed, naming what the slot holds now
void z1_draw_store_preset(int number) {
    static char message[160];
    char        label[8];

    gStoreTo = (number > 0) ? number : gPreset;

    if ((gStoreTo < 1) || (gStoreTo > z1_presets_count())) {
        return;
    }
    (void)z1_presets_refresh();
    z1_preset_label(gStoreTo, label, sizeof(label));
    snprintf(message, sizeof(message), "Store \"%s\" to %s, replacing \"%s\"?", host_name(), label, z1_presets_name(gStoreTo));
    show_confirm("Store Preset", message, "Store", on_store_confirmed);
}

static char gSlotNames[Z1_MAX_PRESETS][Z1_SINGLE_NAME_LENGTH + 8];

static void fill_slot_items(void) {
    (void)z1_presets_refresh();

    for (int n = 1; n <= z1_presets_count(); n++) {
        snprintf(gSlotNames[n - 1], sizeof(gSlotNames[0]), "%s", z1_presets_name(n));   // the browser shows the slot
        gSlotItems[n - 1] = (tBankBrowserItem){
            gSlotNames[n - 1], 0, (uint32_t)(((n - 1) / Z1_BANK_SIZE) + 1), (uint32_t)(((n - 1) % Z1_BANK_SIZE) + 1)
        };
    }
}

static int slot_number(uint32_t bank1Indexed, uint32_t location1Indexed) {
    return (int)(((bank1Indexed - 1) * Z1_BANK_SIZE) + location1Indexed);
}

static void on_load_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

static void on_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        z1_draw_store_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

// "A001-W128, as banks A-W of 128."
static const char * browser_message(void) {
    static char message[80];
    char        first[12], last[12], letters[8];

    z1_preset_label(1, first, sizeof(first));
    z1_preset_label(z1_presets_count(), last, sizeof(last));
    preset_banks_letters(z1_presets_banks(), letters, sizeof(letters));
    snprintf(message, sizeof(message), "%s-%s, as banks A-%s of 128.", first, last, letters);
    return message;
}

// SynthLib's presetBanks moved or removed a bank (to 0), or stored a new set (-1): the preset this editor is on follows
static void banks_changed(int bank, int to) {
    if (bank > 0) {
        gPreset = preset_banks_follow(gPreset, Z1_BANK_SIZE, bank, to);
    }
}

void z1_draw_load_preset_browser(void) {
    fill_slot_items();
    open_bank_browser_lettered("Load Preset", browser_message(), "Load", gSlotItems, (uint32_t)z1_presets_count(), NULL, 0, 0, on_load_slot);
}

void z1_draw_store_preset_browser(void) {
    fill_slot_items();
    open_bank_browser_lettered("Store Preset", "The slot to store the sound as it is now into.", "Store...", gSlotItems, (uint32_t)z1_presets_count(), NULL, 0, 0,
                               on_store_slot);
}

static void on_revert_confirmed(bool confirmed) {
    if (confirmed) {
        load_preset(gPreset);
    }
}

// The front panel's COMPARE: the preset it came from, then the edits back
void z1_draw_compare(void) {
    static char name[64];

    if (synthlib_panel_ui_compare_back(gUser)) {
        gHost->rename(gUser, name);
    } else if (gPreset != 0) {
        snprintf(name, sizeof(name), "%s", gHost->name(gUser));
        synthlib_panel_ui_compare_keep(gUser);
        load_preset(gPreset);
    }
}

void z1_draw_revert_preset(void) {
    static char message[160];
    char        label[8];

    if (gPreset == 0) {
        return;
    }
    (void)z1_presets_refresh();
    z1_preset_label(gPreset, label, sizeof(label));
    snprintf(message, sizeof(message), "Discard the edits and go back to %s \"%s\"?", label, z1_presets_name(gPreset));
    show_confirm("Revert to Stored Preset", message, "Revert", on_revert_confirmed);
}

// ---- import and export - notes §12 ------------------------------------------------------------------------

static uint8_t gImport[Z1_MAX_PRESETS][Z1_SINGLE_LENGTH];
static int     gImportCount = Z1_PRESETS;   // how many of gImport a confirm stores: Import fills the instrument's own banks

// a read from the instrument replaces its own banks; any added after them stay
static void keep_added_banks(void) {
    (void)z1_presets_refresh();

    for (int n = Z1_PRESETS + 1; n <= z1_presets_count(); n++) {
        memcpy(gImport[n - 1], z1_presets_single(n), Z1_SINGLE_LENGTH);
    }

    gImportCount = (z1_presets_count() > Z1_PRESETS) ? z1_presets_count() : Z1_PRESETS;
}

static void on_import_confirmed(bool confirmed) {
    char failed[1200];

    if (confirmed && !z1_presets_store_all((const uint8_t(*)[Z1_SINGLE_LENGTH]) gImport, gImportCount)) {
        snprintf(failed, sizeof(failed), "Could not write %s", z1_presets_path());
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

#define READ_EXPECTED    (256)    // what the instrument holds

static void draw_read_progress(void);

static void draw_read_progress(void) {
    if (gReadStatus[0] == '\0') {
        return;
    }
    tRectangle box  = {{(Z1_CANVAS_W - 360.0) / 2.0, (Z1_CANVAS_H - 90.0) / 2.0}, {360.0, 90.0}};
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

void z1_draw_read_hardware(void) {
    if (gReading) {
        return;
    }

    if (z1_hw_port()[0] == '\0') {
        show_alert("Read from Hardware", "Choose the instrument's output in the MIDI menu first.");
        return;
    }
    tZ1HardwareResult r = z1_hardware_read_start(z1_hw_port(), (uint8_t)lround(gValue[kZ1ParamHwDevice] * 15.0));

    if (r != eZ1HardwareSent) {
        z1_hardware_read_stop();
        show_alert("Read from Hardware", "Could not reach the instrument on that MIDI port.");
        return;
    }
    gReading   = true;
    gReadCount = 0;
    snprintf(gReadStatus, sizeof(gReadStatus), "Asking the instrument...");
}

void z1_draw_read_tick(void) {
    if (!gReading) {
        return;
    }
    tZ1ReadState state = z1_hardware_read_state();

    if ((state == eZ1ReadWaiting) || (state == eZ1ReadReceiving)) {
        if (state == eZ1ReadReceiving) {
            gReadCount = z1_hardware_read_programs();
            snprintf(gReadStatus, sizeof(gReadStatus), "%d of %d programs", gReadCount, READ_EXPECTED);
        }
        return;
    }
    gReading       = false;
    gReadStatus[0] = '\0';

    if (state == eZ1ReadTimedOut) {
        z1_hardware_read_stop();
        show_alert("Read from Hardware", "Nothing came back. Check the MIDI port, the Channel (the Z1's global MIDI channel), and that MIDI runs both ways.");
        return;
    }
    char         path[1100];

    snprintf(path, sizeof(path), "%s", z1_presets_path());
    snprintf(strrchr(path, '/') + 1, 40, "From Hardware.syx");
    bool         saved = z1_hardware_read_save(path);

    z1_hardware_read_stop();

    if (!saved) {
        show_alert("Read from Hardware", "Could not write what came back.");
        return;
    }
    int          found = z1_presets_read_file(path, gImport);

    keep_added_banks();
    confirm_import(found, "the instrument");
}

static void on_import_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        gImportCount = Z1_PRESETS;
        confirm_import(z1_presets_read_file(path, gImport), path);
    }
}

static void on_import_folder_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        gImportCount = Z1_PRESETS;
        confirm_import(z1_presets_read_folder(path, gImport), path);
    }
}

static void on_export_chosen(const char * path) {
    char message[1200];

    if ((path != NULL) && (path[0] != '\0') && !z1_presets_write_file(path)) {
        snprintf(message, sizeof(message), "Could not write %s", path);
        show_alert("Export Presets", message);
    }
}

void z1_draw_import_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_import_folder_chosen, "Import Presets from Folder");
    } else {
        open_file_browser_read(on_import_file_chosen);
    }
}

void z1_draw_export_presets(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_write(on_export_chosen, "Z1Alike Presets.syx");
}

// ---- the name field - notes §10 ---------------------------------------------------------------------------

static const char * current_name(void) {
    return host_name();
}

static void on_rename(void * context, const char * name) {
    (void)context;

    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->rename(gUser, name);
    }
}

static void draw_name_field(double x) {
    gName.maxLength = Z1_SINGLE_NAME_LENGTH;
    gName.capitals  = false;
    gName.commit    = on_rename;
    synthlib_name_field_draw(&gName, mainArea, x, TITLE_Y + 2.0, PATCH_BUTTON_H, NAME_FIELD_SIZING, current_name());
}

// The File menu's Rename: the same edit as a press on the name
void z1_draw_rename(void) {
    synthlib_name_field_begin(&gName, current_name());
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
        z1_preset_label(gPreset, label, sizeof(label));
        strcat(label, gPresetEdited ? "*" : "");
        set_rgb_colour(gPresetEdited ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{gName.rect.coord.x + gName.rect.size.w + 8.0, TITLE_Y + 4.0}, {0.0, 11.0}}, label);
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
    x = gName.rect.coord.x + gName.rect.size.w + 8.0;

    while ((label[0] != '\0') && (x + get_text_width(label, 11.0, eNoCache) + get_text_width(place, 11.0, eNoCache) > Z1_CANVAS_W - MARGIN_X)) {
        label[strlen(label) - 1] = '\0';
    }
    strcat(label, place);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, label);
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is Z1Alike's own part

void z1_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

// ---- the X-Y pad, on the CONTROL page - z1Params notes §27 ------------------------------------------------

#define PAD_X       (22.0)   // on a card under the controller sections
#define PAD_Y       (431.0)
#define PAD_W       (816.0)
#define PAD_SIZE    (164.0)
#define PAD_DOT     (6.0)

static const tRectangle kPad     = {{PAD_X, PAD_Y}, {PAD_W, PAD_SIZE}};
static bool             gPadHeld = false;

static bool on_pad_page(void);

static double pad_fraction(double at, double from, double size) {
    return fmin(1.0, fmax(0.0, (at - from) / size));
}

static void draw_pad(void) {
    double x = gValue[kZ1ParamPadX], y = gValue[kZ1ParamPadY];
    tCoord mid = {PAD_X + (PAD_W / 2.0), PAD_Y + (PAD_SIZE / 2.0)};
    tCoord dot = {PAD_X + (x * PAD_W), PAD_Y + ((1.0 - y) * PAD_SIZE)};

    synthlib_panel_ui_draw_card((tRectangle){{MARGIN_X, PAD_Y - 23.0}, {Z1_CANVAS_W - (2.0 * MARGIN_X), PAD_SIZE + 29.0}}, "PAD", (tRgb)RGB_SECTION_CONTROL);
    set_rgb_colour((tRgb){0.12, 0.13, 0.15});
    render_rectangle(mainArea, kPad);
    set_rgb_colour((tRgb)RGB_GREY_3);
    render_line(mainArea, (tCoord){mid.x, PAD_Y}, (tCoord){mid.x, PAD_Y + PAD_SIZE}, 1.0);
    render_line(mainArea, (tCoord){PAD_X, mid.y}, (tCoord){PAD_X + PAD_W, mid.y}, 1.0);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_line(mainArea, (tCoord){dot.x, PAD_Y}, (tCoord){dot.x, PAD_Y + PAD_SIZE}, 1.0);
    render_line(mainArea, (tCoord){PAD_X, dot.y}, (tCoord){PAD_X + PAD_W, dot.y}, 1.0);
    set_rgb_colour(gPadHeld ? (tRgb)RGB_WHITE : (tRgb){0.45, 0.65, 0.75});
    render_circle_part(mainArea, dot, PAD_DOT, 16, 0, 16);
}

bool z1_draw_pad_press(void * user, double x, double y) {
    if (!on_pad_page() || !within_rectangle((tCoord){x, y}, kPad)) {
        return false;
    }
    gPadHeld = true;
    z1_draw_pad_drag(user, x, y);
    return true;
}

bool z1_draw_pad_held(void) {
    return gPadHeld;
}

void z1_draw_pad_drag(void * user, double x, double y) {
    if (gPadHeld) {
        synthlib_panel_ui_edit(user, kZ1ParamPadX, pad_fraction(x, PAD_X, PAD_W));
        synthlib_panel_ui_edit(user, kZ1ParamPadY, 1.0 - pad_fraction(y, PAD_Y, PAD_SIZE));
    }
}

// z1Params notes §27: back to the centre on release, unless the program's Pad Hold is on
void z1_draw_pad_release(void * user) {
    gPadHeld = false;

    if ((gValue[kZ1ParamPadHold] < 0.5) && !z1_function_on(gValue, eZ1FnPadHold)) {   // z1Params notes §35: the Foot SW's Pad Hold too
        synthlib_panel_ui_edit(user, kZ1ParamPadX, 0.5);
        synthlib_panel_ui_edit(user, kZ1ParamPadY, 0.5);
    }
}

void z1_draw_pad_move(void * user, double x, double y, bool letGo) {
    synthlib_panel_ui_edit(user, kZ1ParamPadX, x);
    synthlib_panel_ui_edit(user, kZ1ParamPadY, y);

    if (letGo) {
        z1_draw_pad_release(user);
    }
}

static void draw_after(void * user) {
    (void)user;

    if (on_pad_page()) {
        draw_pad();
    }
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

    if (synthlib_name_field_press(&gName, at, current_name())) {
        return true;
    }
    const tRectangle * buttons[] = {&gPrevRect, &gNextRect, &gLoadRect};

    for (int i = 0; i < 3; i++) {
        if (within_rectangle(at, draw_button_bounds(*buttons[i]))) {
            if (i < 2) {   // Prev and Next repeat while held (SynthLib buttonPress.h notes §4)
                synthlib_button_press_repeating(buttons[i]);
            } else {
                synthlib_button_press(buttons[i]);
            }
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
        z1_draw_load_preset_browser();
    }
    return (held == &gPrevRect) || (held == &gNextRect) || (held == &gLoadRect);
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;
    return synthlib_name_field_key(&gName, glfwKey, codepoint);
}

// notes §16: Link on but not working - amber, saying why
static const char * warning(void * user, uint32_t paramId) {
    (void)user;

    if (paramId != kZ1ParamHwLink) {
        return NULL;
    }

    if (z1_hw_port()[0] == '\0') {
        return "NO PORT";
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    draw_read_progress();
    SYNTHLIB_UPDATE_TICK("Z1Alike", "chrispurusha/AllAlike");
}

// z1Params notes §20, §24: an oscillator model's sections only while their slot plays that model
static bool shown(void * user, const tSynthLibSection * section, const double * values) {
    (void)user;

    for (uint32_t i = 0; i < gZ1ModelSectionCount; i++) {
        if (gZ1ModelSections[i].section == section) {
            return z1_slot_model(values, gZ1ModelSections[i].slot) == gZ1ModelSections[i].model;
        }
    }

    return true;
}

// z1Params notes §19: a Prophecy parameter the engine does not play yet is drawn dimmed; it still edits, loads and saves
static bool lit(void * user, uint32_t paramId, const double * values) {
    static const uint32_t kPlayed[] = {   // the controls the engine plays; the rest are drawn dim
        kZ1POsc1ReedOSCInstrumentType,                   kZ1POsc1ReedOSCPressureEG,                      kZ1POsc1ReedOSCPressureEGIntensity,             kZ1POsc1ReedOSCPressureEGIntModSource,           kZ1POsc1ReedOSCPressureEGIntModIntensity, kZ1POsc1ReedOSCPressureLFO, kZ1POsc1ReedOSCPressureLFOIntensity, kZ1POsc1ReedOSCPressureModSource, kZ1POsc1ReedOSCPressureModIntensity, kZ1POsc1ReedOSCReedModSource, kZ1POsc1ReedOSCReedModIntensity, kZ1POsc1ReedOSCNoiseLevel,
        kZ1ParamOsc1Type,                                kZ1ParamOsc2Type,                               kZ1POsc1CombFilterOSCNoiseLevel,                kZ1POsc1CombFilterOSCInputWaveForm,              kZ1POsc1CombFilterOSCInputWaveLevel,
        kZ1POsc1CombFilterOSCInputGain,                  kZ1POsc1CombFilterOSCCombFilterFeedback,        kZ1POsc1CombFilterOSCLoopLPFFrequency,
        kZ1POsc1CombFilterOSCFeedbackModEG,              kZ1POsc1CombFilterOSCFeedbackModEGIntensity,    kZ1POsc1CombFilterOSCFeedbackModSource,
        kZ1POsc1CombFilterOSCFeedbackModIntensity,       kZ1POsc2CombFilterOSCNoiseLevel,                kZ1POsc2CombFilterOSCInputWaveForm,
        kZ1POsc2CombFilterOSCInputWaveLevel,             kZ1POsc2CombFilterOSCInputGain,                 kZ1POsc2CombFilterOSCCombFilterFeedback,
        kZ1POsc2CombFilterOSCLoopLPFFrequency,           kZ1POsc2CombFilterOSCFeedbackModEG,             kZ1POsc2CombFilterOSCFeedbackModEGIntensity,
        kZ1POsc2CombFilterOSCFeedbackModSource,          kZ1POsc2CombFilterOSCFeedbackModIntensity,      kZ1POsc1VPMOSCCarrierWave,
        kZ1POsc1VPMOSCCarrierLevel,                      kZ1POsc1VPMOSCCarrierLevelModEG,                kZ1POsc1VPMOSCCarrierLevelModEGIntensity,
        kZ1POsc1VPMOSCCarrierLevelModSource,             kZ1POsc1VPMOSCCarrierLevelModIntensity,         kZ1POsc1VPMOSCCarrierTableShape,
        kZ1POsc1VPMOSCCarrierTableShapeModLFO,           kZ1POsc1VPMOSCCarrierTableShapeModLFOIntensity,
        kZ1POsc1VPMOSCCarrierTableShapeModSource,        kZ1POsc1VPMOSCCarrierTableShapeModIntensity,    kZ1POsc1VPMOSCCarrierFeedbackGain,
        kZ1POsc1VPMOSCModulatorFrequencySemiTone,        kZ1POsc1VPMOSCModulatorFrequencyFineTune,
        kZ1POsc1VPMOSCModulatorPitchKeyboardTrack,       kZ1POsc1VPMOSCModulatorPitchModSource,          kZ1POsc1VPMOSCModulatorPitchModIntensity,
        kZ1POsc1VPMOSCModulatorWave,                     kZ1POsc1VPMOSCModulatorLevel,                   kZ1POsc1VPMOSCModulatorLevelModEG,
        kZ1POsc1VPMOSCModulatorLevelModEGInt,            kZ1POsc1VPMOSCModulatorLevelModSource,          kZ1POsc1VPMOSCModulatorLevelModIntensity,
        kZ1POsc2VPMOSCCarrierWave,                       kZ1POsc2VPMOSCCarrierLevel,                     kZ1POsc2VPMOSCCarrierLevelModEG,
        kZ1POsc2VPMOSCCarrierLevelModEGIntensity,        kZ1POsc2VPMOSCCarrierLevelModSource,            kZ1POsc2VPMOSCCarrierLevelModIntensity,
        kZ1POsc2VPMOSCCarrierTableShape,                 kZ1POsc2VPMOSCCarrierTableShapeModLFO,          kZ1POsc2VPMOSCCarrierTableShapeModLFOIntensity,
        kZ1POsc2VPMOSCCarrierTableShapeModSource,        kZ1POsc2VPMOSCCarrierTableShapeModIntensity,    kZ1POsc2VPMOSCCarrierFeedbackGain,
        kZ1POsc2VPMOSCModulatorFrequencySemiTone,        kZ1POsc2VPMOSCModulatorFrequencyFineTune,
        kZ1POsc2VPMOSCModulatorPitchKeyboardTrack,       kZ1POsc2VPMOSCModulatorPitchModSource,          kZ1POsc2VPMOSCModulatorPitchModIntensity,
        kZ1POsc2VPMOSCModulatorWave,                     kZ1POsc2VPMOSCModulatorLevel,                   kZ1POsc2VPMOSCModulatorLevelModEG,
        kZ1POsc2VPMOSCModulatorLevelModEGInt,            kZ1POsc2VPMOSCModulatorLevelModSource,          kZ1POsc2VPMOSCModulatorLevelModIntensity,
        kZ1POsc2ModOSCModulationType,                    kZ1POsc2ModOSCInputSelect,                      kZ1POsc2ModOSCRingCarrierSelect,                kZ1POsc2ModOSCCrossCarrierSelect,
        kZ1POsc2ModOSCCrossModulationDepth,              kZ1POsc2ModOSCCrossModDepthModEG,               kZ1POsc2ModOSCCrossModDepthModEGIntensity,
        kZ1POsc2ModOSCCrossModDepthModSource,            kZ1POsc2ModOSCCrossModDepthModIntensity,        kZ1POsc2ModOSCSyncSlaveWaveSelect,              kZ1POsc2ModOSCSyncModulatorShape,
        kZ1PSubOSCPitchSource,                           kZ1PSubOSCRelativeSemiTone,                     kZ1PSubOSCRelativeFineTune,                     kZ1PSubOSCWaveForm,
        kZ1POSC2MixerOutput1Level,                       kZ1PSubOSCMixerOutput1Level,
        kZ1PFilter1CutoffFrequencyKBDTRKLowKey,          kZ1PFilter1CutoffFrequencyKBDTRKHighKey,        kZ1PFilter1CutoffFrequencyKBDTRKLowerIntensity, kZ1PFilter1CutoffFrequencyKBDTRKHigherIntensity,
        kZ1PFilter1CutoffFrequencyModEG,                 kZ1PFilter1CutoffFrequencyModEGInt,             kZ1PFilter1CutoffFrequencyModLFO,               kZ1PFilter1CutoffFrequencyModLFOInt,
        kZ1PFilter1CutoffFrequencyModSource,             kZ1PFilter1CutoffFrequencyModIntensity,         kZ1PEG1VelocityControlLevel,                    kZ1PEG2VelocityControlLevel,
        kZ1PEG3VelocityControlLevel,                     kZ1PEG4VelocityControlLevel,
        kZ1PEG1VelocityControlAttackTime,                kZ1PEG1VelocityControlDecayTime,                kZ1PEG1VelocityControlSlopeTime,                kZ1PEG1VelocityControlReleaseTime,
        kZ1PEG2VelocityControlAttackTime,                kZ1PEG2VelocityControlDecayTime,                kZ1PEG2VelocityControlSlopeTime,                kZ1PEG2VelocityControlReleaseTime,
        kZ1PEG3VelocityControlAttackTime,                kZ1PEG3VelocityControlDecayTime,                kZ1PEG3VelocityControlSlopeTime,                kZ1PEG3VelocityControlReleaseTime,
        kZ1PEG4VelocityControlAttackTime,                kZ1PEG4VelocityControlDecayTime,                kZ1PEG4VelocityControlSlopeTime,                kZ1PEG4VelocityControlReleaseTime,
        kZ1PFilterRouting,                               kZ1PFilter2FilterType,                          kZ1PFilter2InputTrim,                           kZ1PFilter2CutoffFrequency,
        kZ1PFilter2Resonance,                            kZ1PFilter2CutoffFrequencyKBDTRKLowKey,         kZ1PFilter2CutoffFrequencyKBDTRKHighKey,        kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity,
        kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity, kZ1PFilter2CutoffFrequencyModEG,                kZ1PFilter2CutoffFrequencyModEGInt,             kZ1PFilter2CutoffFrequencyModLFO,
        kZ1PFilter2CutoffFrequencyModLFOInt,             kZ1PFilter2CutoffFrequencyModSource,            kZ1PFilter2CutoffFrequencyModIntensity,         kZ1POSC1MixerOutput2Level,
        kZ1POSC2MixerOutput2Level,                       kZ1PSubOSCMixerOutput2Level,                    kZ1PAmp1Amplitude,                              kZ1PAmp1AmplitudeKBDTRKLowKey,
        kZ1PAmp1AmplitudeKBDTRKHighKey,                  kZ1PAmp1AmplitudeKBDTRKLowerIntensity,          kZ1PAmp1AmplitudeKBDTRKHigherIntensity,         kZ1PAmp1AmplitudeModEG,
        kZ1PAmp1AmplitudeModEGIntensity,                 kZ1PAmp1AmplitudeModSource,                     kZ1PAmp1AmplitudeModIntensity,                  kZ1PAmp2Amplitude,
        kZ1PAmp2AmplitudeKBDTRKLowKey,                   kZ1PAmp2AmplitudeKBDTRKHighKey,                 kZ1PAmp2AmplitudeKBDTRKLowerIntensity,          kZ1PAmp2AmplitudeKBDTRKHigherIntensity,
        kZ1PAmp2AmplitudeModEG,                          kZ1PAmp2AmplitudeModEGIntensity,                kZ1PAmp2AmplitudeModSource,                     kZ1PAmp2AmplitudeModIntensity,
        kZ1PAmpEGVelocityControlLevel,                   kZ1PAmpEGVelocityControlAttackTime,             kZ1PAmpEGVelocityControlDecayTime,              kZ1PAmpEGVelocityControlSlopeTime,
        kZ1PAmpEGVelocityControlReleaseTime,
        kZ1POutputPanpot,                                kZ1POutputPanpotModSource,                      kZ1POutputPanpotModIntensity,
        kZ1PWahResonance,                                kZ1PWahLowFrequency,                            kZ1PWahHighFrequency,                           kZ1PWahSweepSource,
        kZ1PWahSweepDirection,                           kZ1PWahLevel,                                   kZ1PWahEffectBalance,                           kZ1PDelayReverbSelect,
        kZ1PChorusFlangerDelayTime,                      kZ1PChorusFlangerFeedback,                      kZ1PChorusFlangerLFOSelect,                     kZ1PChorusFlangerDepth,
        kZ1PChorusFlangerEffectBalance,                  kZ1PDelayTime,                                  kZ1PDelayFeedback,                              kZ1PDelayHighDump,
        kZ1PDelayEffectBalance,
        kZ1PEG1StartLevel,                               kZ1PEG1AttackTime,                              kZ1PEG1AttackLevel,                             kZ1PEG1DecayTime,
        kZ1PEG1BreakPoint,                               kZ1PEG1SlopeTime,                               kZ1PEG1SustainLevel,                            kZ1PEG1ReleaseTime,
        kZ1PEG1ReleaseLevel,                             kZ1PEG2StartLevel,                              kZ1PEG2AttackTime,                              kZ1PEG2AttackLevel,
        kZ1PEG2DecayTime,                                kZ1PEG2BreakPoint,                              kZ1PEG2SlopeTime,                               kZ1PEG2SustainLevel,
        kZ1PEG2ReleaseTime,                              kZ1PEG2ReleaseLevel,                            kZ1PEG3StartLevel,                              kZ1PEG3AttackTime,
        kZ1PEG3AttackLevel,                              kZ1PEG3DecayTime,                               kZ1PEG3BreakPoint,                              kZ1PEG3SlopeTime,
        kZ1PEG3SustainLevel,                             kZ1PEG3ReleaseTime,                             kZ1PEG3ReleaseLevel,                            kZ1PEG4StartLevel,
        kZ1PEG4AttackTime,                               kZ1PEG4AttackLevel,                             kZ1PEG4DecayTime,                               kZ1PEG4BreakPoint,
        kZ1PEG4SlopeTime,                                kZ1PEG4SustainLevel,                            kZ1PEG4ReleaseTime,                             kZ1PEG4ReleaseLevel,
        kZ1PLFO1WaveForm,                                kZ1PLFO1KeySyncSW,                              kZ1PLFO1Mode,                                   kZ1PLFO1Frequency,
        kZ1PLFO1Offset,                                  kZ1PLFO1Delay,                                  kZ1PLFO1FadeIn,                                 kZ1PLFO2WaveForm,
        kZ1PLFO2KeySyncSW,                               kZ1PLFO2Mode,                                   kZ1PLFO2Frequency,                              kZ1PLFO2Offset,
        kZ1PLFO2Delay,                                   kZ1PLFO2FadeIn,                                 kZ1PLFO3WaveForm,                               kZ1PLFO3KeySyncSW,
        kZ1PLFO3Mode,                                    kZ1PLFO3Frequency,                              kZ1PLFO3Offset,                                 kZ1PLFO3Delay,
        kZ1PLFO3FadeIn,                                  kZ1PLFO4WaveForm,                               kZ1PLFO4KeySyncSW,                              kZ1PLFO4Mode,
        kZ1PLFO4Frequency,                               kZ1PLFO4Offset,                                 kZ1PLFO4Delay,                                  kZ1PLFO4FadeIn,
        kZ1POSC1PitchModLFO,                             kZ1POSC1PitchModLFOIntensity,                   kZ1POSC1PitchModLFOIntCCn1Control,              kZ1POSC1PitchModSrource,
        kZ1POSC1PitchModIntensity,                       kZ1POSC2PitchModLFO,                            kZ1POSC2PitchModLFOIntensity,                   kZ1POSC2PitchModLFOIntCCn1Control,
        kZ1POSC2PitchModSrource,                         kZ1POSC2PitchModIntensity,
    };

    (void)user;
    (void)values;

    for (size_t i = 0; i < sizeof(kPlayed) / sizeof(kPlayed[0]); i++) {
        if (paramId == kPlayed[i]) {
            return true;
        }
    }

    if (paramId >= kZ1POSC1WaveShapeBalanceModSource) {   // z1Params notes §36, §37: the Z1's own, added last, all played
        return true;
    }

    if (paramId >= kZ1PBOSC1ReedHPFFc) {   // z1Params notes §29: the models' own stages, after the rest
        return z1_block_played(paramId);
    }

    if (paramId >= kZ1ParamSw1Function) {   // z1Params notes §27: the switches and Pad Hold act; their functions not yet
        return paramId <= kZ1ParamFootSw;   // z1Params notes §35: the functions and modes act too
    }

    if (((paramId >= gZ1BlockFields[0].paramId) && (paramId < kZ1ParamOsc1Type)) || (paramId >= kZ1PBOSC1CombInputSelect)) {
        return z1_block_played(paramId);   // z1Params notes §23
    }
    return (paramId < kZ1ParamFirstProgram) || (paramId >= kZ1ParamAftertouch);   // the host's controllers play
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "Z1Alike",
    .canvasWidth = Z1_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .paramCount  = kZ1ParamCount,
    .front       = &gZ1FrontPanel,
    .frontPage   = Z1_FRONT_PAGE,
    .envSeconds  = z1_env_view_seconds,
    .envLevel    = z1_env_view_level,
    .tick        = tick,
    .hooks       = {
        .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = key, .warning = warning, .shown = shown, .lit = lit,
    },
};

static bool on_pad_page(void) {
    return (gPanelUi.pages != NULL) && (strcmp(gPanelUi.pages[synthlib_panel_ui_page()].title, "CONTROL") == 0);
}

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void z1_draw_init(const tZ1Page * pages, uint32_t pageCount, tZ1UnitText units, tZ1DialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = z1_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kZ1ParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gZ1Params[i].stepCount);
    }
}
