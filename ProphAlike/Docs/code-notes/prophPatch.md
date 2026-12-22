# prophPatch.c notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1 The format (2026-12-12)
A Single is the instrument's current-program dump, exactly as it sends it:
- the header `F0 42 3g 41 40 01`, then 535 program bytes packed seven to eight, then `F7`; 619 bytes in all;
- in each packed group, a byte holds the top bits of up to seven bytes after it, the first byte's in bit 0.

The message carries no program number, so a Single has no address. Files are written in the same form, on channel 1.

## §2 Reading files
A `.syx` or `.mid` may hold any number of program dumps. A bank dump (`4C`) is split into its 535-byte programs. The reader takes whichever start, 6, 7 or 8, unpacks to a whole number of programs. One program asked for with `1C <bank> <program> 00` comes back as `4C <bank> <program> 00` and then the packed program, which starts at 8 (confirmed on the reference, 2026-12-21; Read from Hardware saves these, prophHardware notes §3). A whole bank's header is not confirmed yet.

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

## §9 Every program field (2026-12-15)

Beyond the hand-written `kCarried` list, `gProphFields` (generated, prophParams §19) says where each program
parameter sits: its byte, its bit field (lowest bit and width; 8 for a whole byte), and `low`, the stored value of
the control's first step - the control's step is the stored value minus `low`. A field whose `low` is below zero is
two's complement in its width (`low` -99 for -99..+99). The selectors hold mod source numbers: every Mod.EG selector
(EG1..EG4, P.EG, A.EG) is stored 1-6, so its `low` is 1, and every Mod.LFO selector (LFO1..LFO4) 7-10, so its `low`
is 7. Until 2026-12-15 those two had the sign reversed (-1, -7), which loaded every program's EG choice two steps
too far and every LFO choice as LFO4. Loading clamps to the control's range; saving writes only fields that changed against the base program, as §4.

## §10 Oscillator-model fields follow the OSC Set (2026-12-15)

The two slots' bytes are shared by every model: what byte 172 means depends on the model in slot 1. A field with
a slot is read and written only while the program's OSC Set (byte 138) puts its model in that slot, and on save
the program-wide fields - the OSC Set among them - go first so the models' fields are judged by the new Set.
A model's parameters that are not the program's keep what they had.

## 6a. Banks of 64 (2026-12-11; 64 a bank since 2026-12-18)
The Prophecy has two banks of 64 programs, A00-A63 and B00-B63, so a bank here is 64 too: the presets are A and B
and then as many more as have been added, up to 128 - one for each Bank Select value. After B come C ... Z, then AA,
AB and on. Banks were 128 until 2026-12-18, which listed B00-B63 a second time as A064-A127; a Presets.syx is read
in file order, so the same file now fills twice as many banks.

Bank Select (CC32, the instrument's map: 0 A, 1 B) picks a bank of 64 and a program change 0-63 the program in it,
as the instrument does (checked on the instrument, OS v2.0, 2026-12-18: a current-program dump after each change). It
ignores a program change of 64-127 in either bank, and one after a Bank Select its map does not name; here a Bank
Select of 2 and up reaches the banks added after B, and one past the last bank is ignored. A program change's
number in a host's list shows no name for 64-127. The store is SynthLib's presetBanks (its notes), shared with the other Alikes; this file keeps the
format, the label and Import, which fills the instrument's banks and drops added ones. A read from the instrument
keeps the added banks.

## §11 The performance knobs (2026-12-22)
The instrument's five knobs (CC#19-23) each move up to four program parameters, one a page (PE 1-4), on the pages whose
switch is on. An assignment is a parameter number, a left value, a right value (0-100, of the parameter's whole range)
and a curve. The value set is left + (right - left) x c(v) of the range, v the knob 0-127:
- LINER: v / 126, held at 1; EXP: 1 - ln(128 - v) / ln 128; LOG: ln(v + 1) / ln 128.

`prophKnobTargets.inc` holds the byte each number means. Numbers 1-189 are every program's; from 190 on they go by the
oscillator model in the program (`kKnobBlocks`) and do nothing when it is not there: 190 OSC 1 Standard, 196 OSC 2
Standard, 201 and 207 the Combs, 213 and 226 the VPMs, 239 MOD, 243 Brass, 248 Reed, 251 Pluck. 183 and 187 are the upper
bits of a byte they share with another parameter. Checked against the reference by turning all five knobs on the 128
factory programs, at 40 and at 100: 2432 of the 2436 values moved agree within 2.
