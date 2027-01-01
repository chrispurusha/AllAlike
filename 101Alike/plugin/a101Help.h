/*
 * 101Alike - what each control does, in the words of its tooltip.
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
#ifndef __A101_HELP_H__
#define __A101_HELP_H__

#include "controlHelp.h"
#include "monoSeqTab.h"

// *INDENT-OFF*
static const tSynthLibHelp kA101Help[] = {
    MSEQT_HELP,
    {"MODULATOR", "Rate", "How fast the modulator runs: the speed of vibrato, filter sweeps and random steps."},
    {"MODULATOR", "Wave", "The shape of the movement: smooth, switching between two places, a new random value each time, or plain noise."},
    {"MODULATOR", "Env Trig", "What starts the envelopes. Gate+Trig: every key. Gate: only a key played after all are up. LFO: again and again at the modulator's rate, while a key is down."},
    {"VCO", "Mod", "How far the modulator moves the pitch: a little for vibrato, a lot for sirens and trills."},
    {"VCO", "Range", "Moves the pitch by whole octaves. 16' is the lowest, 2' the highest."},
    {"VCO", "PW Mod", "What moves the pulse width: the modulator, nothing, so that PW alone sets it, or the envelope."},
    {"SOURCE MIXER", "Square", "How much of the pulse wave is mixed in. Its tone is set by PW."},
    {"SOURCE MIXER", "Saw", "How much of the sawtooth is mixed in: bright and full."},
    {"SOURCE MIXER", "Sub Osc", "How much of the square wave below the note is mixed in, for weight."},
    {"SOURCE MIXER", "Sub Type", "Where the sub oscillator plays: one octave down, two octaves down, or two down as a thinner pulse."},
    {"SOURCE MIXER", "Noise", "How much noise is mixed in, for breath, wind and drums."},
    {"VCF", "Mod", "How far the modulator moves the cutoff up and down."},
    {"VCF ENV", "Env", "Shared moves the filter with the VCA's envelope, as on the instrument. Own gives it the four dials here."},
    {"VCA", "Mode", "Gate plays at full level for as long as the key is down. Env follows the envelope below."},
    {"PORTAMENTO", "Mode", "On slides between all notes. Auto slides only when a key is played before the last is let go. Off jumps."},
    {"ARPEGGIO", "Arpeggio", "Plays the keys you hold one after another instead of only the last of them."},
    {"ARPEGGIO", "Type", "The order the held notes are played in. 2 Oct goes through them again an octave higher."},
    {"ARPEGGIO", "Step", "The length of each note in beats of the host's tempo."},
    {"ARPEGGIO", "Hold", "Keeps the arpeggio going after the keys are let go. The sustain pedal does the same."},
    {"SCATTER", "Type", "What is done to the scattered steps: dropped, lifted an octave, played twice, accented, or held long."},
    {"SCATTER", "Depth", "How many of every eight steps are scattered. At zero the arpeggio is plain."},
    {"SEQUENCER", "Seq", "On hands the voice to the pattern, and the arpeggio rests. Off leaves it to the keys."},
    {"TB-303", "Slide", "A key played before the last is let go glides to its note in a fixed short time, with no new attack. PORTAMENTO rests while it is on."},
    {"TB-303", "Accent", "How much notes of velocity over 100 stand out: the filter opens further and the note is louder."},
    {"VELOCITY", "VCF Freq", "How much darker soft notes are. At zero every note starts from the same cutoff."},
    {"VELOCITY", "VCF Env", "How much less the envelope opens the filter for soft notes. At zero they are all alike."},
    {"VELOCITY", "VCA", "How much quieter soft notes are. At zero every note is equally loud."},
    {"AMP", "Tone", "Tilts the sound. Below the middle is heavier in the bass, above it brighter; the middle leaves it alone."},
    {"EFFECTS", "Crusher", "Roughens the sound into coarse steps at a falling rate. A little adds grit, a lot breaks it up. Zero is off."},
    {"EFFECTS", "Reverb", "How much of a small plate reverb is heard. It hears the echoes too. Zero is off."},
    {"EFFECTS", "Delay", "How loud the echoes are. Zero is off."},
    {"EFFECTS", "Time", "The time between echoes: in milliseconds, or as a note value with Sync on."},
    {"EFFECTS", "Sync", "On counts the echoes in beats of the host's tempo. Off sets them in milliseconds."},
    {"VOICE", "Parts", "Puts every part on this page back to the value fitted on the board."},
    {"VCF: IR3109", "C48|C47|C50|C51", "One of the four capacitors that set where the filter cuts. Smaller is brighter, larger darker. Changing only one also alters the resonance."},
    {"VCF: IR3109", "R130", "The resistor that carries the filter's output into the amplifier. Smaller is louder and drives it harder; larger is quieter and cleaner."},
    {"ENVELOPES: ADSR", "C59", "The capacitor the envelope charges and empties. Larger makes attack, decay and release all slower."},
    {"ENVELOPES: ADSR", "R148", "The fixed resistor behind the R slider. Larger makes the shortest release longer."},
    {"ENVELOPES: ADSR", "R141", "The fixed resistor behind the A slider. Larger makes the sharpest attack slower."},
    {"ENVELOPES: ADSR", "R164", "The fixed resistor behind the D slider. Larger makes the shortest decay longer."},
    {"ENVELOPES: ADSR", "VR22 A", "The value of the A slider itself. Larger stretches its whole range, for slower attacks."},
    {"ENVELOPES: ADSR", "VR23 D", "The value of the D slider itself. Larger stretches its whole range, for slower decays."},
    {"ENVELOPES: ADSR", "VR25 R", "The value of the R slider itself. Larger stretches its whole range, for slower releases."},
    {"ENVELOPES: ADSR", "R196", "Where one resistor of the envelope sits: as drawn on the circuit diagram, or as fitted on the board. Heard only with the VCA's Mode at Env."},
    {"PLUG-IN", "Osc Reset", "Starts the oscillator at the same point for a note played from silence, so every attack is alike. Off lets it run free, as in the instrument."},
    {"PLUG-IN", "Tails", "On lets the last note and its echoes ring on with the old sound when another preset is loaded. Off cuts them short."},
    {"PLUG-IN", "Effects", "Off leaves the voice alone: Tone, Crusher, Delay and Reverb are all passed by."},
    {"PLAY", "Bend", "How many semitones the pitch wheel bends, with Bend VCO all the way up."},
    {"PLAY", "Bend VCO", "How far the pitch wheel moves the pitch. At zero it leaves it alone."},
    {"PLAY", "Bend VCF", "How far the pitch wheel opens and closes the filter. At zero it leaves it alone."},
    {"PLAY", "LFO Mod", "How deep the vibrato from the mod wheel can be."},
    {"PLAY", "Transpose", "Moves everything you play by an octave: L is down, M as played, H up."},
    {"PLAY", "Ctrl Keys", "Lets the lowest MIDI notes run the sequencer: 0 to 7 pick variation A to H, 9 starts it and 11 stops it. They no longer play notes."},
    {"TUNING", "Master", "The pitch of the A above middle C. 440 Hz is the usual."},
    {"PANEL", "LOAD", "Opens the SEQ page, where the pattern is written."},
    {"PANEL", "PLAY", "Starts and stops the sequencer."},
    {"PANEL", "DOWN", "Plays the held keys as an arpeggio from the highest to the lowest. Pressing it while lit turns the arpeggio off."},
    {"PANEL", "U & D", "Plays the held keys as an arpeggio, up and then down. Pressing it while lit turns the arpeggio off."},
    {"PANEL", "UP", "Plays the held keys as an arpeggio from the lowest to the highest. Pressing it while lit turns the arpeggio off."},
    {"PANEL", "2 OCT", "Runs the arpeggio through the held keys a second time, an octave higher."},
};
// *INDENT-ON*

#endif // __A101_HELP_H__
