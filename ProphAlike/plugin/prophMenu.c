/*
 * ProphAlike - the menu bar.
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
// Notes: Docs/code-notes/prophMenu.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "presetPanel.h"
#include "alertDialog.h"

#include "prophDraw.h"
#include "hardwareLinkMenu.h"
#include "prophMenu.h"
#include "synthlibPanelUi.h"

#define ITEM             (tRgb)RGB_GREY_3
#define ITEM_DISABLED    (tRgb)RGB_GREY_5
#define END_OF_MENU      (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- Help -------------------------------------------------------------------------------------------------

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("ProphAlike"));
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "A work in progress: the whole voice, the effects and the arpeggiator are built and the Prophecy's programs play, "
               "though some still sound different from a Prophecy. Docs/todo.md lists what is off.\n\n"
               "Dials: drag to turn, Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the "
               "pointer round the dial, Vertical and Horizontal count its movement; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
               "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
               "Levels: at the top right, one cycle of the voices before the effects, steady on the lowest key held, a meter of the same, then the left and right output meters.\n\n"
               "Osc Reset (GLOBAL page, PLUG-IN): ON starts every retriggered note's oscillators at the same phase, a voice still sounding too, for a bass that starts the same each time; OFF, the default, as the Prophecy.\n\n"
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
               "Link (HARDWARE, GLOBAL page): a Prophecy on the port chosen in the MIDI menu follows this sound. Using the Hardware, in this menu, says how to set it up. CC In (Receive Panel "
               "Edits in the host) lets edits made on its panel move the plug-in; they come as SysEx, which many hosts do not pass on.\n\n"
               "For a diagnostic log: in Terminal, touch /tmp/prophalike-log, then reload the plug-in; the log is "
               "/tmp/prophalike.log.");
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole keyboard. In play, the five knobs are the performance knobs, and a "
               "bank and three figures choose a program.\n\n"
               "The key beside WRITE changes the row above to the sections of the sound: press one, then "
               "PAGE turns its pages and the five knobs work what is shown. EXIT leaves.\n\n"
               "WRITE stores the sound. COMPARE plays the stored one; press it again for your edits.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void open_help_menu(tCoord anchor) {
    static const tMenuItem         topics[] = {
        {"The Panel...",     ITEM, action_panel_help,     0, NULL, 0, 0.0, NULL},
        {"The PANEL Tab...", ITEM, action_panel_tab_help, 0, NULL, 0, 0.0, NULL},
        END_OF_MENU
    };
    static const tHardwareLinkHelp help     = {
        .about       = "About ProphAlike...",
        .instrument  = "Prophecy",
        .setup       = "Choose the Prophecy's port in the MIDI menu, set Channel to its global MIDI channel, and set the instrument to take system-exclusive messages.",
        .topics      = topics,
        .showUpdates = action_check_for_updates,
        .showAbout   = action_about,
    };

    hardware_link_help_menu(anchor, &help);
}

static const tMenuBarItem gMenuBar[] = {
    {"File",     preset_panel_file_menu              },
    {"Presets",  preset_panel_presets_menu           },
    {"Sort",     preset_panel_sort_menu              },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"MIDI",     hardware_link_port_menu             },
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};

const tMenuBarItem * proph_menu_bar(void) {
    return gMenuBar;
}

tRectangle proph_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            PROPH_CANVAS_W, PROPH_MENU_BAR_H
                        }
    };
}
