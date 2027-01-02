/*
 * OneShot - the menu bar.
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
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibTypes.h"
#include "synthlibVersion.h"
#include "synthlibUpdate.h"
#include "contextMenu.h"
#include "alertDialog.h"

#include "synthlibPanelUi.h"
#include "osDraw.h"
#include "osMenu.h"
#include "osPrefs.h"

#define ITEM           (tRgb)RGB_GREY_3
#define END_OF_MENU    (tMenuItem){NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL}

// ---- File -------------------------------------------------------------------------------------------------

static void action_load(int index) {
    (void)index;
    os_draw_open_sample();
}

static void action_save_preset(int index) {
    (void)index;
    os_draw_save_preset();
}

static void action_load_preset(int index) {
    (void)index;
    os_draw_load_preset();
}

static void action_init(int index) {
    (void)index;
    os_draw_init_preset();
}

// osDraw notes §31: only what reads or writes a file, and Init; Prev / Next, Play and Reset are the panel's buttons
static void open_file_menu(tCoord anchor) {
    static tMenuItem items[8];

    items[0] = (tMenuItem){
        "Init Preset...", ITEM, action_init, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "Load Preset...", ITEM, action_load_preset, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Save Preset...", ITEM, action_save_preset, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "Load Sample...", ITEM, action_load, 0, NULL, 0, 0.0, NULL
    };
    items[4] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

// ---- Controls ---------------------------------------------------------------------------------------------

static void action_oversample(int index) {
    (void)index;
    os_draw_set_oversampling(!os_draw_oversampling());
}

static void action_minimum_phase(int index) {
    (void)index;
    os_draw_set_minimum_phase(!os_draw_minimum_phase());
}

static void action_tails(int index) {
    (void)index;
    os_draw_set_tails(!os_draw_tails());
}

static void action_audition(int index) {
    (void)index;
    os_set_audition_on_browse(!os_audition_on_browse());
}

// SynthLib's Controls menu, then OneShot's own; "* " marks the one in force
static void open_controls_menu(tCoord anchor) {
    tMenuItem items[4];

    items[0] = (tMenuItem){
        os_audition_on_browse() ? "* Play on Load" : "Play on Load", ITEM, action_audition, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        os_draw_oversampling() ? "* Oversample Saturation 2x" : "Oversample Saturation 2x", ITEM, action_oversample, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        os_draw_minimum_phase() ? "* Minimum Phase Oversampling" : "Minimum Phase Oversampling", ITEM, action_minimum_phase, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        os_draw_tails() ? "* Tails" : "Tails", ITEM, action_tails, 0, NULL, 0, 0.0, NULL
    };
    synthlib_panel_ui_open_controls_menu_with(anchor, items, 4);
}

// ---- Help -------------------------------------------------------------------------------------------------

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("OneShot"));
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "Up to four samples, one a layer on the tabs, held in memory. Each layer has its own controls and a key range "
               "(Low to High); a note plays every layer it falls in, all in step; under each tab, Sample / Body switches the layer between a sample and a synthesised kick body, Mute silences it, Clear empties it. Play sounds the stack at the shown layer's root "
               "key; a click on the waveform plays that layer alone.\n\n"
               "Load... opens a WAV or AIFF file. < Sample and Sample > step through the other samples in its folder, "
               "as do the arrow keys; each one plays as it loads (Controls > Play on Load). Browse shows folders and sounds in place of the controls: "
               "click a sound to hear it, double-click it to load it here, or drag it to a layer's tab. Sound files can also be dropped on the panel from elsewhere, several at once for several layers. Play, a click on the "
               "waveform or Space plays it again. File > Save Preset... keeps the whole instance - every layer's sample "
               "and controls - as a .oneshot file; Load Preset... brings one back. Samples beside or below a preset are "
               "named relative to it, so a folder of presets and their samples can be moved whole. < Preset and Preset > step through "
               "the presets in the folder of the last one loaded or saved.\n\n"
               "Body: the layer plays a kick body made from its controls - Sweep (Start falling to End over Sweep, its Curve; "
               "Hard a steeper chirped sweep; Deep a further drop), Wave (Phase, Low Cut, Drive and its Mode), Body (Attack, Hold, "
               "Decay) and Fade (a dip under a click layer: Cut, Time, Width; Level). It is made again when a control changes and "
               "plays from the next note. Global: Punch, Clip, a high shelf, an EQ bell and Level on every layer together; "
               "Anti-alias makes bodies at 4x and filters them, Precision 32-bit rounds their settings to 32-bit floats, 64-bit keeps them whole.\n\n"
               "Mode: One Shot ignores the note off; Gate starts the Release at it. Voices: Poly lets hits "
               "overlap, Mono cuts the last one off. Keys On plays it at the pitch of the note, from the Root key.\n\n"
               "Trim: Delay holds a note back before it sounds. Start and End (the yellow lines) are where in the sample it "
               "begins and stops, in the sample's own time; Snap moves both to the nearest zero crossing. The waveform shows "
               "Start to End. Reverse plays it backwards, Start and End counting from its end.\n\n"
               "Stretch: the sample's length times x0.25 to x4, its pitch kept. Sync On stretches it from its own tempo (BPM) "
               "to the host's as well. Protect keeps the start as it is (the purple line) - the rest takes up the change - and its Snap moves its end to a zero crossing. "
               "With either on, Tune and Keys change the pitch but not the length, and the envelope's times stretch too. "
               "After a tempo change the first note still plays at the old tempo while the new one is prepared. "
               "Material says what is being stretched: Auto judges the sample itself; Drums keeps hits tight; Solo is for one voice or lead line; "
               "Tonal for chords, pianos and basses; Pad for long, slow sounds with nothing struck in them.\n\n"
               "Envelope: AHR is Attack, Hold, then Release to silence; Hold at its top is Inf, the whole sample. AHDSR adds Decay "
               "to Sustain; its Release needs Gate mode. In Gate mode a note off always starts the Release. The curves bend each "
               "stage: + drops fast then tails off, - the reverse. The green line on the waveform is the envelope.\n\n"
               "Filter: Low Cut and High Cut; Slope Soft (a gentle 12 dB Low Cut, a 6 dB High Cut), 12 or 24 dB an octave; LC Vel and HC Vel move each cut with velocity, by up to 8 octaves. Saturation: Classic (soft), Drums (hard) or Tape (Warmth "
               "shapes the lows, HF the highs), with Gain in and Output after. Both are per layer. 2x Oversample (on the SATURATION heading, or in Controls) is cleaner: Linear for 0.5 ms of latency the host makes up, Min Phase for none (a few samples of phase shift in the highs).\n\n"
               "Dials: drag to turn, Shift-drag for fine steps (Attack has 1000, a fifth of them in its first 5 ms); "
               "double-click one to put it back to its default. Controls: Shaded Look + Skirts puts a ribbed skirt round the dials.\n\n"
               "The project keeps the sample's path, not the sample: a moved file shows as Missing.\n\n"
               "For a diagnostic log: in Terminal, touch /tmp/oneshot-log, then reload the plug-in; the log is "
               "/tmp/oneshot.log.");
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
        "About OneShot...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[3] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

const tMenuBarItem gOsMenuBar[] = {
    {"File",     open_file_menu    },
    {"Controls", open_controls_menu},
    {"Help",     open_help_menu    },
    {NULL,       NULL              },
};
