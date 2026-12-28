/*
 * VoyAlike - the menu bar: File, Controls and Help.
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
// Notes: Docs/code-notes/vyMenu.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "alertDialog.h"
#include "bankBrowser.h"

#include "vyDraw.h"
#include "hardwareLinkMenu.h"
#include "vyMenu.h"
#include "synthlibPanelUi.h"
#include "vyParams.h"
#include "vyPatch.h"
#include "presetPanel.h"

#define ITEM             (tRgb)RGB_GREY_3
#define ITEM_DISABLED    (tRgb)RGB_GREY_5
#define END_OF_MENU      (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- the instrument ---------------------------------------------------------------------------------------

static void action_send_to_hardware(int index) {
    (void)index;
    vy_draw_send_to_hardware();
}

// notes §4: the instrument - nothing here writes its memory; MIDI Port picks the port it is on, by name
static void open_voyager_menu(tCoord anchor) {
    static tMenuItem items[4];
    int              i = 0;

    items[i++] = (tMenuItem){
        "Send Sound to Voyager", ITEM, action_send_to_hardware, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = (tMenuItem){
        "MIDI Port", ITEM, NULL, 0, hardware_link_port_items(), 0, 0.0, NULL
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
    show_alert("About", synthlib_about_text("VoyAlike"));
}

// notes §2: one alert per topic; each about 11 wrapped lines at most, or it runs off the 320-high panel
#define HELP_TOPICS      (8)
#define HELP_HARDWARE    (4)
#define HELP_PROJECT     (5)

static const char *const kHelpTitles[HELP_TOPICS] = {"The Panel", "The PANEL Tab", "Sounds and Program Changes", "Linking a Voyager", "Using the Hardware", "Hardware in a Project", "Plug-in Settings", "Anomalies"};
static const char *const kHelpTexts[HELP_TOPICS]  = {
    "The pages across the top hold every control of the instrument; GLOBAL has the performance and plug-in settings.\n\n"
    "Dials: drag to turn, Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the pointer "
    "round the dial, Vertical and Horizontal count its movement; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
    "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
    "Levels: at the top right, one cycle of the sound as it leaves the plug-in, steady on the lowest key held, then the left and right output meters.\n\n"
    "Lists (filter mode, bus sources and destinations) open a menu of their values on a click.\n\n"
    "The name field: click to rename the sound (14 characters, capitals); Return keeps it, Escape drops it. "
    "It reaches a file at the next save.\n\n"
    "< Prev and Next > step through the presets in the order the Sort menu sets, or the .syx files in the current sound's folder; Load... opens the file browser.",

    "PANEL is the instrument's front panel.\n\n"
    "EDIT and MASTER open its pages: -1 and +1 turn them, ENTER goes into one, CURSOR and -1 +1 change its values.",

    "The plug-in keeps the Voyager's 128 presets, 1-128, read from your own Voyager dumps in a folder named "
    "Voyager beside the plug-in's settings (Library/Application Support/VoyAlike on a Mac), or, where it exists, in iCloud Drive's Patches/Voyager: \"NNN Name.syx\" single presets, and an All Presets Dump for any number missing. "
    "Program changes 0-127 play them. < Prev and Next > step through them; P012* means the sound has been edited "
    "since.\n\n"
    "More banks: every All Presets Dump in that folder's Banks folder, in name order, is a bank after the Voyager's own "
    "(2:001-2:128, 3:001 and on, up to 16). Bank Select 1 on with a program change plays them; they can be loaded "
    "and stepped through but not stored into.\n\n"
    "Presets > Store Preset puts the sound as it is into a slot, which then plays in place of the Voyager's; "
    "Revert discards the edits.\n\n"
    "Single sounds are .syx files: File > Open Patch, Save Patch, Save Patch As. Init Patch sets every control "
    "to its default.\n\n"
    "A host project keeps its sound as edited: reopening it does not reload the preset.",

    "A preset 1-128 selects the same preset on the Voyager; then each change goes as it is made, by the panel's own MIDI "
    "controller where there is one and as a Panel Dump otherwise.\n\n"
    "Voyager > Send Sound to Voyager sends the sound once. Neither stores anything to the Voyager's memory.\n\n"
    "Using the Hardware and Hardware in a Project, in this menu, say how to set Link up.",

    NULL, NULL,   // SynthLib's, below

    "Oversample: 1, 2 or 4 times the host's rate (2 by default, 4 the cleanest). Changing it clicks once.\n\n"
    "Thump (on by default): the low bump the Voyager makes as its amplifier opens, a step in the first few "
    "milliseconds and a slow swing back that can last half a second, below 60 Hz. It is there on every sound, "
    "even with the oscillators silent, larger at higher Volume and with a fast amp attack (a slow attack turns "
    "it into a dip). Off leaves only the sound itself - for a sound that will be layered, or a mix whose low end "
    "the bump would crowd.\n\n"
    "Same Note (with Voices above 1): Piano, the default, gives a key struck again its own voice back, as a piano's "
    "damper does - the better choice with a sustain pedal, where repeated notes would otherwise pile up and use every "
    "voice. Stack lets each strike ring on and takes another voice.\n\n"
    "Osc Reset (off by default): On starts the three oscillators together at the same place on every note the amp "
    "envelope starts again, a note still sounding too (the jump softened over about a millisecond), so each note "
    "begins alike; Off lets them run free, as on the instrument.\n\n"
    "Headroom: how far under the instrument's own level the plug-in plays, 0 to -30 dB, -12 by default.\n\n"
    "Aftertouch (on by default): Off ignores every pressure, for controllers whose pads press at a touch.\n\n"
    "CC In (HARDWARE, off by default; Receive CCs in the host): On lets the Voyager's own knobs, sent as MIDI "
    "controllers, move the plug-in.\n\n"
    "Tune (420-460 Hz) and Transpose (+-24) shift every sound. A new instance starts at 440 and 0.\n\n"
    "None of these, nor Anomalies, is saved with a sound. Diagnostic log: touch /tmp/voyalike-log, reload "
    "the plug-in, read /tmp/voyalike.log.",

    "Anomalies (a dial, 50 by default) is how much of a real Voyager's unsteadiness is kept. At 0 the oscillators are exactly "
    "in tune and everything moves smoothly. At 50 they wander and spread across the keys as a warm Voyager's do, and "
    "envelopes and modulation move the filter in its softened 1 ms steps. Higher, they drift like one not yet warm.\n\n"
    "At every setting the rest of the analogue character stays: the VCA's overshoot, the noise's "
    "colour and the filter's saturation. Thump, the low bump as the amplifier opens, has its own switch.",
};

static void action_help(int index) {
    int topic = (int)gContextMenu.items[index].param;

    if (topic == HELP_HARDWARE) {
        show_alert(kHelpTitles[topic], hardware_link_help_setup("Voyager", "Choose the Voyager's port in Voyager > MIDI Port; its MIDI OUT must come back on the same port. Set Channel to its MIDI channel. Both are remembered."));
    } else if (topic == HELP_PROJECT) {
        show_alert(kHelpTitles[topic], hardware_link_help_project("Voyager", NULL));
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
        "About VoyAlike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[i++] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

static const tMenuBarItem gMenuBar[] = {
    {"File",     preset_panel_file_menu              },
    {"Presets",  preset_panel_presets_menu           },
    {"Sort",     preset_panel_sort_menu              },
    {"Voyager",  open_voyager_menu                   },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

const tMenuBarItem * vy_menu_bar(void) {
    return gMenuBar;
}

tRectangle vy_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            VY_CANVAS_W, VY_MENU_BAR_H
                        }
    };
}
