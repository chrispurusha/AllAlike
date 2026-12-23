/*
 * VoyAlike - the editor panel.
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
// Notes: Docs/code-notes/vyDraw.md - "// notes §k" refers there.

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "vyDraw.h"
#include "synthlibPanelUi.h"
#include "synthlibNameField.h"
#include "vyHardware.h"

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

#define VY_CATEGORY_COUNT    (32u)   // kCategoryNames, below
#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"
#include "synthlibGlobals.h"

#include "vyFrontPanel.h"
#include "vyMenu.h"
#include "vyParams.h"
#include "vyPatch.h"
#include "vyPrefs.h"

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

#define MAX_PARAMS           (kVyParamCount) // every parameter, however many there come to be
#define MARGIN_X             (16.0)
#define TITLE_Y              (30.0)          // below the menu bar
#define TAB_Y                (58.0)
#define PAGE_Y               (90.0)
#define LABEL_H              (11.0)
#define PATCH_BUTTON_H       (14.0)
#define PATCH_BUTTON_GAP     (6.0)
#define PATCH_ABOVE_TAB      (2)                   // AMP: the patch bar starts above it
#define NAME_FIELD_SIZING    "WWWWWWWWWWWWWW"      // VY_SOUND_NAME_LENGTH of the widest capital

// notes §2: the open value menu - which control it sets, and what was chosen

// notes §4: the patch bar
static const tVyPatchHost * gHost;
static void *               gUser;
static char                 gPatchPath[1024];
static int                  gPreset;
static bool                 gLinkBusy;
static bool                 gBackupRunning;
static int                  gBackupAsked, gBackupFound;
static bool                 gPresetEdited;
static tRectangle           gPrevRect, gNextRect, gLoadRect;

// notes §1 (SynthLib buttonPress.h): lit while held, acts on the release
static tRectangle draw_held_button(const tRectangle * rect, const char * text, tRgb colour) {
    return draw_button(mainArea, *rect, text, synthlib_button_held(rect) ? synthlib_button_held_colour(colour) : colour);
}

// notes §6: the sound's name, edited in place as SynthPatchLibEdit's program name is
static tSynthLibNameField   gName;

void vy_draw_set_host(const tVyPatchHost * host) {
    gHost = host;
}

static bool                 gClip;

// notes §20: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;
static tSynthLibMeter       gMeterVoices, gMeterLeft, gMeterRight;

void vy_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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

// notes §20
static void draw_levels(void) {
    struct timespec now;
    double          x          = VY_CANVAS_W - MARGIN_X - LEVELS_W;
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

void vy_draw_set_clip(bool on) {
    gClip = on;
}

void vy_draw_set_user(void * user) {
    gUser = user;
}

void vy_draw_set_patch(const char * path) {
    snprintf(gPatchPath, sizeof(gPatchPath), "%s", (path != NULL) ? path : "");
}

static void patch_folder(char * out, size_t len) {
    if (gPatchPath[0] != '\0') {
        snprintf(out, len, "%s", gPatchPath);
        char * slash = strrchr(out, '/');

        if (slash != NULL) {
            *slash = '\0';
            return;
        }
    }
    snprintf(out, len, "%s", vy_patch_sounds_folder());
}

static void load(const char * path) {
    if ((path != NULL) && (gHost != NULL)) {
        gHost->load(gUser, path);
        vy_draw_set_patch(path);
    }
}

void vy_draw_set_preset(int number, bool edited) {
    gPreset       = number;
    gPresetEdited = edited;
}

int vy_draw_preset(void) {
    return gPreset;
}

static void load_preset(int number) {
    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->loadPreset(gUser, number);
        gPreset       = number;
        gPresetEdited = false;
        vy_draw_set_patch("");
    }
}

static void fill_slot_items(void);
static const char *const kCategoryNames[];
static tBankBrowserItem  gSlotItems[];
static int               gSlotCount;

// notes §4, §15: Prev/Next step through every preset in the order the Sort menu sets, and wrap; from a numbered file,
// from its number; from any other, Next is the first and Prev the last
static void step_patch(int direction) {
    static uint32_t order[VY_PRESETS_MAX];
    int             from = (gPreset != 0) ? gPreset : vy_patch_file_number(gPatchPath);
    int             at   = -1;
    int             count;

    fill_slot_items();
    count = gSlotCount;
    bank_browser_sorted_order(gSlotItems, (uint32_t)count, kCategoryNames, VY_CATEGORY_COUNT, bank_browser_sort_mode(), order);

    for (int i = 0; (i < count) && (from != 0); i++) {
        if ((int)order[i] == (from - 1)) {
            at = i;
            break;
        }
    }

    int             next = (at < 0) ? ((direction > 0) ? 0 : (count - 1)) : ((((at + direction) % count) + count) % count);

    load_preset((int)order[next] + 1);
}

static void on_file_chosen(const char * path) {
    load(path);
}

static const char * browser_start(void) {
    static char folder[1024];

    patch_folder(folder, sizeof(folder));
    return folder;
}

// ---- what the menus ask for (vyMenu.c) - notes §5 ----------------------------------------------------------

void vy_draw_open_patch(void) {
    set_file_browser_start_directory_provider(browser_start);
    open_file_browser_read(on_file_chosen);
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
        vy_draw_set_patch("");
        return;
    }
    snprintf(failed, sizeof(failed), "Could not write %s", vy_presets_path());
    show_alert("Store Preset", failed);
}

// notes §4: always confirmed, naming what the slot holds now
void vy_draw_store_preset(int number) {
    static char  message[160];
    const char * name = ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";

    gStoreTo = (number > 0) ? number : gPreset;

    if ((gStoreTo < 1) || (gStoreTo > VY_PATCH_SLOTS)) {
        return;
    }
    snprintf(message, sizeof(message), "Store \"%s\" to P%03d, replacing \"%s\"?", name, gStoreTo, vy_presets_name(gStoreTo));
    show_confirm("Store Preset", message, "Store", on_store_confirmed);
}

// ---- choosing a slot - notes §4: SynthLib's bank browser, as SynthPatchLibEdit and G2Alike choose one -----------------

static tBankBrowserItem  gSlotItems[VY_PRESETS_MAX];
static char              gSlotNames[VY_PRESETS_MAX][VY_SOUND_NAME_LENGTH + 1];

// notes §4: the Voyager's Sound Categories, as it names them
static const char *const kCategoryNames[] = {
    "Not Assigned", "Piano",       "Organs",    "Strings", "Clav",     "Pads",      "Soft Lead",   "Bright Lead", "Res Lead", "Sync",       "Brass",
    "Horn",         "Instruments", "Evolution", "Motion",  "Interval", "Synth",     "Vox",         "Bells",       "Sequence", "Percussion", "Model D",
    "Classic",      "Generic",     "Harmonics", "Ring",    "Noise",    "Soft Bass", "Bright Bass", "Res Bass",    "Sub Bass", "Sound FX"
};
_Static_assert(sizeof(kCategoryNames) / sizeof(kCategoryNames[0]) == VY_CATEGORY_COUNT, "VY_CATEGORY_COUNT is kCategoryNames' length");

static void fill_slot_items(void) {
    vy_presets_refresh();
    gSlotCount = vy_presets_count();

    for (int n = 1; n <= gSlotCount; n++) {
        uint8_t dump[VY_DUMP_LENGTH];
        bool    banked = gSlotCount > VY_PATCH_SLOTS;    // notes §4: one numbered list, or banks of 128 once any is added

        vy_presets_dump(n, dump);
        snprintf(gSlotNames[n - 1], sizeof(gSlotNames[0]), "%s", vy_presets_name(n));
        gSlotItems[n - 1] = (tBankBrowserItem){
            gSlotNames[n - 1], (uint8_t)((dump[VY_DUMP_CATEGORY] < VY_CATEGORY_COUNT) ? dump[VY_DUMP_CATEGORY] : 0),
            banked ? (uint32_t)(((n - 1) / VY_PATCH_SLOTS) + 1) : 0, banked ? (uint32_t)(((n - 1) % VY_PATCH_SLOTS) + 1) : (uint32_t)n
        };
    }
}

static int slot_number(uint32_t bank1Indexed, uint32_t location1Indexed) {
    return (bank1Indexed == 0) ? (int)location1Indexed : (int)(((bank1Indexed - 1) * VY_PATCH_SLOTS) + location1Indexed);
}

static void on_load_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

static void on_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        vy_draw_store_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

void vy_draw_step_preset(int direction) {
    step_patch(direction);
}

bool vy_draw_clip(void) {
    return gClip;
}

void vy_draw_load_preset_browser(void) {
    fill_slot_items();
    open_bank_browser("Load Preset", (gSlotCount > VY_PATCH_SLOTS) ? "Bank 1 is the Voyager's own; the rest are the banks added." : "Presets 1-128.", "Load",
                      gSlotItems, (uint32_t)gSlotCount, kCategoryNames, VY_CATEGORY_COUNT, on_load_slot);
}

void vy_draw_store_preset_browser(void) {
    fill_slot_items();
    open_bank_browser("Store Preset", "The slot to store the sound as it is now into.", "Store...", gSlotItems, VY_PATCH_SLOTS, kCategoryNames, VY_CATEGORY_COUNT,
                      on_store_slot);
}

// ---- Backup Voyager to Presets - notes §11 ---------------------------------------------------------------

void vy_draw_set_backup(bool running, int asked, int found) {
    gBackupRunning = running;
    gBackupAsked   = asked;
    gBackupFound   = found;
}

bool vy_draw_backing_up(void) {
    return gBackupRunning;
}

static void on_backup_confirmed(bool confirmed) {
    if (confirmed && (gHost != NULL) && (gUser != NULL)) {
        int result = gHost->backup(gUser);

        if (result == eVyHardwareSent) {
            gBackupRunning = true;
            gBackupAsked   = gBackupFound = 0;
        } else {
            vy_draw_hardware_problem(result);
        }
    }
}

void vy_draw_backup(void) {
    show_confirm("Backup Voyager to Presets",
                 "Read all 500 sounds from the Voyager into the presets, replacing them? It takes under a minute; slots "
                 "that do not answer become INIT. Nothing on the Voyager changes.", "Backup", on_backup_confirmed);
}

void vy_draw_cancel_backup(void) {
    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->cancelBackup(gUser);
    }
}

void vy_draw_backup_done(int found, bool stored) {
    char message[1200];

    if (found == 0) {
        show_alert("Backup Voyager to Presets", "Cancelled. The presets are as they were.");
    } else if (!stored) {
        snprintf(message, sizeof(message), "Read %d sounds, but could not write %s.", found, vy_presets_path());
        show_alert("Backup Voyager to Presets", message);
    } else {
        snprintf(message, sizeof(message), "Read %d sounds into the presets; %d slots did not answer and are INIT.", found,
                 VY_PATCH_SLOTS - found);
        show_alert("Backup Voyager to Presets", message);
    }
}

// As SynthPatchLibEdit's "Backing Up Bank": a box over the panel, the count and a bar
static void draw_backup_progress(void) {
    double boxW = 360.0, boxH = 90.0, margin = 10.0, titleH = 24.0;
    double boxX = (VY_CANVAS_W - boxW) / 2.0, boxY = (VY_CANVAS_H - boxH) / 2.0;
    double barW = boxW - (margin * 2.0), barY = boxY + boxH - margin - 8.0;
    char   line[96];

    if (!gBackupRunning) {
        return;
    }
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_rectangle_with_border(mainArea, (tRectangle){{boxX, boxY}, {boxW, boxH}});
    set_rgb_colour((tRgb)RGB_GREY_3);
    render_rectangle(mainArea, (tRectangle){{boxX, boxY}, {boxW, titleH}});
    set_rgb_colour((tRgb)RGB_BLACK);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + 6.0}, {0.0, 13.0}}, "Backing Up Voyager");
    set_rgb_colour((tRgb)RGB_WHITE);
    snprintf(line, sizeof(line), "Sound %d of %d", gBackupAsked, VY_PATCH_SLOTS);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + titleH + margin}, {0.0, 13.0}}, line);
    snprintf(line, sizeof(line), "%d read so far (Voyager > Cancel Backup to stop)", gBackupFound);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + titleH + margin + 19.0}, {0.0, 13.0}}, line);
    set_rgb_colour((tRgb)RGB_GREY_2);
    render_rectangle(mainArea, (tRectangle){{boxX + margin, barY}, {barW, 8.0}});
    set_rgb_colour((tRgb)RGB_GREEN_ON);
    render_rectangle(mainArea, (tRectangle){{boxX + margin, barY}, {barW * gBackupAsked / VY_PATCH_SLOTS, 8.0}});
}

// ---- import and export - notes §10 ------------------------------------------------------------------------

static uint8_t gImport[VY_PATCH_SLOTS][VY_DUMP_LENGTH];

static void on_import_confirmed(bool confirmed) {
    char failed[1200];

    if (!confirmed) {
        return;
    }

    if (!vy_presets_store_all(gImport)) {
        snprintf(failed, sizeof(failed), "Could not write %s", vy_presets_path());
        show_alert("Import Presets", failed);
    }
}

static void confirm_import(int count, const char * from) {
    static char message[1400];

    if (count == 0) {
        snprintf(message, sizeof(message), "No Voyager sounds found in %s", from);
        show_alert("Import Presets", message);
        return;
    }
    snprintf(message, sizeof(message), "Replace all %d presets with the %d sound%s in %s? Slots it has no sound for become INIT.",
             VY_PATCH_SLOTS, count, (count == 1) ? "" : "s", from);
    show_confirm("Import Presets", message, "Replace", on_import_confirmed);
}

static void on_import_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        confirm_import(vy_presets_read_file(path, gImport), path);
    }
}

static void on_import_folder_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        confirm_import(vy_presets_read_folder(path, gImport), path);
    }
}

static void on_export_file_chosen(const char * path) {
    char message[1200];

    if ((path == NULL) || (path[0] == '\0')) {
        return;
    }

    if (!vy_presets_write_file(path)) {
        snprintf(message, sizeof(message), "Could not write %s", path);
        show_alert("Export Presets", message);
    }
}

static void on_export_folder_chosen(const char * path) {
    char message[1200];
    int  written;

    if ((path == NULL) || (path[0] == '\0')) {
        return;
    }
    written = vy_presets_write_folder(path);

    if (written < VY_PATCH_SLOTS) {
        snprintf(message, sizeof(message), "Wrote %d of %d files to %s", written, VY_PATCH_SLOTS, path);
        show_alert("Export Presets", message);
    }
}

void vy_draw_import_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_import_folder_chosen, "Import Presets from Folder");
    } else {
        open_file_browser_read(on_import_file_chosen);
    }
}

void vy_draw_export_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_export_folder_chosen, "Export Presets to Folder");
    } else {
        open_file_browser_write(on_export_file_chosen, "VoyAlike Presets.syx");
    }
}

static void on_revert_confirmed(bool confirmed) {
    if (confirmed) {
        load_preset(gPreset);
    }
}

void vy_draw_revert_preset(void) {
    static char message[160];

    if (gPreset == 0) {
        return;
    }
    char        label[16];

    vy_preset_label(gPreset, label, sizeof(label));
    snprintf(message, sizeof(message), "Discard the edits and go back to %s \"%s\"?", label, vy_presets_name(gPreset));
    show_confirm("Revert to Stored Preset", message, "Revert", on_revert_confirmed);
}

bool vy_draw_has_patch_file(void) {
    return strchr(gPatchPath, '/') != NULL;
}

static void save_to(const char * path) {
    char failed[1400];

    if ((gHost != NULL) && gHost->save(gUser, path)) {
        vy_draw_set_patch(path);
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

    if (((n < 4) || (strcmp(full + n - 4, ".syx") != 0)) && (n + 4 < sizeof(full))) {
        strcat(full, ".syx");
    }
    save_to(full);
}

static void on_overwrite_confirmed(bool confirmed) {
    if (confirmed) {
        save_to(gPatchPath);
    }
}

void vy_draw_save_patch(bool chooseFile) {
    static char  message[1200];
    const char * base = strrchr(gPatchPath, '/');

    if (!chooseFile && (base != NULL)) {
        snprintf(message, sizeof(message), "Overwrite \"%s\" with the sound as it is now?", base + 1);
        show_confirm("Save Patch", message, "Save", on_overwrite_confirmed);
        return;
    }
    // the suggestion: the current file's number, if it has one, and the sound's name
    {
        static char  suggested[64];
        const char * name   = ((gHost != NULL) && (gUser != NULL) && (gHost->name(gUser)[0] != '\0')) ? gHost->name(gUser) : "Untitled";
        int          number = (base != NULL) ? atoi(base + 1) : 0;

        if ((number > 0) && isdigit((unsigned char)base[1])) {
            snprintf(suggested, sizeof(suggested), "%03d %s.syx", number, name);
        } else {
            snprintf(suggested, sizeof(suggested), "%s.syx", name);
        }
        set_file_browser_start_directory_provider(browser_start);
        open_file_browser_write(on_save_chosen, suggested);
    }
}

static void on_init_confirmed(bool confirmed) {
    if (confirmed && (gHost != NULL)) {
        gHost->init(gUser);
        vy_draw_set_patch("Init");
    }
}

void vy_draw_send_to_hardware(void) {
    if ((gHost != NULL) && (gHost->send != NULL) && (gUser != NULL)) {
        int result = gHost->send(gUser);

        if (result != eVyHardwareSent) {
            vy_draw_hardware_problem(result);
        }
    }
}

// ---- Store Sound to Voyager Slot - notes §13: one flash write, always confirmed; P500 is never offered ---------

static int gHardwareStoreTo;

static void on_hardware_store_confirmed(bool confirmed) {
    static char message[160];
    int         result = eVyHardwareNoMidi;

    if (!confirmed || (gHost == NULL) || (gHost->storeToHardware == NULL) || (gUser == NULL)) {
        return;
    }
    result = gHost->storeToHardware(gUser, gHardwareStoreTo);

    if (result == eVyHardwareSent) {
        snprintf(message, sizeof(message), "Stored to the Voyager's P%03d.", gHardwareStoreTo);
        show_alert("Store Sound to Voyager Slot", message);
        return;
    }
    vy_draw_hardware_problem(result);
}

static void on_hardware_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    static char  message[320];
    const char * name = ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";

    if (!confirmed) {
        return;
    }
    gHardwareStoreTo = slot_number(bank1Indexed, location1Indexed);

    if ((gHardwareStoreTo < 1) || (gHardwareStoreTo > VY_HARDWARE_LAST_STORE_SLOT)) {
        vy_draw_hardware_problem(eVyHardwareBadSlot);
        return;
    }
    snprintf(message, sizeof(message),
             "Store \"%s\" to P%03d on the Voyager? This writes the instrument's memory. The slot held \"%s\" at the last backup.",
             name, gHardwareStoreTo, vy_presets_name(gHardwareStoreTo));
    show_confirm("Store Sound to Voyager Slot", message, "Store", on_hardware_store_confirmed);
}

void vy_draw_store_to_hardware_browser(void) {
    fill_slot_items();
    open_bank_browser("Store Sound to Voyager Slot", "The Voyager slot to store the sound into (P001-P499; P500 is the random generator).",
                      "Store...", gSlotItems, VY_HARDWARE_LAST_STORE_SLOT, NULL, 0, on_hardware_store_slot);
}

void vy_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

void vy_draw_hardware_problem(int result) {
    char message[300];

    if (result == eVyHardwareNotFound) {
        snprintf(message, sizeof(message), "No MIDI port named like \"%s\". Pick the one the Voyager is on in Voyager > MIDI Port.", vy_hardware_port_name());
    } else {
        snprintf(message, sizeof(message), "%s",
                 (result == eVyHardwareBusy) ? "Another VoyAlike has the Voyager (its Link is on). Turn that off first."
                 : (result == eVyHardwareNoReply) ? "The Voyager did not answer a Panel Dump request. Is its MIDI OUT connected back to the same port, and is it on the Channel set?"
                 : "CoreMIDI would not send to the Voyager.");
    }
    show_alert("Voyager", message);
}

void vy_draw_init_patch(void) {
    show_confirm("Init Patch", "Set every sound parameter to its default? No file is changed.", "Init", on_init_confirmed);
}

double vy_draw_value(uint32_t paramId) {
    return (paramId < MAX_PARAMS) ? gValue[paramId] : 0.0;
}

void vy_draw_edit(uint32_t paramId, double normalized) {
    if ((paramId < MAX_PARAMS) && (gHost != NULL)) {
        synthlib_panel_ui_set_value(paramId, normalized);
        gHost->edit(gUser, paramId, normalized);
    }
}

// ---- the name field - notes §6 ------------------------------------------------------------------------------

static const char * current_name(void) {
    return ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";
}

void vy_draw_rest(void * user, char * upper, char * lower, size_t len) {
    char label[16] = "Sound";

    (void)user;

    if (gPreset > 0) {
        vy_preset_label(gPreset, label, sizeof(label));
    }
    snprintf(upper, len, "%s%s", label, ((gPreset > 0) && gPresetEdited) ? "  edited" : "");
    snprintf(lower, len, "%s", current_name());
}

static void on_rename(void * context, const char * name) {
    (void)context;

    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->rename(gUser, name);
    }
}

static void draw_name_field(double x) {
    gName.maxLength = VY_SOUND_NAME_LENGTH;
    gName.capitals  = true;
    gName.commit    = on_rename;
    synthlib_name_field_draw(&gName, mainArea, x, TITLE_Y + 2.0, PATCH_BUTTON_H, NAME_FIELD_SIZING, current_name());
}

// The File menu's Rename: the same edit as a press on the name
void vy_draw_rename(void) {
    synthlib_name_field_begin(&gName, current_name());
}

// ---- the Touch Surface, on the TOUCH page - notes §21 ----------------------------------------------------------

#define PAD_X       (566.0)  // on the TOUCH PAD card, right of each axis's own dial
#define PAD_Y       (208.0)
#define PAD_W       (129.0)  // the instrument's proportions
#define PAD_H       (100.0)
#define PAD_CARD    {{364.0, 186.0}, {400.0, 127.0}}  // its section's, carried on down the page
#define PAD_A_W     (24.0)
#define PAD_GAP     (6.0)
#define PAD_DOT     (5.0)

static const tRectangle kPad     = {{PAD_X, PAD_Y}, {PAD_W, PAD_H}};
static const tRectangle kPadA    = {{PAD_X + PAD_W + PAD_GAP, PAD_Y}, {PAD_A_W, PAD_H}};
static int              gPadHeld = -1;     // 0 the X/Y square, 1 the A strip, -1 neither
static const tVyPage *  gPanelUiPages;     // vy_draw_init's

static bool page_is(const char * title) {
    return (gPanelUiPages != NULL) && (strcmp(gPanelUiPages[synthlib_panel_ui_page()].title, title) == 0);
}

// the front panel's surface has no strip for A: its spot's size shows it, and Shift with a drag up or down sets it
static tRectangle pad_area(void) {
    return page_is("PANEL") ? vy_front_pad() : kPad;
}

static double pad_fraction(double at, double from, double size) {
    return fmin(1.0, fmax(0.0, (at - from) / size));
}

static void draw_pad(void) {
    double x = gValue[kVyParamTouchX], y = gValue[kVyParamTouchY], a = gValue[kVyParamTouchA];
    tCoord dot = {kPad.coord.x + (x * PAD_W), kPad.coord.y + ((1.0 - y) * PAD_H)};

    set_rgb_colour((tRgb){0.12, 0.13, 0.15});
    render_rectangle(mainArea, kPad);
    render_rectangle(mainArea, kPadA);
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_line(mainArea, (tCoord){dot.x, kPad.coord.y}, (tCoord){dot.x, kPad.coord.y + PAD_H}, 1.0);
    render_line(mainArea, (tCoord){kPad.coord.x, dot.y}, (tCoord){kPad.coord.x + PAD_W, dot.y}, 1.0);
    set_rgb_colour((gPadHeld == 0) ? (tRgb)RGB_WHITE : (tRgb){0.45, 0.65, 0.75});
    render_circle_part(mainArea, dot, PAD_DOT, 16, 0, 16);
    set_rgb_colour((gPadHeld == 1) ? (tRgb)RGB_WHITE : (tRgb){0.45, 0.65, 0.75});
    render_rectangle(mainArea, (tRectangle){{kPadA.coord.x, kPadA.coord.y + ((1.0 - a) * PAD_H)}, {PAD_A_W, a * PAD_H}});
    set_rgb_colour((tRgb)RGB_GREY_7);
    render_text(mainArea, (tRectangle){{kPad.coord.x + 4.0, kPad.coord.y + PAD_H - LABEL_H - 3.0}, {0.0, LABEL_H}}, "X");
    render_text(mainArea, (tRectangle){{kPad.coord.x + 4.0, kPad.coord.y + 3.0}, {0.0, LABEL_H}}, "Y");
    render_text(mainArea, (tRectangle){{kPadA.coord.x + 8.0, kPadA.coord.y + 3.0}, {0.0, LABEL_H}}, "A");
}

static void draw_front_pad(void) {
    tRectangle pad  = vy_front_pad();
    double     a    = gValue[kVyParamTouchA];
    bool       held = gPadHeld == 0;
    double     r    = 3.0 + (9.0 * a);
    tCoord     spot = {pad.coord.x + (gValue[kVyParamTouchX] * pad.size.w), pad.coord.y + ((1.0 - gValue[kVyParamTouchY]) * pad.size.h)};

    spot.x = fmin(pad.coord.x + pad.size.w - r, fmax(pad.coord.x + r, spot.x));
    spot.y = fmin(pad.coord.y + pad.size.h - r, fmax(pad.coord.y + r, spot.y));
    set_rgb_colour(held ? (tRgb){0.95, 0.62, 0.35}
                                                   : (tRgb){0.36, 0.25, 0.18});
    render_circle_part(mainArea, spot, r, 32, 0, 32);
    set_rgb_colour(held ? (tRgb)RGB_WHITE : (tRgb){0.62, 0.44, 0.32});
    render_circle_part(mainArea, spot, 1.8, 16, 0, 16);
}

bool vy_draw_pad_press(void * user, double x, double y) {
    tCoord at = {x, y};

    if (!page_is("TOUCH") && !page_is("PANEL")) {
        return false;
    }
    gPadHeld = within_rectangle(at, pad_area()) ? 0 : ((page_is("TOUCH") && within_rectangle(at, kPadA)) ? 1 : -1);

    if (gPadHeld < 0) {
        return false;
    }
    vy_draw_pad_drag(user, x, y);
    return true;
}

bool vy_draw_pad_held(void) {
    return gPadHeld >= 0;
}

void vy_draw_pad_drag(void * user, double x, double y) {
    tRectangle pad = pad_area();

    if ((gPadHeld == 0) && page_is("PANEL") && shift_modifier_held()) {
        synthlib_panel_ui_edit(user, kVyParamTouchA, 1.0 - pad_fraction(y, pad.coord.y, pad.size.h));
    } else if (gPadHeld == 0) {
        synthlib_panel_ui_edit(user, kVyParamTouchX, pad_fraction(x, pad.coord.x, pad.size.w));
        synthlib_panel_ui_edit(user, kVyParamTouchY, 1.0 - pad_fraction(y, pad.coord.y, pad.size.h));
    } else if (gPadHeld == 1) {
        synthlib_panel_ui_edit(user, kVyParamTouchA, 1.0 - pad_fraction(y, kPadA.coord.y, PAD_H));
    }
}

void vy_draw_pad_release(void) {
    gPadHeld = -1;
}

#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is VoyAlike's own part

void vy_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
    (void)handle_bank_browser_mouse_move((tCoord){x, y});   // its scrollbar drags only while it hears the mouse move
}

static void draw_patch_bar(double clipEnd) {
    char         name[160];
    const char * base = strrchr(gPatchPath, '/');
    double       x;

    x         = fmax(clipEnd, synthlib_panel_ui_tab_rect(PATCH_ABOVE_TAB).coord.x);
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
        char label[16];

        vy_preset_label(gPreset, label, sizeof(label));
        snprintf(name, sizeof(name), "%s%s", label, gPresetEdited ? "*" : "");
        set_rgb_colour(gPresetEdited ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{gName.rect.coord.x + gName.rect.size.w + 8.0, TITLE_Y + 4.0}, {0.0, 11.0}}, name);
    } else if (base != NULL) {
        snprintf(name, sizeof(name), "%s", base + 1);

        if ((strlen(name) > 4) && (strcmp(name + strlen(name) - 4, ".syx") == 0)) {
            name[strlen(name) - 4] = '\0';
        }
        x = gName.rect.coord.x + gName.rect.size.w + 8.0;

        while ((name[0] != '\0') && (x + get_text_width(name, 11.0, eNoCache) > VY_CANVAS_W - MARGIN_X)) {
            name[strlen(name) - 1] = '\0';
        }
        set_rgb_colour((tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, name);
    }
}

static void draw_before(void * user) {
    (void)user;

    if (page_is("TOUCH")) {
        synthlib_panel_ui_draw_card((tRectangle)PAD_CARD, NULL, (tRgb)RGB_WHITE);
    }
    // the clip lamp just after the title, and nothing to its right may start before it ends
    tRectangle clipRect = {{MARGIN_X + get_text_width("VoyAlike", 18.0, eNoCache) + 10.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}};

    synthlib_panel_ui_fitted_button(clipRect, "CLIP", gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_levels();
    draw_patch_bar(clipRect.coord.x + clipRect.size.w + (3.0 * PATCH_BUTTON_GAP));
}

static tSynthLibPanelUi gPanelUi;   // below

static void draw_after(void * user) {
    (void)user;

    if (page_is("TOUCH")) {
        draw_pad();
    } else if (page_is("PANEL")) {
        draw_front_pad();
    }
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
        vy_draw_load_preset_browser();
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

    if (paramId != kVyParamHwLink) {
        return NULL;
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    draw_backup_progress();
    SYNTHLIB_UPDATE_TICK("VoyAlike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "VoyAlike",
    .canvasWidth = VY_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .front       = &gVyFrontPanel,
    .frontPage   = VY_FRONT_PAGE,
    .paramCount  = kVyParamCount,
    .envSeconds  = vy_env_view_seconds,
    .envLevel    = vy_env_view_level,
    .tick        = tick,
    .hooks       = {
        .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = key, .warning = warning,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void vy_draw_init(const tVyPage * pages, uint32_t pageCount, tVyUnitText units, tVyDialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUiPages          = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = vy_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gVyParams[i].stepCount);
    }
}
