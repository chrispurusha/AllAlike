/*
 * Restrike - what each control does, for its tooltip.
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
// The rows are looked in before SynthLib's own: its code-notes/controlHelp.c.md.

#ifndef RS_HELP_H
#define RS_HELP_H

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kRsHelp[] = {
    {"SOUND", "Morph", "Goes from sound A to sound B: the tones slide and the noise changes. It does nothing without a sound B."},
    {"SOUND", "Body", "The loudness of the ringing tones. At the bottom only the noise is left."},
    {"SOUND", "Noise", "The loudness of the noise: the stick, the wires, the hiss. At the bottom only the tones are left."},
    {"PITCH", "Tune", "The pitch of the whole sound, in semitones."},
    {"PITCH", "Bend", "Starts the tones this far above or below their pitch and lets them glide to it."},
    {"PITCH", "Time", "How long the Bend takes."},
    {"PITCH", "Spread", "Moves the higher tones away from the lowest, or towards it. It changes the material rather than the pitch."},
    {"SHAPE", "Decay", "How long the tones ring, against how long they were made to."},
    {"SHAPE", "Noise Decay", "How long the noise lasts, against how long it was made to."},
    {"SHAPE", "Snap", "Makes the first hundredth of a second louder or softer: a harder or a softer stick."},
    {"SHAPE", "Tone", "Tilts the whole sound: up is brighter, down is darker."},
    {"PLAY", "Velocity", "How much a softer note is quieter and duller. At 0 every note is the same."},
    {"PLAY", "Human", "How much one hit differs from the next. At 0 the tones are the same every time."},
    {"PLAY", "Choke", "Pads with the same number cut each other off, as a closed hi-hat does an open one."},
    {"OUTPUT", "Pan", "Where the pad is between left and right."},
    {"OUTPUT", "Level", "The loudness of this pad."},
    {"WHOLE", "Keys", "Plays the chosen pad up and down the keyboard, from C2 up. The pads stay on their own notes."},
    {"WHOLE", "Volume", "The loudness of all the pads together."},
};
// *INDENT-ON*

#endif
