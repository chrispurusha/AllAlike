/*
 * TempestAlike - what each control does, in the words of its tooltip.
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
#ifndef __TP_HELP_H__
#define __TP_HELP_H__

#include "controlHelp.h"

// *INDENT-OFF*
static const tSynthLibHelp kTpHelp[] = {
    {"OSC #", "Shape", "The wave it plays: saw, triangle, a mix of the two, then pulses from thin to square and back. At the bottom it is off."},
    {"OSC #", "Freq", "Its pitch, in semitones."},
    {"OSC #", "Key", "On follows the keyboard. Off plays the same pitch whichever key is held, as a drum does."},
    {"OSC #", "Reset", "On starts the wave at the same place for every note, so each hit is alike. Off lets it run on, so each differs a little."},
    {"OSC #", "Sync 2", "Restarts oscillator 1 with each cycle of oscillator 2. Moving oscillator 1's pitch then changes the tone instead, hard and bright."},
    {"OSC #", "Sample", "The recorded sound it plays. Click it to choose another. An amber name has nothing to play."},
    {"OSC #", "Reverse", "Plays the sample backwards."},
    {"PITCH", "Glide", "How glides are timed: at a steady speed, or taking the same time however far they go. Legato glides only when notes overlap."},
    {"PITCH", "Slop", "Lets the pitch of the two analogue oscillators wander slowly by chance, for a looser, more alive sound."},
    {"PITCH", "Keys", "In Mono, what a key played before the last is let go does: start the envelopes again, or only change the pitch."},
    {"MIX", "Osc 1/2", "The balance between oscillators 1 and 2."},
    {"MIX", "Post Filt", "Takes the two samples round both filters, so that they stay bright whatever the filters do."},
    {"MIX", "Feedback", "Sends the output back into the filters. A little adds weight, a lot growls and howls."},
    {"LOWPASS", "Freq", "Where the lowpass starts to cut. Lower is darker, higher is brighter."},
    {"LOWPASS", "Poles", "How steeply the lowpass cuts. 4 Pole is darker and rounder, and can whistle by itself; 2 Pole is more open."},
    {"LOWPASS", "Key", "How far the lowpass follows the keyboard, so high notes stay as bright as low ones."},
    {"LOWPASS", "Audio Mod", "Lets oscillator 1 shake the lowpass at audio speed, for clangs and grit. With oscillator 1 off it only opens the filter a little."},
    {"HIGHPASS", "Key", "How far the highpass follows the keyboard, so high notes are thinned as much as low ones."},
    {"AMP", "VCA Level", "Holds the sound open at this level whatever the envelope does, so that it drones. At zero the envelope alone decides."},
    {"MODE", "Shape", "AD plays straight through, as a drum does, with Peak as the time it holds. ADSR waits at Sustain until the key is let go."},
    {"AMP ENVELOPE", "Amount", "How loud the envelope makes each note."},
    {"* ENVELOPE", "Peak", "How long it holds at the top before the decay begins, when MODE is at AD."},
    {"LFO #", "Rate", "How fast this LFO goes round. The top of the range is in note lengths, locked to the tempo."},
    {"LFO #", "Restart", "What starts the LFO again from the top: nothing, each note, each time round the beat, or the sequencer's start."},
    {"MOD #", "From", "What does the moving: an envelope, an LFO, velocity, a slider, a wheel and so on."},
    {"PLAYED", "Slider #", "The place of this strip, as a source for the mod paths and FX. The strips are on PANEL."},
    {"PLAYED", "# Press", "How far across this strip is pressed, as a source for the mod paths and FX."},
    {"PLAYED", "Mod Whl|Pressure|Breath|Expr|Pedal #", "Where this controller stands now, as a source for the mod paths. It follows the one you play."},
    {"BEAT", "Follow Host", "On starts and stops the beat with the host. Off leaves it to START. The tempo is the host's either way."},
    {"BEAT", "Quantize", "The step grid: what the steps below show, where recorded hits are moved to, and how fast Roll repeats."},
    {"BEAT", "Roll", "On repeats a held key at the rate of Quantize."},
    {"BEAT", "Change At", "When a newly chosen beat takes over: at the end of the one playing, or at the next bar, half bar and so on."},
    {"NOTE FX", "FX # From", "What moves this effect: one of the two strips, up and down from its middle or from the bottom, its pressure, a pedal or a wheel."},
    {"NOTE FX", "To", "What is moved, for the notes it is played on. Recorded hits keep it, each its own."},
    {"NOTE FX", "Amount", "How far it is moved. Below zero moves it the other way."},
    {"DELAY", "Delay", "On strikes each note again after it, softer each time, rather than echoing its sound."},
    {"DELAY", "Send", "How loud the repeated strokes are."},
    {"DELAY", "Time", "The time between the strokes, as a length of note."},
    {"DELAY", "Repeats", "How many more times the note is struck."},
    {"OUTPUT", "Reverse", "Turns the sound round: the envelopes' attack and decay change places, and samples play backwards."},
    {"OUTPUT", "Output", "Main goes through the distortion and the compressor. Voice goes round both."},
    {"OUTPUT", "Distort", "How hard the main output is driven. More is dirtier and thicker."},
    {"OUTPUT", "Compress", "How firmly the main output is held together. More is tighter and louder between the hits. It is never quite off."},
    {"COMPRESSOR ENVELOPE", "Attack", "How long the level takes to move to Amount when a note starts."},
    {"COMPRESSOR ENVELOPE", "Peak", "How long the level stays there before it comes back."},
    {"COMPRESSOR ENVELOPE", "Decay", "How long the level takes to come back."},
    {"COMPRESSOR ENVELOPE", "Amount", "How far each note pushes the whole output down, or lifts it on the other side. At zero this does nothing."},
    {"CLICK", "Click", "Plays a click on the beat while the sequencer runs."},
    {"CLICK", "Level", "How loud the click is."},
    {"CLICK", "Count In", "Plays a bar of clicks before the beat starts: never, always, or only when recording."},
    {"WHOLE BEAT", "Osc Pitch", "Moves the pitch of everything in the beat. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "Audio Mod", "Adds to or takes from Audio Mod for everything in the beat. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "LP Freq", "Opens or closes the lowpass for everything in the beat. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "Resonance", "Raises or lowers the resonance for everything in the beat. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "HP Freq", "Moves the highpass for everything in the beat. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "Feedback", "Adds to or takes from Feedback for everything in the beat. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "Attack", "Makes every attack in the beat slower or faster. The sound itself is not changed; the middle leaves it as it is."},
    {"WHOLE BEAT", "Decay", "Makes every decay in the beat longer or shorter. The sound itself is not changed; the middle leaves it as it is."},
    {"BEAT FX", "FX # From", "What moves this effect: one of the strips, up and down from its middle or from the bottom, its pressure, a pedal or a wheel."},
    {"BEAT FX", "To", "What is moved, for the whole beat at once."},
    {"BEAT FX", "Amount", "How far it is moved. Below zero moves it the other way."},
    {"SLIDERS", "Slider #", "The place of this strip, from top to bottom. What it moves is set in NOTE FX, BEAT FX and the mod paths; 3 and 4 reach the FX only."},
    {"SLIDERS", "# Press", "How far across this strip is pressed: a second movement beside the slider's."},
    {"SLIDERS", "# Latch", "On leaves the strip where it was let go. Off lets it fall back."},
    {"SLIDERS", "Playback", "On lets the strips change the hits the beat plays by itself as well, and writes that into them while recording. Off leaves them to the notes you play."},
    {"BEAT ROLL", "Roll", "Goes round the last part of the beat for as long as it is on."},
    {"BEAT ROLL", "Size", "How long the part is that Roll goes round."},
    {"MUTE", "Mute", "Silences this copy of the plug-in. The beat goes on counting."},
    {"MUTE", "Solo", "Silences every other copy in the same program. It is not saved."},
    {"MUTE", "Silences", "What Mute and Solo silence: the beat and the keys, or the beat alone."},
    {"PLAYED BY HAND", "Velocity", "How hard a key counts. As Played takes it as it comes; 1 asks for the hardest playing, 4 for the lightest."},
    {"PLAYED BY HAND", "Fixed Level", "On plays every key at Fixed Vel, however hard it is struck."},
    {"PLAYED BY HAND", "Fixed Vel", "The velocity every key plays at while Fixed Level is on."},
    {"PLUG-IN", "Oversample", "Works at a higher rate inside, for cleaner highs. Uses more of the computer; beyond 384 kHz it goes no higher."},
    {"PLUG-IN", "Polarity", "Inverted turns the wave upside down, as the instrument's own output is. Heard only when it is mixed with another copy of the sound."},
    {"PLUG-IN", "Choke Note", "A key that plays nothing and ends whatever is sounding, as a closed hat does to an open one."},
    {"PANEL", "SHIFT", "Gives the controls their second meaning, the paler legend under each. It stays on until pressed again."},
    {"PANEL", "OSC SELECT", "Chooses which of the four oscillators the knobs here turn. With Shift it shows that oscillator's page."},
    {"PANEL", "4 POLE", "Makes the lowpass cut more steeply, darker and rounder. With Shift it shows the filters' page."},
    {"PANEL", "AD MODE", "On plays the envelopes straight through, as a drum does. Off waits at the sustain level until the key is let go."},
    {"PANEL", "ENV *", "Chooses the envelope the knobs above turn. Pressed again, or with Shift, it shows that envelope's page."},
    {"PANEL", "LFO2", "Chooses whether the knobs above turn LFO 1 or 2. With Shift it shows that LFO's page."},
    {"PANEL", "MOD PATHS", "Shows the eight mod paths: what moves what, and how far."},
    {"PANEL", "MUTE", "Silences this copy of the plug-in. With Shift it shows the mixer's page."},
    {"PANEL", "SOLO", "Silences every other copy in the same program."},
    {"PANEL", "DELAY ON", "Strikes each note again after it, softer each time. With Shift it shows the delay's page."},
    {"PANEL", "EXIT", "Closes the page on the display. With none open it puts back the sound there was before you began to load others."},
    {"PANEL", "PAGE UP|PAGE DOWN", "Goes to the page before or after on the display."},
    {"PANEL", "VALUE UP|VALUE DOWN", "Steps the value chosen on the display up or down."},
    {"PANEL", "LEFT|RIGHT", "Chooses the value before or after on the display."},
    {"PANEL", "PREVIOUS SOUND", "Loads the sound before this one."},
    {"PANEL", "NEXT SOUND", "Loads the sound after this one."},
    {"PANEL", "REC", "Writes what you play into the beat. It starts the sequencer if it stands."},
    {"PANEL", "STOP", "Stops the sequencer, and recording with it."},
    {"PANEL", "PLAY", "Starts the sequencer from the top of the beat."},
    {"PANEL", "PLAYBACK", "On lets the strips change the hits the beat plays by itself as well. With Shift it shows what the strips move."},
    {"PANEL", "LATCH ON", "On leaves the strip where it was let go. With Shift the strip becomes slider 3 or 4."},
    {"PANEL", "16 BEATS", "The pads choose which of the sixteen beats plays, and the knobs then move the whole beat. With Shift the pads play tunings."},
    {"PANEL", "16 TIME STEPS", "The pads become the steps of the beat: lit ones play. With Shift the pads play tunings."},
    {"PANEL", "16 SOUNDS", "The pads play this sound at sixteen pitches of a scale. With Shift they play it at sixteen strengths."},
    {"PANEL", "16 LEVELS", "The pads play this sound at sixteen strengths, from softest to hardest."},
    {"PANEL", "BANK B", "The pads play a lower set of pitches."},
    {"PANEL", "REVERSE", "Turns the sound round: the envelopes' attack and decay change places, and samples play backwards."},
    {"PANEL", "ROLL", "Repeats a held pad or key at the rate of Quantize. While the pads choose beats it goes round the last part of the beat instead."},
    {"PANEL", "FIXED LEVEL", "Plays every pad and key at the same strength."},
    {"PANEL", "PLAY LIST", "Plays the beats in the order of the play list. With Shift it opens the page where the list is written."},
    {"PANEL", "EVENTS", "Opens the SEQ page, where the beat's steps are written."},
    {"PANEL", "PADS", "Closes the page on the display, back to the pads and the categories of sounds."},
    {"PANEL", "SOUNDS", "Shows the page of the oscillator chosen."},
    {"PANEL", "CLICK", "Plays a click on the beat while the sequencer runs. With Shift it shows the click's page."},
    {"PANEL", "UNDO REC", "Takes back the last change to the beat. With Shift it takes back the last change to the sound."},
    {"PANEL", "ERASE", "While the beat runs, takes out the hits as they pass. Standing, it clears the whole beat."},
    {"PANEL", "COPY", "Takes a copy of this beat. The next pad pressed is where it goes."},
    {"PANEL", "SYSTEM", "Shows the settings that belong to the whole plug-in."},
    {"PANEL", "SAVE/LOAD", "Loads a sound. With Shift it stores this one."},
};
// *INDENT-ON*

#endif // __TP_HELP_H__
