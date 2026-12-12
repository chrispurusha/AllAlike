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

#include "p2Menu.h"
#include "p2Params.h"
#include "p2Patch.h"
#include "p2Prefs.h"

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH               alike_font_path()     // tools/windows/alikeWin.c: Arial from the Windows fonts folder
#else
#define FONT_PATH               "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif
#define FONT_PRELOAD_SIZE       (16.0)

#define DOUBLE_CLICK_S          (0.4)           // notes §14
#define DRAG_FINE               (0.25)          // notes §16
#define DRAG_PIXELS             (200.0)         // a dial from end to end
#define MAX_PARAMS              (kP2ParamCount) // every parameter, however many there come to be
#define UNITY_COLOUR            {1.0, 0.78, 0.25} // notes §17: the one gold every Alike marks 1:1 with
#define MAX_PLACED              (64)
#define MAX_PAGES               (16)
#define MARGIN_X                (16.0)
#define TITLE_Y                 (30.0)       // below the menu bar
#define TAB_Y                   (58.0)
#define TAB_H                   (14.0)
#define TAB_GAP                 (6.0)
#define TAB_PAD                 (4.0)        // either side of a tab's title
#define PAGE_Y                  (90.0)
#define ROW_H                   (112.0)
#define SECTION_GAP             (16.0)
#define CONTROL_W               (58.0)
#define DIAL_SIZE               (40.0)
#define LABEL_H                 (11.0)
#define LABEL_CLEAR             (4.0)      // between one control's text and the next's
#define LABEL_MIN_H             (7.0)
#define HEADING_TO_DIAL         (34.0)
#define ENV_COLUMNS             (3)        // notes §19: an envelope's drawing, in control columns
#define BUTTON_H                (12.0)
#define PATCH_BUTTON_H          (14.0)
#define PATCH_BUTTON_GAP        (6.0)
#define PATCH_ABOVE_TAB         (2)                // AMP: the patch bar starts above it
#define NAME_FIELD_SIZING       "WWWWWWWWWWWWWW"   // P2_SOUND_NAME_LENGTH of the widest capital
#define MENU_BG                 {0.22, 0.22, 0.25}
#define MENU_MAX                (32)
#define MENU_CELL_W             (96.0)
#define MENU_ROWS_PER_COLUMN    (8)
#define OPENING_RELEASE_SLOP    (4.0)     // notes §12: how far the pointer may move and still be the opening click

typedef struct {
    const tP2Control * control;
    const tP2Section * section;
    tRectangle         dial;          // the dial's square; a choice's button sits across its middle
    double             x;             // the control's column
} tPlaced;

typedef struct {
    const tP2Section * section;
    double             x, y, w;
    tRectangle         envelope;    // notes §19: its drawing, when the section has one
} tPlacedSection;

static const tP2Page *        gPages;
static uint32_t               gPageCount;
static uint32_t               gPage;
static double                 gValue[MAX_PARAMS];     // normalized, as the host holds them
static double                 gDefault[MAX_PARAMS];   // notes §14: what a double-click puts a dial back to
static bool                   gHasDefault[MAX_PARAMS];
static int32_t                gUnityStep[MAX_PARAMS]; // notes §17: a dial's one-to-one step, 0 for none
static const void *           gLastPressed;           // notes §14: the dial pressed last, and when
static double                 gLastPressAt;
static bool                   gFontReady;
static tCoord                 gMouse;

static tPlaced                gPlaced[MAX_PLACED];
static uint32_t               gPlacedCount;
static tPlacedSection         gPlacedSections[MAX_PLACED];
static const tPlacedSection * gEnvGrabbed;   // notes §19: the envelope whose point is being dragged, and which
static int                    gEnvPoint   = -1;
static tCoord                 gEnvGrabAt;
static uint32_t               gPlacedSectionCount;
static tRectangle             gTabs[MAX_PAGES];

// the dial being dragged; its value runs unrounded while it moves
static const tP2Control *     gGrabbed;
static double                 gGrabValue;
static tRectangle             gGrabDial;        // the grabbed dial's square, for a rotary drag

// notes §2: the open value menu - which control it sets, and what was chosen
static const tP2Control *     gMenuFor;
static int                    gMenuChoice = -1;
static tMenuItem              gMenuItems[MENU_MAX + 1];

// notes §4: the patch bar
static const tP2PatchHost *   gHost;
static void *                 gUser;
static char                   gPatchPath[1024];
static int                    gPreset;
static bool                   gOpeningClick; // notes §12: the press that opened a menu, until its release
static tCoord                 gOpeningAt;
static bool                   gLinkBusy;
static bool                   gBackupRunning;
static int                    gBackupAsked, gBackupFound;
static bool                   gPresetEdited;
static tRectangle             gPrevRect, gNextRect, gLoadRect, gNameRect;

// notes §1 (SynthLib buttonPress.h): lit while held, acts on the release
static tRectangle draw_held_button(const tRectangle * rect, const char * text, tRgb colour) {
    return draw_button(mainArea, *rect, text, synthlib_button_held(rect) ? synthlib_button_held_colour(colour) : colour);
}

// notes §6: the sound's name, edited in place as SynthPatchLibEdit's program name is
static struct {
    bool     active;
    char     buffer[P2_SOUND_NAME_LENGTH + 1];
    uint32_t cursor;
}                             gNameEdit;

static void menu_action(int index) {
    gMenuChoice = index;
}

static void mouse_coord(tCoord * coord) {
    if (coord != NULL) {
        *coord = gMouse;
    }
}

static bool pointer_captured(void) {
    return gGrabbed != NULL;
}

void p2_draw_init(void) {
    synthlib_host_init((tSynthLibHost){.mouseCoord = mouse_coord, .pointerCaptured = pointer_captured});
    synthlib_popups_set_menu_bar(p2_menu_bar(), p2_menu_bar_rect);
    gFontReady = preload_glyph_textures(FONT_PATH, FONT_PRELOAD_SIZE);
}

void p2_draw_set_pages(const tP2Page * pages, uint32_t count) {
    gPages     = pages;
    gPageCount = (count < MAX_PAGES) ? count : MAX_PAGES;

    if (gPage >= gPageCount) {
        gPage = 0;
    }
}

void p2_draw_set_value(uint32_t paramId, double normalized) {
    if (paramId < MAX_PARAMS) {
        gValue[paramId] = normalized;
    }
}

// notes §14: a parameter's default, from the plug-in's table
void p2_draw_set_default(uint32_t paramId, double normalized) {
    if (paramId < MAX_PARAMS) {
        gDefault[paramId]    = normalized;
        gHasDefault[paramId] = true;
    }
}

// notes §17: a keyboard-tracking dial's one-to-one step: marked, and what a double-click goes back to
void p2_draw_set_unity(uint32_t paramId, int32_t step, int32_t steps) {
    if (paramId < MAX_PARAMS) {
        gUnityStep[paramId] = step;
        p2_draw_set_default(paramId, (double)step / (double)steps);
    }
}

// notes §14: a second press on the same dial within DOUBLE_CLICK_S
static bool double_clicked(const void * control) {
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    double          seconds = (double)now.tv_sec + ((double)now.tv_nsec * 1e-9);
    bool            again   = (control == gLastPressed) && ((seconds - gLastPressAt) < DOUBLE_CLICK_S);

    gLastPressed = again ? NULL : control;
    gLastPressAt = seconds;
    return again;
}

void p2_draw_set_mouse(double x, double y) {
    gMouse.x = x;
    gMouse.y = y;
    (void)handle_file_browser_mouse_move(gMouse);
    (void)handle_bank_browser_mouse_move(gMouse);   // its scrollbar drags only while it hears the mouse move
}

bool p2_draw_menu_active(void) {
    return gContextMenu.active || synthlib_popups_modal_active();
}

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
        gValue[paramId] = normalized;
        gHost->edit(gUser, paramId, normalized);
    }
}

// ---- the name field - notes §6 ------------------------------------------------------------------------------

static void draw_name_field(double x) {
    const char * shown = gNameEdit.active ? gNameEdit.buffer : (((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "");

    gNameRect = (tRectangle){{
                                 x, TITLE_Y + 2.0
                             }, {
                                 get_text_width(NAME_FIELD_SIZING, PATCH_BUTTON_H, eNoCache), PATCH_BUTTON_H
                             }
    };
    draw_button(mainArea, gNameRect, shown, gNameEdit.active ? (tRgb){0.88, 0.88, 0.88}
                                                                                        : (tRgb)RGB_GREY_7);

    if (gNameEdit.active) {
        char   before[P2_SOUND_NAME_LENGTH + 1];
        double cursorX, top = gNameRect.coord.y + DRAW_BUTTON_MARGIN;

        snprintf(before, sizeof(before), "%.*s", (int)gNameEdit.cursor, gNameEdit.buffer);
        cursorX = gNameRect.coord.x + DRAW_BUTTON_MARGIN + get_text_width(before, PATCH_BUTTON_H, eNoCache);
        set_rgb_colour((tRgb)RGB_BLACK);
        render_line(mainArea, (tCoord){cursorX, top}, (tCoord){cursorX, top + PATCH_BUTTON_H}, 1.0);
    }
}

static void name_edit_begin(void) {
    snprintf(gNameEdit.buffer, sizeof(gNameEdit.buffer), "%s", ((gHost != NULL) && (gUser != NULL)) ? gHost->name(gUser) : "");
    gNameEdit.cursor = (uint32_t)strlen(gNameEdit.buffer);
    gNameEdit.active = true;
}

static void name_edit_commit(void) {
    gNameEdit.active = false;

    if ((gHost != NULL) && (gUser != NULL)) {
        gHost->rename(gUser, gNameEdit.buffer);
    }
}

// Return keeps it, Escape drops it; the instrument's names are capitals, so typing is too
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

    if ((glfwKey != GLFW_KEY_UNKNOWN) || (codepoint < 0x20u) || (codepoint > 0x7Eu) || (len >= P2_SOUND_NAME_LENGTH)) {
        return glfwKey != GLFW_KEY_UNKNOWN;   // an editing key with no meaning here is still the field's
    }
    memmove(&gNameEdit.buffer[gNameEdit.cursor + 1], &gNameEdit.buffer[gNameEdit.cursor], len - gNameEdit.cursor + 1);
    gNameEdit.buffer[gNameEdit.cursor++] = (char)toupper((int)codepoint);
    return true;
}

// ---- the arpeggiator's steps, on the ARP page - notes §7 ------------------------------------------------------

#define ARP_STEPS      (16)
#define STEPS_Y        (210.0)
#define STEP_ROW_H     (17.0)
#define STEP_CELL_H    (14.0)

static const char *const kStepEvents[] = {"OFF", "SOFT", "NORM", "HARD", "EVEN", "ODD", "OCT+", "1ST", "RESET"};
static const char *const kStepTimes[]  = {"25%", "50%", "75%", "100%"};
static tRectangle        gStepCell[ARP_STEPS][3];       // event, time, glide
static int               gStepMenuStep = -1, gStepMenuField = -1;

static bool arp_page(void) {
    return (gPageCount > 0) && (strcmp(gPages[gPage].title, "ARP") == 0);
}

static int step_byte(int i) {
    long v = lround(gValue[kP2ParamArpStep1 + (uint32_t)i] * 127.0);

    return (int)((v < 0) ? 0 : ((v > 127) ? 127 : v));
}

static void fitted_button(tRectangle r, const char * text, tRgb colour);

static void draw_steps(void) {
    int    length = (int)lround(gValue[kP2ParamArpLength] * 15.0) + 1;
    double w      = (P2_CANVAS_W - (2.0 * MARGIN_X)) / ARP_STEPS;
    char   number[8];

    set_rgb_colour((tRgb)RGB_WHITE);
    render_text(mainArea, (tRectangle){{MARGIN_X, STEPS_Y}, {0.0, 12.0}}, "STEPS");
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_line(mainArea, (tCoord){MARGIN_X, STEPS_Y + 15.0}, (tCoord){P2_CANVAS_W - MARGIN_X, STEPS_Y + 15.0}, 1.0);

    for (int i = 0; i < ARP_STEPS; i++) {
        int    b      = step_byte(i);
        int    event  = ((b & 0x0F) > 8) ? 8 : (b & 0x0F);
        double x      = MARGIN_X + (i * w);
        tRgb   colour = (i < length) ? (tRgb){
            0.65, 0.65, 0.65
        }
                                                                : (tRgb)RGB_GREY_5;

        snprintf(number, sizeof(number), "%d", i + 1);
        set_rgb_colour((i < length) ? (tRgb)RGB_GREY_7 : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x, STEPS_Y + 20.0}, {0.0, LABEL_H}}, number);

        for (int f = 0; f < 3; f++) {
            gStepCell[i][f] = (tRectangle){{
                                               x, STEPS_Y + 34.0 + (f * STEP_ROW_H)
                                           }, {
                                               w - 3.0, STEP_CELL_H
                                           }
            };
        }

        fitted_button(gStepCell[i][0], kStepEvents[event], colour);
        fitted_button(gStepCell[i][1], kStepTimes[(b >> 4) & 3], colour);
        fitted_button(gStepCell[i][2], (b & 0x40) ? "GLIDE" : "-", ((b & 0x40) && (i < length)) ? (tRgb)RGB_GREEN_ON : colour);
    }
}

static void step_edit(int i, int b, tP2Edit * edit) {
    edit->paramId                          = kP2ParamArpStep1 + (uint32_t)i;
    edit->normalized                       = b / 127.0;
    gValue[kP2ParamArpStep1 + (uint32_t)i] = edit->normalized;
}

// A press on a step: Event and Time open their lists, Glide toggles at once
static bool step_press(double x, double y, tP2Edit * edit) {
    for (int i = 0; i < ARP_STEPS; i++) {
        for (int f = 0; f < 3; f++) {
            if (!within_rectangle((tCoord){x, y}, draw_button_bounds(gStepCell[i][f]))) {
                continue;
            }

            if (f == 2) {
                step_edit(i, step_byte(i) ^ 0x40, edit);
                return true;
            }
            int count = (f == 0) ? 9 : 4;

            for (int k = 0; k < count; k++) {
                gMenuItems[k] = (tMenuItem){
                    .label = (f == 0) ? kStepEvents[k] : kStepTimes[k], .colour = (tRgb)MENU_BG, .action = menu_action, .param = (uint32_t)k
                };
            }

            gMenuItems[count] = (tMenuItem){
                .label = NULL, .action = NULL
            };
            gMenuFor          = NULL;
            gMenuChoice       = -1;
            gStepMenuStep     = i;
            gStepMenuField    = f;
            open_context_menu(below_rect(gStepCell[i][f]), gMenuItems, 1, 0.0);
            gOpeningClick     = true;
            gOpeningAt        = (tCoord){
                x, y
            };
            return true;
        }
    }

    return false;
}

// A button whose label is shrunk to fit it (a mod target's name is wider than its box)

#define CLIP_COLOUR         {1.0, 0.15, 0.1}
#define LINK_WARN_COLOUR    {0.85, 0.6, 0.15}

// ../Docs/panel-layout.md: a choice of two is a button that flips on the release, not a menu
static bool is_toggle(const tP2Control * c) {
    return (c->kind == eP2ControlChoice) && (c->steps == 1) && (c->names != NULL);
}

// a name that says the thing is not happening
static bool off_name(const char * name) {
    return (strcasecmp(name, "OFF") == 0) || (strcasecmp(name, "REST") == 0) || (strcasecmp(name, "BYPASS") == 0);
}

// one that can be off is lit when it is not, its colour dimmed when it is; any other two keep their colour
static bool is_off_on(const tP2Control * c) {
    return is_toggle(c) && (off_name(c->names[0]) || off_name(c->names[1]));
}

static void fitted_button_text(tRectangle r, const char * text, tRgb colour, tRgb textColour) {
    double h = r.size.h;

    while ((h > LABEL_MIN_H) && (get_text_width(text, h, eNoCache) > r.size.w)) {
        h -= 0.5;
    }
    // where draw_button puts its own label: the box grows by its margin all round, the text starts a margin in
    draw_button(mainArea, r, "", colour);
    set_rgb_colour(textColour);
    render_text(mainArea, (tRectangle){{r.coord.x + DRAW_BUTTON_MARGIN, r.coord.y + DRAW_BUTTON_MARGIN + ((r.size.h - h) / 2.0)}, {0.0, h}}, text);
}

static void fitted_button(tRectangle r, const char * text, tRgb colour) {
    fitted_button_text(r, text, colour, (tRgb)RGB_BLACK);
}

static int32_t step_of(const tP2Control * c) {
    long step = lround(gValue[c->paramId] * c->steps);

    return (int32_t)((step < 0) ? 0 : ((step > c->steps) ? c->steps : step));
}

// notes §19: what SynthLib's envelope view reads the dials through
static double env_value(uint32_t paramId, void * user) {
    (void)user;
    return (paramId < MAX_PARAMS) ? gValue[paramId] : 0.0;
}

static int32_t env_steps(uint32_t paramId, void * user) {
    (void)user;
    return (paramId < kP2ParamCount) ? gP2Params[paramId].stepCount : 127;
}

static const tEnvValues kEnvValues = {
    env_value, p2_env_view_seconds, p2_env_view_level, env_steps, NULL
};

static const tPlacedSection * envelope_at(tCoord at, int * point) {
    for (uint32_t s = 0; s < gPlacedSectionCount; s++) {
        const tPlacedSection * ps = &gPlacedSections[s];

        if (ps->section->envelope != NULL) {
            int p = synthlib_envelope_hit(ps->envelope, ps->section->envelope, &kEnvValues, at);

            if (p >= 0) {
                *point = p;
                return ps;
            }
        }
    }

    return NULL;
}

// notes §3: sections flow left to right and wrap onto a new row when the next would not fit
static void layout(void) {
    gPlacedCount        = 0;
    gPlacedSectionCount = 0;

    if ((gPages == NULL) || (gPage >= gPageCount)) {
        return;
    }
    const tP2Page * page = &gPages[gPage];
    double          x    = MARGIN_X;
    double          y    = PAGE_Y;

    for (uint32_t s = 0; (s < page->count) && (gPlacedSectionCount < MAX_PLACED); s++) {
        const tP2Section * section = &page->sections[s];
        uint32_t           columns = (section->envelope != NULL) ? ENV_COLUMNS : 0;
        double             w       = (section->count + columns) * CONTROL_W;

        if ((x > MARGIN_X) && ((x + w) > (P2_CANVAS_W - MARGIN_X))) {
            x  = MARGIN_X;
            y += ROW_H;
        }
        gPlacedSections[gPlacedSectionCount++] = (tPlacedSection){
            section, x, y, w, {{
                                   x, y + 22.0
                               }, {
                                   (columns * CONTROL_W) - 10.0, HEADING_TO_DIAL + DIAL_SIZE + 12.0 - 22.0
                               }
            }
        };

        for (uint32_t i = 0; (i < section->count) && (gPlacedCount < MAX_PLACED); i++) {
            double cx = x + ((i + columns) * CONTROL_W);

            if (section->controls[i].kind == eP2ControlGap) {
                continue;
            }
            gPlaced[gPlacedCount++] = (tPlaced){
                &section->controls[i], section,
                {{
                     cx + ((CONTROL_W - DIAL_SIZE) / 2.0), y + HEADING_TO_DIAL
                 }, {
                     DIAL_SIZE, DIAL_SIZE
                 }
                },
                cx
            };
        }

        x += w + SECTION_GAP;
    }
}

static void value_text(const tP2Control * c, char * out, size_t len) {
    int32_t step = step_of(c);

    if (c->names != NULL) {
        snprintf(out, len, "%s", c->names[step]);
    } else {
        snprintf(out, len, "%d", (int)lround(c->plainMin + step));
    }
}

// Each title is measured at the height draw_button draws it (TAB_H), centred with TAB_PAD each side; if the tabs
// would run past the panel, the padding shrinks so they fit (TiAlike has twelve)
static void draw_tabs(void) {
    double   x     = MARGIN_X;
    double   textW[MAX_PAGES];
    double   total = 0.0;
    double   pad   = TAB_PAD;
    uint32_t p     = 0;

    for (p = 0; (p < gPageCount) && (p < MAX_PAGES); p++) {
        textW[p] = get_text_width(gPages[p].title, TAB_H, eNoCache);
        total   += textW[p] + (2.0 * DRAW_BUTTON_MARGIN) + ((p > 0) ? TAB_GAP : 0.0);
    }

    if ((p > 0) && ((total + (2.0 * pad * p)) > (P2_CANVAS_W - (2.0 * MARGIN_X)))) {
        pad = fmax(0.0, ((P2_CANVAS_W - (2.0 * MARGIN_X)) - total) / (2.0 * p));
    }

    for (p = 0; (p < gPageCount) && (p < MAX_PAGES); p++) {
        double w      = textW[p] + (2.0 * pad);
        tRgb   colour = (p == gPage) ? (tRgb)RGB_GREEN_ON : (tRgb)RGB_GREY_7;

        gTabs[p] = (tRectangle){{
                                    x, TAB_Y
                                }, {
                                    w, TAB_H
                                }
        };
        draw_held_button(&gTabs[p], "", colour);
        set_rgb_colour(contrasting_text_colour(colour));
        render_text(mainArea, (tRectangle){{x + DRAW_BUTTON_MARGIN + pad, TAB_Y + DRAW_BUTTON_MARGIN}, {0.0, TAB_H}}, gPages[p].title);
        x       += w + TAB_GAP;
    }
}

// A label or a value, drawn smaller where it would run into the next control's
static void fitted_text(double x, double y, const char * text) {
    double h = LABEL_H;

    while ((h > LABEL_MIN_H) && (get_text_width(text, h, eNoCache) > (CONTROL_W - LABEL_CLEAR))) {
        h -= 0.5;
    }
    render_text(mainArea, (tRectangle){{x, y + (LABEL_H - h)}, {0.0, h}}, text);
}

void p2_draw_frame(int pixelWidth, int pixelHeight) {
    char       text[64];

    if ((pixelWidth <= 0) || (pixelHeight <= 0)) {
        return;
    }
    render_backend_set_surface(pixelWidth, pixelHeight);
    set_render_width(pixelWidth);
    set_render_height(pixelHeight);
    gGlobalGuiScale = (double)pixelWidth / P2_CANVAS_W;
    render_backend_clear((tRgb)RGB_BACKGROUND_GREY);

    if (!gFontReady) {
        render_backend_flush();
        return;
    }
    set_rgb_colour((tRgb){0.95, 0.95, 0.97});
    render_text(mainArea, (tRectangle){{MARGIN_X, TITLE_Y}, {0.0, 18.0}}, "Pulse2Alike");
    // the clip lamp just after the title, and nothing to its right may start before it ends
    tRectangle clipRect = {{MARGIN_X + get_text_width("Pulse2Alike", 18.0, eNoCache) + 10.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}};
    double     clipEnd  = clipRect.coord.x + clipRect.size.w + (3.0 * PATCH_BUTTON_GAP);

    fitted_button_text(clipRect, "CLIP", gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                       gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
    draw_tabs();
    draw_levels();
    layout();
    {
        char         name[160];
        const char * base = strrchr(gPatchPath, '/');
        double       x;

        x         = fmax(clipEnd, (gPageCount > PATCH_ABOVE_TAB) ? gTabs[PATCH_ABOVE_TAB].coord.x : MARGIN_X);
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
            render_text(mainArea, (tRectangle){{gNameRect.coord.x + gNameRect.size.w + 8.0, TITLE_Y + 4.0}, {0.0, 11.0}}, name);
        } else if (base != NULL) {
            snprintf(name, sizeof(name), "%s", base + 1);

            if ((strlen(name) > 4) && (strcmp(name + strlen(name) - 4, ".syx") == 0)) {
                name[strlen(name) - 4] = '\0';
            }
            x = gNameRect.coord.x + gNameRect.size.w + 8.0;

            while ((name[0] != '\0') && (x + get_text_width(name, 11.0, eNoCache) > P2_CANVAS_W - MARGIN_X)) {
                name[strlen(name) - 1] = '\0';
            }
            set_rgb_colour((tRgb)RGB_GREY_5);
            render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, name);
        }
    }

    for (uint32_t s = 0; s < gPlacedSectionCount; s++) {
        tPlacedSection * ps = &gPlacedSections[s];

        set_rgb_colour((tRgb)RGB_WHITE);
        render_text(mainArea, (tRectangle){{ps->x, ps->y}, {0.0, 12.0}}, ps->section->title);
        set_rgb_colour((tRgb)RGB_GREY_5);
        render_line(mainArea, (tCoord){ps->x, ps->y + 15.0}, (tCoord){ps->x + ps->w - 6.0, ps->y + 15.0}, 1.0);

        if (ps->section->envelope != NULL) {   // notes §19
            int  hover = -1;
            bool held  = (gEnvGrabbed != NULL) && (gEnvGrabbed->section == ps->section);

            if (!held && (gEnvGrabbed == NULL) && (envelope_at(gMouse, &hover) != ps)) {
                hover = -1;
            }
            synthlib_envelope_draw(ps->envelope, ps->section->envelope, &kEnvValues,
                                   (tRgb){ps->section->colour[0], ps->section->colour[1], ps->section->colour[2]}, hover, held ? gEnvPoint : -1);
        }
    }

    for (uint32_t i = 0; i < gPlacedCount; i++) {
        tPlaced *          pc     = &gPlaced[i];
        const tP2Control * c      = pc->control;
        tRgb               colour = {pc->section->colour[0], pc->section->colour[1], pc->section->colour[2]};

        set_rgb_colour((tRgb)RGB_GREY_7);
        fitted_text(pc->x, pc->dial.coord.y - 14.0, c->label);
        value_text(c, text, sizeof(text));

        if (is_off_on(c)) {   // ../Docs/panel-layout.md: lit when on, its colour dimmed when off
            bool on  = !off_name(c->names[(step_of(c) > 0) ? 1 : 0]);
            tRgb lit = on ? colour : synthlib_button_off_colour(colour);

            // notes §8: Link on while another instance has the instrument - amber, saying so
            if (on && (c->paramId == kP2ParamHwLink) && gLinkBusy) {
                lit = (tRgb)LINK_WARN_COLOUR;
                snprintf(text, sizeof(text), "%s", "BUSY");
            }
            lit = synthlib_button_held(pc) ? synthlib_button_held_colour(lit) : lit;
            fitted_button_text((tRectangle){{pc->x, pc->dial.coord.y + ((DIAL_SIZE - BUTTON_H) / 2.0)}, {CONTROL_W - 6.0, BUTTON_H}}, text, lit, on ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);
        } else if (c->kind == eP2ControlChoice) {
            fitted_button((tRectangle){{pc->x, pc->dial.coord.y + ((DIAL_SIZE - BUTTON_H) / 2.0)}, {CONTROL_W - 6.0, BUTTON_H}}, text, synthlib_button_held(pc) ? synthlib_button_held_colour(colour) : colour);
        } else {
            if ((gUnityStep[c->paramId] > 0) && (step_of(c) == gUnityStep[c->paramId])) {   // notes §17
                colour = (tRgb)UNITY_COLOUR;
            }
            render_dial(mainArea, pc->dial, (uint32_t)step_of(c), (uint32_t)c->steps + 1u, 0, colour);
            set_rgb_colour((tRgb)RGB_WHITE);
            fitted_text(pc->x, pc->dial.coord.y + DIAL_SIZE + 6.0, text);
        }
    }

    if (arp_page()) {
        draw_steps();
    }
    render_menu_bar(p2_menu_bar(), p2_menu_bar_rect());
    SYNTHLIB_UPDATE_TICK("Pulse2Alike", "chrispurusha/AllAlike");
    synthlib_popups_tick();
    draw_backup_progress();
    synthlib_popups_render();  // menus, the file browser and dialogues, front-most last
    render_backend_flush();
}

static const tPlaced * hit(double x, double y) {
    for (uint32_t i = 0; i < gPlacedCount; i++) {
        tPlaced * pc = &gPlaced[i];

        if ((x >= pc->x) && (x < pc->x + CONTROL_W) && (y >= pc->dial.coord.y - 16.0) && (y < pc->dial.coord.y + DIAL_SIZE + 20.0)) {
            return pc;
        }
    }

    return NULL;
}

static void open_value_menu(const tPlaced * pc) {
    const tP2Control * c       = pc->control;
    int                count   = (c->steps + 1 < MENU_MAX) ? (c->steps + 1) : MENU_MAX;
    uint32_t           columns = (uint32_t)((count + MENU_ROWS_PER_COLUMN - 1) / MENU_ROWS_PER_COLUMN);

    for (int i = 0; i < count; i++) {
        gMenuItems[i] = (tMenuItem){
            .label = c->names[i], .colour = (tRgb)MENU_BG, .action = menu_action, .param = (uint32_t)i
        };
    }

    gMenuItems[count] = (tMenuItem){
        .label = NULL, .action = NULL
    };
    gMenuFor          = c;
    gMenuChoice       = -1;
    open_context_menu(below_rect(pc->dial), gMenuItems, columns, MENU_CELL_W);
}

// notes §1
bool p2_draw_press(double x, double y, tP2Edit * edit, bool * grabbed) {
    *grabbed       = false;
    edit->paramId  = UINT32_MAX;
    edit->paramId2 = UINT32_MAX;

    // notes §5: the popups first, front to back - a dialogue or the file browser takes every press, a menu the
    // presses on it, the menu bar its own; a press anywhere else while a menu is open only closes it
    if (synthlib_popups_dispatch_click((tCoord){x, y}, mouseButtonLeftDown)) {
        return true;
    }

    if (gContextMenu.active) {
        close_context_menu();
        gMenuFor = NULL;
        return true;
    }

    // notes §6: a press on the name edits it; anywhere else while editing keeps the edit, then acts as usual
    if (within_rectangle((tCoord){x, y}, draw_button_bounds(gNameRect))) {
        if (!gNameEdit.active) {
            name_edit_begin();
        }
        return true;
    }

    if (gNameEdit.active) {
        name_edit_commit();
    }

    if (within_rectangle((tCoord){x, y}, draw_button_bounds(gPrevRect))) {
        synthlib_button_press(&gPrevRect);
        return true;
    }

    if (within_rectangle((tCoord){x, y}, draw_button_bounds(gNextRect))) {
        synthlib_button_press(&gNextRect);
        return true;
    }

    if (within_rectangle((tCoord){x, y}, draw_button_bounds(gLoadRect))) {
        synthlib_button_press(&gLoadRect);
        return true;
    }

    for (uint32_t p = 0; p < gPageCount; p++) {
        if (within_rectangle((tCoord){x, y}, draw_button_bounds(gTabs[p]))) {
            synthlib_button_press(&gTabs[p]);
            return true;
        }
    }

    if (arp_page() && step_press(x, y, edit)) {
        return true;
    }
    layout();

    int                    point = -1;
    const tPlacedSection * env   = envelope_at((tCoord){x, y}, &point);

    if (env != NULL) {   // notes §19: the point follows the pointer, which stays in view
        gEnvGrabbed = env;
        gEnvPoint   = point;
        gEnvGrabAt  = (tCoord){
            x, y
        };
        *grabbed    = true;
        return true;
    }
    const tPlaced *        pc    = hit(x, y);

    if (pc == NULL) {
        return false;
    }

    if (is_toggle(pc->control)) {   // flips on the release
        synthlib_button_press(pc);
        return true;
    }

    if (pc->control->kind == eP2ControlChoice) {
        open_value_menu(pc);
        gOpeningClick = true;
        gOpeningAt    = (tCoord){
            x, y
        };
        return true;
    }

    if (double_clicked(pc->control) && gHasDefault[pc->control->paramId]) {   // notes §14
        edit->paramId         = pc->control->paramId;
        edit->normalized      = gDefault[pc->control->paramId];
        gValue[edit->paramId] = edit->normalized;
        return true;
    }
    gGrabbed   = pc->control;
    gGrabValue = gValue[pc->control->paramId];
    gGrabDial  = pc->dial;
    *grabbed   = true;
    return true;
}

bool p2_draw_drag_by(double dx, double dy, tP2Edit * edit) {
    edit->paramId2            = UINT32_MAX;

    // up or right raises it, as the Controls menu chose
    double move = (p2_dial_mode() == eDialModeHorizontal) ? dx : -dy;

    if (shift_modifier_held()) {
        move *= DRAG_FINE;   // notes §16: Shift for fine adjustment
    }

    if (gGrabbed == NULL) {
        return false;
    }
    gGrabValue                = fmin(1.0, fmax(0.0, gGrabValue + (move / DRAG_PIXELS)));
    edit->paramId             = gGrabbed->paramId;
    edit->normalized          = gGrabValue;
    gValue[gGrabbed->paramId] = gGrabValue;
    return true;
}

// notes §9: Rotary - the pointer stays, and the dial takes its angle
bool p2_draw_drag_to(double x, double y, tP2Edit * edit) {
    edit->paramId2 = UINT32_MAX;

    if (gEnvGrabbed != NULL) {   // notes §19
        tEnvEdit edits[2];
        int      n = synthlib_envelope_drag(gEnvGrabbed->envelope, gEnvGrabbed->section->envelope, &kEnvValues, gEnvPoint, gEnvGrabAt,
                                            (tCoord){x, y}, shift_modifier_held(), edits);

        if (n == 0) {
            return false;
        }
        edit->paramId            = edits[0].paramId;
        edit->normalized         = edits[0].normalized;
        gValue[edits[0].paramId] = edits[0].normalized;

        if (n > 1) {
            edit->paramId2           = edits[1].paramId;
            edit->normalized2        = edits[1].normalized;
            gValue[edits[1].paramId] = edits[1].normalized;
        }
        return true;
    }

    if ((gGrabbed == NULL) || (gGrabbed->steps <= 0)) {
        return false;
    }
    uint32_t range = (uint32_t)gGrabbed->steps + 1;

    gGrabValue                = (double)angle_to_value(calculate_mouse_angle((tCoord){x, y}, gGrabDial), range) / (double)gGrabbed->steps;
    edit->paramId             = gGrabbed->paramId;
    edit->normalized          = gGrabValue;
    gValue[gGrabbed->paramId] = gGrabValue;
    return true;
}

// A release ends a drag, and is where a menu's choice is taken (the press opened it, the release on an item picks)
void p2_draw_release(double x, double y, tP2Edit * edit) {
    edit->paramId  = UINT32_MAX;
    edit->paramId2 = UINT32_MAX;
    gEnvGrabbed    = NULL;
    gEnvPoint      = -1;
    gGrabbed       = NULL;
    gMenuChoice    = -1;

    // notes §1 (SynthLib buttonPress.h): a button acts on the release that lands on it
    tCoord       at   = {x, y};
    const void * held = synthlib_button_release();

    if (held != NULL) {
        if (synthlib_button_clicked(held, &gPrevRect, draw_button_bounds(gPrevRect), at)) {
            step_patch(-1);
        }

        if (synthlib_button_clicked(held, &gNextRect, draw_button_bounds(gNextRect), at)) {
            step_patch(1);
        }

        if (synthlib_button_clicked(held, &gLoadRect, draw_button_bounds(gLoadRect), at)) {
            p2_draw_load_preset_browser();
        }

        for (uint32_t p = 0; p < gPageCount; p++) {
            if (synthlib_button_clicked(held, &gTabs[p], draw_button_bounds(gTabs[p]), at)) {
                gPage = p;
            }
        }

        // an Off/On button flips if the release lands on it
        for (uint32_t i = 0; i < gPlacedCount; i++) {
            const tPlaced * pc = &gPlaced[i];

            if ((held == pc) && (hit(x, y) == pc)) {
                edit->paramId                = pc->control->paramId;
                edit->normalized             = (gValue[pc->control->paramId] >= 0.5) ? 0.0 : 1.0;
                gValue[pc->control->paramId] = edit->normalized;
            }
        }

        return;
    }

    // notes §12: the release of the click that opened a menu is not a choice, even where the menu was moved up
    // to fit and so opened under the pointer
    if (gOpeningClick) {
        gOpeningClick = false;

        if (gContextMenu.active && (fabs(x - gOpeningAt.x) <= OPENING_RELEASE_SLOP) && (fabs(y - gOpeningAt.y) <= OPENING_RELEASE_SLOP)) {
            return;
        }
    }

    if (synthlib_popups_dispatch_click((tCoord){x, y}, mouseButtonLeftUp) && (gMenuChoice >= 0) && (gMenuFor != NULL)) {
        edit->paramId             = gMenuFor->paramId;
        edit->normalized          = (double)gMenuChoice / gMenuFor->steps;
        gValue[gMenuFor->paramId] = edit->normalized;
    } else if ((gStepMenuStep >= 0) && (gMenuChoice >= 0)) {
        int b = step_byte(gStepMenuStep);

        b             = (gStepMenuField == 0) ? ((b & ~0x0F) | gMenuChoice) : ((b & ~0x30) | (gMenuChoice << 4));
        step_edit(gStepMenuStep, b, edit);
        gStepMenuStep = -1;
    }

    if (!gContextMenu.active) {
        gStepMenuStep = -1;
    }

    if (!gContextMenu.active) {
        gMenuFor = NULL;
    }
}

void p2_draw_scroll(double dy) {
    // the browsers count rows, the wheel logical units
    if (!synthlib_popups_dispatch_scroll(-dy / 20.0) && gContextMenu.active) {
        context_menu_scroll(dy / 20.0);
    }
}

bool p2_draw_key(int glfwKey, unsigned int codepoint, bool isRepeat) {
    int action = isRepeat ? GLFW_REPEAT : GLFW_PRESS;

    if (gNameEdit.active && !synthlib_popups_modal_active()) {
        return name_edit_key(glfwKey, codepoint);
    }

    if ((glfwKey == GLFW_KEY_ESCAPE) && gContextMenu.active && !synthlib_popups_modal_active()) {
        close_context_menu();
        gMenuFor = NULL;
        return true;
    }

    if (glfwKey != GLFW_KEY_UNKNOWN) {
        return synthlib_popups_dispatch_key(glfwKey, 0, action);
    }
    return (codepoint >= 0x20u) && (codepoint != 0x7Fu) && synthlib_popups_dispatch_char(codepoint);
}

// notes §19: an envelope's point keeps the pointer in view, whatever the dials do
bool p2_draw_keeps_pointer(void) {
    return gEnvGrabbed != NULL;
}
