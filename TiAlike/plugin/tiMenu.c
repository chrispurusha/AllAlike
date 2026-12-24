/*
 * TiAlike - the menu bar.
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
// Notes: Docs/code-notes/tiMenu.md - "// notes §k" refers there.

#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "alertDialog.h"
#include "presetPanel.h"

#include "tiDraw.h"
#include "hardwareLinkMenu.h"
#include "tiHardware.h"
#include "tiMenu.h"
#include "synthlibPanelUi.h"

#define ITEM             (tRgb)RGB_GREY_3
#define ITEM_DISABLED    (tRgb)RGB_GREY_5
#define END_OF_MENU      (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- Wavetable - notes §4: a user wavetable for each oscillator; Prev/Next are beside its Wave on the panel ---

static void action_table_load(int index) {
    ti_draw_load_table((int)gContextMenu.items[index].param);
}

static void open_table_menu(tCoord anchor) {
    static tMenuItem items[3];

    items[0] = (tMenuItem){
        "Osc 1 Load Wavetable...", ITEM, action_table_load, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "Osc 2 Load Wavetable...", ITEM, action_table_load, 1, NULL, 0, 0.0, NULL
    };
    items[2] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- Virus TI - notes §2 ----------------------------------------------------------------------------------

static void action_read_hardware(int index) {
    ti_draw_read_hardware(gContextMenu.items[index].param != 0);
}

static void action_write_hardware(int index) {
    ti_draw_write_hardware((int)gContextMenu.items[index].param);
}

static void open_hardware_menu(tCoord anchor) {
    static tMenuItem items[4 + TI_HW_RAM_BANKS];
    static char      labels[TI_HW_RAM_BANKS][48];
    int              n = 0;

    items[n++] = (tMenuItem){
        "Read Banks A-D into Presets...", ITEM, action_read_hardware, 0, NULL, 0, 0.0, NULL
    };
    items[n++] = (tMenuItem){
        "Read All Banks A-W into Presets...", ITEM, action_read_hardware, 1, NULL, 0, 0.0, NULL
    };

    for (int b = 1; b <= TI_HW_RAM_BANKS; b++) {
        snprintf(labels[b - 1], sizeof(labels[0]), "Write Presets %c to Bank %c...", 'A' + b - 1, 'A' + b - 1);
        items[n++] = (tMenuItem){
            labels[b - 1], ITEM, action_write_hardware, (uint32_t)b, NULL, 0, 0.0, NULL
        };
    }

    items[n]   = END_OF_MENU;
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
    show_alert("About", synthlib_about_text("TiAlike"));
}

// notes §5: one topic a window - an alert holds about 32 wrapped lines
static void action_help_panel(int index) {
    (void)index;
    show_alert("The Panel",
               "The tabs along the top choose a page: OSC, TABLES, FILTER, AMP, ENV, LFO, the matrix (MOD 1-3, MOD 4-6), "
               "DRIVE, MOD FX, EFFECTS, ARP, PANEL and GLOBAL. Each page is the instrument's own controls, grouped as on the Virus TI.\n\n"
               "Dials: drag to turn, with Shift to turn finely. Controls chooses how a drag turns them: Rotary follows the "
               "pointer round the dial, Vertical and Horizontal count how far it moves; Classic or Shaded Look draws the dials and buttons flat or shaded.\n\n"
               "Envelopes: the drawing beside an envelope's dials shows its shape; drag a point sideways for its time and up or down for its level, Shift to move it finely.\n\n"
               "Levels: at the top right, one cycle of the voices before the effects, steady on the lowest key held, a meter of the same, then the left and right output meters.\n\n"
               "Lists (a wave, a filter mode, a matrix source) open a menu of their values on a click.\n\n"
               "Beside each oscillator's Wave are Prev and Next for its user wavetable - see User Wavetables.\n\n"
               "The CLIP lamp lights when the output reaches full scale.\n\n"
               "For a diagnostic log: in Terminal, touch /tmp/tialike-log; the log is /tmp/tialike.log. Remove the "
               "first file to stop it.");
}

static void action_help_panel_tab(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the instrument's front panel.\n\n"
               "EDIT opens a section's menu in the display, < PARAMETERS > turns its pages, the VALUE knobs change what it "
               "shows, and EXIT closes it.\n\n"
               "Dimmed controls are not in this plug-in.");
}

static void action_help_patches(int index) {
    (void)index;
    show_alert("Patches and Presets",
               "One instance plays one Single. < Prev and Next > in the top bar step through the presets, A001 to "
               "W128 and any banks added after them, in the order the Sort menu chooses: bank and location, category, or name. Load... opens the preset "
               "browser. The name beside them edits on a click.\n\n"
               "File opens a .syx or .mid of Singles (choosing one when it holds several), saves the sound as a .syx, or "
               "starts again from Init.\n\n"
               "Presets stores the sound back to its preset or to another, reverts to the stored one, and imports or "
               "exports the whole set as .syx files. Presets > Add Banks puts the sounds in a .syx or .mid (or a folder of them) after the last bank as new banks (after W come X, Y, Z, then AA, AB and on); Presets > Banks moves a bank earlier or later, or removes it.\n\n"
               "A Single keeps every byte it came with, so one saved here loads on the instrument as it was. Singles "
               "from before the TI format load too.\n\n"
               "The host's project keeps the sound as edited, and any user wavetables, so it reopens as it was left.");
}

static void action_help_tables(int index) {
    (void)index;
    show_alert("User Wavetables",
               "Each oscillator can play a wavetable of your own. Wavetable > Osc 1 (or Osc 2) Load Wavetable... opens "
               "one; the oscillator switches to the Wavetable model and its Wave to User, which shows the table's name. "
               "Index then sweeps through its frames, and Wave PWM, Grain and Formant read it too.\n\n"
               "Read: WAV files of single cycles - Serum-style tables (2048 a cycle, as their file marks), PPG tables "
               "(22.05 kHz files of 256-sample cycles), and other WAVs of 2048 or 256-sample cycles - and Waldorf user "
               "wavetable dumps as .syx or .mid. Up to 256 frames.\n\n"
               "Prev and Next beside the oscillator's Wave step through the other tables in the same folder, in name "
               "order. They are greyed unless the oscillator is playing its user table.\n\n"
               "The table is kept inside the host's project, so it plays even if the file moves. A preset or .syx keeps "
               "only Wave = User, not the table: load the table again after loading such a sound.");
}

static void action_help_global(int index) {
    (void)index;
    show_alert("Global Settings",
               "On the GLOBAL page, PLUG-IN:\n\n"
               "Voices - the most voices the instance plays at once.\n\n"
               "Same Note - Stack (the default) lets each strike of a key ring on and takes another voice, as the instrument "
               "does. Piano gives a key struck again its own voice back, as a piano's damper does - the better choice with a "
               "sustain pedal, where repeated notes would otherwise pile up and use every voice.\n\n"
               "Pressure - what a sound's Chan Pressure reads. CHANNEL (the default, as the instrument): one pressure "
               "for every note; a keyboard sending polyphonic pressure moves them all. POLY: each note follows its own "
               "key's polyphonic pressure. MPE: each note follows the pressure and pitch bend on its own MIDI channel "
               "(2-16, bend +-48 semitones), as an MPE controller such as the Osmose sends them; channel 1 still "
               "moves every note. In POLY and MPE the channel's own pressure still counts, the higher of the two "
               "winning. For MPE the host must pass it through; in Ableton, turn on MPE for the plug-in.\n\n"
               "Osc Reset - On starts every new note's oscillators at the same phase, a voice still sounding too, for a bass "
               "that starts the same each time. Off, the default, is as the instrument.\n\n"
               "Anti-alias - On (the default) makes the oscillators band-limited: clean, with nothing folding back from "
               "above the top of the audio band. Off makes them as the instrument does, aliasing included - the "
               "classic oscillators, the sub, Osc 3, sync and the HyperSaw - for its grittier top end. Off costs more "
               "processing, most of all with a big HyperSaw.\n\n"
               "Maths - FLOAT, or FIXED for the instrument's own fixed-point arithmetic where it is built (the filter "
               "so far). The two differ only far below the signal.\n\n"
               "Headroom - how far under the instrument's own level the plug-in plays, 0 to -30 dB. -6 dB (the default) keeps the "
               "loudest sounds under full scale; 0 dB plays at the instrument's level, for comparing with it directly.\n\n"
               "Aftertouch - Off ignores every pressure, for controllers whose pads press at a touch. On is the default.\n\n"
               "Tails - On, the default, lets the notes and echoes of the sound you leave play out when another is loaded. Off cuts "
               "them, as the instrument does.\n\n"
               "Delay and Reverb - switch those effects off for this instance, to use the host's instead.\n\n"
               "HARDWARE: Link, Engine and Notes - see Using the Hardware and Hardware in a Project; Channel is for Notes. CC In (Receive CCs in the host) - On "
               "lets the instrument's own knobs, sent as MIDI controllers, move the plug-in; off by default.\n\n"
               "The INPUT page brings audio in through the plug-in's side-chain: through the voices, as an envelope follower, the "
               "vocoder or the Atomizer.\n\n"
               "PLAY, UNISON and CONTROL are the Single's own key mode, unison and controller settings.");
}

static void action_help_hardware(int index) {
    (void)index;
    show_alert("The Virus TI",
               "With a Virus TI connected over USB, Link on the GLOBAL page sends it the sound and then every edit, so "
               "the instrument plays what the panel shows. Using the Hardware, in this menu, says more. MIDI chooses the port, the instrument's own USB port by "
               "default.\n\n"
               "The Virus TI menu reads the instrument's banks into the presets - A-D, or every bank A-W - and writes "
               "a bank of presets to one of its RAM banks. Both ask first: reading replaces those presets, writing "
               "replaces that bank on the instrument.\n\n"
               "Notes are not sent: play the instrument from its own keyboard or MIDI, or play TiAlike from the host.");
}

static void open_help_menu(tCoord anchor) {
    static const tMenuItem         topics[] = {
        {"The Panel...",           ITEM, action_help_panel,     0, NULL, 0, 0.0, NULL},
        {"The PANEL Tab...",       ITEM, action_help_panel_tab, 0, NULL, 0, 0.0, NULL},
        {"Patches and Presets...", ITEM, action_help_patches,   0, NULL, 0, 0.0, NULL},
        {"User Wavetables...",     ITEM, action_help_tables,    0, NULL, 0, 0.0, NULL},
        {"Global Settings...",     ITEM, action_help_global,    0, NULL, 0, 0.0, NULL},
        {"The Virus TI...",        ITEM, action_help_hardware,  0, NULL, 0, 0.0, NULL},
        END_OF_MENU
    };
    static const tHardwareLinkHelp help     = {
        .about       = "About TiAlike...",
        .instrument  = "Virus TI",
        .setup       = "Connect the Virus TI over USB; its own port is found by itself, or choose another in the MIDI menu.",
        .topics      = topics,
        .showUpdates = action_check_for_updates,
        .showAbout   = action_about,
    };

    hardware_link_help_menu(anchor, &help);
}

static const tMenuBarItem gMenuBar[] = {
    {"File",      preset_panel_file_menu              },
    {"Presets",   preset_panel_presets_menu           },
    {"Sort",      preset_panel_sort_menu              },
    {"Wavetable", open_table_menu                     },
    {"Virus TI",  open_hardware_menu                  },
    {"Controls",  synthlib_panel_ui_open_controls_menu},
    {"MIDI",      hardware_link_port_menu             },
    {"Help",      open_help_menu                      },
    {NULL,        NULL                                },
};

const tMenuBarItem * ti_menu_bar(void) {
    return gMenuBar;
}

tRectangle ti_menu_bar_rect(void) {
    return (tRectangle){{
                            0.0, 0.0
                        }, {
                            TI_CANVAS_W, TI_MENU_BAR_H
                        }
    };
}
