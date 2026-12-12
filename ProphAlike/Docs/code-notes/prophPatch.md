# prophPatch.c notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1 The format (2026-12-12)
A Single is the instrument's current-program dump, exactly as it sends it:
- the header `F0 42 3g 41 40 01`, then 535 program bytes packed seven to eight, then `F7`; 619 bytes in all;
- in each packed group, a byte holds the top bits of up to seven bytes after it, the first byte's in bit 0.

The message carries no program number, so a Single has no address. Files are written in the same form, on channel 1.

## §2 Reading files
A `.syx` or `.mid` may hold any number of program dumps. A bank dump (`4C`) is split into its 535-byte programs. Its header is not confirmed yet, so the reader takes whichever start, 6 or 7, unpacks to a whole number of programs. No bank dump has been read yet.

## §3 What a program sets
Only what the engine models is carried; every other parameter keeps its value.

| Bytes | Parameters |
|---|---|
| 0-15 | the name |
| 158-160 | OSC 1 Octave (32' 16' 8' 4' as -2..+1), Semitone and Fine, both signed |
| 172-176 | OSC 1 Wave, Edge, Wave Level, Ramp Level, Wave Form (signed) |
| 285 | OSC 1's mixer level into Filter 1 |
| 316-318, 329 | Filter 1 type, Input Trim, Cutoff, Resonance |
| 366-373 | Amp EG Start, Attack, Attack Level, Decay, Break, Slope, Sustain, Release |
| 432 | Output Level |

Bytes 172-176 are the Standard oscillator's only when the OSC Set (byte 138) puts it on OSC 1, sets 1-4; the other sets use them for their own oscillators. A program with another oscillator leaves OSC 1's controls as they were.

## §4 Writing back
Saving writes over the program the sound came from, and a byte changes only if its parameter did. Init starts from a program of zeros named "Init".

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §7

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## 6a. Banks past the instrument's (2026-12-11)
The presets are the instrument's banks (A-L) and then as many more as have been added, up to 128 - one for each Bank
Select value. After L come M ... Z, then AA, AB and on. The store is SynthLib's presetBanks (its notes), shared with the other Alikes; this file keeps the
format, the label and Import, which fills the instrument's banks and drops added ones. A read from the instrument
keeps the added banks.
