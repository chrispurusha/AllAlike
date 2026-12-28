/*
 * Pulse2Alike - the menu bar: File, Controls and Help.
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
// Notes: Docs/code-notes/p2Menu.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "hardwareLinkMenu.h"
#include "alertDialog.h"
#include "bankBrowser.h"

#include "p2Draw.h"
#include "p2Menu.h"
#include "synthlibPanelUi.h"
#include "p2Params.h"
#include "p2Patch.h"
#include "presetPanel.h"

#define ITEM             (tRgb)RGB_GREY_3
#define ITEM_DISABLED    (tRgb)RGB_GREY_5
#define END_OF_MENU      (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- the instrument ---------------------------------------------------------------------------------------

static void action_send_to_hardware(int index) {
    (void)index;
    p2_draw_send_to_hardware();
}

static void action_store_to_hardware(int index) {
    (void)index;
    p2_draw_store_to_hardware_browser();
}

static void action_backup(int index) {
    (void)index;
    p2_draw_backup();
}

static void action_cancel_backup(int index) {
    (void)index;
    p2_draw_cancel_backup();
}

// notes §4: the instrument - only Store Sound to Pulse 2 Slot writes its memory, one slot, after a confirm
static void open_pulse2_menu(tCoord anchor) {
    static tMenuItem items[5];
    bool             running = p2_draw_backing_up();
    int              i       = 0;

    items[i++] = (tMenuItem){
        "Send Sound to Pulse 2", running ? ITEM_DISABLED : ITEM, running ? NULL : action_send_to_hardware, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = (tMenuItem){
        "Store Sound to Pulse 2 Slot...", running ? ITEM_DISABLED : ITEM, running ? NULL : action_store_to_hardware, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = running ? (tMenuItem){
        "Cancel Backup", ITEM, action_cancel_backup, 0, NULL, 0, 0.0, NULL
    }
      : (tMenuItem){
        "Backup Pulse 2 to Presets...", ITEM, action_backup, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = END_OF_MENU;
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
    show_alert("About", synthlib_about_text("Pulse2Alike"));
}

// notes §2: one alert per topic; each about 11 wrapped lines at most, or it runs off the 320-high panel
#define HELP_TOPICS      (8)
#define HELP_HARDWARE    (4)
#define HELP_PROJECT     (5)

static const char *const kHelpTitles[HELP_TOPICS] = {"The Panel", "The PANEL Tab", "Sounds and Program Changes", "Linking a Pulse 2", "Using the Hardware", "Hardware in a Project", "Plug-in Settings", "Anomalies"};
static const char *const kHelpTexts[HELP_TOPICS]  = {
    "The pages across the top hold every control of the instrument; GLOBAL has the performance and plug-in settings.\n\n"
    "Dials: drag to turn, Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the pointer "
    "round the dial, Vertical and Horizontal count its movement; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
    "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
    "Levels: at the top right, one cycle of the sound as it leaves the plug-in, steady on the lowest key held, then the left and right output meters.\n\n"
    "Lists (shapes, filter type, modulation sources and targets) open a menu of their values on a click.\n\n"
    "The name field: click to rename the sound (14 characters, capitals); Return keeps it, Escape drops it. "
    "It reaches a file at the next save.\n\n"
    "< Prev and Next > step through the presets in the order the Sort menu sets, or the .syx files in the current sound's folder; Load... opens the file browser.",
    "PANEL is the whole unit. The button of a row lights it, and the six dials turn what that row says; the oscillator and "
    "envelope buttons, pressed again, take the next one.\n\n"
    "The Selection dial changes the program, or steps through an open list; the arrows go in and out of one.\n\n"
    "With its row lit, the lowest button is Shift: press it, then another row's button for what is written at its left - "
    "Utility, Store, Global or Mod.",

    "The plug-in keeps 500 presets, P001-P500, as the instrument does. Program changes play them: bank select "
    "(CC 32) picks the hundred, bank 0 for P001-P100 up to bank 4 for P401-P500. < Prev and Next > step through "
    "them; P012* means the sound has been edited since.\n\n"
    "Presets > Load Preset and Store Preset to choose a slot; Store Preset puts it back where it came from, "
    "Revert discards the edits. Import from a file or a folder of \"NNN Name.syx\" files replaces all 500; "
    "Export writes them out. Pulse 2 > Backup reads all 500 from the instrument.\n\n"
    "Single sounds are .syx files: File > Open Patch, Save Patch, Save Patch As. Init Patch sets every control "
    "to its default.\n\n"
    "A host project keeps its sound as edited: reopening it does not reload the preset.",

    "A sound loaded by number also selects that number on the instrument; then each change goes by MIDI controller where "
    "the Pulse 2 has one, and the whole sound as a dump otherwise.\n\n"
    "Pulse 2 > Send Sound to Pulse 2 sends the sound once, to its edit buffer. Pulse 2 > Store Sound to Pulse 2 Slot is the "
    "one thing that writes to its memory: the sound into one of its slots, P001-P499, after asking. P500 is never written: it "
    "is the Pulse 2's random sound generator.\n\n"
    "Using the Hardware and Hardware in a Project, in this menu, say how to set Link up.",

    NULL, NULL,   // SynthLib's, below

    "Oversample: 1, 2 or 4 times the host's rate (2 by default, 4 the cleanest). Changing it clicks once.\n\n"
    "Hiss (off by default): the instrument's faint hiss while a note sounds, about 74 dB under it - its air on "
    "dark sounds.\n\n"
    "Thump (on by default): the low bump the Pulse 2 makes as its amplifier opens, a step in the first few "
    "milliseconds and a slow swing back that can last half a second, below 60 Hz. It is there on every sound, "
    "even with the oscillators silent, larger at higher Volume and with a fast amp attack (a slow attack turns "
    "it into a dip). Off leaves only the sound itself - for a sound that will be layered, or a mix whose low end "
    "the bump would crowd.\n\n"
    "Drive Fade (on by default): with a drive curve on, the Pulse 2 turns its output down as the filter closes, so a "
    "dark sound can fade out on low notes. Off keeps it sounding.\n\n"
    "Same Note (with Voices above 1): Piano, the default, gives a key struck again its own voice back, as a piano's "
    "damper does - the better choice with a sustain pedal, where repeated notes would otherwise pile up and use every "
    "voice. Stack lets each strike ring on and takes another voice.\n\n"
    "Osc Reset (off by default): On starts the three oscillators together at the same place on every note the amp "
    "envelope starts again, a note still sounding too (the jump softened over about a millisecond), so each note "
    "begins alike; Off lets them run free, as on the instrument.\n\n"
    "Headroom: how far under the instrument's own level the plug-in plays, 0 to -30 dB, -6 by default.\n\n"
    "Aftertouch (on by default): Off ignores every pressure, for controllers whose pads press at a touch.\n\n"
    "CC In (HARDWARE, off by default; Receive CCs in the host): On lets the Pulse 2's own knobs, sent as MIDI "
    "controllers, move the plug-in.\n\n"
    "Tune (420-460 Hz) and Transpose (+-24) shift every sound. A new instance starts at 440 and 0.\n\n"
    "None of these, nor Anomalies, is saved with a sound. Diagnostic log: touch /tmp/pulse2alike-log, reload "
    "the plug-in, read /tmp/pulse2alike.log.",

    "Anomalies (a dial, 50 by default) keeps the quirks of the Pulse 2 this was measured on:\n\n"
    "- envelopes and modulation move the filter in softened 1 ms steps, as the instrument's do\n"
    "- the drive's FX curve is silent\n"
    "- a chord kept by one HOLD arpeggio sound starts again in the next HOLD sound\n\n"
    "At 0 it is the idealised instrument: everything moves smoothly, FX drives like NONE, and no chord carries "
    "over. Over 50 the oscillators begin to drift, each by itself, which the Pulse 2's own do not.",
};

static void action_help(int index) {
    int topic = (int)gContextMenu.items[index].param;

    if (topic == HELP_HARDWARE) {
        show_alert(kHelpTitles[topic], hardware_link_help_setup("Pulse 2", "Connect the Pulse 2 over USB; its port is found by itself. Set Channel to its MIDI channel, which is remembered for every project."));
    } else if (topic == HELP_PROJECT) {
        show_alert(kHelpTitles[topic], hardware_link_help_project("Pulse 2", NULL));
    } else {
        show_alert(kHelpTitles[topic], kHelpTexts[topic]);
    }
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[HELP_TOPICS + 3];
    static char      labels[HELP_TOPICS][48];
    int              i = 0;

    for (int t = 0; t < HELP_TOPICS; t++) {
        snprintf(labels[t], sizeof(labels[t]), "%s...", kHelpTitles[t]);
        items[i++] = (tMenuItem){
            labels[t], ITEM, action_help, (uint32_t)t, NULL, 0, 0.0, NULL
        };
    }

    items[i++] = (tMenuItem){
        "Check for Updates...", ITEM, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = (tMenuItem){
        "About Pulse2Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

static const tMenuBarItem gMenuBar[] = {
    {"File",     preset_panel_file_menu              },
    {"Presets",  preset_panel_presets_menu           },
    {"Sort",     preset_panel_sort_menu              },
    {"Pulse 2",  open_pulse2_menu                    },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

const tMenuBarItem * p2_menu_bar(void) {
    return gMenuBar;
}

tRectangle p2_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            P2_CANVAS_W, P2_MENU_BAR_H
                        }
    };
}
