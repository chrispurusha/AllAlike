/*
 * 303Alike - the panel's menu bar: Controls and Help.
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

#include <stdio.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "alertDialog.h"

#include "synthlibPanelUi.h"
#include "a303Menu.h"

#define ITEM           (tRgb)RGB_GREY_3
#define END_OF_MENU    (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("303Alike"));
}

// Each fits the panel: SynthLib's alert is 420 wide and 76 + 16 a line tall
static void action_playing_help(int index) {
    (void)index;
    show_alert("Playing",
               "One voice, the last key held plays. A key pressed while another is held slides to it; "
               "a key pressed after release starts the envelopes again.\n\n"
               "Velocity 100 or more plays the note accented; the Accent knob sets how much.\n\n"
               "Pitch bend moves the pitch by up to Bend Range. There is no sequencer yet: play it from "
               "the host's MIDI.");
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "VCO and VCF are the instrument's own knobs, in the order the signal meets them. Volume is last.\n\n"
               "Extras: Soft Atk opens the VCA over a few milliseconds instead of at once (Off as built); "
               "Bend Range sets the pitch bend's reach. Headroom lowers the output in steps.\n\n"
               "Dials drag; Controls sets how, and the Classic or Shaded Look.\n\n"
               "A diagnostic log: touch /tmp/x303alike-log, reload; read /tmp/x303alike.log.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[5];

    items[0] = (tMenuItem){
        "Playing...", ITEM, action_playing_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "The Panel...", ITEM, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Check for Updates...", ITEM, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "About 303Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[4] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

const tMenuBarItem gA303MenuBar[] = {
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};
