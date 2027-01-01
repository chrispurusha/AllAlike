/*
 * VoyAlike - what each control does, in the words of its tooltip.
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
#ifndef __VY_HELP_H__
#define __VY_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kVyHelp[] = {
    {"OSC #", "Wave", "The shape of the wave, changing smoothly from a soft triangle through a full saw to a hollow square and a thin, nasal pulse."},
    {"OSC 3", "Range", "LO drops the oscillator six octaves, slow enough to work as an extra LFO. HI is for playing notes."},
    {"SYNC / FM", "1-2 Sync", "Oscillator 1 restarts oscillator 2 at every cycle. Tuning oscillator 2 then changes the tone instead, hard and bright."},
    {"SYNC / FM", "3-1 FM", "Lets oscillator 3 bend the pitch of oscillator 1: metallic and growling, or a deep vibrato with its Range at LO."},
    {"MIXER", "Ext", "How much of the sound coming into the plug-in goes through the filter and the envelope."},
    {"GLIDE", "Glide", "Whether notes slide into one another, in the way Mode says."},
    {"GLIDE", "Mode", "Which notes slide. Normal slides them all; the Legato modes choose by whether a key was still held when the next came."},
    {"GLIDE", "Rate", "How slowly the pitch slides. Wider jumps take longer."},
    {"FILTER", "Mode", "Dual LP is two low-pass filters, one each side, for a wide sound. HP/LP is a low-pass followed by a high-pass, which thins the lows."},
    {"FILTER", "Cutoff", "Where the filters start to cut. Lower is darker, higher is brighter."},
    {"FILTER", "Spacing", "In Dual LP: how far the left filter stands from the right, so a sweep moves across the sides. In HP/LP: how high the lows are cut away."},
    {"FILTER", "Poles A", "How steeply the right filter cuts. 4 poles is round and dark; 1 is gentle and open."},
    {"FILTER", "Poles B", "How steeply the left filter cuts in Dual LP. 4 poles is round and dark; 1 is gentle and open."},
    {"FILTER", "Output", "Stereo plays both filters, one each side. Left or Right plays that one filter on both sides, which suits a bass."},
    {"MODULATION", "Env", "How far the filter envelope moves the cutoff for each note. Below zero moves it down."},
    {"MODULATION", "Keytrk", "How far the cutoff follows the keyboard, so high notes stay as bright as low ones."},
    {"AMP", "Volume", "The loudness of this sound, saved with it."},
    {"MASTER", "Master", "The loudness of the whole plug-in. It stays as it is when the sound changes."},
    {"FILTER ENV|AMP ENV", "Trigger", "RET starts it again at every new key. SNG starts it only after all keys are up, so overlapping notes run on."},
    {"LFO 1", "Speed", "How fast the LFO goes round. What it moves is set on the BUSSES page."},
    {"MOD WHEEL", "Source", "Chooses what the mod wheel brings in, such as the LFO for vibrato. PGM takes the one set at PGM Src."},
    {"MOD WHEEL", "Dest", "Chooses what the mod wheel moves with it: pitch, the filter or the wave. PGM takes the one set at PGM Dst."},
    {"MOD WHEEL", "Amount", "How far it moves with the wheel fully up."},
    {"MOD WHEEL|PEDAL", "Shape", "Chooses what makes this stronger or weaker as you play: the filter envelope, how hard you play or press, or the two set below."},
    {"MOD WHEEL|PEDAL", "PGM Src", "The source used when Source is set to PGM."},
    {"MOD WHEEL|PEDAL", "PGM Dst", "What is moved when Dest is set to PGM."},
    {"PEDAL", "Source", "Chooses what the pedal brings in, such as the LFO for vibrato. PGM takes the one set at PGM Src."},
    {"PEDAL", "Dest", "Chooses what the pedal moves with it: pitch, the filter or the wave. PGM takes the one set at PGM Dst."},
    {"PEDAL", "Amount", "How far it moves with the pedal fully down. With no pedal it is always fully on."},
    {"PGM SHAPING", "Src #", "With a Shape set to On: what makes that modulation stronger or weaker as you play."},
    {"PGM SHAPING", "Value #", "With the source beside it at a fixed value: how strong the modulation stays."},
    {"KEYS", "KB Mode", "Which key sounds when several are held: the lowest, the highest or the last one played."},
    {"KEYS", "Release", "On uses the Release dials. Off ends notes much sooner, for a tighter feel."},
    {"KEYS", "LFO Sync", "What starts the LFO again: KB every key, GATE only a key played after all are up. OFF lets it run on, and so does MIDI here."},
    {"POT MAP #", "Source", "Chooses a wheel, a key, how hard you play, or another dial, to move a second control with."},
    {"POT MAP #", "Dest", "Chooses the control it moves."},
    {"POT MAP #", "Dir", "Whether it moves the control the same way or the opposite way."},
    {"POT MAP #", "Amount", "How far it moves the control about where it stands. At 100% it takes the control over completely."},
    {"TOUCH X", "Dest", "Chooses what moving left and right on the pad changes."},
    {"TOUCH Y", "Dest", "Chooses what moving up and down on the pad changes."},
    {"TOUCH A", "Dest", "Chooses what the pad's third movement, how flat the finger lies, changes."},
    {"TOUCH GATE", "Ctrl", "The MIDI controller the real instrument sends when its pad is touched. With CC In on, it counts as a touch here."},
    {"TOUCH *", "Ctrl", "The MIDI controller the real instrument sends for this movement. With CC In on, it moves the pad here."},
    {"TOUCH X|TOUCH Y|TOUCH A", "Dir", "Whether the movement turns the control up or down."},
    {"TOUCH X|TOUCH Y|TOUCH A", "Amount", "How far the movement takes the control about where it stands. At 100% the pad takes it over completely."},
    {"TOUCH GATE", "Switch", "Chooses a switch that turns over while the pad is touched, such as glide or an oscillator in the mix."},
    {"TOUCH GATE", "Pol", "Which way round the instrument's touch message is read, if it arrives reversed."},
    {"TOUCH GATE", "LFO Rst", "Starts the LFO again each time the pad is touched."},
    {"TOUCH GATE", "Memory", "Keeps the controls where the pad left them when you let go. Off sends them back to their dials."},
    {"TOUCH GATE", "Mod Bus", "Keeps the pad's effect on the busses when you let go. Off sends it back to the middle."},
    {"TOUCH PAD", "X", "Left and right on the pad. It moves the control chosen at Touch X."},
    {"TOUCH PAD", "Y", "Up and down on the pad. It moves the control chosen at Touch Y."},
    {"TOUCH PAD", "A", "How flat the finger lies on the real pad. It moves the control chosen at Touch A."},
    {"PLUG-IN", "OvrSmp", "Works at a higher rate inside, for cleaner highs. Uses more of the computer."},
    {"PLUG-IN", "Anomalies", "How much it strays like old circuits. 0 is exactly in tune and steady, 50 a warmed-up instrument, 100 one just switched on."},
    {"PLUG-IN", "Thump", "Keeps the low bump heard under the start of a note as the amplifier opens."},
    {"PERFORMANCE", "Bend +", "How far the pitch wheel bends up, in semitones."},
    {"PERFORMANCE", "Bend -", "How far the pitch wheel bends down, in semitones."},
    {"PANEL", "FREQUENCY", "Tunes this oscillator against oscillator 1, by up to about seven semitones either way. With sync or its keyboard control off it reaches further."},
    {"PANEL", "OCTAVE", "Moves this oscillator up or down by whole octaves. 32' is the lowest."},
};
// *INDENT-ON*

#endif // __VY_HELP_H__
