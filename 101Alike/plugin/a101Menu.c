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
#include "synthlibPresetBar.h"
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
               "PORTAMENTO Mode: On glides every note at its Time, Auto only a key pressed while another is held, "
               "Off never. Env Trig: Gate+Trig attacks on every key, Gate only after all keys are up, LFO repeats "
               "the envelopes at the MODULATOR's rate.\n\n"
               "Pitch bend is the bender's lever: GLOBAL's Bend is its reach (12 st, the hardware's, at Bend VCO "
               "10), Bend VCF how far it moves the filter; the mod wheel is its push, LFO Mod how deep. Hold, or "
               "the sustain pedal, keeps a note sounding after the key is up.\n\n"
               "EXTRAS, ours and Off at first: VELOCITY lowers the VCF's Freq (by up to 2), its Env amount and "
               "the level (by up to 30 dB) for a softer note. TB-303: Slide glides only a key pressed while "
               "another is held, in a TB-303's time, with no new attack; Accent opens the filter and lifts the "
               "level for velocity over 100.\n\n"
               "SEQ's Keys: Play, the keys play as above; Transpose, a key moves the running pattern by its distance "
               "from Root. GLOBAL's Ctrl Keys On: MIDI notes 0 to 7 play variation A to H, 9 starts, 11 stops.");
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The Panel",
               "101: the instrument's sections in the order the signal meets them, sliders 0 to 10 as printed. "
               "VCA holds the instrument's one envelope; VCF ENV is ours: Shared, the VCF follows that envelope "
               "as built, Own gives it an ADSR of its own.\n\n"
               "ARP: the arpeggio and its SCATTER (Help > The Arpeggio).\n\n"
               "SEQ: the step sequencer and its randomizer; Seq On gives it the voice. EXTRAS: velocity, the "
               "TB-303 touches (Help > Playing) and the effects (Help > The Effects).\n\n"
               "CIRCUIT: parts of the voice's circuit as the schematic names them, each from a quarter to four times "
               "the board's value; BOARD puts every part back. R196: Drawn as the schematic, Board as built.\n\n"
               "GLOBAL: Headroom lowers the output in steps; Osc Reset starts the VCO's cycle afresh on a new "
               "note; Effects Off bypasses the effects; the bender, TRANSPOSE; Master sets A, 420 to 460 Hz.\n\n"
               "Presets: the top row is the sound, the row under it the pattern; the Presets menu stores, renames "
               "and removes them. A program change loads a sound. GLOBAL's Tails On lets the note you leave, and its "
               "echoes, end in the old sound; the next note plays the new one. The meters, the scope and CLIP show the output.\n\n"
               "Dials drag; Controls sets how, and the Classic or Shaded Look. "
               "A diagnostic log: touch /tmp/x101alike-log, reload; read /tmp/x101alike.log.");
}

static void action_arp_help(int index) {
    (void)index;
    show_alert("The Arpeggio",
               "Arpeggio On plays the keys held one at a time. Type: Up, low to high; U&D, up and back (the top "
               "and bottom once each); Down, high to low; the 2 Oct types run the keys, then the same an octave "
               "up. Off plays the keys as they are; SEQ's Seq On takes the voice from it.\n\n"
               "The first note sounds as the first key goes down; the rest follow on the host's beat at Step, "
               "1/4 to 1/32, with triplets. Each lasts half its step. With the host stopped it keeps its own time at "
               "the host's last tempo.\n\n"
               "SCATTER varies the rhythm: Depth sets how many of every eight steps it touches, always the same "
               "ones. Rests drops their notes, Octaves lifts them an octave, Ratchet plays them twice, Accents at "
               "full velocity, Long holds them nearly the whole step.\n\n"
               "Hold, or the sustain pedal, keeps the keys playing after they are let go; keys pressed while some "
               "are still down join them, and a new chord after letting go replaces them.\n\n"
               "The arpeggio's notes run through Porta Mode as notes played one after another.");
}

static void action_seq_help(int index) {
    (void)index;
    show_alert("The Sequencer",
               "Up to 16 steps in each of eight variations, A to H. A step has a note, its octave, a gate (rest, "
               "note or tie), an accent and a slide. Click a cell: NOTE and OCTAVE, the left half lowers, the right "
               "half raises; GATE goes rest, note, tie; ACCENT and SLIDE turn on and off. A step's number sets the last "
               "step. A note's gate lasts half a step; a slide holds it into the next note and glides at the Porta "
               "time; a tie holds the note through its step. An accent plays the note at velocity 120 instead of 90, "
               "heard through Vel VCF and Vel VCA.\n\n"
               "It follows the host's position and tempo, every note on its sample. Sync On starts and stops it with "
               "the host; START runs it on its own. Scale is the step's length; Shuffle delays every second step, 50 % "
               "straight to 75 %. Mode: Forward, Reverse, Ping-pong, Random. Transpose moves the pattern.\n\n"
               "EDIT picks the variation shown, PLAY the ones played in turn; right-click either for Cut, Copy, Paste "
               "and Clear. VIEW shows 1 to 8. ROT moves the steps round; shift-click selects. DRAG MIDI drags a clip; "
               "CC 102 On marks its slides with controller 102 too.");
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

static void action_effects_help(int index) {
    (void)index;
    show_alert("The Effects",
               "On EXTRAS, all off at first. The voice goes through Tone, then Crusher, then the Volume, "
               "then the Delay and last the Reverb, which hears the echoes too. GLOBAL's Effects Off takes them "
               "all out and gives the voice alone. Every knob runs 0 to 255.\n\n"
               "AMP Tone: flat at 0; turned down it lifts the bass, up the treble, by up to about 12 dB.\n\n"
               "Crusher holds the signal at a rate that falls as it is turned up, in coarse steps; its first "
               "steps blend it in.\n\n"
               "Delay is the echoes' level, 0 off; Time is from 10 to 800 ms, or with Sync On a note value at "
               "the host's tempo, 1/32 to a whole note.\n\n"
               "Reverb is a small plate's level.");
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole instrument, with this plug-in's own controls in the same style: the "
               "filter's separate envelope, and the effects to the right of the keys. The control moved "
               "shows its value.\n\n"
               "The keys play. PLAY starts and stops the sequencer, LOAD opens the SEQ tab to write one, "
               "and KEY TRANSPOSE has the keys move the running pattern.");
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
        "The Arpeggio...", ITEM, action_arp_help, 0, NULL, 0, 0.0, NULL
    };
    items[4] = (tMenuItem){
        "The Sequencer...", ITEM, action_seq_help, 0, NULL, 0, 0.0, NULL
    };
    items[5] = (tMenuItem){
        "The Randomizer...", ITEM, action_rand_help, 0, NULL, 0, 0.0, NULL
    };
    items[6] = (tMenuItem){
        "The Effects...", ITEM, action_effects_help, 0, NULL, 0, 0.0, NULL
    };
    items[7] = (tMenuItem){
        "Check for Updates...", ITEM, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[8] = (tMenuItem){
        "About 101Alike...", ITEM, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[9] = END_OF_MENU;
    open_context_menu(anchor, items, 0, 0.0);
}

const tMenuBarItem gA101MenuBar[] = {
    {"Presets",  slpb_open_menu                      },
    {"Controls", synthlib_panel_ui_open_controls_menu},
    {"Help",     open_help_menu                      },
    {NULL,       NULL                                },
};
