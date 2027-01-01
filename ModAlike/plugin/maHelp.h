/*
 * ModAlike - what each control does, in the words of its tooltip.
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
#ifndef __MA_HELP_H__
#define __MA_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kMaHelp[] = {
    {"EFFECT", "Effect", "Chooses the effect: phaser, chorus or flanger. The other two are dimmed and keep their settings."},
    {"PHASER", "Type", "Two voicings of the phaser. Type II cuts one more notch and sweeps lower."},
    {"PHASER", "Rate", "How fast the notches sweep up and down."},
    {"CHORUS", "Detune", "How fast the copies drift in pitch against the sound."},
    {"CHORUS", "Amount", "How much of the drifting copies is mixed in. More is thicker and wider."},
    {"CHORUS", "Input", "Stereo keeps the place of each sound between left and right. Mono joins both sides first and widens the result."},
    {"FLANGER", "Range", "How deep the sweep goes. More reaches lower and sounds more like a jet passing."},
    {"STEREO", "Mode", "Linked moves both sides together. Wide lets the right side trail the left. Mid/Side treats only the middle and leaves the width alone."},
    {"STEREO", "LFO Offset", "In Wide: how far the right side's sweep trails the left. 180 degrees is exactly opposite."},
    {"OUTPUT", "Mix", "How much of the effect is heard against the plain sound."},
    {"OUTPUT", "Output", "The loudness of the result."},
    {"PLUG-IN", "Anti-alias", "With Rate at Host rate: softens the very top before the effect, so that it does not turn into harsh tones."},
    {"PLUG-IN", "Maths", "Float is the plain calculation. Fixed rounds every step finely, as older digital effects did."},
    {"PLUG-IN", "Rate", "96 kHz runs the effect at a high rate inside, with a tiny delay that the host makes up for. Host rate has none and sounds very close."},
    {"PLUG-IN", "Stage", "On takes a little off the very top, as an output converter does. It does nothing at Host rate."},
};
// *INDENT-ON*

#endif // __MA_HELP_H__
