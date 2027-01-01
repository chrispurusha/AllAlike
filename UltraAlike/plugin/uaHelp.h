/*
 * UltraAlike - what each control does, in the words of its tooltip.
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
#ifndef __UA_HELP_H__
#define __UA_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kUaHelp[] = {
    {"PITCH", "Transp", "Moves the whole preset up or down by semitones, as if it were played on other keys."},
    {"PITCH", "Coarse", "Tunes the sound up or down by semitones."},
    {"PITCH", "Fine", "Tunes the sound by small fractions of a semitone."},
    {"PITCH", "NonTr", "On plays the sample at one pitch on every key. Off follows the keyboard."},
    {"PITCH", "Root", "For a sample on its own: the key that plays it at its own pitch."},
    {"PITCH", "Low", "The lowest key that plays."},
    {"PITCH", "High", "The highest key that plays."},
    {"PLAY", "Solo", "Off plays chords. Every other setting plays one note at a time, a new note ending the last; for now they all do it in the same way."},
    {"PLAY", "Glide", "How long the pitch takes to slide from the last note to the new one."},
    {"PLAY", "Bend", "How far the pitch wheel bends, in semitones. A bank's own preset may set this itself."},
    {"SAMPLE", "Start", "How far into the sample it starts. Moving it in cuts off the attack."},
    {"CHORUS", "Amount", "Doubles each note, one a little flat and one a little sharp, for a thicker sound. 0 is off."},
    {"CHORUS", "Width", "How far apart left and right the two stand."},
    {"CHORUS", "Delay", "Starts one of the two a moment after the other."},
    {"OUTPUT", "Velocity", "How much louder harder playing is. Most bank presets set this themselves with a cord."},
    {"AMP ENV RATE", "Atk#", "How slowly the level moves through this part of the attack. 0 jumps, higher is slower."},
    {"AMP ENV RATE", "Dcy#", "How slowly the level moves through this part of the decay. 0 jumps, higher is slower."},
    {"AMP ENV RATE", "Rls#", "How slowly the level moves through this part of the release, once the key is let go. 0 jumps, higher is slower."},
    {"AMP ENV LEVEL", "Atk#", "The level this part of the attack goes to."},
    {"AMP ENV LEVEL", "Dcy1", "The level the first part of the decay goes to."},
    {"AMP ENV LEVEL", "Dcy2", "The level the note is held at while the key is down."},
    {"AMP ENV LEVEL", "Rls#", "The level this part of the release goes to. 0 is silence."},
    {"AMP ENV LEVEL", "Depth", "How wide a range the envelope covers. Lower settings make the falls deeper and faster."},
    {"FILTER", "Type", "What the filter does: low-pass, high-pass, band-pass, swept EQs, phasers, vowels, or two bands that morph between two settings."},
    {"FILTER", "Freq", "Where the filter works: its cutoff, its sweep, or for the Morph types how far it has gone from one setting to the other."},
    {"FILTER", "Q", "How strongly the filter stresses the frequencies around its cutoff, or how deep a swept EQ is."},
    {"MORPH", "EQ# Low", "Where this band stands at the bottom of the morph."},
    {"MORPH", "EQ# High", "Where this band stands at the top of the morph."},
    {"MORPH", "EQ# Gain", "How far this band is turned up or down."},
    {"MORPH", "Low Freq", "Where the filter stands at the bottom of the morph."},
    {"MORPH", "Low Shelf", "How the shelf leans at the bottom of the morph: towards the lows or the highs."},
    {"MORPH", "Low Peak", "How strong the peak is at the bottom of the morph."},
    {"MORPH", "High Freq", "Where the filter stands at the top of the morph."},
    {"MORPH", "High Shelf", "How the shelf leans at the top of the morph: towards the lows or the highs."},
    {"MORPH", "High Peak", "How strong the peak is at the top of the morph."},
    {"FX B*", "Algorithm", "Which chorus, flanger, delay or distortion this unit plays."},
    {"FX B*", "LFO Rate", "How fast the chorus or flanger sweeps."},
    {"FX B*", "Delay", "The time between repeats, for the algorithms that are delays."},
    {"FX B*", "Feedback", "How much is fed round again: more repeats, or a sharper, ringing sweep."},
    {"FX B*", "Into A", "How much of this effect goes on into effect A, so that the reverb takes it up."},
    {"FX A*", "Algorithm", "Which reverb, delay or multitap this unit plays."},
    {"FX A*", "Decay", "How long the reverb takes to die away."},
    {"FX A*", "HF Damp", "How quickly the highs die away. It changes the tone of the space from bright to dark."},
    {"FX #*", "Send", "How much of the sound is sent to this effect. The plain sound stays as it is."},
    {"FILTER ENV RATE|AUX ENV RATE", "*", "How slowly this part of the envelope moves to its level. 0 jumps, higher is slower."},
    {"FILTER ENV LEVEL|AUX ENV LEVEL", "Dcy2", "The level held while the key is down. Below zero moves what it is sent to the other way."},
    {"FILTER ENV LEVEL|AUX ENV LEVEL", "*", "The level this part of the envelope goes to. Below zero moves what it is sent to the other way."},
    {"LFO #", "Var", "Makes each note's LFO run a little faster by chance, so that a chord does not move as one."},
    {"LFO #", "Sync", "Key Sync starts the LFO afresh with each note. Free Run lets it go on regardless."},
    {"LFO #", "Rate", "How fast this LFO goes round. The CORDS tabs send it to what it should move."},
    {"LFO #", "Shape", "The path it takes: smooth, a ramp, jumps of several lengths, little tunes in steps, or random."},
    {"LFO #", "Delay", "How long after a note starts the LFO waits before it moves."},
    {"LAG", "Lag #", "How slowly this lag follows what the cords send into it. It turns jumps into glides, for another cord to take."},
    {"CORD*", "Source", "What does the moving: key, velocity, a wheel, an envelope, an LFO, chance or a clock."},
    {"CORD*", "Dest", "What this cord moves: pitch, filter, level, pan, an envelope's speed, another cord, and so on."},
    {"CORD*", "Amount", "How far the source moves it. Below zero moves it the other way."},
    {"GLOBAL", "Anti-alias", "On plays samples cleanly at every pitch. Off adds the grit that hardware samplers give when a sample is moved far from its own pitch."},
    {"GLOBAL", "Headroom", "How far under full level the plug-in plays, to leave room for chords."},
    {"GLOBAL", "Polarity", "Inverted turns the wave upside down, as the hardware's main outputs do. It matters only when mixed with the same sound."},
    {"GLOBAL", "Voices", "The most notes that can sound at once. Fewer uses less of the computer."},
    {"GLOBAL", "Steal", "Which note gives way when every voice is taken: the quietest one already let go, or the oldest."},
    {"GLOBAL", "Same Note", "Piano fades a key's last note when it is struck again, as a damper does. Stack lets each strike ring on."},
    {"GLOBAL", "Pan Bug", "On keeps hard left and right at half the pan range, as some hardware versions did. Off uses the whole range."},
    {"GLOBAL", "Tune", "Tunes the whole instrument up or down a little, to match others."},
};
// *INDENT-ON*

#endif // __UA_HELP_H__
