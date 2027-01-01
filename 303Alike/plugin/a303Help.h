/*
 * 303Alike - what each control does, in the words of its tooltip.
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
#ifndef __A303_HELP_H__
#define __A303_HELP_H__

#include "controlHelp.h"
#include "monoSeqTab.h"

// *INDENT-OFF*
static const tSynthLibHelp kA303Help[] = {
    MSEQT_HELP,
    {"VCO", "Wave", "The waveform it plays: the saw is bright and full, the square hollow and woody."},
    {"VCO", "Tuning", "Tunes it up or down by as much as an octave."},
    {"VCF", "Env Mod", "How far each note opens the filter before it falls back. Low is even, high is the familiar squelch."},
    {"VCF", "Decay", "How long the filter takes to fall back after a note starts. Accented notes always use the shortest."},
    {"VCF", "Accent", "How much accented notes stand out: louder and brighter. Accented steps and keys of velocity 100 and over count."},
    {"CONDITION", "Condition", "The age of this copy. New plays exactly as set; higher lets parts stray, with hiss and drift. Each copy strays in its own way, kept with the project."},
    {"CONDITION", "VCF Trim", "The trimmer inside that centres the filter. Lower brightens the whole range of Cutoff, higher darkens it."},
    {"CONDITION", "Soft Atk", "Opens each note over a few milliseconds, taking off the click at its start. Zero is as built."},
    {"DRIVE", "Type", "How it distorts, from warm overdrive to fuzz and metal. Compressor evens out the level instead."},
    {"DRIVE", "Tone", "Tilts the sound after the drive. Below the middle is heavier in the bass, above it brighter."},
    {"DRIVE", "Depth", "How hard the sound is pushed. Zero is off; more is dirtier and more even."},
    {"DELAY", "Type", "What is added: echoes, echoes from side to side, a chorus, a flanger, or chorus and echoes together."},
    {"DELAY", "Time", "The time between echoes, in milliseconds or as a note value. For the chorus and flanger it is the speed of the movement."},
    {"DELAY", "Level", "How loud the echoes are, or how deep the chorus or flanger is. Zero is off."},
    {"VOICE", "Parts", "Puts every part on this page back to the value fitted on the board."},
    {"SLIDE", "C35", "The capacitor that smooths the pitch between notes. Larger makes slides slower."},
    {"SLIDE", "R93", "The resistor that feeds the slide's capacitor. Larger makes slides slower."},
    {"VCF: LADDER", "C18|C19|C24|C26", "One of the four capacitors that set where the filter cuts. Larger is darker, smaller brighter. Changing only one also alters the resonance."},
    {"VCF: LADDER", "C25", "The capacitor in the path that feeds the resonance back. It sets how much of the bass takes part in the resonance."},
    {"VCF: LADDER", "VR4", "The value of the Reso knob itself. It sets the resonance's range, and how far accents sweep the filter with Reso up."},
    {"VCF: ENVELOPE (MEG)", "C62", "The capacitor of the filter's envelope. Larger makes the filter fall more slowly on every note."},
    {"VCF: ENVELOPE (MEG)", "R138", "The fixed resistor behind the Decay knob. Larger lengthens the shortest decay, which accented notes always use."},
    {"VCF: ENVELOPE (MEG)", "VR6", "The value of the Decay knob itself. Larger allows a longer decay."},
    {"ACCENT SWEEP", "C13", "The capacitor that stores up accents. Larger makes the filter's sweep on an accent slower, and lets accents close together build up more."},
    {"ACCENT SWEEP", "R46", "The resistor that feeds the accent's capacitor. Larger makes the filter's sweep on an accent slower to rise."},
    {"VCA: ENVELOPE", "C42", "The capacitor of the loudness envelope. Larger lets a held note ring for longer."},
    {"VCA: ENVELOPE", "R123", "The resistor that empties the loudness envelope. Larger lets a held note ring for longer."},
    {"PLUG-IN", "Tails", "On lets the last note and its echoes ring on with the old sound when another preset is loaded. Off cuts them short."},
    {"PLUG-IN", "Smooth", "On glides the cutoff as it is turned. Off lets it step, as coarse controllers do."},
    {"PLUG-IN", "Effects", "Off leaves the voice alone: Drive and Delay are both passed by."},
    {"PLAY", "Ctrl Keys", "Lets the lowest MIDI notes run the sequencer: 0 to 7 pick variation A to H, 9 starts it and 11 stops it. They no longer play notes."},
    {"TUNING", "Master", "The pitch of the A above middle C. 440 Hz is the usual."},
    {"PANEL", "RUN/STOP", "Starts and stops the sequencer."},
    {"PANEL", "PITCH MODE", "Makes the keys below play notes."},
    {"PANEL", "NORMAL MODE", "Makes the white keys below pick patterns."},
    {"PANEL", "WHITE KEY #", "In NORMAL MODE picks a pattern of this group and section. In PITCH MODE plays a note."},
    {"PANEL", "BLACK KEY", "Plays a note in PITCH MODE."},
    {"PANEL", "TRANSPOSE DOWN", "Moves the pattern down a semitone."},
    {"PANEL", "TRANSPOSE UP", "Moves the pattern up a semitone."},
    {"PANEL", "SECTION A", "The white keys pick the first eight patterns of the group."},
    {"PANEL", "SECTION B", "The white keys pick the second eight patterns of the group."},
};
// *INDENT-ON*

#endif // __A303_HELP_H__
