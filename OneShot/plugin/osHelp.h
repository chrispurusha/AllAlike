/*
 * OneShot - what each control does, in the words of its tooltip.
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
#ifndef __OS_HELP_H__
#define __OS_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kOsHelp[] = {
    {"PLAY", "Mode", "One Shot plays the sample through however short the note is. Gate starts the release when the note is let go."},
    {"PLAY", "Voices", "Poly lets hits overlap. Mono cuts the last one off when a new one starts."},
    {"PLAY", "Reverse", "Plays the sound backwards. Start and End are then counted from its end."},
    {"TRIM", "Delay", "Holds this layer back after the note, to line it up with the others or to flam."},
    {"TRIM", "Start", "Where in the sample it begins, the yellow line at the left of the waveform."},
    {"TRIM", "End", "Where in the sample it stops, the yellow line at the right of the waveform."},
    {"TRIM", "Snap", "On moves Start and End to the nearest place where the wave crosses zero, so they do not click."},
    {"STRETCH", "Stretch", "Makes the sample shorter or longer, from a quarter to four times its length, without changing its pitch."},
    {"STRETCH", "Sync", "On stretches the sample from its own tempo, set as BPM, to the host's."},
    {"STRETCH", "BPM", "The sample's own tempo, which Sync stretches from."},
    {"STRETCH", "Protect", "How much of the start is left unstretched, so the hit keeps its punch: up to the purple line on the waveform."},
    {"STRETCH", "Snap", "On moves the end of the protected part to where the wave crosses zero, so the join does not click."},
    {"STRETCH", "Material", "What is being stretched. Drums keeps hits tight, Solo suits one voice, Tonal chords and basses, Pad long soft sounds. Auto judges for itself."},
    {"PITCH", "Tune", "Tunes the layer up or down by semitones."},
    {"PITCH", "Fine", "Tunes it by hundredths of a semitone."},
    {"PITCH", "Keys", "On plays the layer at the pitch of each key. Off plays it at one pitch on every key."},
    {"PITCH", "Root", "The key that plays the sample at its own pitch."},
    {"PITCH", "Low", "The lowest key that plays this layer."},
    {"PITCH", "High", "The highest key that plays this layer."},
    {"AMP ENVELOPE", "Type", "AHR rises, holds and fades away. AHDSR also falls to a level it keeps while the key is down, for Gate mode."},
    {"AMP ENVELOPE", "Hold", "How long it stays at full level. Inf, at the top, plays the whole sample."},
    {"AMP ENVELOPE", "Release", "How long the sound takes to fade: after the hold, or when the note is let go in Gate mode."},
    {"CURVE", "Attack|Decay|Release", "Bends this stage of the envelope. Above zero it moves fast at first and then tails off, below zero the reverse."},
    {"FILTER", "On", "Switches the layer's filter on or off."},
    {"FILTER", "Low Cut", "Takes away everything below this frequency. Higher is thinner."},
    {"FILTER", "High Cut", "Takes away everything above this frequency. Lower is darker."},
    {"FILTER", "LC Vel", "How far playing strength moves the Low Cut, in octaves. Above zero soft notes keep more lows."},
    {"FILTER", "HC Vel", "How far playing strength moves the High Cut, in octaves. Above zero soft notes are darker."},
    {"FILTER", "Slope", "How firmly both cuts work. Soft shades the sound, 24 dB cuts sharply."},
    {"SATURATION", "On", "Switches the saturation on or off."},
    {"SATURATION", "Mode", "Classic rounds the sound softly, Drums flattens peaks hard, Tape is warmer and has tone dials of its own."},
    {"SATURATION", "Warmth", "In Tape mode: turns the lows up or down before the saturation."},
    {"SATURATION", "HF", "In Tape mode: how much of the top is left. Lower is duller."},
    {"OUTPUT", "Normal", "Raises a quiet sample: at 100% its highest peak reaches full level."},
    {"OUTPUT", "Volume", "The loudness of this layer."},
    {"SWEEP", "Start", "The pitch the kick begins at. Higher gives a sharper knock."},
    {"SWEEP", "End", "The pitch the kick settles at: its note."},
    {"SWEEP", "Sweep", "How long the pitch takes to fall from Start to End. Short is a click, long is a boom."},
    {"SWEEP", "Curve", "How the pitch falls: low drops it almost at once and leaves a long tail, high falls steadily."},
    {"SWEEP", "Shape", "Classic is one smooth fall. Hard starts with a steeper chirp, for a sharper front."},
    {"SWEEP", "Chirp", "In the Hard shape: how long the chirp at the front lasts."},
    {"SWEEP", "Deep", "Lets the pitch sink further all through the tail, for a long, falling boom."},
    {"WAVE", "Phase", "Where in its cycle the wave starts. It changes the click at the very front and how the layer adds to others."},
    {"WAVE", "Low Cut", "Fades the tail out once its pitch is below this frequency, so it does not rumble under what speakers play."},
    {"WAVE", "Mode", "What Drive adds: soft rounding, coarse steps, a saw, a hum, one overtone, or a wave file of your own."},
    {"WAVE", "Drive", "How much of the chosen Mode is added to the plain sine. More is harder and brighter."},
    {"BODY", "Attack", "How long the kick takes to reach full level."},
    {"BODY", "Hold", "How long the kick stays at full level before it falls."},
    {"BODY", "Decay", "How long the kick takes to die away. Long settings ring on like a bass note."},
    {"FADE", "Cut", "Dips the start of the body, to make room for a click on another layer."},
    {"FADE", "Time", "Where the dip is, counted from the start of the hit."},
    {"FADE", "Width", "How long the dip lasts."},
    {"FADE", "Level", "How loud the body is going into the layer's own effects."},
    {"DRUM", "Model", "Which drum machine's bass drum the layer plays: the deep, ringing 808 or the punchy 909."},
    {"DRUM", "Freq", "The pitch the drum settles at."},
    {"DRUM", "Sweep", "How far the pitch falls at the start. 100% is what the drum itself does, 0% holds the pitch steady."},
    {"DRUM", "Time", "How long that fall takes. 100% is what the drum itself does."},
    {"DRUM", "Gain", "Drives the drum into its own ceiling. More is louder, flatter and dirtier."},
    {"ORIGINAL #", "Accent", "How hard the drum is struck."},
    {"ORIGINAL #", "Decay", "How long the drum rings."},
    {"ORIGINAL #", "Tone", "How much of the click is heard: dull at the bottom, clicky at the top."},
    {"ORIGINAL #", "Tune", "How long the pitch takes to fall at the start, which is how the drum's dial of this name works."},
    {"ORIGINAL #", "Attack", "How loud the click at the start is."},
    {"ORIGINAL #", "Level", "How loud the drum is going into the layer's own effects."},
    {"CIRCUIT", "Reset", "Lit while every part below is as the drum was built. A click puts them all back."},
    {"CIRCUIT", "C41|C42|R167|R166", "The value of one part of the ringing circuit, as if it were swapped on the board. It moves the pitch and how long the drum rings."},
    {"CIRCUIT", "C14|R59", "The value of a part of the oscillator, as if it were swapped on the board. It moves the drum's pitch."},
    {"CIRCUIT", "C9", "The value of a part of the pitch sweep, as if it were swapped on the board. It changes how long the fall takes."},
    {"CIRCUIT", "C8", "The value of a part of the level envelope, as if it were swapped on the board. It changes how long the drum lasts."},
    {"TONE", "Freq", "The pitch of the tone."},
    {"TONE", "Sweep", "How many semitones above Freq the tone starts before it falls."},
    {"TONE", "Time", "How long that fall takes."},
    {"TONE", "Partials", "How many overtones the tone is made of, from a plain sine to eight."},
    {"TONE", "Stretch", "How the overtones are spaced: crowded like a drum skin, even like a string, or spread like a bell."},
    {"TONE", "Bright", "How loud the upper overtones are."},
    {"TONE", "Decay", "How long the tone takes to die away."},
    {"TONE", "Damping", "How much sooner the upper overtones die away than the lowest."},
    {"NOISE", "Seed", "Picks another take of the noise. Every hit with the same seed is alike; layers with different seeds sound wider apart."},
    {"NOISE", "Low", "The noise keeps only what is above this frequency."},
    {"NOISE", "High", "The noise keeps only what is below this frequency."},
    {"NOISE", "Ring", "Adds a peak at the Low frequency, for a metallic hat rather than a hiss."},
    {"NOISE", "Darken", "How far the top of the noise closes as it dies away."},
    {"NOISE SHAPE", "Bursts", "How many times the noise starts again, for a clap."},
    {"NOISE SHAPE", "Spacing", "The time between those bursts."},
    {"NOISE SHAPE", "Attack", "How long the noise takes to rise. Short for hats, longer for shakers."},
    {"NOISE SHAPE", "Decay", "How long the noise takes to die away."},
    {"NOISE SHAPE", "Tail", "How much of a second, slower fall is mixed in: an open hat's ring or a snare's wires."},
    {"NOISE SHAPE", "Tail Time", "How long that second fall lasts."},
    {"MIX", "Mix", "The balance between the tone and the noise. Either end is only one of them."},
    {"MIX", "Level", "How loud the drum is going into the layer's own effects."},
    {"SHAPE", "Punch", "Lifts the front of every note against its tail. Below zero it softens it."},
    {"SHAPE", "Clip", "Cuts the peaks of the whole stack off flat, for a louder, squarer kick. 0 is off."},
    {"TONE", "Shelf", "Turns everything above about 2 kHz up or down: the brightness of the click."},
    {"TONE", "EQ Gain", "Turns a broad band up or down, for weight or for knock."},
    {"TONE", "EQ Freq", "Where that band is."},
    {"OUTPUT", "Level", "The loudness of every layer together."},
    {"QUALITY", "Anti-alias", "On keeps Body layers clean when they are driven. Off lets harsh, out-of-tune tones fold back, as older instruments do."},
    {"QUALITY", "Precision", "How finely a Body layer's settings are kept. The difference is very small."},
};
// *INDENT-ON*

#endif // __OS_HELP_H__
