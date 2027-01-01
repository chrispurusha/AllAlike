/*
 * AllAlike - what each control ProphAlike and Z1Alike share does, in the words of its tooltip.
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
// Each product's own table has these after its own rows, and both come before SynthLib's: its code-notes/controlHelp.c.md.
#ifndef __PZ_HELP_H__
#define __PZ_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
#define PZ_HELP_ROWS \
    {"OSC #", "Freq Ofs", "Shifts the pitch by a fixed number of cycles a second. Against the other oscillator the beating keeps the same speed on every key."}, \
    {"OSC #", "Low Key", "Below this key the pitch follows the keyboard by Lo Slope; from here up to High Key it is tuned as usual."}, \
    {"OSC #", "High Key", "Above this key the pitch follows the keyboard by Hi Slope; from here down to Low Key it is tuned as usual."}, \
    {"OSC #", "Lo Slope", "How the pitch follows the keys below Low Key. +50 is normal tuning, 0 holds one pitch, and below zero lower keys play higher."}, \
    {"OSC #", "Hi Slope", "How the pitch follows the keys above High Key. +50 is normal tuning, 0 holds one pitch, and below zero higher keys play lower."}, \
    {"OSC #", "LFO", "Chooses which LFO moves this oscillator's pitch, for vibrato and sweeps."}, \
    {"OSC #", "LFO Int", "How far the LFO moves the pitch. Low settings are a fine vibrato, the top is two octaves."}, \
    {"OSC #", "LFO AT", "How much vibrato pressing harder on the keys adds."}, \
    {"OSC #", "LFO CC#", "How much vibrato the mod wheel adds."}, \
    {"PITCH EG", "Level", "How far this envelope's depth follows the keyboard, on the first Level dial, or how hard you play, on the second."}, \
    {"PITCH EG", "Time", "How far this envelope's speed follows the keyboard, on the first Time dial, or how hard you play, on the second."}, \
    {"PITCH EG|AMP EG|EG#", "Decay", "How long it takes to fall from its peak to the break level."}, \
    {"BENDER", "Int (+X)", "How far the pitch moves with the bender pushed fully up, in semitones."}, \
    {"BENDER", "Int (-X)", "How far the pitch moves with the bender pulled fully down, in semitones."}, \
    {"BENDER", "Step (+X)", "Whether bending up is smooth, or goes in steps of the size chosen, like a run of separate notes."}, \
    {"BENDER", "Step (-X)", "Whether bending down is smooth, or goes in steps of the size chosen, like a run of separate notes."}, \
    {"BENDER", "AT Bend", "How far pressing harder on the keys bends the pitch, in semitones, up or down."}, \
    {"PORTAMENTO", "Fingered", "Normal slides between all notes. Fingered slides only between notes that overlap."}, \
    {"PORTAMENTO", "Time", "How long a slide takes, the same whatever the distance. 0 jumps straight to the note; the top is about five seconds."}, \
    {"PORTAMENTO", "Vel Time", "Lets how hard you play change the slide. Above zero soft notes slide faster, below zero hard ones do."}, \
    {"SUB OSC / NOISE", "Nse LPF", "How bright the noise is. Lower takes its highs away, for a darker rumble."}, \
    {"SUB OSC / NOISE", "LPF Kbd", "How far the noise's brightness follows the keyboard. Above zero it opens as you play higher."}, \
    {"STD", "Wave Sel", "The main wave: a saw, full and bright, or a pulse, hollow and woody."}, \
    {"STD", "Edge", "How sharp the corners of the wave are. Low is soft and dull, high is crisp and bright."}, \
    {"STD", "Wave Edge", "How sharp the corners of the wave are. Low is soft and dull, high is crisp and bright."}, \
    {"STD", "Wave Lvl", "How loud the saw or pulse is within this oscillator."}, \
    {"STD", "Form", "The shape of the wave: the width of the pulse, or how far a second saw splits the first, towards an octave up."}, \
    {"STD", "Form LFO", "Chooses which LFO moves Form, for a thick, moving sound."}, \
    {"STD", "Form LFOI", "How far the LFO moves Form. Slow and deep sounds like two oscillators beating."}, \
    {"STD", "Form Src", "Chooses what else moves Form while you play. The Int beside it sets how far."}, \
    {"COMB", "Noise Lvl", "How much noise is sent into the comb, which turns it into a breathy, pitched tone."}, \
    {"COMB", "InWvForm", "The wave sent into the comb beside the noise: saw and square are bright, triangle is soft."}, \
    {"COMB", "In Wv Lvl", "How much of the wave is sent into the comb."}, \
    {"COMB", "In Gain", "How hard the wave and the noise are driven into the comb. More is louder and fuller."}, \
    {"COMB", "Feedback", "How long the comb rings. Low is a faint colour on the noise, high a clear, sustained, string-like pitch."}, \
    {"COMB", "FB EG", "Chooses which envelope moves the feedback, so the ring can grow or die during a note."}, \
    {"COMB", "Loop LPF", "How long the highs ring. Lower dulls the sound as it goes round, like a damped string."}, \
    {"VPM CARRIER", "Level", "How loud this oscillator is before the mixer."}, \
    {"VPM CARRIER", "Level EG", "Chooses which envelope moves this oscillator's loudness."}, \
    {"VPM CARRIER", "Tbl Shape", "Packs more repeats of the wave into each cycle. More is brighter and harder, a little like oscillator sync."}, \
    {"VPM CARRIER", "Shp LFO", "Chooses which LFO moves the table shape."}, \
    {"VPM CARRIER", "Shp LFOI", "How far the LFO moves the table shape, for a sweeping, sync-like movement."}, \
    {"VPM CARRIER", "Fdbk Gain", "Feeds the oscillator's own output back into it. A little is brighter, a lot breaks up into noise."}, \
    {"VPM MODULATOR", "Semi", "The modulator's pitch against the carrier. Whole multiples sound smooth, others like a bell."}, \
    {"VPM MODULATOR", "Pitch Kbd", "How the modulator follows the keyboard. 0 keeps the tone alike on every key, +99 climbs twice as fast, -99 stands still."}, \
    {"VPM MODULATOR", "Wave", "The wave that bends the carrier. Sine is smooth, the others add more edge; OSC uses the other oscillator."}, \
    {"VPM MODULATOR", "Level", "How strongly the modulator bends the carrier. More is brighter and more metallic."}, \
    {"VPM MODULATOR", "Level EG", "Chooses which envelope moves the modulator's level, so the brightness changes during each note."}, \
    {"VPM MODULATOR", "EG Kbd", "Lets the envelope's effect follow the keyboard. Above zero it is stronger on high notes, below zero on low ones."}, \
    {"BRASS", "Instr Typ", "The brass instrument modelled: its size, and how the pipe answers the lips."}, \
    {"REED", "Instr Typ", "The reed instrument modelled: its pipe, its reed and how readily it speaks."}, \
    {"BRASS|REED", "Bend Ctl", "Chooses what bends the pitch smoothly, the way a player slides the note."}, \
    {"BRASS|REED", "Bend Int", "How far the bend goes, up to an octave."}, \
    {"BRASS|REED", "Bend Dir", "Whether the bend goes up, down, or both ways."}, \
    {"BRASS|REED", "Press EG", "Chooses which envelope shapes the breath. More breath is louder and brighter; too little and the note will not speak."}, \
    {"BRASS|REED", "EG Int", "How much breath the envelope gives."}, \
    {"BRASS|REED", "EG M.Src", "Chooses what changes the envelope's share of the breath, such as how hard you play."}, \
    {"BRASS|OSC #", "Press LFO", "Chooses which LFO moves the breath, for a tremble like a player's vibrato."}, \
    {"OSC #", "Press Src", "Chooses what adds to the breath while you play, such as pressure or the wheel."}, \
    {"OSC #", "Press Int", "How much breath that source adds or takes away."}, \
    {"OSC #", "Lip", "How tightly the lips work. It sets how brassy the note is and how readily it speaks; 0 is silent."}, \
    {"OSC #", "Bell Tone", "The colour the bell gives. Higher is thinner and brighter."}, \
    {"OSC #", "Bell Reso", "How strongly the bell stresses that colour."}, \
    {"OSC #", "Noise Lvl", "How much breath noise is heard in the tone."}, \
    {"OSC #", "Reed Src", "Chooses what changes the strength of the reed while you play."}, \
    {"OSC #", "Reed Int", "How far that source makes the reed stiffer or softer, which changes its bite."}, \
    {"PLUCK", "Att Lvl", "How hard the string is struck. More is louder and brighter."}, \
    {"PLUCK", "Att Vel", "How far playing harder strikes the string harder."}, \
    {"PLUCK", "Nse Lvl", "How much of the strike is noise, for a scratchier, more percussive start."}, \
    {"PLUCK", "Nse Vel", "How far playing harder puts more noise into the strike."}, \
    {"PLUCK", "Nse Flt", "Which part of the strike's noise is kept: the lows, the highs or the middle."}, \
    {"PLUCK", "Nse Fc", "Where the strike's noise is cut. Higher is brighter when the lows are kept, thinner when the highs are."}, \
    {"PLUCK", "Fc Vel", "How far playing harder moves that cut."}, \
    {"PLUCK", "Nse Reso", "Stresses the noise around the cut, for a knock with a pitch to it."}, \
    {"PLUCK", "Curve Up", "How quickly the pluck pushes the string. Higher is a sharper, brighter start."}, \
    {"OSC #", "Up Vel", "How far playing harder makes the push quicker."}, \
    {"OSC #", "Curve Dn", "How quickly the pluck lets the string go. Higher is shorter and brighter."}, \
    {"OSC #", "Dn Vel", "How far playing harder makes the release quicker."}, \
    {"OSC #", "Position", "Where along the string it is plucked. The middle is hollow and round, either end full and bright."}, \
    {"OSC #", "Pos Vel", "How far playing harder moves the place it is plucked."}, \
    {"OSC #", "Pos Src", "Chooses what else moves the place it is plucked. The Int beside it sets how far."}, \
    {"OSC #", "Loss", "How quickly the highs die out of the string. More is a duller, softer string."}, \
    {"OSC #", "Loss Kbd", "How far that loss follows the keyboard, either side of middle C."}, \
    {"OSC #", "Inharm", "How stiff the string is. More spreads its overtones, towards a piano wire and then a bell."}, \
    {"OSC #", "Inh Kbd", "How far the stiffness follows the keyboard."}, \
    {"OSC #", "Decay", "How long the string rings while the key is held."}, \
    {"OSC #", "Decay Kbd", "How far the decay follows the keyboard. Above zero high notes die away faster, as on a real string."}, \
    {"OSC #", "Release", "How long the string rings after the key is let go."}, \
    {"OSC #", "Rel Kbd", "How far the release follows the keyboard."}, \
    {"MOD", "Mod Type", "How this oscillator and its input combine. Ring is bell-like, Cross harsh and metallic, Sync a hard, tearing tone."}, \
    {"MOD", "Input Sel", "What it works on: oscillator 1, the sound fed back from the filter, or noise."}, \
    {"MOD", "Ring Car", "With Ring: the wave the input is multiplied by."}, \
    {"MOD", "X Carrier", "With Cross: the wave whose pitch the input bends."}, \
    {"MOD", "X Depth", "With Cross: how hard the input bends the pitch. More is brighter, then noisy."}, \
    {"MOD", "X EG", "With Cross: chooses which envelope moves the depth."}, \
    {"MOD", "X Src", "With Cross: chooses what else moves the depth. The Int beside it sets how far."}, \
    {"MOD", "Slave Wv", "With Sync: the wave that is restarted by the input."}, \
    {"MOD", "Sync Shp", "With Sync: how sharp each restart is. Low is rounded and mild, high is hard and bright."}, \
    {"OSC # WAVE SHAPE", "In Gain", "How hard the oscillator is driven into the shaper. More is brighter and dirtier."}, \
    {"OSC # WAVE SHAPE", "In Offset", "Pushes the wave to one side before it is shaped, so it distorts unevenly, for a warmer, fuller edge."}, \
    {"OSC # WAVE SHAPE", "Feedback", "Feeds the shaper's output back into it, for a rougher, wilder tone."}, \
    {"OSC # WAVE SHAPE", "X Loop", "Feeds the other oscillator's shaper into this one, so the two distort each other."}, \
    {"SHAPE", "Table", "How it distorts: Clip flattens the peaks, Reso folds them over for a ringing, resonant edge."}, \
    {"SHAPE", "Shape", "How far the wave is bent. More is harder and brighter."}, \
    {"SHAPE", "Out Gain", "How much of the shaped sound is heard."}, \
    {"SHAPE", "Thru", "How much of the oscillator passes by unshaped."}, \
    {"OSC# > #", "Level", "How much of this oscillator goes to filter 1 or 2, the number beside its name. More also drives the filter harder."}, \
    {"SUB OSC > #", "Level", "How much of the sub oscillator goes to filter 1 or 2, the number beside its name."}, \
    {"NOISE > #", "Level", "How much noise goes to filter 1 or 2, the number beside its name."}, \
    {"FEEDBACK > #", "Level", "How much of the sound's own output is fed back into filter 1 or 2, the number beside its name. A little is fatter, a lot growls."}, \
    {"OSC# > #|SUB OSC > #|NOISE > #|FEEDBACK > #", "Level Int", "How far that source moves the level: above zero towards full, below zero down from where it stands."}, \
    {"ROUTING", "Routing", "How the filters are joined. Seri1: mix 1 through both, mix 2 past them. Seri2: both, with filter 1 alone on Amp 2. Para: one each."}, \
    {"FILTER #", "Trim", "How much sound goes into the filter."}, \
    {"FILTER #", "In Trim", "How much sound goes into the filter."}, \
    {"FILTER #", "Type|Flt Type", "What the filter keeps: the lows, the highs, a band in the middle, or all but a band. Thru leaves the sound alone."}, \
    {"FILTER #", "Lo Key", "Below this key the cutoff follows the keyboard by Lo Int."}, \
    {"FILTER #", "Hi Key", "Above this key the cutoff follows the keyboard by Hi Int."}, \
    {"FILTER #", "Lo Int", "How the cutoff moves as you play below Lo Key. Above zero opens the filter, below zero closes it."}, \
    {"FILTER #", "Hi Int", "How the cutoff moves as you play above Hi Key. Above zero opens the filter, below zero closes it."}, \
    {"FILTER #", "EG", "Chooses which envelope moves the cutoff."}, \
    {"FILTER", "LFO", "Chooses which LFO moves the cutoff."}, \
    {"AMP #", "Amplitude", "How loud this side of the sound is. Amp 1 and Amp 2 are added together."}, \
    {"AMP #", "Lo Key", "Below this key the loudness follows the keyboard by Lo Int."}, \
    {"AMP #", "Hi Key", "Above this key the loudness follows the keyboard by Hi Int."}, \
    {"AMP #", "Lo Int", "How the loudness changes as you play below Lo Key. Above zero is louder, below zero quieter."}, \
    {"AMP #", "Hi Int", "How the loudness changes as you play above Hi Key. Above zero is louder, below zero quieter."}, \
    {"AMP #", "Amp EG", "Chooses which envelope shapes the loudness of each note."}, \
    {"AMP #", "AmpEGInt", "How much of that envelope gets through. At zero or below this amp is silent."}, \
    {"AMP #", "Amp Int", "How far that source changes the loudness. Above zero more of it is louder, below zero quieter."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Kbd Att", "How far the attack follows the keyboard. Above zero it is longer on high notes, below zero shorter."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Kbd Dec", "How far the decay follows the keyboard. Above zero it is longer on high notes, below zero shorter."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Kbd Slp", "How far the slope, from break to sustain, follows the keyboard. Above zero it is longer on high notes, below zero shorter."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Kbd Rel", "How far the release follows the keyboard. Above zero it is longer on high notes, below zero shorter."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Vel Lvl", "How far playing harder deepens this envelope. Below zero soft notes have more of it."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Vel Att", "How far how hard you play changes the attack. Above zero soft notes are quicker, below zero hard ones are."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Vel Dec", "How far how hard you play changes the decay. Above zero soft notes are quicker, below zero hard ones are."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Vel Slp", "How far how hard you play changes the slope. Above zero soft notes are quicker, below zero hard ones are."}, \
    {"AMP EG|AMP|EG#|EG #/#", "Vel Rel", "How far how hard you play changes the release. Above zero soft notes are quicker, below zero hard ones are."}, \
    {"LFO#", "Mode", "Off holds the LFO still where it was when the note began. The other settings let it run."}, \
    {"LFO#", "Offset", "Moves the whole swing up or down, so that it pushes one way more than the other."}, \
    {"LFO#", "Kbd Trk", "How far its speed follows the keyboard. Above zero it is faster on high notes."}, \
    {"LFO#", "CC# Ctl", "How much faster the mod wheel makes it."}, \
    {"LFO#", "Amp Src", "Chooses what changes how deep the LFO swings. The Int beside it sets how far."}, \
    {"COMMON", "Category", "The kind of sound this is, kept with it for finding it again. It changes nothing you hear."}, \
    {"COMMON", "User Cat", "A second label for the sound, kept with it for finding it again. It changes nothing you hear."}, \
    {"COMMON", "Osc Mode", "Kept from the instrument, which has only the one choice here."}, \
    {"COMMON", "Hold", "Keeps the last note sounding after its key is let go, until the next is played."}, \
    {"COMMON", "Trigger", "When playing one voice: Multi starts the envelopes at every key, Single only after all are up, Velocity by how hard the key is played."}, \
    {"COMMON", "Thr Vel", "With Trigger at Velocity: how hard a key must be played to count."}, \
    {"COMMON", "Abv/Blw", "With Trigger at Velocity: whether notes harder or softer than Thr Vel start the envelopes again."}, \
    {"COMMON", "Key", "The note the Scale is tuned around."}, \
    {"COMMON", "Scale", "How the twelve notes are tuned: equal as usual, older tunings that are purer in one key, or your own from the GLOBAL page."}, \
    {"COMMON", "Random", "Puts each note slightly out of tune by chance, up to half a semitone, as on an old analogue synth."}, \
    {"CONTROLLERS", "Wheel#*|Ribbon *|Pedal|Foot SW", "Which MIDI controller this sends on the real instrument, kept with the sound. Here each controller works by its own number."}, \
    {"CONTROLLERS", "X Center", "A setting for the real instrument's ribbon, kept with the sound. It changes nothing here."}, \
    {"PE#|PE #/#", "K# Param", "Which setting this knob turns while this set is switched on."}, \
    {"PE#|PE #/#", "K# Left", "Where that setting stands with the knob fully left."}, \
    {"PE#|PE #/#", "K# Right", "Where that setting stands with the knob fully right. Lower than Left turns it backwards."}, \
    {"PE#|PE #/#", "K# Curve", "How the setting moves between the two ends: evenly, mostly late in the turn, or mostly early."}, \
    {"PERFORMANCE", "PE# SW", "Switches this set of knob assignments on. Several sets can be on at once."}, \
    {"PERFORMANCE", "Porta SW", "Turns the portamento on or off."}, \
    {"WHEELS", "Wheel #", "The mod wheel. What it does is up to the sound: often vibrato or a brighter filter."}, \
    {"PEDAL & TOUCH", "Pressure", "How hard the keys are pressed once down. What it does is up to the sound."}, \
    {"ARPEGGIATOR|PATTERN", "Reso", "The length of each step in the pattern."}, \
    {"ARPEGGIATOR", "Pattern", "Which pattern of steps the arpeggiator plays."}, \
    {"ARPEGGIATOR", "Key Sync", "Starts the pattern at once with the first key. Off waits for the next step of the host's beat."}, \
    {"PATTERN", "Sort", "On plays the held notes in order of pitch, Off in the order you pressed them."}, \
    {"PATTERN", "Oct Move", "How the run goes through its octaves."}, \
    {"SCAN ZONE", "Bottom", "The lowest key the arpeggiator takes. Keys below it are left out of the run."}, \
    {"SCAN ZONE", "Top", "The highest key the arpeggiator takes. Keys above it are left out of the run."}, \
    {"PLUG-IN", "Amp Start", "Zero starts each note from the envelope's own start, so a note over one still fading can dip. Current goes on from the level it has."}, \
    {"PAN", "*", NULL}, \
    {"USER SCALE #", "*", "How far this note is tuned from its usual pitch, in cents. Heard when a sound's Scale is User 1."},
// *INDENT-ON*

#endif // __PZ_HELP_H__
