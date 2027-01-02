/*
 * Restrike - the menu bar.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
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
#include "rsDraw.h"
#include "rsMenu.h"

#define ITEM(label, action)    (tMenuItem){label, (tRgb)RGB_GREY_3, action, 0, NULL, 0, 0.0, NULL}
#define END_OF_MENU    (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

static void action_open_kit(int index) {
    (void)index;
    rs_draw_open_kit();
}

static void action_save_kit(int index) {
    (void)index;
    rs_draw_save_kit();
}

static void action_learn(int index) {
    (void)index;
    rs_draw_learn();
}

static void action_open_sound(int index) {
    (void)index;
    rs_draw_open_sound();
}

static void action_save_sound(int index) {
    (void)index;
    rs_draw_save_sound();
}

static void open_file_menu(tCoord anchor) {
    static tMenuItem items[6];

    items[0] = ITEM("Open Kit...", action_open_kit);
    items[1] = ITEM("Save Kit...", action_save_kit);
    items[2] = ITEM("Learn Sample...", action_learn);
    items[3] = ITEM("Open Sound...", action_open_sound);
    items[4] = ITEM("Save Sound...", action_save_sound);
    items[5] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("Restrike"));
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "Eight pads, on the notes C1 to G1 (36 to 43). Click one to hear it and to see its controls.\n\n"
               "Each pad has a Sound A and, if you like, a Sound B; Morph goes from one to the other. Nothing is a recording: "
               "a sound is a set of ringing tones and bands of noise, made afresh at every hit, so no two are quite the same "
               "and every part of it can be changed.\n\n"
               "The picture shows that set: a line for each tone, as tall as it is loud and as bright as it is long, and the noise "
               "behind them, from low on the left to high on the right.\n\n"
               "Keys plays one pad up and down the keyboard, from C2 up, at its own pitch on C3.");
}

static void action_learn_help(int index) {
    (void)index;
    show_alert("Learning a Sample",
               "Learn Sample... takes a recording of one hit and works out the tones and the noise that make it up. You can "
               "also drop a sound file on a pad, or several for the pads after it. It takes a second or so; after that the recording is not used.\n\n"
               "It suits one clean hit of a drum, a block, a bell or a shaker, up to six seconds. It is an imitation: the "
               "figure beside the name says how far it is from the recording on average, and under 3 dB is close. Rooms, loops, "
               "voices and several hits together will not come out well. Hear Original plays the recording, to compare.\n\n"
               "Learned sounds are kept in your project, and in a saved kit. Save Sound... keeps one by itself.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[5];

    items[0] = ITEM("The Panel...", action_panel_help);
    items[1] = ITEM("Learning a Sample...", action_learn_help);
    items[2] = ITEM("Check for Updates...", action_check_for_updates);
    items[3] = ITEM("About Restrike...", action_about);
    items[4] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

const tMenuBarItem gRsMenuBar[] = {
    {"File",     open_file_menu                      },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};
