# z1Patch.c notes

Programs to and from the Z1's own SysEx (2026-12-16). Every byte offset below is in the unpacked program.

## §1 The format
A Single is the Z1's current-program dump, exactly as it sends it:
- the header `F0 42 3g 46 40 01`, then 576 program bytes packed seven to eight, then `F7`; 666 bytes in all;
- in each packed group, a byte holds the top bits of up to seven bytes after it, the first byte's in bit 0.

The message carries no program number, so a Single has no address. Files are written in the same form, on channel 1.

## §2 Reading files
A `.syx` or `.mid` may hold any number of program dumps. An all-programs dump (`4C`) is split into its 576-byte
programs: its header is eight bytes (`F0 42 3g 46 4C 20 00 00`), and the reader takes whichever start, 6 to 9, splits
the data evenly. A Z1's whole memory (A000-B127) arrives as one such message of 168,531 bytes.

## §3 What a program sets
Every Z1 field that has a Z1Alike parameter, through the table in `z1ProgramMap.inc` (§11). Parameters with no
counterpart in the program, such as the plug-in's own settings, keep their values.

## §4 Writing back
Saving writes over the program the sound came from, and a field changes only if its parameter did, so what Z1Alike
does not model comes back as it was. Init starts from a program of zeros named "Init". All 256 programs of a Z1's
memory come back byte for byte when read and written unchanged.

## §5 Banks
The presets are the Z1's two banks, A and B, 128 programs each, and then as many more as have been added (§5a).
Bank Select LSB (CC#32) picks the bank and a program change the program, as on the Z1.

## §5a Banks past the instrument's
After B come C ... Z, then AA, AB and on, up to one per Bank Select value. The store is SynthLib's presetBanks (its
notes), shared with the other Alikes; this file keeps the format, the label and Import, which fills the instrument's
banks and drops added ones.

## §6 Preset files
At start the presets are read from `~/Library/Application Support/Z1Alike/Presets.syx`, or failing that from every
`.syx` and `.mid` in its `Patches` folder in name order, in file order from A000. Slots left over are Init.

## §10 Oscillator types and the OSC Set
Each oscillator's block starts with its type (byte 154 for OSC 1, 206 for OSC 2; 52 bytes each): 0 Standard, 1 Comb,
2 VPM, 3 Resonance, 4 Ring, 5 Cross, 6 Sync, 7 Organ, 8 E.Piano, 9 Brass, 10 Reed, 11 Pluck, 12 Bowed. The Z1 takes
any two; the engine holds the pairs its OSC Set lists. On reading:
- Ring, Cross and Sync are the engine's Mod oscillator, with its Modulation Type set to match.
- A pair the Set has only the other way round (VPM in slot 1 with Standard in slot 2, say) swaps the two blocks and
  OSC 1's and OSC 2's two mixer outputs (bytes 280-285 and 286-291); saving swaps them back.
- A type the engine does not have yet plays as a Standard saw; when the pair still does not fit, the Mod oscillator
  in slot 1, then whatever is in slot 2, stands as Standard.
- Brass, Reed and Pluck fill both slots, so OSC 2's type is left as it was.

On saving, the OSC Set writes the two types, keeping the stored one wherever its model is the one the Set names, so
a Resonance program saved unchanged is still a Resonance program.

## §11 The field table
`z1ProgramMap.inc` is generated. Each row gives a parameter, its byte, its bit field (lowest bit and width), whether
it is signed, and the slot and model it belongs to (slot 0 for program-wide fields). A model's field is read and
written only while its slot holds that model; the Mod rows only for the type they were written against. The value
is either `raw x scale + offset` in the parameter's plain units, or the raw value minus `low` indexed into a value
map: a list of the parameter's own entries, -1 where the Z1 has a value Z1Alike lacks (such entries read as the
first). A raw value outside the map, which a few stored programs hold, is clamped into it; since an unchanged field
is never written (§4), it still comes back as it was.

Where one Z1 control is two here, two rows read the same byte: the effects' Balance gives the output and the thru
levels (scale 1 and -1, offset 99).

## §12 The sub oscillator's pitch
The Z1's sub oscillator has its own octave, semitone and fine tune (bytes 258-260); here it follows OSC 1 at a
relative interval, so a program sets the relative semitone and fine tune to the difference between the two.

## §13 The amp EG starts from zero
The Z1's amp EG has Attack Time and Level, Decay, Break, Slope, Sustain and Release, but no Start Level: a note rises
from silence. The engine's amp EG is the Prophecy's, which has one, and no Z1 field sets it, so every Z1 program kept
the parameter's default of 99 - each note started at full level and fell to its Attack Level, 4-10 dB over the held
level for the first 50 ms where the Z1 starts 15-25 dB under it (factory bank captures, 2026-12-16). Reading a Z1
program sets it to zero.

## §14 Pluck, Reed and Brass fields
The Z1 names the Pluck's fields its own way: Dispersion is the engine's Inharmonicity, Damping its String Loss (with
its key track and modulator). The Z1's Pluck has no attack-noise filter, so a Z1 program opens the engine's fully
(Fc 99); at its default of 0 the noise is lost, and a program whose excitation is mostly noise played nothing. The
Z1's Harmonics, Pickup and Low EQ have no counterpart yet. Reed and Brass read their pressure, noise, reed, lip and
bell fields; their instrument types are not read, the Z1 having 17 and 6 where the engine has 13 and 4.

## §15 Voice Assign Mode
The Z1 keeps it in byte 18, bits 3-4: 0 Mono-Multi, 1 Mono-Single, 2 Poly. A mono program sets the panel's Mode to
Mono and Trigger to Multi or Single (voices notes §42); a poly one sets Mode to Poly and leaves Trigger alone. 26 of the
factory programs are mono. Unison (byte 21: type in bits 0-1, on in bit 2, Fixed/Dynamic in bit 3; Detune in byte 22)
is not built.

## §16 The cutoff's two routes
Each Z1 filter's cutoff has an EG route and two source routes (Mod1 and Mod2); the engine's filter has an EG, an LFO
and one source. Mod1 reads into the source slot through the field table. When either route's source is an LFO
(Z1 sources 6-9) it goes into the LFO slot instead and the other route into the source slot, so both play; Mod2 is
preferred for the LFO slot. When neither is an LFO, Mod2 is lost - in the factory bank it is then mostly the joystick
X, at rest in a capture.

