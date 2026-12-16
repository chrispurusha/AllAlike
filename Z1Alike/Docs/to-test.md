# Z1Alike to test

- Open the VST3 and the Audio Unit in a host: the editor, notes, saved state.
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
