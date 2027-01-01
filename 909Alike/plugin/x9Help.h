/*
 * 909Alike - what each control does, in the words of its tooltip.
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
#ifndef X9_HELP_H
#define X9_HELP_H

#include "controlHelp.h"
#include "drumSeqGrid.h"

// *INDENT-OFF*
static const tSynthLibHelp kX9Help[] = {
    DSG_HELP,
    {"BASS DRUM", "Tune", "How high the pitch starts before it falls. Higher is a harder knock; the low note it settles on stays the same."},
    {"BASS DRUM", "Attack", "How loud the click at the very start is. More cuts through a mix."},
    {"BASS DRUM", "Decay", "How long the drum booms after the knock."},
    {"SNARE DRUM", "Tune", "Tunes the drum's two tones up or down."},
    {"SNARE DRUM", "Tone", "How long the noise of the snare rings, and with it how bright the drum is."},
    {"SNARE DRUM", "Snappy", "How much of the rattle of the snare wires is heard."},
    {"* TOM", "Tune", "Tunes the tom up or down."},
    {"* TOM", "Decay", "How long the tom rings."},
    {"RIM SHOT|HAND CLAP", "Tune", "Tunes the sound by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"CLOSED HAT|OPEN HAT", "Tune", "Tunes the hat by as much as an octave up or down. The middle is the instrument's own pitch."},
    {"CLOSED HAT|OPEN HAT", "Decay", "How long the hat rings. The two hats are one circuit, so each cuts the other off."},
    {"CRASH|RIDE", "Tune", "Tunes the cymbal up or down; lower is also longer."},
    {"CRASH|RIDE", "Decay", "Makes the cymbal ring for a quarter to four times as long. The middle is the instrument's own length."},
    {"BASS DRUM|SNARE DRUM|LOW TOM*|MID TOM*|HI TOM*|RIM*|*CLAP*|CLOSED HAT|OPEN HAT|CYMBAL|COWBELL|CRASH|RIDE", "Gain", "Pushes the drum into a soft ceiling before Level. Its tail gets louder and its peaks flatten, for a thicker, harder sound."},
    {"MASTER", "Accent", "How much louder accented hits are: those on accented steps, and keys of velocity over 100."},
    {"BASS DRUM: VCO, ENVELOPES", "Reset", "Puts the bass drum's parts back to the values fitted on the board."},
    {"BASS DRUM: VCO, ENVELOPES", "C14|R59", "A part of the oscillator that sets how low the drum is. Larger lowers its pitch, smaller raises it."},
    {"BASS DRUM: VCO, ENVELOPES", "C9", "The capacitor of the pitch envelope. Larger makes the fall in pitch at the start last longer."},
    {"BASS DRUM: VCO, ENVELOPES", "C8", "The capacitor of the loudness envelope. Larger lets the drum boom for longer."},
    {"SNARE: VCOS", "Reset", "Puts the snare's parts back to the values fitted on the board."},
    {"SNARE: VCOS", "C69|C71", "The capacitor that sets the pitch of one of the snare's two tones. Larger lowers it, smaller raises it."},
    {"RIM SHOT: BRIDGED-T", "Reset", "Puts the rim shot's parts back to the values fitted on the board."},
    {"RIM SHOT: BRIDGED-T", "C*", "The capacitor that sets the pitch of one of the rim shot's three rings. Smaller raises it, larger lowers it."},
    {"* TOM: VCOS", "Reset", "Puts this tom's parts back to the values fitted on the board."},
    {"* TOM: VCOS", "C*", "The capacitor that sets the pitch of one of the tom's three oscillators. Larger lowers it, smaller raises it."},
    {"OUTPUTS", "*", "MAIN mixes this drum with the others. OWN sends it to an output pair of its own, after its Level and Pan, for the host to treat apart."},
    {"PLUG-IN", "Anti-alias", "Keeps the edge that Gain adds clean, so that no out-of-tune tones come with it. Off is rougher and uses less of the computer."},
    {"PLUG-IN", "Tails", "On lets hits still ringing end with the old sound when another kit is loaded. Off cuts them short."},
    {"PLUG-IN", "Sample Sets", "Plays each drum from a set of up to eight hits made in advance at its present setting, which saves the computer work. Off makes every hit afresh."},
    {"PLUG-IN", "Hat Samples", "YOURS plays the hats and cymbals from your own samples where you have put them. GENERATED always makes them in the plug-in."},
    {"PANEL", "START", "Starts the pattern from its first step."},
    {"PANEL", "STOP/CONT", "Stops the pattern, or starts it again."},
    {"PANEL", "PATTERN PLAY #", "Makes the keys below pick patterns 1 to 16, 17 to 32 or 33 to 48. Pressing the lit one again makes them write."},
    {"PANEL", "TEMPO", "Shows the host's tempo in the display. Pressing it again goes back."},
    {"PANEL", "BACK", "Goes to the variation before this one."},
    {"PANEL", "FWD", "Goes to the next variation."},
    {"PANEL", "TOTAL ACCENT", "Makes the keys below write the accents, which every drum follows. Pressing it again goes back to a drum."},
    {"PANEL", "LAST STEP", "The next key pressed becomes the pattern's last step."},
    {"PANEL", "SCALE", "Changes the length of each step: 1/16 triplets, 1/8 triplets, 1/32 or 1/16. The lamp shows which."},
    {"PANEL", "SHUFFLE/FLAM", "Makes the keys below set the feel: 1 to 7 the shuffle, 9 to 16 how wide the flams are."},
    {"PANEL", "CLEAR", "Empties the chosen drum's steps. After SHIFT it empties the whole variation."},
    {"PANEL", "INSTRUMENT SELECT", "The next key pressed picks the drum to write."},
    {"PANEL", "SHIFT", "Changes what the next button does: CLEAR empties all drums, and PATTERN PLAY makes the keys write."},
    {"PANEL", "STEP KEY", "While writing, steps through on, soft and off for the chosen drum. With a PATTERN PLAY button lit it picks a pattern."},
};
// *INDENT-ON*

#endif // X9_HELP_H
