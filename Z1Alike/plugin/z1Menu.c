/*
 * Z1Alike - the menu bar.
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
// Notes: Docs/code-notes/z1Menu.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "bankBrowser.h"
#include "presetBanks.h"
#include "alertDialog.h"

#include "z1Draw.h"
#include "z1Hardware.h"
#include "z1Menu.h"
#include "synthlibPanelUi.h"
#include "z1Patch.h"
#include "z1Prefs.h"

#define ITEM             (tRgb)RGB_GREY_3
#define ITEM_DISABLED    (tRgb)RGB_GREY_5
#define END_OF_MENU      (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- File -------------------------------------------------------------------------------------------------

static void action_open(int index) {
    (void)index;
    z1_draw_open_patch();
}

static void action_save(int index) {
    (void)index;
    z1_draw_save_patch(false);
}

static void action_save_as(int index) {
    (void)index;
    z1_draw_save_patch(true);
}

static void action_init(int index) {
    (void)index;
    z1_draw_init_patch();
}

static void action_rename(int index) {
    (void)index;
    z1_draw_rename();
}

static void open_file_menu(tCoord anchor) {
    static tMenuItem items[6];
    bool             haveFile = z1_draw_has_patch_file();

    items[0] = (tMenuItem){
        "Open Patch...", ITEM, action_open, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "Save Patch", haveFile ? ITEM : ITEM_DISABLED, haveFile ? action_save : NULL, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Save Patch As...", ITEM, action_save_as, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "Rename Patch...", ITEM, action_rename, 0, NULL, 0, 0.0, NULL
    };
    items[4] = (tMenuItem){
        "Init Patch...", ITEM, action_init, 0, NULL, 0, 0.0, NULL
    };
    items[5] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- Presets - notes §1 -----------------------------------------------------------------------------------

static void action_load_preset(int index) {
    (void)index;
    z1_draw_load_preset_browser();
}

static void action_store(int index) {
    (void)index;
    z1_draw_store_preset(0);
}

static void action_store_to(int index) {
    (void)index;
    z1_draw_store_preset_browser();
}

static void action_revert(int index) {
    (void)index;
    z1_draw_revert_preset();
}

static void action_import(int index) {
    z1_draw_import_presets(gContextMenu.items[index].param != 0);
}

static void action_export(int index) {
    (void)index;
    z1_draw_export_presets();
}

static void action_read_hardware(int index) {
    (void)index;
    z1_draw_read_hardware();
}

// notes §1a: after the last bank, from a file or every file in a folder (SynthLib presetBanks notes §7)
static void action_add_banks(int index) {
    preset_banks_add(z1_presets(), gContextMenu.items[index].param != 0);
}

static void open_presets_menu(tCoord anchor) {
    static tMenuItem items[12];
    uint32_t         bankColumns;
    tMenuItem *      banks    = preset_banks_menu(z1_presets(), ITEM, ITEM_DISABLED, &bankColumns);
    static char      storeLabel[32], revertLabel[40];
    int              preset   = z1_draw_preset();
    char             label[8] = "";

    if (preset > 0) {
        z1_preset_label(preset, label, sizeof(label));
    }
    snprintf(storeLabel, sizeof(storeLabel), (preset > 0) ? "Store Preset to %s" : "Store Preset", label);
    snprintf(revertLabel, sizeof(revertLabel), (preset > 0) ? "Revert to Stored %s" : "Revert to Stored Preset", label);
    items[0]  = (tMenuItem){
        "Load Preset...", ITEM, action_load_preset, 0, NULL, 0, 0.0, NULL
    };
    items[1]  = (tMenuItem){
        storeLabel, (preset > 0) ? ITEM : ITEM_DISABLED, (preset > 0) ? action_store : NULL, 0, NULL, 0, 0.0, NULL
    };
    items[2]  = (tMenuItem){
        "Store Preset to...", ITEM, action_store_to, 0, NULL, 0, 0.0, NULL
    };
    items[3]  = (tMenuItem){
        revertLabel, (preset > 0) ? ITEM : ITEM_DISABLED, (preset > 0) ? action_revert : NULL, 0, NULL, 0, 0.0, NULL
    };
    items[4]  = (tMenuItem){
        "Import Presets from File...", ITEM, action_import, 0, NULL, 0, 0.0, NULL
    };
    items[5]  = (tMenuItem){
        "Import Presets from Folder...", ITEM, action_import, 1, NULL, 0, 0.0, NULL
    };
    items[6]  = (tMenuItem){
        "Export Presets to File...", ITEM, action_export, 0, NULL, 0, 0.0, NULL
    };
    items[7]  = (tMenuItem){
        "Add Banks from File...", ITEM, action_add_banks, 0, NULL, 0, 0.0, NULL
    };
    items[8]  = (tMenuItem){
        "Add Banks from Folder...", ITEM, action_add_banks, 1, NULL, 0, 0.0, NULL
    };
    items[9]  = (tMenuItem){
        "Banks", ITEM, NULL, 0, banks, bankColumns, 0.0, NULL
    };
    items[10] = (tMenuItem){
        "Read from Hardware...", ITEM, action_read_hardware, 0, NULL, 0, 0.0, NULL
    };
    items[11] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- Help -------------------------------------------------------------------------------------------------

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    static char text[2048];

    snprintf(text, sizeof(text), "%s\n\nIncomplete and approximate: fitted to measurements of a Z1's sound, not built from Korg's own design, "
             "so parts are missing and it may never be an exact reproduction.", synthlib_about_text("Z1Alike"));
    show_alert("About", text);
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "A work in progress: every oscillator type, the filters, envelopes, LFOs, Unison, the effects and the arpeggiator "
               "play, most of them fitted to measurements of a Z1, so programs can still sound different from one. "
               "Docs/todo.md lists what is off.\n\n"
               "Dials: drag to turn, Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the "
               "pointer round the dial, Vertical and Horizontal count its movement; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
               "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
               "Levels: at the top right, one cycle of the voices before the effects, steady on the lowest key held, a meter of the same, then the left and right output meters.\n\n"
               "Osc Reset (GLOBAL page, PLUG-IN): ON starts every retriggered note's oscillators at the same phase, a voice still sounding too, for a bass that starts the same each time; OFF, the default, as the Z1.\n\n"
               "Same Note (PLUG-IN, GLOBAL page; with Voices above 1): Piano, the default, gives a key struck again its own voice back, "
               "as a piano's damper does. Stack lets each strike ring on and takes another voice.\n\n"
               "Anti-alias (PLUG-IN, GLOBAL page): On, the default, keeps the oscillators clean. Off plays them as the instrument "
               "makes them, aliases included.\n\n"
               "Headroom (PLUG-IN, GLOBAL page): how far under the instrument's own level the plug-in plays, 0 to -30 dB. -6 dB, the "
               "default, keeps the loudest sounds under full scale.\n\n"
               "Tails (PLUG-IN, GLOBAL page): On, the default, lets the notes and echoes of the sound you leave play out when another is "
               "loaded. Off cuts them, as the instrument does.\n\n"
               "Amp Start (PLUG-IN, GLOBAL page): where a retriggered note's amp envelope starts - Zero, or Current, the level it had "
               "reached.\n\n"
               "Link (HARDWARE, GLOBAL page): a Z1 on the port chosen in the MIDI menu follows this sound.\n\n"
               "For a diagnostic log: in Terminal, touch /tmp/z1alike-log, then reload the plug-in; the log is "
               "/tmp/z1alike.log.");
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole keyboard; drag the small picture under it to slide it along.\n\n"
               "A section key opens its pages in the display: PAGE and TAB turn them, the five knobs "
               "under the display work what is shown, and PROG leaves. In PROG the number keys choose a "
               "program.\n\n"
               "WRITE stores the sound. COMPARE plays the stored one; press it again for your edits. The "
               "X-Y pad's two axes also have dials on the CONTROL tab.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[5];

    items[0] = (tMenuItem){
        "The Panel...", ITEM, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "The PANEL Tab...", ITEM, action_panel_tab_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Check for Updates...", ITEM, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "About Z1Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[4] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- MIDI -------------------------------------------------------------------------------------------------

static char gPortNames[Z1_HARDWARE_MAX_PORTS][256];
static char gPortLabels[Z1_HARDWARE_MAX_PORTS][260];

static void action_port(int index) {
    z1_set_hw_port(gPortNames[gContextMenu.items[index].param]);
    (void)z1_hardware_identify_start(z1_hw_port());   // hardware notes §4: the SysEx ID follows from the reply
}

static void open_midi_menu(tCoord anchor) {
    static tMenuItem items[Z1_HARDWARE_MAX_PORTS + 2];
    int              count = 0;

    for (int i = 0; i < z1_hardware_port_count(); i++) {
        if (z1_hardware_port_name(i, gPortNames[count], sizeof(gPortNames[count]))) {
            snprintf(gPortLabels[count], sizeof(gPortLabels[count]), "%s%s", (strcmp(gPortNames[count], z1_hw_port()) == 0) ? "* " : "", gPortNames[count]);
            items[count] = (tMenuItem){
                gPortLabels[count], ITEM, action_port, count, NULL, 0, 0.0, NULL
            };
            count++;
        }
    }

    if (count == 0) {
        items[count++] = (tMenuItem){
            "No MIDI outputs", ITEM_DISABLED, NULL, 0, NULL, 0, 0.0, NULL
        };
    }
    items[count] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- Sort - notes §2: the order the preset browser lists in and Prev/Next step through ---------------------------

static void action_sort(int index) {
    bank_browser_set_sort_mode((int32_t)gContextMenu.items[index].param);
}

static void open_sort_menu(tCoord anchor) {
    static tMenuItem items[3];
    int32_t          mode = bank_browser_sort_mode();

    items[0] = (tMenuItem){
        (mode != 2) ? "* Bank / Location" : "Bank / Location", ITEM, action_sort, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        (mode == 2) ? "* A-Z" : "A-Z", ITEM, action_sort, 2, NULL, 0, 0.0, NULL
    };
    items[2] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

static const tMenuBarItem gMenuBar[] = {
    {"File",     open_file_menu                      },
    {"Presets",  open_presets_menu                   },
    {"Sort",     open_sort_menu                      },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"MIDI",     open_midi_menu                      },
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

const tMenuBarItem * z1_menu_bar(void) {
    return gMenuBar;
}

tRectangle z1_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            Z1_CANVAS_W, Z1_MENU_BAR_H
                        }
    };
}
