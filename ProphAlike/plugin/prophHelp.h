/*
 * ProphAlike - what each control does, in the words of its tooltip.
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
#ifndef __PROPH_HELP_H__
#define __PROPH_HELP_H__

#include "controlHelp.h"
#include "../../Shared/pzHelp.h"   // by its place, so that the file can be read from another folder

// *INDENT-OFF*
static const tSynthLibHelp kProphHelp[] = {
    {"OSC SET", "Set", "Which kind of oscillator each of the two is, from plain waves to modelled brass, reeds and strings. The pages show the controls of the pair chosen."},
    {"SUB OSC / NOISE", "Pitch Src", "Which oscillator's pitch the sub oscillator follows."},
    {"SUB OSC / NOISE", "Semi", "Tunes the sub oscillator by semitones from the oscillator it follows."},
    {"STD", "Ramp Lvl", "How loud the softer triangle beside the main wave is."},
    {"OSC #", "Bell Type", "Open is a bright, open bell. Mute is thin and nasal, like a mute in the bell."},
    {"OSC #", "Edge", "How sharp the pluck's push is. Low is soft, like a fingertip, high hard, like a plectrum."},
    {"WAH", "Resonance", "How strongly the wah stresses its own pitch as it opens. Higher is more vocal."},
    {"WAH", "Sweep Src", "Chooses what opens and closes the wah while you play."},
    {"WAH", "Sweep Dir", "Whether the source opens the wah, for +, or closes it, for -."},
    {"WAH", "Level", "How loud the wah's own sound is."},
    {"CHORUS / FLANGER", "Delay Tm", "The delay it sweeps around. Short is a hollow flanger, longer a chorus, like a second player."},
    {"CHORUS / FLANGER", "Feedback", "How much is fed round again, for a sharper, more ringing tone. Below zero is hollower."},
    {"CHORUS / FLANGER", "LFO Sel", "Chooses which of the sound's LFOs sweeps it."},
    {"SELECT", "Select", "Which effect plays: chorus and delay together, or reverb."},
    {"DELAY", "High Dump", "How much duller each repeat is than the one before. At the top the highs are gone at once."},
    {"REVERB", "High Dump", "How quickly the highs die away. More is a softer, darker space."},
    {"EQ", "High Freq", "The middle of the upper band it turns up or down."},
    {"EQ", "Low Freq", "The middle of the lower band it turns up or down."},
    {"EQ", "High Gain", "Turns the upper band up or down."},
    {"EQ", "Low Gain", "Turns the lower band up or down."},
    {"CONTROLLERS", "Vel Ctrl", "Chooses what makes the arpeggio's notes harder or softer while it runs, such as the mod wheel."},
    {"CONTROLLERS", "Gate Ctrl", "Chooses what makes the arpeggio's notes longer or shorter while it runs."},
    {"CONTROLLERS", "Vel Int", "How far that source moves the velocity: above zero harder, below zero softer."},
    {"CONTROLLERS", "Gate Int", "How far that source moves the length: above zero longer, below zero shorter."},
    {"WHEELS", "W# Up", "Wheel 3 pushed up. What it does is up to the sound."},
    {"WHEELS", "W# Down", "Wheel 3 pulled down. What it does is up to the sound."},
    {"RIBBON", "X", "Where the ribbon is touched, left to right. What it does is up to the sound."},
    {"RIBBON", "Z", "How hard the ribbon is pressed. What it does is up to the sound."},
    {"PEDAL & TOUCH", "Pedal", "The foot pedal. What it does is up to the sound."},
    {"ARPEGGIATOR", "Arp", "Plays the keys you hold one after another, in time with the host. It runs when the sound plays one note at a time."},
    {"PATTERN", "Velocity", "How hard the arpeggio's notes are played: always the same, as hard as the keys, or as each step says."},
    {"PATTERN", "Gate", "How long each note lasts in its step, in percent, or as each step says. 100% joins it to the next."},
    {"PATTERN", "Type", "What a step does when its tone is past the keys held: a rest, the last key, or round through the keys again."},
    {"STEP (PAT *)", "Step", "Chooses which step the dials beside it show and change."},
    {"STEP (PAT *)", "Tone", "Which of the held keys this step plays, counted from the first. Rest is silent, and the end mark goes back to step 1."},
    {"STEP (PAT *)", "Velocity", "How hard this step is played, when the pattern's Velocity is set to Step."},
    {"STEP (PAT *)", "Gate", "How long this step's note lasts, when the pattern's Gate is set to Step."},
    {"STEP (PAT *)", "Offset", "Plays this step early or late, by a part of a step, for swing and push."},
    {"EFFECTS", "Effects", "Bypass takes the effects away. The EQ, pan and level stay."},
    {"EFFECTS", "Delay|Reverb", NULL},
    PZ_HELP_ROWS
};
// *INDENT-ON*

#endif // __PROPH_HELP_H__
