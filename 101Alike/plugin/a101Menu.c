/*
 * 101Alike - the panel's menu bar: Controls and Help.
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
#include "a101Menu.h"

#define ITEM           (tRgb)RGB_GREY_3
#define END_OF_MENU    (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("101Alike"));
}

// Each fits the panel: SynthLib's alert is 420 wide and 76 + 16 a line tall
static void action_playing_help(int index) {
    (void)index;
    show_alert("Playing",
               "One voice, the last key held plays; letting it go returns to a key still held.\n\n"
               "Porta Mode: On glides every note at the Porta time, Auto only a key pressed while another is "
               "held, Off never. ENV Trigger: Gate+Trig attacks on every key, Gate only after all keys are "
               "up, LFO repeats the envelope at the MODULATOR's rate.\n\n"
               "Pitch bend is the bender's lever (Bend VCO and Bend VCF set how far); the mod wheel is its "
               "push, LFO Mod how deep. There is no arpeggiator or sequencer yet.");
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "The instrument's sections in the order the signal meets them: MODULATOR, VCO, SOURCE MIXER, "
               "VCF, VCA, ENV, then the controller's. Sliders read 0 to 10 as printed beside them. Volume is last.\n\n"
               "Headroom lowers the output in steps.\n\n"
               "Dials drag; Controls sets how, and the Classic or Shaded Look.\n\n"
               "A diagnostic log: touch /tmp/x101alike-log, reload; read /tmp/x101alike.log.");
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
        "About 101Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[4] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

const tMenuBarItem gA101MenuBar[] = {
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};
