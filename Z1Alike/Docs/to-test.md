# Z1Alike to test

- Open the VST3 and the Audio Unit in a host: the editor, notes, saved state.
- Effect switches (CC#92/94/95, SW1/SW2/Foot SW set to an effect) fade a slot out and in over about 15 ms in the plug-in, as on the Z1 (z1Effect notes §18): listen for clicks at the switch.
- Presets: with a Z1 dump in `~/Library/Application Support/Z1Alike/`, banks A and B list the Z1's names; Bank Select LSB (CC#32) and a program change pick them; Prev/Next step through them.
- Save a program, load it back, and send it to the Z1: it should be the program it came from with only the edited fields changed.
- Play a Standard saw and a VPM program and compare by ear with the Z1.
- Sine Level and Triangle Level on OSC 1 and OSC 2's Standard oscillator.
- No click on a new note over a sounding one, and no thump when a note lands in a release (2026-12-16, voices notes §8, §46)
- No pop on Next or a program change while a note sounds (2026-12-16, plugin notes §18)
- GLOBAL Amp Start CURRENT (the default): a quick note in a release is never quieter than with ZERO (voices notes §48)
- Sine Level is kept with a sound: change it, change sound and back, save and reload a project (2026-12-16)
- Z1 programs read 2026-12-16 with the reader fixes (patch notes §13-§14): Filter 1/2 types, Filter 2 Cutoff, amp EG from zero, Pluck/Reed/Brass fields, EG velocity - play a few against the Z1
- Filters on the Z1's own cutoff scale, lift, damping and gain (z1Filter notes §12, 2026-12-16): factory programs with filter sweeps and high resonance should now sit where the Z1's do - listen against the Z1.
- Filter key tracking above intensity 50 now 1 + (i - 50) x 0.1017 steps a key (was a tenth of that) and modulation 1.000 steps a unit (z1Voices notes §23, 2026-12-16): programs with strong key tracking should now brighten up the keyboard as the Z1's do.
- LFO rate (the Z1's table, 4.096 ms tick, Frequency read 0-199 from a Z1 program) and EG times (the Z1's four segments): matched to sweeps on the Z1 2026-12-16 - listen to vibrato and pad programs against the Z1
- Undo and redo (2026-12-16, SynthLib synthlibUndo notes): Edit menu after File, and the circular-arrow buttons at the menu bar's right end (anticlockwise Undo, clockwise Redo, grey when there is nothing, drawn pushed in while held and acting on the release); a dial drag, a double-click to default, a list choice, a preset or patch loaded and a name typed are each one step, named ("Undo Cutoff", "Undo Load Preset", "Undo Rename"); undoing puts the values and the name back and the host's own undo and automation see each value as an edit; Cmd-Z / Shift-Cmd-Z where the host passes the keys (not in Live)
- Held Prev / Next (2026-12-16, SynthLib buttonPress.h notes §4): holding either steps again after half a second, then about eight a second, faded as a click is; letting go after repeats does not step once more; a quick click still steps once
- Controller functions (2026-12-18, z1Params notes §35): SW1/SW2/Foot SW functions and Unlatch, CC#65/66/75/92/94/95, host CC#7 and CC#11 - rendered offline (FIXED and FLOAT agree), not heard in a host; try Unlatch with the pointer, a Volume pedal, Sostenuto. The Z1 itself confirmed the CC#7/11/10 laws (§35)
- Note Exp (z1Voices notes §66): built from the Z1's ten-key read; listen to a program using it on the Amp or filter
