/*
 * 808Alike - what each control does, in the words of its tooltip.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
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
// The rows are looked in before SynthLib's own: its code-notes/controlHelp.c.md.
#ifndef X8_HELP_H
#define X8_HELP_H

#include "controlHelp.h"
#include "drumSeqGrid.h"

// *INDENT-OFF*
static const tSynthLibHelp kX8Help[] = {
    DSG_HELP,
    {"BASS DRUM", "Tune", "Tunes the drum, from about half an octave below the instrument's own pitch to a little less than that above it."},
    {"BASS DRUM", "Decay", "How long the drum booms: from a short thud to a long, deep tail."},
    {"BASS DRUM", "Tone", "How much of the click at the start is heard. Lower is soft and round, higher has more attack."},
    {"SNARE DRUM", "Board", "Which of the two circuit boards is heard. REV 1, the earlier one, rings higher and brighter than REV 2."},
    {"SNARE DRUM", "Tune", "Tunes the drum by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"SNARE DRUM", "Tone", "The balance of the drum's two rings. Lower is deeper and rounder, higher is brighter and harder."},
    {"SNARE DRUM", "Snappy", "How much of the rattle of the snare wires is heard."},
    {"*TOM/CONGA", "Sound", "Which of the two the sequencer's track plays. From the keyboard each has a key of its own."},
    {"*TOM/CONGA", "Tuning", "Tunes the drum up or down, tom and conga alike."},
    {"*TOM/CONGA", "Decay", "Makes the drum ring for a quarter to four times as long. The middle is the instrument's own length."},
    {"RIM/CLAVES|CLAP/MARACAS", "Sound", "Which of the two the sequencer's track plays. From the keyboard each has a key of its own."},
    {"RIM/CLAVES|CLAP/MARACAS", "Tune", "Tunes the sound by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"COWBELL", "Tune", "Tunes the bell by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"CLOSED HAT", "Tune", "Tunes the hat by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"CLOSED HAT", "Decay", "Makes the closed hat ring for a quarter to four times as long. The middle is the instrument's own length."},
    {"OPEN HAT", "Tune", "Tunes the hat by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"OPEN HAT", "Decay", "How long the open hat rings. A closed hat cuts it off."},
    {"CYMBAL", "Tone", "The balance of low clang and high sizzle. Higher is brighter."},
    {"CYMBAL", "Decay", "How long the cymbal rings."},
    {"BASS DRUM|SNARE DRUM|LOW TOM*|MID TOM*|HI TOM*|RIM*|*CLAP*|CLOSED HAT|OPEN HAT|CYMBAL|COWBELL|CRASH|RIDE", "Gain", "Pushes the drum into a soft ceiling before Level. Its tail gets louder and its peaks flatten, for a thicker, harder sound."},
    {"MASTER", "Accent", "How much louder accented hits are: those on accented steps, and keys of velocity over 100."},
    {"SNARE: LOWER RESONATOR|SNARE: UPPER RESONATOR", "C58|C59|C60|C61", "One of the two capacitors of this ring. Smaller raises its pitch, larger lowers it."},
    {"SNARE: LOWER RESONATOR|SNARE: UPPER RESONATOR", "R197|R198", "The resistor to ground that sets this ring's pitch. Smaller raises it, larger lowers it."},
    {"SNARE: LOWER RESONATOR|SNARE: UPPER RESONATOR", "R196|R195", "The resistor that feeds this ring back into itself. Larger lets it ring for longer; it shifts the pitch too."},
    {"SNARE: TRIGGER AND TONE", "Reset", "BOARD puts the snare's parts back to the values fitted on the board chosen beside it. REV 1 is the earlier board, which rings higher."},
    {"SNARE: TRIGGER AND TONE", "R191", "The resistor that carries the trigger to the upper ring. Smaller strikes it harder."},
    {"SNARE: TRIGGER AND TONE", "R200", "The resistor between the upper ring and Tone. Larger makes that ring quieter. Only the REV 1 board has it."},
    {"SNARE: TRIGGER AND TONE", "Tone", "The balance of the drum's two rings. Lower is deeper and rounder, higher is brighter and harder."},
    {"BASS DRUM: BRIDGED-T|RIM SHOT: BRIDGED-T|LOW TOM: BRIDGED-T|MID TOM: BRIDGED-T|HIGH TOM: BRIDGED-T", "Reset", "Puts this drum's parts back to the values fitted on the board."},
    {"BASS DRUM: BRIDGED-T|RIM SHOT: BRIDGED-T|LOW TOM: BRIDGED-T|MID TOM: BRIDGED-T|HIGH TOM: BRIDGED-T", "C*", "One of the two capacitors that set the drum's pitch. Smaller raises it, larger lowers it."},
    {"BASS DRUM: BRIDGED-T|RIM SHOT: BRIDGED-T|LOW TOM: BRIDGED-T|MID TOM: BRIDGED-T|HIGH TOM: BRIDGED-T", "R167|R316|R228|R257|R284", "The resistor to ground that sets the drum's pitch. Smaller raises it, larger lowers it."},
    {"BASS DRUM: BRIDGED-T|RIM SHOT: BRIDGED-T|LOW TOM: BRIDGED-T|MID TOM: BRIDGED-T|HIGH TOM: BRIDGED-T", "R166|R315", "The resistor that feeds the drum's ring back into itself. Larger lets it ring for longer; it shifts the pitch too."},
    {"COWBELL: OSCILLATORS", "Reset", "Puts the cowbell's parts back to the values fitted on the board."},
    {"COWBELL: OSCILLATORS", "C6|R44", "The capacitor and resistor that set the lower of the bell's two notes. Larger lowers it, smaller raises it."},
    {"COWBELL: OSCILLATORS", "C5|R45", "The capacitor and resistor that set the upper of the bell's two notes. Larger lowers it, smaller raises it."},
    {"OUTPUTS", "*", "MAIN mixes this drum with the others. OWN sends it to an output pair of its own, after its Level and Pan, for the host to treat apart."},
    {"PLUG-IN", "Anti-alias", "Keeps the edge that Gain adds clean, so that no out-of-tune tones come with it. Off is rougher and uses less of the computer."},
    {"PLUG-IN", "Tails", "On lets hits still ringing end with the old sound when another kit is loaded. Off cuts them short."},
    {"PLUG-IN", "Sample Sets", "Plays each drum from a set of up to eight hits made in advance at its present setting, which saves the computer work. Off makes every hit afresh."},
    {"PANEL", "CLEAR", "With the mode dial at PATTERN CLEAR, empties the pattern. While writing, the next step key pressed becomes the last step."},
    {"PANEL", "START/STOP", "Starts and stops the pattern."},
    {"PANEL", "TAP", "Plays a fill for as long as it is held: variation E or F, as the switch above chooses."},
    {"PANEL", "STEP KEY", "In the two WRITE modes turns this step on or off for the drum chosen. In the play modes picks a pattern."},
};
// *INDENT-ON*

#endif // X8_HELP_H
