/*
 * Pulse2Alike - what each control does, in the words of its tooltip.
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
#ifndef __P2_HELP_H__
#define __P2_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kP2Help[] = {
    {"OSC 2", "Shape", "The waveform it plays. X3-PWM and X1-PWM mix its pulse with oscillator 3 or 1 into a rougher, clashing tone."},
    {"OSC 1", "Shape", "The waveform it plays. Some choices stack several detuned copies, or let the keys held play as a chord."},
    {"OSC 3", "Shape", "The waveform it plays, or in its place the sound coming into the plug-in, or the sound's own output fed back."},
    {"OSC 3", "Route", "Where oscillator 3 goes: into the mix, or unheard, shaking oscillator 2's level, the cutoff or the drive for a rough edge."},
    {"OSC 3", "Sync", "Restarts oscillator 2 with each cycle of oscillator 3, for a hard, bright tone. Oscillator 3 need not be heard."},
    {"MIXER", "Unison", "How far apart the copies are tuned in the unison waveforms. More is wider and thicker."},
    {"GLIDE", "Mode", "When notes slide: never, always, only when they overlap, or only on the way to, or back from, an overlapping note."},
    {"MODULATION", "Env", "How far the filter envelope moves the cutoff for each note. Below zero moves it down."},
    {"MODULATION", "Keytrk", "How far the cutoff follows the keyboard, so high notes stay as bright as low ones."},
    {"MODULATION", "Velo", "How much harder playing opens the filter."},
    {"AMP", "Curve", "How Drive distorts: Tube is warm and round, Fuzz hard and buzzy. FX is silent, as on the instrument, unless Anomalies is at 0."},
    {"AMP", "Volume", "The loudness of this sound, saved with it."},
    {"MASTER", "Master", "The loudness of the whole plug-in. It stays as it is when the sound changes."},
    {"FILTER ENV|AMP ENV", "Loop", "Keeps the envelope going while the key is held: A-D repeats the attack and decay, D-D falls and rises evenly."},
    {"FILTER ENV|AMP ENV", "Trigger", "Single starts it only after all keys are up. Retrigger starts it at every key. Those marked 2 start from zero each time."},
    {"MOD #", "Source", "Chooses what moves it while you play: an envelope, an LFO, a wheel or the keyboard. The Amount beside it sets how far."},
    {"MOD #", "Target", "Chooses what the source moves."},
    {"ARPEGGIATOR", "Arp", "Plays the keys you hold one after another, in time with the host. Hold keeps them running after you let go, until the next key."},
    {"ARPEGGIATOR", "Mode", "The order of the notes: as you played them, or by pitch for those marked #, up, down or both ways. Rand is any order."},
    {"ARPEGGIATOR", "Pattern", "The number of the pattern the real instrument takes its steps from. Here the STEPS below are what plays."},
    {"TIMING", "Step", "How long each note lasts against its step. Low is short and clipped; above 100% notes run into one another."},
    {"TIMING", "Swing", "Makes every other step longer, so straight steps lean towards a shuffle. 50% is straight."},
    {"TIMING", "Delay", "Moves the whole arpeggio earlier or later against the host's beat."},
    {"TIMING", "Accent", "Chooses something, such as an LFO, that plays a step harder whenever it is higher than the key was played."},
    {"PLUG-IN", "OvrSmp", "Works at a higher rate inside, for cleaner highs. Uses more of the computer."},
    {"PLUG-IN", "Anomalies", "How many of the instrument's quirks are kept. 0 is without them, 50 as measured; above that the oscillators drift."},
    {"PLUG-IN", "Hiss", "Keeps the instrument's faint hiss under the notes."},
    {"PLUG-IN", "Thump", "Keeps the low bump heard under the start of a note as the amplifier opens."},
    {"PLUG-IN", "Drive Fade", "On lets a driven sound grow quieter as the filter closes, as on the instrument. Off keeps its level."},
    {"PERFORMANCE", "Bend +", "How far the pitch wheel bends up, in semitones."},
    {"PERFORMANCE", "Bend -", "How far the pitch wheel bends down, in semitones."},
    {"PERFORMANCE", "Fade 1", "With the Para waveforms: how long a note you let go takes to fade while others are still held."},
    {"PERFORMANCE", "Fade 2", "With the Para-4 waveforms: how long oscillator 2's notes take to fade once let go while others are still held."},
    {"PERFORMANCE", "Ctrl X", "The number of the MIDI controller that Control X stands for as a modulation source."},
};
// *INDENT-ON*

#endif // __P2_HELP_H__
