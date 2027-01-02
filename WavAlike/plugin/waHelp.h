/*
 * WavAlike - what each control does, in the words of its tooltip.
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
#ifndef __WA_HELP_H__
#define __WA_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kWaHelp[] = {
    {"OSC #", "Table", "Which wavetable it plays while Wave is Wavetable."},
    {"OSC #", "FM", "While Wave is FM: how many sine waves act on one another and at what pitches. More of them is brighter, and uneven ratios ring like bells."},
    {"OSC 1", "Misc", "While Wave is Misc: three kinds of noise, sines with overtones, a synced sine, or a pulse of fixed width."},
    {"OSC 1", "Sync", "With Pulse, Saw and Triangle: restarts the wave at the note's own pitch, for a hard, bright tone that Shape then sweeps."},
    {"OSC 1", "Shape", "Bends the wave: the width of a pulse, a second saw against the first, the edge of a triangle or FM, the pitch of a sync, the tone of a noise."},
    {"OSC 2", "Shape", "Bends the wave: the width of a pulse, a second saw against the first, the edge of a triangle or FM. Samples use Decay instead."},
    {"OSC MOD", "Type", "How oscillator 2 bends oscillator 1: FM moves its pitch, PM its phase, which keeps the same depth on every key."},
    {"OSC MOD", "Amount", "How strongly oscillator 2 bends oscillator 1. A little adds edge; a lot turns to bells and noise."},
    {"OSC 2", "Sample", "Which sampled instrument it plays while Wave is Sample."},
    {"OSC 2", "S.Wave", "Which single sampled wave it plays while Wave is Sampled Wave."},
    {"OSC 2", "Skip Attack", "On starts the sample after its attack, so that it can be given another."},
    {"OSC 2", "Decay", "While Wave is Sample: how long the sample takes to fade away by itself."},
    {"PLAYING", "Mono", "Poly plays chords. Mono plays one note at a time; Legato does too, and joined notes do not start the envelopes again."},
    {"PLAYING", "Vibrato", "What brings the vibrato in: nothing, a wait after the note of three lengths, finger pressure or the wheel."},
    {"PLAYING", "Octave", "Moves this slot up or down by octaves."},
    {"PLAYING", "Chord", "On plays the chord you held when it was switched on from every single key."},
    {"FILTER", "Type", "What the filter does: low-pass, high-pass, band-pass, a comb that rings at a pitch, several peaks at once, or vowels."},
    {"FILTER", "Slope", "How steeply LP, HP and BP cut. 24 dB is rounder and darker, 12 dB more open. With Comb it changes the tone."},
    {"FILTER", "Res/Vocal", "Stresses the frequencies around the cutoff. With Vocal it changes the vowel instead."},
    {"SLOT OUT", "Level", "The loudness of this slot against the other."},
    {"LFO 1", "Poly", "On gives every note an LFO of its own. Off moves all notes together."},
    {"LFO 2", "Single", "On runs the LFO once for each note and then rests, like a small envelope."},
    {"MOD ENVELOPE", "Dec/Rel", "How long it takes to fall again: from its peak, or with AR on from when the key is let go."},
    {"MOD ENVELOPE", "AR", "On holds the peak while the key is down and falls when it is let go. Off falls at once."},
    {"CHORUS", "Chorus", "Thickens this slot with a slowly moving copy, in three strengths."},
    {"TUBE AMP", "On", "Switches the tube amplifier's drive in or out. Both slots go through it."},
    {"DELAY", "Tempo", "How long before the sound comes back."},
    {"DELAY", "Stereo", "On throws the repeats from side to side. Off keeps them in the middle."},
    {"PLUG-IN", "Tails", "On lets the notes of the program you leave play out when another is loaded. Off cuts them."},
    {"PLUG-IN", "Anti-alias", "On keeps high notes clean of harsh, out-of-tune tones. Off is how the hardware behaves."},
    {"TUNING", "Transpose", "Moves everything you play up or down by semitones."},
    {"TUNING", "Vibrato", "How fast the vibrato goes."},
};
// *INDENT-ON*

#endif // __WA_HELP_H__
