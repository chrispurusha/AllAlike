# ProphAlike to test

The current implementation is temporary scaffolding and has not been validated against the instrument.

- Banks of 64 (2026-12-18): the preset browser lists A000-A063, B000-B063, then C onward with no repeat of B in A; Bank Select 0/1 + program change 0-63 loads A/B, 64-127 does nothing
- Open the VST3 and Audio Unit in a host; confirm each editor, audio render, note handling and saved state.
- Confirm the hardware link and preset import/export are clearly understood as inherited placeholder code before enabling either in a real session.
- Replace this list with checks against measured Prophecy behaviour as the engine is implemented.
- First playable version (2026-11-21): Filter 1 (THRU/LPF/HPF/BPF/BRF, Cutoff, Resonance) by ear against the Prophecy, in Maths FIXED and FLOAT; the Amp EG's eight controls
- Tails (GLOBAL > PLUG-IN > Tails): with it On, change sound mid-note with a long release and delay/reverb - the old sound should play out under the new one with no click, and stop a few seconds after it falls silent
- Mod wheel saved and picked up (2026-12-07, SynthLib state notes §7): a project saved with the wheel up reopens with the wheel's effect still on; moving the real wheel changes nothing until it reaches or passes that position, from above or below
- Panel now SynthLib's synthlibPanelUi (2026-12-13): page tabs, dials in each drag mode, double-click reset, Shift fine, lists and Off/On buttons, envelope points dragged (two-parameter points too), the patch bar (Prev/Next/Load, name edit), Link's NO PORT/BUSY amber, Controls menu; editor otherwise pixel-identical; the delay Sync menu now offers all 35 values in narrow cells (was cut at 32)
- Headroom dial (2026-12-13): GLOBAL's Headroom steps 0 to -30 dB, -6 the default; check the level changes by the steps it says
- Asleep when silent (2026-12-14): 3 s after the last sound the engine stops (MPC idle Sn2Alike 25% -> 10%, owner); check the first note after a pause plays at once and whole, a long delay/reverb tail is not cut, and a fresh instance plays its first note
- MPC build (2026-12-14): Anti-alias defaults Off and the resampler filter is half length (equal rates pass straight through); check the sound on the MPC is acceptable and turning Anti-alias On there still works
- Rename (2026-12-15, now SynthLib's name field): File > Rename Patch... or a click on the name, type, Return; Save Patch As suggests the new name and the saved .syx carries it (load it back); in Live, typing must not play notes
- Distortion and Reverb (2026-12-16, fx notes §8-§13): in a host, a REVERB program (B006 Short De-Cay, B002) rings on after note-off and its Time, High Damp, Pre Delay and Balance move it; a distortion program (B52 303Growler, B11) breaks up and Gain/Tone/Level/Balance act; switching Delay/Reverb Select mid-sound does not click badly
- Chord headroom (2026-12-16, plugin notes §22): above one voice the output drops by Voices^-1/4 (-3 dB at 4), none in Mono or at one voice; check a chord in a host does not clip and a single note is not too quiet
- Arpeggiator (2026-12-16): in a host, in Mono (in Poly above one voice it is off) - UP on the grid at the host tempo, a loop in the arrangement keeps it on the beat, Key Sync, Latch, PAT 1-5, editing a step on the ARP page and the pattern surviving a save and reopen; the VST3 as well as the AU
- Pitch section (2026-12-16, voices notes §34-§40): in a host, the bender on a program with a Step (19 presets use 1 semitone) moves in steps and an OFF one smoothly, each side to its own range; After Touch bends where a program sets it; a program with Portamento SW on glides in the same time whatever the interval, and with Fingered only between held keys
- EG times (2026-12-16, modulators notes §8, §8a): a program with velocity-controlled times is snappier at the soft end it names; KBD TRK makes high keys shorter or longer as set
- Effect balance and Chorus Depth modulation, resonance modulation (2026-12-16): a program using the mod wheel on a balance or resonance follows the wheel
- LFOs ported tick for tick (2026-12-16, modulators notes §3-§6): RANDOM 1-6 now move, Delay is linear (0.92 s at 3, 30 s at 99) and holds the note-on value, Fade 51 is faster than 50, Mode OFF freezes - check by ear on a preset with a long LFO Delay and on C099 New Power Arp
- Keys and glides (2026-12-16, voices notes §12a, §40a-§42): in a host, in Mono: Key Priority High/Low, Single and Velocity triggers on legato playing, Hold; a glide (Glide section or the program's portamento) between any two notes - none glided once a voice had played; Random Pitch on a program that sets it (76 do)
- Brass and Reed Smooth Bending, the Reed's refitted types (taps following the pitch, filter tuning, pressure scale, the mixer's noise filter word) and the Brass's pitch trim (2026-12-16): play Reed and Brass presets with the bender and the Smooth Bending controller
- Init Patch and a fresh instance play the instrument's Init Program: keys track at 16', pan centred (prophParams notes §22)
- Comb programs start from a primed comb (2026-12-16, combOsc notes §7): Kentar and other programs whose feedback a note drives high now sound; play Comb presets and check nothing comes in too loud
- Brass breath follows the key (2026-12-16, brassOsc notes §4a): play Brass presets across the keyboard
- No click on a new note over a sounding one (2026-12-16, voices notes §45): A21 The Sine, played legato and detached
- No pop on Next or a program change while a note sounds (2026-12-16, plugin notes §18: the voice sets swapped, not copied)
- A note into a sounding release keeps its oscillators running (2026-12-16, voices notes §8): A21 with Amp Release 63 - only the instrument's short amp dip should remain
- GLOBAL Amp Start CURRENT (the default): a note into a sounding release does not dip (2026-12-16, voices notes §47); ZERO dips as the instrument does
- Undo and redo (2026-12-16, SynthLib synthlibUndo notes): Edit menu after File, and the circular-arrow buttons at the menu bar's right end (anticlockwise Undo, clockwise Redo, grey when there is nothing, drawn pushed in while held and acting on the release); a dial drag, a double-click to default, a list choice, a preset or patch loaded and a name typed are each one step, named ("Undo Cutoff", "Undo Load Preset", "Undo Rename"); undoing puts the values and the name back and the host's own undo and automation see each value as an edit; Cmd-Z / Shift-Cmd-Z where the host passes the keys (not in Live)
- Held Prev / Next (2026-12-16, SynthLib buttonPress.h notes §4): holding either steps again after half a second, then about eight a second, faded as a click is; letting go after repeats does not step once more; a quick click still steps once
- Osc Reset: try by ear in a host (2026-12-19, GLOBAL > PLUG-IN, prophVoices notes §49): ON, a bass note struck again in its release starts the same each time with no click; OFF unchanged
- CC In (hardware notes §5, 2026-12-21): with Link and CC In on, turn a knob on the Prophecy; the plug-in's dial follows within a second and the sound does not restart (the instrument must transmit system exclusive)
