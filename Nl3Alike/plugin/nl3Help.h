/*
 * Nl3Alike - what each control does, in the words of its tooltip.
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
#ifndef __NL3_HELP_H__
#define __NL3_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kNl3Help[] = {
    {"OSC #*", "Wave", "The waveform it plays: its basic tone before the filter. With Sync on, Dual Sine becomes an FM pair and Noise a pitched buzz."},
    {"OSC 1", "Shape", "Bends the waveform: a narrower Pulse, a flatter Triangle, a brighter Sine, more of Dual Sine's octave, the colour of the Noise. Saw has none."},
    {"OSC 2", "Shape", "Bends the waveform: a narrower Pulse, a flatter Triangle, a brighter Sine, more of Dual Sine's second sine, the resonance of the Noise. Saw has none."},
    {"OSC #*", "Sync", "Restarts the waveform at the note's own pitch by a hidden oscillator, for a hard, bright tone that Detune sweeps. Dual Sine becomes FM and Noise pitched."},
    {"OSC #*", "Detune", "With Sync on: how far the oscillator runs above the note, up to five octaves. Sweeping it gives the tearing sync sound."},
    {"OSC #*", "Timbre", "With Sync on and the Noise waveform: which of 15 buzzing tones it makes."},
    {"OSC #*", "FM", "With Sync on and the Dual Sine waveform: how hard the second sine bends the first. More is brighter and more metallic."},
    {"OSC 2", "Coarse", "Tunes oscillator 2 by semitones from the note, or with Partial on by whole-number steps of its overtones."},
    {"OSC 2", "KBT Off", "On holds oscillator 2 at one pitch whichever key is played. Off follows the keyboard."},
    {"OSC 2", "Partial", "On tunes by the note's own overtones, which stay in tune with it. Off tunes by semitones."},
    {"OSC 2*", "Carrier", "With the Dual Sine waveform: the pitch of the first sine, the one that is heard most."},
    {"OSC 2*", "Mod", "With the Dual Sine waveform: the pitch of the second sine. Far from the first it sounds like a bell."},
    {"OSC 2*", "N Type", "With the Noise waveform: what its filter keeps - the lows, the middle or the highs, a third of the dial each."},
    {"OSC 2*", "N Freq", "With the Noise waveform: where its filter stands, counted from the note, so the noise follows the keyboard. 64 is the note itself."},
    {"MOD / MIX", "Amount", "How strongly the chosen type works: more is brighter and rougher. For DM it is the pitch of the hidden tone instead, 64 being the note played."},
    {"MOD / MIX", "Type", "DM multiplies by a hidden tone, DIST distorts, FILT shakes the filter with oscillator 2, FM and DFM bend oscillator 1 with it, RM multiplies the two."},
    {"MOD / MIX", "Mix", "The balance between oscillator 1 and oscillator 2."},
    {"MOD / MIX", "Noise3", "On puts plain noise in the mix in place of oscillator 2."},
    {"FILTER", "Mode", "Single is one filter, set by Type. Multi is two working together, set by Multi, with a cutoff each."},
    {"FILTER", "Type", "What the single filter does: LP keeps the lows, HP the highs, BP the middle, BR cuts the middle out. Classic is a ladder, Dist LP distorts."},
    {"FILTER", "Slope", "How steeply LP, HP and BP cut beyond the cutoff. 6 dB is open and soft, 24 dB firm and rounder."},
    {"FILTER", "Multi", "What the two filters do in Multi mode: two bands side by side, one after the other (HP>LP), or a row of peaks or notches."},
    {"FILTER", "Freq 2", "The second cutoff in Multi mode. For Peak and Notch it sets how wide they are instead."},
    {"FILTER", "Dist", "How hard the Dist LP filter distorts what comes out of it. The other types do not use it."},
    {"FILTER", "KB Track", "On moves the cutoff with the keyboard, so high notes stay as bright as low ones."},
    {"FILTER", "Osc2 Byp", "On sends oscillator 2 round the filter, so it stays bright whatever the cutoff. With Noise3 on, both oscillators go round."},
    {"FILTER", "F2 Env", "On moves the second cutoff with the first by the envelope and the LFOs. Off leaves it where Freq 2 stands."},
    {"FILTER ENV", "Amount", "How far this envelope raises the cutoff, up to five octaves."},
    {"FILTER ENV", "Vel", "On makes harder playing open the filter further. Off ignores how hard you play."},
    {"FILTER ENV|MOD ENV", "Invert", "Turns the envelope upside down, so it starts at the far end and comes back."},
    {"OUTPUT", "Level", "The loudness of this sound, saved with it."},
    {"OUTPUT", "Master", "The loudness of the plug-in, whichever sound is loaded."},
    {"LFO #", "Rate", "How fast this LFO goes round while Clock is off, from half a minute a cycle to the pitch of a note."},
    {"LFO #", "Wave", "The path it takes: even, a ramp, a jump between two levels, random steps, random curves, or Special's three uneven peaks."},
    {"LFO #", "Env/KBS", "KB Sync starts the LFO again with each key. Env does too, and runs it once only, like an envelope."},
    {"MOD ENV", "Attack", "How long the envelope takes to rise when a note starts."},
    {"MOD ENV", "Dec/Rel", "How long it takes to fall: straight after the attack in Decay mode, after the key is let go in Release mode."},
    {"MOD ENV", "Mode", "Decay rises and falls again whether the key is held or not. Release stays up until the key is let go."},
    {"MOD ENV", "Repeat", "On runs the envelope over and over while the key is held, in Decay mode."},
    {"GLIDE", "Glide", "On slides from note to note. Auto slides only between notes that overlap."},
    {"VIBRATO", "Source", "What brings the vibrato in: pressure on the keys or the mod wheel. Off has none."},
    {"VOICE", "Mono", "On plays one note at a time. Off plays chords."},
    {"VOICE", "Legato", "On lets overlapping notes take over the sounding voices without starting their envelopes again, one note or whole chords."},
    {"VOICE", "Priority", "Which held key sounds in Mono: the newest (Off), the lowest or the highest."},
    {"VOICE", "Unison", "On adds a sharp and a flat copy of every voice at each side, for a wide, thick sound. It uses no extra voices."},
    {"VOICE", "Detune", "How far Unison's copies, and the repeated notes of a stored chord, are tuned apart."},
    {"VOICE", "Octave", "Moves the keyboard up or down by whole octaves."},
    {"VOICE", "Transp", "Moves the keyboard up or down by eighths of a semitone, six semitones at most."},
    {"VOICE", "Chord", "On plays the chord stored in the sound from every single key."},
    {"ARPEGGIO", "Rate", "How fast the steps come while Clock is off."},
    {"ARPEGGIO", "Clock", "On counts the steps in beats of the host's tempo, by Divisor. Off goes by Rate."},
    {"SUB / MASK", "Mode", "Sub plays a small run from each note of the arpeggio. Mask leaves out the steps set to REST. Sub+Mask does both."},
    {"SUB / MASK", "Sub Dir", "Which way the small runs go. Still repeats the one note."},
    {"SUB / MASK", "Sub Rng", "How many notes each small run takes in."},
    {"SUB / MASK", "Length", "How many of the mask's steps are used before it starts again. An odd length drifts against the notes."},
    {"MASK*", "#", "On plays a note at this step. REST leaves it out, and the note before it rings on."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "L# Rate", "How far this source moves the LFO's Rate at its full reach. Below zero slows it; at zero it leaves it alone."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "L# Amt", "How far this source moves the LFO's Amount at its full reach: bring in vibrato or wobble from nothing."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "ME Att|A Att|F Att", "How far this source lengthens the envelope's attack at its full reach. Below zero shortens it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "ME Dec|A Dec|F Dec", "How far this source lengthens the envelope's decay at its full reach. Below zero shortens it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "A Sus|F Sus", "How far this source raises the envelope's sustain at its full reach. Below zero lowers it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "A Rel|F Rel", "How far this source lengthens the envelope's release at its full reach. Below zero shortens it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "ME Amt", "How far this source raises the Mod Envelope's Amount at its full reach. Below zero lowers it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "F Amt", "How far this source raises the filter envelope's Amount at its full reach. Below zero lowers it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "Level", "How far this source raises the sound's Level at its full reach. Below zero lowers it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "O2 Fine|O2 Crs", "How far this source moves oscillator 2's tuning at its full reach."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "OscMod", "How far this source moves the amount of oscillator modulation at its full reach. Above zero is brighter and rougher."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "OscMix", "How far this source moves the oscillator mix at its full reach: above zero towards oscillator 2, below towards 1."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "O# Shp", "How far this source moves the oscillator's Shape at its full reach, or with Sync on its Detune, Timbre or FM."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "Freq #", "How far this source moves the cutoff at its full reach. Above zero opens the filter, below closes it."},
    {"WHEEL:*|AFTERTOUCH:*|VELOCITY:*|KEYBOARD:*", "Res", "How far this source moves the resonance at its full reach."},
    {"PLUG-IN", "Same Note", "A key struck again while it still sounds: Stack lets it ring on and takes another voice, Piano gives it its own voice back."},
    {"PLUG-IN", "Headroom", "How far below the instrument's own level the plug-in plays, so that loud chords stay clear of clipping."},
    {"PLUG-IN", "Tails", "On lets the notes of the sound you leave play out when another is loaded. Off cuts them."},
    {"PLUG-IN", "Aftertouch", "Off ignores pressure on the keys, for controllers whose pads press at a touch."},
    {"HARDWARE", "SysEx ID", "The instrument's SysEx ID, as set in its own MIDI menu. Both must agree for the link to work."},
};
// *INDENT-ON*

#endif // __NL3_HELP_H__
