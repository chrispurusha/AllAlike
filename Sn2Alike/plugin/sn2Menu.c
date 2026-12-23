/*
 * Sn2Alike - the menu bar.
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
// Notes: Docs/code-notes/sn2Menu.md - "// notes §k" refers there.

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

#include "sn2Draw.h"
#include "sn2Hardware.h"
#include "sn2Menu.h"
#include "synthlibPanelUi.h"
#include "sn2Patch.h"
#include "sn2Prefs.h"

#define ITEM             (tRgb)RGB_GREY_3
#define ITEM_DISABLED    (tRgb)RGB_GREY_5
#define END_OF_MENU      (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- File -------------------------------------------------------------------------------------------------

static void action_open(int index) {
    (void)index;
    sn2_draw_open_patch();
}

static void action_save(int index) {
    (void)index;
    sn2_draw_save_patch(false);
}

static void action_save_as(int index) {
    (void)index;
    sn2_draw_save_patch(true);
}

static void action_init(int index) {
    (void)index;
    sn2_draw_init_patch();
}

static void action_rename(int index) {
    (void)index;
    sn2_draw_rename();
}

static void open_file_menu(tCoord anchor) {
    static tMenuItem items[6];
    bool             haveFile = sn2_draw_has_patch_file();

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
    sn2_draw_load_preset_browser();
}

static void action_store(int index) {
    (void)index;
    sn2_draw_store_preset(0);
}

static void action_store_to(int index) {
    (void)index;
    sn2_draw_store_preset_browser();
}

static void action_revert(int index) {
    (void)index;
    sn2_draw_revert_preset();
}

static void action_import(int index) {
    sn2_draw_import_presets(gContextMenu.items[index].param != 0);
}

static void action_export(int index) {
    (void)index;
    sn2_draw_export_presets();
}

static void action_read_hardware(int index) {
    (void)index;
    sn2_draw_read_hardware();
}

// notes §1a: after the last bank, from a file or every file in a folder (SynthLib presetBanks notes §7)
static void action_add_banks(int index) {
    preset_banks_add(sn2_presets(), gContextMenu.items[index].param != 0);
}

static void open_presets_menu(tCoord anchor) {
    static tMenuItem items[12];
    uint32_t         bankColumns;
    tMenuItem *      banks    = preset_banks_menu(sn2_presets(), ITEM, ITEM_DISABLED, &bankColumns);
    static char      storeLabel[32], revertLabel[40];
    int              preset   = sn2_draw_preset();
    char             label[8] = "";

    if (preset > 0) {
        sn2_preset_label(preset, label, sizeof(label));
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
    show_alert("About", synthlib_about_text("Sn2Alike"));
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "Three oscillators (Saw, Square, Double Saw or the audio input), noise and the ring modulators, the filter in all "
               "twelve types, the envelopes, LFOs and modulation routes, glide, unison, the effects and the arpeggiator (ARP page). "
               "Performances are not read.\n\n"
               "PANEL is the instrument's front panel. A menu button opens its section in the display, page - and page + turn "
               "the pages, the two knobs beside it change the values, and the same menu button closes it. Dimmed controls "
               "are not in this plug-in.\n\n"
               "Maths (GLOBAL page) chooses floating point, the faster, or the instrument's own "
               "fixed-point arithmetic.\n\n"
               "Patches: < Prev and Next > step through the presets, A000-L127 and any banks added after them, in the order the Sort menu sets; Load... opens a .syx or .mid file of "
               "Singles, choosing one when it holds several. The name beside them edits on a click. A Single keeps "
               "every byte it came with, though only what is built so far plays. Presets > Add Banks puts the sounds in a .syx or .mid (or a folder of them) after the last bank as new banks (after L come M ... Z, then AA, AB and on); Presets > Banks moves a bank earlier or later, or removes it.\n\n"
               "Link (HARDWARE, GLOBAL page): the Supernova II follows this sound. Play it from the host on its own MIDI channel: Link sends no notes, so a key sounds once. Choose its output in the MIDI menu (the button reads NO PORT, in amber, until you do, and BUSY while another instance has the instrument); Channel must match the instrument's Global MIDI channel. Only its edit buffer is written, never a stored program.\n\n"
               "Dials: drag to turn, Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the "
               "pointer round the dial, Vertical and Horizontal count its movement; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
               "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
               "Levels: at the top right, one cycle of the voices before the effects, steady on the lowest key held, a meter of the same, then the left and right output meters.\n\n"
               "Lists (the oscillator's shape, the filter's mode) open a menu of their values on a click.\n\n"
               "Same Note (PLUG-IN, GLOBAL page): Program, the default, does as the program says (Poly 1 or Poly 2). Piano gives a key struck again its own voice back, as a piano's "
               "damper does - the better choice with a sustain pedal, where repeated notes would otherwise pile up and use every "
               "voice. Stack lets each strike ring on and takes another voice.\n\n"
               "Osc Reset (PLUG-IN, GLOBAL page): On starts every new note's oscillators at the same phase, a voice still sounding too, "
               "for a bass that starts the same each time. Off, the default, is as the instrument.\n\n"
               "Anti-alias (PLUG-IN, GLOBAL page): On, the default, keeps the oscillators clean - no tones folding back from above "
               "the top of the audio band. Off plays them as the instrument makes them, aliases included, for its grittier top end, "
               "most of all at a high Soften.\n\n"
               "Headroom (PLUG-IN, GLOBAL page): how far under the instrument's own level the plug-in plays, 0 to -30 dB. -6 dB, the "
               "default, keeps the loudest sounds under full scale; 0 dB plays at the instrument's level, for comparing with it directly.\n\n"
               "Tails (PLUG-IN, GLOBAL page): On, the default, lets the notes and echoes of the sound you leave play out when another is "
               "loaded. Off cuts them, as the instrument does.\n\n"
               "CC In (HARDWARE, GLOBAL page; Receive CCs in the host): On lets the Supernova II's own knobs, sent as MIDI controllers, "
               "move the plug-in. Off by default.\n\n"
               "For a diagnostic log: in Terminal, touch /tmp/sn2alike-log, then reload the plug-in; the log is "
               "/tmp/sn2alike.log.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[4];

    items[0] = (tMenuItem){
        "The Panel...", ITEM, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "Check for Updates...", ITEM, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "About Sn2Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[3] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- MIDI -------------------------------------------------------------------------------------------------

static char gPortNames[SN2_HARDWARE_MAX_PORTS][256];
static char gPortLabels[SN2_HARDWARE_MAX_PORTS][260];

static void action_port(int index) {
    sn2_set_hw_port(gPortNames[gContextMenu.items[index].param]);
    (void)sn2_hardware_identify_start(sn2_hw_port());   // hardware notes §4: Channel follows from the reply
}

static void open_midi_menu(tCoord anchor) {
    static tMenuItem items[SN2_HARDWARE_MAX_PORTS + 2];
    int              count = 0;

    for (int i = 0; i < sn2_hardware_port_count(); i++) {
        if (sn2_hardware_port_name(i, gPortNames[count], sizeof(gPortNames[count]))) {
            snprintf(gPortLabels[count], sizeof(gPortLabels[count]), "%s%s", (strcmp(gPortNames[count], sn2_hw_port()) == 0) ? "* " : "", gPortNames[count]);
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

const tMenuBarItem * sn2_menu_bar(void) {
    return gMenuBar;
}

tRectangle sn2_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            SN2_CANVAS_W, SN2_MENU_BAR_H
                        }
    };
}
