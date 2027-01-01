/*
 * PpgAlike - what each control does, in the words of its tooltip.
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
#ifndef __WV_HELP_H__
#define __WV_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kWvHelp[] = {
    {"WAVES", "Table", "Which of thirty wavetables it plays from: rows of waves that run from one tone to another. 28 and 29 hold ramps and pulses."},
    {"WAVES", "Upper", "Plays from the second wavetable instead, which is the same one for every sound."},
    {"WAVES", "Osc", "Where in the wavetable the oscillator plays: its basic tone. The last four places are plain waves."},
    {"WAVES", "Env 1", "How far envelope 1 sweeps through the wavetable on each note. This is the sound's main movement."},
    {"WAVES", "Key", "How far the place in the wavetable follows the keyboard, so high notes have another tone than low ones."},
    {"SUB OSC", "Mode", "Offset keeps its wave at a distance from the main one's, Own holds it where Waves is, Env 3 sweeps it with envelope 3, Sub Off silences it."},
    {"SUB OSC", "Waves", "Where in the wavetable the sub oscillator plays. In Offset mode, its distance from the main oscillator's place."},
    {"SUB OSC", "Detune", "How far the sub oscillator is tuned from the main one: a few hundredths of a semitone to thicken, or a fifth, one or two octaves."},
    {"LFO", "Shape", "The path it takes: triangle, rising saw, falling ramp or square, a quarter of the dial each."},
    {"LFO", "Delay", "How long the LFO takes to fade in after a note starts."},
    {"LFO", "Mod", "How strongly the LFO moves what is switched on under LFO TO on the MOD tab. The modulation wheel turns it too."},
    {"ENVELOPE 1", "Attack", "How long the filter and waves take to reach their peak. Above 96 the envelope has an attack and a release only."},
    {"ENVELOPE 2", "Attack", "How long a note takes to reach full level. Above 96 the envelope has an attack and a release only."},
    {"ENVELOPE 1", "Decay|Sustain|Release", "Shapes how the filter and the waves settle during a note. Each one's amount is set by the Env 1 dials."},
    {"ENVELOPE 2", "Decay", "How long a note takes to fall from its peak to the sustain level."},
    {"ENVELOPE 2", "Sustain", "The level a note holds while the key is down."},
    {"ENVELOPE 2", "Release", "How long a note takes to fade after the key is let go."},
    {"ENVELOPE 3", "Attack", "How long it takes to rise. Envelope 3 bends the pitch, or sweeps the sub oscillator's waves."},
    {"ENVELOPE 3", "Decay", "How long it takes to fall back again."},
    {"ENVELOPE 3", "Amount", "How far envelope 3 moves what is switched on under ENVELOPE 3 TO on the MOD tab, and the sub's waves in its Env 3 mode."},
    {"LOUDNESS", "Env 2", "How much level envelope 2 gives each note. At zero the sound is silent."},
    {"LOUDNESS", "Key", "Favours the low notes or the high ones by turning the others down. Even treats them all alike."},
    {"LFO TO", "Pitch", "On lets the LFO move the pitch: vibrato. How much is set by Mod."},
    {"LFO TO", "Sub Pitch", "On lets the LFO move the sub oscillator's pitch."},
    {"LFO TO", "Waves", "On lets the LFO sweep to and fro in the wavetable."},
    {"LFO TO", "Filter", "On lets the LFO open and close the filter."},
    {"LFO TO", "Loudness", "On lets the LFO move the level: tremolo."},
    {"ENVELOPE 3 TO", "Pitch", "On bends the pitch with envelope 3 at each note's start."},
    {"ENVELOPE 3 TO", "Sub Pitch", "On bends only the sub oscillator's pitch with envelope 3."},
    {"TOUCH TO", "Mod", "On lets finger pressure fade the LFO in, in place of its Delay."},
    {"TOUCH TO", "Waves", "On lets finger pressure move the place in the wavetable."},
    {"TOUCH TO", "Filter", "On lets finger pressure move the filter's cutoff."},
    {"TOUCH TO", "Loudness", "On lets finger pressure move the level."},
    {"VELOCITY TO", "Filter", "On makes harder playing brighter."},
    {"VELOCITY TO", "Loudness", "On makes harder playing louder."},
    {"BENDER", "To", "What the pitch wheel moves: the pitch, the filter, the waves, the sub oscillator, or two of them together."},
    {"BENDER", "Interval", "How far the wheel bends the pitch at its end."},
    {"KEYBOARD", "Voices", "How many voices each key plays. Stacking them is thicker, or a chord, and leaves fewer notes: eight, four, two or one."},
    {"SEMITONES", "Voice #", "Tunes this voice up by semitones. With voices stacked on a key it builds chords; otherwise the notes take the voices in turn."},
    {"PLUG-IN", "Headroom", "Lowers the output, so that loud chords stay clear of clipping."},
    {"PLUG-IN", "Tails", "On lets the notes of the preset you leave play out when another is loaded. Off carries them on in the new one."},
    {"PLUG-IN", "Smooth Scan", "On glides and blends from wave to wave as a sound moves through its table. Off steps between them, grainy, as the instrument does."},
    {"TUNING", "Master", "Tunes the whole instrument up or down a little, to match others."},
    {"CALIBRATION", "Filter Open", "How far the filter opens with Cutoff right up. Higher is brighter at the top of the dial."},
    {"CALIBRATION", "Res Trim", "How strong the emphasis is at the top of its dial. Lower is stronger."},
    {"PANEL", "PROGRAM", "Shows the program on the display: its number, wavetable and keyboard mode. The number pad fills in the values."},
    {"PANEL", "DIGITAL", "Shows the switches for the LFO, envelope 3, touch and the bender on the display."},
    {"PANEL", "TUNING", "Shows the tuning of the eight voices on the display."},
    {"PANEL", "ANALOG", "Shows the knobs' values on the display, to type them in."},
    {"PANEL", "DATAT.", "Goes to the data transfer field on the display. Typing 9 there stores the sound."},
    {"PANEL", "KEYB.", "Goes to the keyboard mode on the display: how many voices each key plays."},
};
// *INDENT-ON*

#endif // __WV_HELP_H__
