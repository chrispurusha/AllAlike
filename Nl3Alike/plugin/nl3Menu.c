/*
 * Nl3Alike - the menu bar.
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
// Notes: Docs/code-notes/nl3Menu.md - "// notes §k" refers there.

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

#include "nl3Draw.h"
#include "hardwareLinkMenu.h"
#include "nl3Menu.h"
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
    show_alert("About", synthlib_about_text("Nl3Alike"));
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "Every oscillator, Osc Mod type, filter mode, envelope, LFO, morph group and the arpeggiator play, measured on the "
               "instrument; the README lists what is still to do. Maths (GLOBAL page) chooses floating "
               "point or the instrument's fixed-point arithmetic, for the stages that have it.\n\n"
               "Patches: < Prev and Next > step through the presets, 1:1-8:128 and any banks added after them, in the order the Sort menu sets; Load... opens a .syx or .mid file of "
               "Singles, choosing one when it holds several. The name beside them edits on a click. A Single keeps "
               "every byte it came with, though only what is built so far plays. Presets > Add Banks puts the sounds in a .syx or .mid (or a folder of them) after the last bank as new banks (9:, 10: and on); Presets > Banks moves a bank earlier or later, or removes it.\n\n"
               "Link (GLOBAL page): the Nord Lead 3 follows this sound. It plays nothing by itself: turn Notes on, or play it from a MIDI track. Choose its output in the MIDI menu; Channel and SysEx ID must match the instrument's own. Only its edit buffer is written, never a stored program. Using the Hardware, in this menu, says how to set it up.\n\n"
               "Dials: drag to turn, Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the "
               "pointer round the dial, Vertical and Horizontal count its movement; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
               "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
               "Levels: at the top right, one cycle of the voices before the effects, steady on the lowest key held, a meter of the same, then the left and right output meters.\n\n"
               "Lists (the oscillator's shape, the filter's mode) open a menu of their values on a click.\n\n"
               "Same Note (PLUG-IN, GLOBAL page): Stack, the default, lets each strike of a key ring on and takes another voice, "
               "as the Nord Lead 3 itself does. Piano gives a key struck again its own sounding voice back, as a piano's damper "
               "does - the better choice with a sustain pedal, where repeated notes would otherwise pile up and use every voice.\n\n"
               "Osc Reset (PLUG-IN, GLOBAL page): On starts every new note's oscillators at the same phase, a voice still sounding too, "
               "for a bass that starts the same each time. Off, the default, is as the instrument.\n\n"
               "Anti-alias (PLUG-IN, GLOBAL page): On, the default, keeps the oscillators clean - no tones folding back from above "
               "the top of the audio band. Off plays them as the instrument makes them, aliases included, for its grittier "
               "top end.\n\n"
               "Headroom (PLUG-IN, GLOBAL page): how far under the instrument's own level the plug-in plays, 0 to -30 dB. -6 dB, the "
               "default, keeps the loudest sounds under full scale; 0 dB plays at the instrument's level, for comparing with it directly.\n\n"
               "Tails (PLUG-IN, GLOBAL page): On, the default, lets the notes and echoes of the sound you leave play out when another is "
               "loaded. Off cuts them, as the instrument does.\n\n"
               "Aftertouch (PLUG-IN, GLOBAL page): Off ignores every pressure, for controllers whose pads press at a touch. On is the default.\n\n"
               "CC In (HARDWARE, GLOBAL page; Receive CCs in the host): On lets the Nord Lead 3's own knobs, sent as MIDI controllers, "
               "move the plug-in. Off by default.\n\n"
               "For a diagnostic log: in Terminal, touch /tmp/nl3alike-log, then reload the plug-in; the log is "
               "/tmp/nl3alike.log.");
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole keyboard. A ring of lamps shows where each knob stands; the buttons "
               "under a column of lamps step through it.\n\n"
               "SHIFT gives a control its second legend. Hold a morph button and turn a knob to set how "
               "far that morph moves it.\n\n"
               "The menu buttons open the display's pages.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void open_help_menu(tCoord anchor) {
    static const tMenuItem         topics[] = {
        {"The Panel...",     ITEM, action_panel_help,     0, NULL, 0, 0.0, NULL},
        {"The PANEL Tab...", ITEM, action_panel_tab_help, 0, NULL, 0, 0.0, NULL},
        END_OF_MENU
    };
    static const tHardwareLinkHelp help     = {
        .about       = "About Nl3Alike...",
        .instrument  = "Nord Lead 3",
        .setup       = "Choose the Nord Lead 3's port in the MIDI menu, and set Channel and SysEx ID as they are on the instrument.",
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

const tMenuBarItem * nl3_menu_bar(void) {
    return gMenuBar;
}

tRectangle nl3_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            NL3_CANVAS_W, NL3_MENU_BAR_H
                        }
    };
}
