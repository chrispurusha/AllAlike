/*
 * Pulse2Alike - the editor panel.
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
// Notes: Docs/code-notes/p2Draw.md - "// notes §k" refers there.

#include <ctype.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "p2Draw.h"
#include "synthlibPanelUi.h"
#include "synthlibNameField.h"
#include "p2Hardware.h"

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

#define P2_CLASS_COUNT    (20u)   // kClassNames, below
#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"
#include "synthlibGlobals.h"

#include "p2FrontPanel.h"
#include "p2Menu.h"
#include "p2Params.h"
#include "p2Patch.h"
#include "p2Prefs.h"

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

#define MAX_PARAMS           (kP2ParamCount) // every parameter, however many there come to be
#define MARGIN_X             (16.0)
#define TITLE_Y              (30.0)          // below the menu bar
#define TAB_Y                (58.0)
#define PAGE_Y               (90.0)
#define LABEL_H              (11.0)
#define PATCH_BUTTON_H       (14.0)
#define PATCH_BUTTON_GAP     (6.0)
#define PATCH_ABOVE_TAB      (2)                   // AMP: the patch bar starts above it
#define NAME_FIELD_SIZING    "WWWWWWWWWWWWWW"      // P2_SOUND_NAME_LENGTH of the widest capital

// notes §2: the open value menu - which control it sets, and what was chosen

// notes §4: the patch bar
static const tP2PatchHost * gHost;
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

void p2_draw_set_host(const tP2PatchHost * host) {
    gHost = host;
}

static bool                 gClip;

// notes §20: the voices before the effects, for the oscilloscope and a meter, and what leaves the plug-in
static const tSynthLibTap * gTapVoices;
static const tSynthLibTap * gTapOutput;
static tSynthLibMeter       gMeterVoices, gMeterLeft, gMeterRight;

void p2_draw_set_taps(const tSynthLibTap * voices, const tSynthLibTap * output) {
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
    double          x          = P2_CANVAS_W - MARGIN_X - LEVELS_W;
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

void p2_draw_set_clip(bool on) {
    gClip = on;
}

void p2_draw_set_user(void * user) {
    gUser = user;
}

void p2_draw_set_patch(const char * path) {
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
    snprintf(out, len, "%s", p2_patch_sounds_folder());
}

static void load(const char * path) {
    if ((path != NULL) && (gHost != NULL)) {
        gHost->load(gUser, path);
        p2_draw_set_patch(path);
    }
}

void p2_draw_set_preset(int number, bool edited) {
    gPreset       = number;
    gPresetEdited = edited;
}

int p2_draw_preset(void) {
    return gPreset;
}

static void load_preset(int number) {
    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->loadPreset(gUser, number);
        gPreset       = number;
        gPresetEdited = false;
        p2_draw_set_patch("");
    }
}

void p2_draw_load_preset(int number) {
    load_preset(number);
}

bool p2_draw_preset_edited(void) {
    return gPresetEdited;
}

static void fill_slot_items(void);
static const char *const kClassNames[];
static tBankBrowserItem  gSlotItems[];

// notes §4, §15: Prev/Next step through P001-P500 in the order the Sort menu sets, and wrap; from a numbered file,
// from its number; from any other, Next is the first and Prev the last
static void step_patch(int direction) {
    static uint32_t order[P2_PATCH_SLOTS];
    int             from = (gPreset != 0) ? gPreset : p2_patch_file_number(gPatchPath);
    int             at   = -1;

    fill_slot_items();
    bank_browser_sorted_order(gSlotItems, P2_PATCH_SLOTS, kClassNames, P2_CLASS_COUNT, bank_browser_sort_mode(), order);

    for (int i = 0; (i < P2_PATCH_SLOTS) && (from != 0); i++) {
        if ((int)order[i] == (from - 1)) {
            at = i;
            break;
        }
    }

    int             next = (at < 0) ? ((direction > 0) ? 0 : (P2_PATCH_SLOTS - 1)) : ((((at + direction) % P2_PATCH_SLOTS) + P2_PATCH_SLOTS) % P2_PATCH_SLOTS);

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

// ---- what the menus ask for (p2Menu.c) - notes §5 ----------------------------------------------------------

void p2_draw_open_patch(void) {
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
        p2_draw_set_patch("");
        return;
    }
    snprintf(failed, sizeof(failed), "Could not write %s", p2_presets_path());
    show_alert("Store Preset", failed);
}

// notes §4: always confirmed, naming what the slot holds now
void p2_draw_store_preset(int number) {
    static char  message[160];
    const char * name = ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";

    gStoreTo = (number > 0) ? number : gPreset;

    if ((gStoreTo < 1) || (gStoreTo > P2_PATCH_SLOTS)) {
        return;
    }
    snprintf(message, sizeof(message), "Store \"%s\" to P%03d, replacing \"%s\"?", name, gStoreTo, p2_presets_name(gStoreTo));
    show_confirm("Store Preset", message, "Store", on_store_confirmed);
}

// ---- choosing a slot - notes §4: SynthLib's bank browser, as SynthPatchLibEdit and G2Alike choose one -----------------

static tBankBrowserItem  gSlotItems[P2_PATCH_SLOTS];
static char              gSlotNames[P2_PATCH_SLOTS][P2_SOUND_NAME_LENGTH + 1];

// notes §4: a sound's CLASS (its last sound byte), as the instrument names it
static const char *const kClassNames[] = {
    "ARP",  "ATMO", "BASS", "DRUM", "FX",   "KEYS", "LEAD", "MONO", "PAD",  "PERC",
    "POLY", "SEQ",  "DUB",  "LUSH", "STRG", "PLUK", "WIND", "NOIS", "EXFX", "INIT"
};
#define CLASS_COUNT    ((uint32_t)(sizeof(kClassNames) / sizeof(kClassNames[0])))
_Static_assert(sizeof(kClassNames) / sizeof(kClassNames[0]) == P2_CLASS_COUNT, "P2_CLASS_COUNT is kClassNames' length");
#define CLASS_BYTE     (7 + 127)   // the dump's header, then sound byte 127

static void fill_slot_items(void) {
    p2_presets_refresh();

    for (int n = 1; n <= P2_PATCH_SLOTS; n++) {
        uint8_t dump[P2_DUMP_LENGTH];

        p2_presets_dump(n, dump);
        snprintf(gSlotNames[n - 1], sizeof(gSlotNames[0]), "%s", p2_presets_name(n));
        gSlotItems[n - 1] = (tBankBrowserItem){
            gSlotNames[n - 1], (uint8_t)((dump[CLASS_BYTE] < CLASS_COUNT) ? dump[CLASS_BYTE] : (CLASS_COUNT - 1)),
            0, (uint32_t)n                                  // bank 0: one list numbered 1-500 (SynthLib bankBrowser notes §9)
        };
    }
}

int p2_draw_preset_class(int number) {
    uint8_t dump[P2_DUMP_LENGTH];

    p2_presets_dump(number, dump);
    return (dump[CLASS_BYTE] < CLASS_COUNT) ? dump[CLASS_BYTE] : (int)(CLASS_COUNT - 1);
}

const char * p2_draw_class_name(int kind) {
    return kClassNames[kind];
}

int p2_draw_class_count(void) {
    return (int)CLASS_COUNT;
}

static int slot_number(uint32_t bank1Indexed, uint32_t location1Indexed) {
    (void)bank1Indexed;
    return (int)location1Indexed;
}

static void on_load_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        load_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

static void on_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    if (confirmed) {
        p2_draw_store_preset(slot_number(bank1Indexed, location1Indexed));
    }
}

void p2_draw_load_preset_browser(void) {
    fill_slot_items();
    open_bank_browser("Load Preset", "Presets 1-500.", "Load", gSlotItems, P2_PATCH_SLOTS, kClassNames, CLASS_COUNT, on_load_slot);
}

void p2_draw_store_preset_browser(void) {
    fill_slot_items();
    open_bank_browser("Store Preset", "The slot to store the sound as it is now into.", "Store...", gSlotItems, P2_PATCH_SLOTS, kClassNames, CLASS_COUNT,
                      on_store_slot);
}

// ---- Backup Pulse 2 to Presets - notes §11 ---------------------------------------------------------------

void p2_draw_set_backup(bool running, int asked, int found) {
    gBackupRunning = running;
    gBackupAsked   = asked;
    gBackupFound   = found;
}

bool p2_draw_backing_up(void) {
    return gBackupRunning;
}

static void on_backup_confirmed(bool confirmed) {
    if (confirmed && (gHost != NULL) && (gUser != NULL)) {
        int result = gHost->backup(gUser);

        if (result == eP2HardwareSent) {
            gBackupRunning = true;
            gBackupAsked   = gBackupFound = 0;
        } else {
            p2_draw_hardware_problem(result);
        }
    }
}

void p2_draw_backup(void) {
    show_confirm("Backup Pulse 2 to Presets",
                 "Read all 500 sounds from the Pulse 2 into the presets, replacing them? It takes under a minute; slots "
                 "that do not answer become INIT. Nothing on the Pulse 2 changes.", "Backup", on_backup_confirmed);
}

void p2_draw_cancel_backup(void) {
    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->cancelBackup(gUser);
    }
}

void p2_draw_backup_done(int found, bool stored) {
    char message[1200];

    if (found == 0) {
        show_alert("Backup Pulse 2 to Presets", "Cancelled. The presets are as they were.");
    } else if (!stored) {
        snprintf(message, sizeof(message), "Read %d sounds, but could not write %s.", found, p2_presets_path());
        show_alert("Backup Pulse 2 to Presets", message);
    } else {
        snprintf(message, sizeof(message), "Read %d sounds into the presets; %d slots did not answer and are INIT.", found,
                 P2_PATCH_SLOTS - found);
        show_alert("Backup Pulse 2 to Presets", message);
    }
}

// As SynthPatchLibEdit's "Backing Up Bank": a box over the panel, the count and a bar
static void draw_backup_progress(void) {
    double boxW = 360.0, boxH = 90.0, margin = 10.0, titleH = 24.0;
    double boxX = (P2_CANVAS_W - boxW) / 2.0, boxY = (P2_CANVAS_H - boxH) / 2.0;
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
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + 6.0}, {0.0, 13.0}}, "Backing Up Pulse 2");
    set_rgb_colour((tRgb)RGB_WHITE);
    snprintf(line, sizeof(line), "Sound %d of %d", gBackupAsked, P2_PATCH_SLOTS);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + titleH + margin}, {0.0, 13.0}}, line);
    snprintf(line, sizeof(line), "%d read so far (Pulse 2 > Cancel Backup to stop)", gBackupFound);
    render_text(mainArea, (tRectangle){{boxX + margin, boxY + titleH + margin + 19.0}, {0.0, 13.0}}, line);
    set_rgb_colour((tRgb)RGB_GREY_2);
    render_rectangle(mainArea, (tRectangle){{boxX + margin, barY}, {barW, 8.0}});
    set_rgb_colour((tRgb)RGB_GREEN_ON);
    render_rectangle(mainArea, (tRectangle){{boxX + margin, barY}, {barW * gBackupAsked / P2_PATCH_SLOTS, 8.0}});
}

// ---- import and export - notes §10 ------------------------------------------------------------------------

static uint8_t gImport[P2_PATCH_SLOTS][P2_DUMP_LENGTH];

static void on_import_confirmed(bool confirmed) {
    char failed[1200];

    if (!confirmed) {
        return;
    }

    if (!p2_presets_store_all(gImport)) {
        snprintf(failed, sizeof(failed), "Could not write %s", p2_presets_path());
        show_alert("Import Presets", failed);
    }
}

static void confirm_import(int count, const char * from) {
    static char message[1400];

    if (count == 0) {
        snprintf(message, sizeof(message), "No Pulse 2 sounds found in %s", from);
        show_alert("Import Presets", message);
        return;
    }
    snprintf(message, sizeof(message), "Replace all 500 presets with the %d sound%s in %s? Slots it has no sound for become INIT.",
             count, (count == 1) ? "" : "s", from);
    show_confirm("Import Presets", message, "Replace", on_import_confirmed);
}

static void on_import_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        confirm_import(p2_presets_read_file(path, gImport), path);
    }
}

static void on_import_folder_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        confirm_import(p2_presets_read_folder(path, gImport), path);
    }
}

static void on_export_file_chosen(const char * path) {
    char message[1200];

    if ((path == NULL) || (path[0] == '\0')) {
        return;
    }

    if (!p2_presets_write_file(path)) {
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
    written = p2_presets_write_folder(path);

    if (written < P2_PATCH_SLOTS) {
        snprintf(message, sizeof(message), "Wrote %d of 500 files to %s", written, path);
        show_alert("Export Presets", message);
    }
}

void p2_draw_import_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_import_folder_chosen, "Import Presets from Folder");
    } else {
        open_file_browser_read(on_import_file_chosen);
    }
}

void p2_draw_export_presets(bool folder) {
    set_file_browser_start_directory_provider(browser_start);

    if (folder) {
        open_file_browser_folder(on_export_folder_chosen, "Export Presets to Folder");
    } else {
        open_file_browser_write(on_export_file_chosen, "Pulse2Alike Presets.syx");
    }
}

static void on_revert_confirmed(bool confirmed) {
    if (confirmed) {
        load_preset(gPreset);
    }
}

void p2_draw_revert_preset(void) {
    static char message[160];

    if (gPreset == 0) {
        return;
    }
    snprintf(message, sizeof(message), "Discard the edits and go back to P%03d \"%s\"?", gPreset, p2_presets_name(gPreset));
    show_confirm("Revert to Stored Preset", message, "Revert", on_revert_confirmed);
}

bool p2_draw_has_patch_file(void) {
    return strchr(gPatchPath, '/') != NULL;
}

static void save_to(const char * path) {
    char failed[1400];

    if ((gHost != NULL) && gHost->save(gUser, path)) {
        p2_draw_set_patch(path);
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

void p2_draw_save_patch(bool chooseFile) {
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
        p2_draw_set_patch("Init");
    }
}

void p2_draw_send_to_hardware(void) {
    if ((gHost != NULL) && (gHost->send != NULL) && (gUser != NULL)) {
        int result = gHost->send(gUser);

        if (result != eP2HardwareSent) {
            p2_draw_hardware_problem(result);
        }
    }
}

// ---- Store Sound to Pulse 2 Slot - notes §13: one flash write, always confirmed; P500 is never offered ---------

static int gHardwareStoreTo;

static void on_hardware_store_confirmed(bool confirmed) {
    static char message[160];
    int         result = eP2HardwareNoMidi;

    if (!confirmed || (gHost == NULL) || (gHost->storeToHardware == NULL) || (gUser == NULL)) {
        return;
    }
    result = gHost->storeToHardware(gUser, gHardwareStoreTo);

    if (result == eP2HardwareSent) {
        snprintf(message, sizeof(message), "Stored to the Pulse 2's P%03d.", gHardwareStoreTo);
        show_alert("Store Sound to Pulse 2 Slot", message);
        return;
    }
    p2_draw_hardware_problem(result);
}

static void on_hardware_store_slot(bool confirmed, uint32_t bank1Indexed, uint32_t location1Indexed) {
    static char  message[320];
    const char * name = ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";

    if (!confirmed) {
        return;
    }
    gHardwareStoreTo = slot_number(bank1Indexed, location1Indexed);

    if ((gHardwareStoreTo < 1) || (gHardwareStoreTo > P2_HARDWARE_LAST_STORE_SLOT)) {
        p2_draw_hardware_problem(eP2HardwareBadSlot);
        return;
    }
    snprintf(message, sizeof(message),
             "Store \"%s\" to P%03d on the Pulse 2? This writes the instrument's memory. The slot held \"%s\" at the last backup.",
             name, gHardwareStoreTo, p2_presets_name(gHardwareStoreTo));
    show_confirm("Store Sound to Pulse 2 Slot", message, "Store", on_hardware_store_confirmed);
}

void p2_draw_store_to_hardware_browser(void) {
    fill_slot_items();
    open_bank_browser("Store Sound to Pulse 2 Slot", "The Pulse 2 slot to store the sound into (P001-P499; P500 is the random generator).",
                      "Store...", gSlotItems, P2_HARDWARE_LAST_STORE_SLOT, NULL, 0, on_hardware_store_slot);
}

void p2_draw_set_link_busy(bool busy) {
    gLinkBusy = busy;
}

void p2_draw_hardware_problem(int result) {
    show_alert("Pulse 2", (result == eP2HardwareNotFound) ? "No MIDI port with \"Pulse\" in its name. Is the Pulse 2 connected by USB?"
               : (result == eP2HardwareBusy) ? "Another Pulse2Alike has the Pulse 2 (its Link is on), or a backup is running. Turn that off first."
               : (result == eP2HardwareBadSlot) ? "Only P001-P499 can be stored to: P500 is the Pulse 2's random sound generator."
               : "CoreMIDI would not send to the Pulse 2.");
}

void p2_draw_init_patch(void) {
    show_confirm("Init Patch", "Set every sound parameter to its default? No file is changed.", "Init", on_init_confirmed);
}

double p2_draw_value(uint32_t paramId) {
    return (paramId < MAX_PARAMS) ? gValue[paramId] : 0.0;
}

void p2_draw_edit(uint32_t paramId, double normalized) {
    if ((paramId < MAX_PARAMS) && (gHost != NULL)) {
        synthlib_panel_ui_set_value(paramId, normalized);
        gHost->edit(gUser, paramId, normalized);
    }
}

// ---- the name field - notes §6 ------------------------------------------------------------------------------

static const char * current_name(void) {
    return ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "";
}

const char * p2_draw_name(void) {
    return current_name();
}

static void on_rename(void * context, const char * name) {
    (void)context;

    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->rename(gUser, name);
    }
}

static void draw_name_field(double x) {
    gName.maxLength = P2_SOUND_NAME_LENGTH;
    gName.capitals  = true;
    gName.commit    = on_rename;
    synthlib_name_field_draw(&gName, mainArea, x, TITLE_Y + 2.0, PATCH_BUTTON_H, NAME_FIELD_SIZING, current_name());
}

// The File menu's Rename: the same edit as a press on the name
void p2_draw_rename(void) {
    synthlib_name_field_begin(&gName, current_name());
}

// ---- the arpeggiator's steps, on the ARP page - notes §7 ------------------------------------------------------

#define ARP_STEPS      (16)
#define STEPS_Y        (191.0)   // the second row of cards
#define STEPS_PAD      (5.0)     // inside their card
#define STEP_ROW_H     (17.0)
#define STEP_CELL_H    (14.0)

static const char *const kStepEvents[] = {"OFF", "SOFT", "NORM", "HARD", "EVEN", "ODD", "OCT+", "1ST", "RESET"};
static const char *const kStepTimes[]  = {"25%", "50%", "75%", "100%"};

const char * p2_draw_step_text(int field, int value) {
    return (field == 0) ? kStepEvents[value] : ((field == 1) ? kStepTimes[value] : ((value != 0) ? "ON" : "OFF"));
}

static tRectangle        gStepCell[ARP_STEPS][3];       // event, time, glide
static int               gStepMenuStep = -1, gStepMenuField = -1;

static int step_byte(int i) {
    long v = lround(gValue[kP2ParamArpStep1 + (uint32_t)i] * 127.0);

    return (int)((v < 0) ? 0 : ((v > 127) ? 127 : v));
}

static void draw_steps(void) {
    int    length = (int)lround(gValue[kP2ParamArpLength] * 15.0) + 1;
    double w      = (P2_CANVAS_W - (2.0 * MARGIN_X) - (2.0 * STEPS_PAD)) / ARP_STEPS;
    char   number[8];

    synthlib_panel_ui_draw_card((tRectangle){{MARGIN_X, STEPS_Y - 5.0}, {P2_CANVAS_W - (2.0 * MARGIN_X), 95.0}}, "STEPS", (tRgb)RGB_SECTION_PLAY);

    for (int i = 0; i < ARP_STEPS; i++) {
        int    b      = step_byte(i);
        int    event  = ((b & 0x0F) > 8) ? 8 : (b & 0x0F);
        double x      = MARGIN_X + STEPS_PAD + (i * w);
        tRgb   colour = (i < length) ? (tRgb){
            0.65, 0.65, 0.65
        }
                                                                : (tRgb)RGB_GREY_5;

        snprintf(number, sizeof(number), "%d", i + 1);
        set_rgb_colour((i < length) ? (tRgb)RGB_GREY_7 : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x + ((w - 3.0 - get_text_width(number, LABEL_H, eNoCache)) / 2.0) + 1.0, STEPS_Y + 18.0}, {0.0, LABEL_H}}, number);

        for (int f = 0; f < 3; f++) {
            gStepCell[i][f] = (tRectangle){{
                                               x, STEPS_Y + 33.0 + (f * STEP_ROW_H)
                                           }, {
                                               w - 3.0, STEP_CELL_H
                                           }
            };
        }

        synthlib_panel_ui_fitted_button(gStepCell[i][0], kStepEvents[event], colour, (tRgb)RGB_BLACK);
        synthlib_panel_ui_fitted_button(gStepCell[i][1], kStepTimes[(b >> 4) & 3], colour, (tRgb)RGB_BLACK);
        synthlib_panel_ui_fitted_button(gStepCell[i][2], (b & 0x40) ? "GLIDE" : "-", ((b & 0x40) && (i < length)) ? (tRgb)RGB_GREEN_ON : colour, (tRgb)RGB_BLACK);
    }
}


#define CLIP_COLOUR    {1.0, 0.15, 0.1}

// ---- SynthLib's panel ---------------------------------------------------------------------------------------
// The sections, tabs, envelopes and value menus are SynthLib's synthlibPanelUi; what follows is Pulse2Alike's own part

void p2_draw_set_mouse(double x, double y) {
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
        snprintf(name, sizeof(name), "P%03d%s", gPreset, gPresetEdited ? "*" : "");
        set_rgb_colour(gPresetEdited ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{gName.rect.coord.x + gName.rect.size.w + 8.0, TITLE_Y + 4.0}, {0.0, 11.0}}, name);
    } else if (base != NULL) {
        snprintf(name, sizeof(name), "%s", base + 1);

        if ((strlen(name) > 4) && (strcmp(name + strlen(name) - 4, ".syx") == 0)) {
            name[strlen(name) - 4] = '\0';
        }
        x = gName.rect.coord.x + gName.rect.size.w + 8.0;

        while ((name[0] != '\0') && (x + get_text_width(name, 11.0, eNoCache) > P2_CANVAS_W - MARGIN_X)) {
            name[strlen(name) - 1] = '\0';
        }
        set_rgb_colour((tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, name);
    }
}

static void draw_before(void * user) {
    (void)user;
    // the clip lamp just after the title, and nothing to its right may start before it ends
    tRectangle clipRect = {{MARGIN_X + get_text_width("Pulse2Alike", 18.0, eNoCache) + 10.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}};

    synthlib_panel_ui_fitted_button(clipRect, "CLIP", gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_levels();
    draw_patch_bar(clipRect.coord.x + clipRect.size.w + (3.0 * PATCH_BUTTON_GAP));
}

static tSynthLibPanelUi gPanelUi;   // below

static bool arp_page(void) {
    return (gPanelUi.pages != NULL) && (strcmp(gPanelUi.pages[synthlib_panel_ui_page()].title, "ARP") == 0);
}

static void draw_after(void * user) {
    (void)user;

    if (arp_page()) {
        draw_steps();
    }
}

static void step_edit(void * user, int i, int b) {
    synthlib_panel_ui_edit(user, kP2ParamArpStep1 + (uint32_t)i, b / 127.0);
}

static void step_chosen(void * user, int choice) {
    int b = step_byte(gStepMenuStep);

    b             = (gStepMenuField == 0) ? ((b & ~0x0F) | choice) : ((b & ~0x30) | (choice << 4));
    step_edit(user, gStepMenuStep, b);
    gStepMenuStep = -1;
}

// A press on a step: Event and Time open their lists, Glide toggles at once
static bool step_press(void * user, tCoord at) {
    for (int i = 0; i < ARP_STEPS; i++) {
        for (int f = 0; f < 3; f++) {
            if (!within_rectangle(at, draw_button_bounds(gStepCell[i][f]))) {
                continue;
            }

            if (f == 2) {
                step_edit(user, i, step_byte(i) ^ 0x40);
                return true;
            }
            gStepMenuStep  = i;
            gStepMenuField = f;
            synthlib_panel_ui_open_menu(gStepCell[i][f], (f == 0) ? kStepEvents : kStepTimes, (f == 0) ? 9 : 4, 1, 0.0, step_chosen, at);
            return true;
        }
    }

    return false;
}

// notes §10: a press on the name edits it; anywhere else while editing keeps the edit, then acts as usual
static bool press(void * user, tCoord at) {
    if (arp_page() && step_press(user, at)) {
        return true;
    }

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
        p2_draw_load_preset_browser();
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

    if (paramId != kP2ParamHwLink) {
        return NULL;
    }
    return gLinkBusy ? "BUSY" : NULL;
}

static void tick(void) {
    draw_backup_progress();
    SYNTHLIB_UPDATE_TICK("Pulse2Alike", "chrispurusha/AllAlike");
}

static tSynthLibPanelUi gPanelUi = {
    .product     = "Pulse2Alike",
    .canvasWidth = P2_CANVAS_W,
    .tabsTop     = TAB_Y,
    .sectionsTop = PAGE_Y,
    .cards       = true,
    .paramCount  = kP2ParamCount,
    .envSeconds  = p2_env_view_seconds,
    .envLevel    = p2_env_view_level,
    .tick        = tick,
    .front       = &gP2FrontPanel,
    .frontPage   = P2_FRONT_PAGE,
    .hooks       = {
        .drawBefore = draw_before, .drawAfter = draw_after, .press = press, .release = release, .key = key, .warning = warning,
    },
};

// The pages, and the hooks that turn a dial's value into its text, before the panel starts
void p2_draw_init(const tP2Page * pages, uint32_t pageCount, tP2UnitText units, tP2DialDisplay display) {
    gPanelUi.pages         = pages;
    gPanelUi.pageCount     = pageCount;
    gPanelUi.menuBar       = p2_menu_bar();
    gPanelUi.hooks.units   = units;
    gPanelUi.hooks.display = display;
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kP2ParamCount; i++) {
        synthlib_panel_ui_set_steps(i, gP2Params[i].stepCount);
    }
}
