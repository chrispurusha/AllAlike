/*
 * 303Alike - the panel's menu bar: Presets, Controls and Help.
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
#include "synthlibPresetBar.h"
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
               "a key pressed after release starts the envelopes again. Velocity 100 or more plays the note "
               "accented; the Accent knob sets how much. Pitch bend moves the pitch by up to GLOBAL's Bend.\n\n"
               "SEQ's Keys: Play, the keys play the voice as above; Transpose, a key moves the running pattern by "
               "its distance from Root and holds it there until the next key.\n\n"
               "Control keys (GLOBAL's Ctrl Keys On), the lowest octave, MIDI notes 0 to 11, whatever Keys says: notes 0 to 7 "
               "play variation A to H alone from the end of the one playing, 9 starts the sequencer, 11 stops it.");
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "303: VCO, VCF and VCA are the instrument's own knobs, in the order the signal meets them. "
               "CONDITION is the unit's wear and its filter trimmer (Help > Condition); DRIVE and DELAY "
               "are the effects (Help > The Effects).\n\n"
               "SEQ: the step sequencer and its randomizer (Help has a page for each).\n\n"
               "CIRCUIT: the parts of the voice's circuit as the schematic names them, each from a quarter to four "
               "times the board's value; BOARD puts every part back.\n\n"
               "GLOBAL: Headroom lowers the output in steps; Smooth glides the cutoff (Off, it steps); Effects "
               "Off bypasses DRIVE and DELAY. Bend is "
               "the bend's reach, Ctrl Keys the control keys (Help > Playing); Master sets A, 420 to 460 Hz.\n\n"
               "Presets: the top row is the sound, the row under it the pattern; the Presets menu stores, renames "
               "and removes them. A program change loads a sound. GLOBAL's Tails On lets the note you leave, and its "
               "echoes, end in the old sound; the next note plays the new one. The meters, the scope and CLIP show the output.\n\n"
               "Dials drag; Controls sets how, and the Classic or Shaded Look. "
               "A diagnostic log: touch /tmp/x303alike-log, reload; read /tmp/x303alike.log.");
}

static void action_condition_help(int index) {
    (void)index;
    show_alert("Condition",
               "Condition is how worn the unit is. At New every part has the value the service notes give. Turned "
               "up, each part strays from it - resistors up to about 5 %, capacitors 10 % (electrolytics 20 %), "
               "pots 20 % - and the pitch and cutoff gain an offset, the square a wider pulse, the output a little "
               "hiss and the tuning a slow drift. Each copy of 303Alike is a unit of its own: its parts are drawn "
               "once and saved with the project, so it reopens as the same unit; Condition sets how far they "
               "stray.\n\n"
               "VCF Trim is TM3, the trimmer the cutoff is set up with: 63 k as trimmed, lower brightens the "
               "filter, higher darkens it.\n\n"
               "Soft Atk opens the VCA over a few milliseconds instead of at once (Off as built).");
}

static void action_effects_help(int index) {
    (void)index;
    show_alert("The Effects",
               "The voice goes through DRIVE, then the Volume, then DELAY; GLOBAL's Effects Off takes both out "
               "and gives the voice alone. Every knob runs 0 to 255.\n\n"
               "DRIVE: Overdrive, Distortion, Metal, Fuzz and Drive clip the voice, each its own way; Compressor "
               "evens it out. Depth is how hard, 0 off; Tone tilts the result to the bass below 128 and the "
               "treble above it. The drive runs at twice the rate, so its new harmonics do not fold back, and "
               "takes 15 samples, which the host is told of.\n\n"
               "DELAY: Delay repeats the sound, Pan Delay across the two sides, Delay+Chorus with a slow chorus "
               "over it all; Time is from 10 to 800 ms, or with Sync On a note value at the host's tempo. "
               "Chorus, Stereo Chorus and Flanger sweep a short delay: Time is then the rate, Level the depth. "
               "Level 0 is off.");
}

static void action_seq_help(int index) {
    (void)index;
    show_alert("The Sequencer",
               "Up to 16 steps in each of eight variations, A to H. A step has a note, its octave, a gate (rest, "
               "note or tie), an accent and a slide. Click a cell: NOTE and OCTAVE, the left half lowers, the right "
               "half raises; GATE goes rest, note, tie; ACCENT and SLIDE turn on and off. A step's number sets the last "
               "step. A note's gate lasts half a step; a slide holds it into the next note and glides there; a tie "
               "holds the note through its step.\n\n"
               "It follows the host's position and tempo, every note on its sample. Sync On starts and stops it with "
               "the host; START runs it on its own at the host's tempo. Scale is the step's length; Shuffle delays every "
               "second step, 50 % straight to 75 %. Mode: Forward, Reverse, Ping-pong (back each pass), Random. "
               "Transpose and its buttons move the pattern.\n\n"
               "EDIT picks the variation shown, PLAY the ones played in turn; right-click either for Cut, Copy, Paste "
               "and Clear. VIEW shows 1 to 8 side by side. ROT moves the steps round; shift-click steps to select "
               "them, SELECT for all shown. DRAG MIDI drags the pattern out as a clip; with CC 102 on, each slide also "
               "sends controller 102, for hardware that glides only with it.");
}

static void action_rand_help(int index) {
    (void)index;
    show_alert("The Randomizer",
               "GEN writes the variation shown (or the steps selected) afresh; MOD changes about a third of its "
               "steps a little: a note a scale step up or down, an accent or slide again, now and then a rest "
               "for a note. UNDO goes back one GEN or MOD at a time, up to 64.\n\n"
               "Notes come from the keys lit under SCALE NOTES between Low Key and High Key. Root is where they "
               "centre; Spread how far from it they wander, 0 the root alone. Preset lights a scale from the root.\n\n"
               "Density is how many steps play a note rather than rest (the first always plays). Accent and Slide "
               "are how many notes have one; Ties how many notes hold on from the one before; Octave how many jump "
               "an octave.\n\n"
               "RANDOMIZES: the parts GEN and MOD may change - Pitch, Gate, Accent, Slide. The rest stay.");
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole machine. Its knobs are the sound; the one turned shows its value.\n\n"
               "RUN/STOP plays the sequencer, and PATT. GROUP and the pattern keys choose a pattern. "
               "With PITCH MODE on, the keys play the voice.\n\n"
               "Write patterns on the SEQ tab.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[10];

    items[0] = (tMenuItem){
        "Playing...", ITEM, action_playing_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "The Panel...", ITEM, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "The PANEL Tab...", ITEM, action_panel_tab_help, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "Condition...", ITEM, action_condition_help, 0, NULL, 0, 0.0, NULL
    };
    items[4] = (tMenuItem){
        "The Effects...", ITEM, action_effects_help, 0, NULL, 0, 0.0, NULL
    };
    items[5] = (tMenuItem){
        "The Sequencer...", ITEM, action_seq_help, 0, NULL, 0, 0.0, NULL
    };
    items[6] = (tMenuItem){
        "The Randomizer...", ITEM, action_rand_help, 0, NULL, 0, 0.0, NULL
    };
    items[7] = (tMenuItem){
        "Check for Updates...", ITEM, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[8] = (tMenuItem){
        "About 303Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[9] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

const tMenuBarItem gA303MenuBar[] = {
    {"Presets",  slpb_open_menu                      },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};
