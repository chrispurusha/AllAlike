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
the data evenly. A Z1's whole memory (A000-B127) arrives as one such message of 168,531 bytes. A Triton or Karma `.PCG`
holding EXB-MOSS programs is read too (§18).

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
`.syx`, `.mid` and `.PCG` in its `Patches` folder in name order, in file order from A000. Slots left over are Init.

## §9 A parameter's place in a program
Where each parameter sits in a Z1 program is the loader's row, `tZ1ProgramField` (§11): byte, bit field, the value
stored as 0, scale, offset, value map, and the slot and model it belongs to. Slot 0 is a program-wide field, read and
written always; slot 1 or 2 is a field of that oscillator's block, taken only while that slot's type is the named model
(§10). Until 2026-12-19 a second table, `gZ1Fields`, kept the Prophecy's program layout beside it (Hold at byte 17,
LFO1's Fade In at 104, ...); nothing read it, and it went that day.

## §10 Oscillator types, one per slot (2026-12-17)
Each oscillator's block starts with its type (byte 154 for OSC 1, 206 for OSC 2; 52 bytes each): 0 Standard, 1 Comb,
2 VPM, 3 Resonance, 4 Ring, 5 Cross, 6 Sync, 7 Organ, 8 E.Piano, 9 Brass, 10 Reed, 11 Pluck, 12 Bowed. OSC 2 takes
the first nine. The two types are read into OSC1 Type and OSC2 Type as they are, with no swapping, and each block's
settings into the parameters of the type it holds (z1Params §23); saving writes them back the same way. Where the
engine has no model for a type yet (Resonance, Organ, E.Piano, Bowed) that slot plays as a Standard saw. Brass, Reed
and Pluck sound alone, so OSC 2 is silent beside them.

Until 2026-12-17 the Prophecy's OSC Set chose the pair, and a pair it held only the other way round was read with the
two blocks swapped. That left everything outside the blocks (the Sub OSC's pitch source among them) following the
wrong oscillator.

## §11 The field table
`z1ProgramMap.inc` is generated. Each row gives a parameter, its byte, its bit field (lowest bit and width), whether
it is signed, and the slot and model it belongs to (slot 0 for program-wide fields). A model's field is read and
written only while its slot holds that model; the Mod rows only for the type they were written against. The value
is either `raw x scale + offset` in the parameter's plain units, or the raw value minus `low` indexed into a value
map: a list of the parameter's own entries, -1 where the Z1 has a value Z1Alike lacks (such entries read as the
first). A raw value outside the map, which a few stored programs hold, is clamped into it; since an unchanged field
is never written (§4), it still comes back as it was.
The Reed's and Brass's Pressure EG are 1-5 on the Z1, EG1-4 and the Amp EG, read as the mod sources of those numbers
(the Amp EG is the engine's source 6); until 2026-12-19 the Amp EG read as Off.

Where one Z1 control is two here, two rows read the same byte: the effects' Balance gives the output and the thru
levels (scale 1 and -1, offset 99).

## §12 The sub oscillator's pitch
The Z1's sub oscillator has a pitch block of its own (bytes 258-270: octave, semitone, fine tune, frequency offset,
Center Key and its two slopes, Mod1 with its controller, Mod2), read into its own parameters (z1Params §25). The
Prophecy's relative semitone and fine tune, an interval from OSC 1, are set to zero. Until 2026-12-17 the sub followed
OSC 1 at that interval, OSC 1's pitch modulation included, which is wrong for the classic sync sweep: there the sub is
the master and holds its pitch while OSC 1 sweeps.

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
factory programs are mono. Checked on the Z1 (2026-12-19) on a plain saw with a falling Amp EG, Key Priority Last, 48
held and 60 played over it then let go: Mono-Multi restarts the EG on 60 and again on the return to 48, Mono-Single
glides on without restarting, Poly plays both; ours within 1 dB of every 50 ms frame and on the same key. Unison (byte 21: type in bits 0-1, on in bit 2, Fixed/Dynamic in bit 3; Detune in byte 22)
is not built.

## §16 The cutoff's two routes
Each Z1 filter's cutoff has an EG route and two source routes (Mod1 and Mod2); the engine's filter has an EG, an LFO
and one source. Mod1 reads into the source slot through the field table. When either route's source is an LFO
(Z1 sources 6-9) it goes into the LFO slot instead and the other route into the source slot, so both play; Mod2 is
preferred for the LFO slot. When neither is an LFO, Mod2 is lost - in the factory bank it is then mostly the joystick
X, at rest in a capture.
Since the filters took a second source of their own (z1Voices notes §49) both routes play whatever their sources; this
slotting is how they were read before.

## §17 One Center Key for both slopes
An oscillator's pitch slope bends the keyboard's pitch law either side of a key (z1Voices notes §38). The engine has two
keys for it, Low Key and High Key, where the Z1 stores a single Center Key, byte 5 of the oscillator's block (52 bytes from
byte 154 for OSC 1, 206 for OSC 2). Reading a program sets both of an oscillator's keys to that one value, so the lower and the higher slope
meet at the Center Key and the pitch has no flat stretch between them. The two oscillators each take their own block's key.

## §18 EXB-MOSS programs in a .PCG (2026-12-18)
The EXB-MOSS board in a Triton or a Karma is the Z1's synthesis on a card, and Korg publishes its conversions of the
Z1's preload, the ZSC01 card and more as Triton `.PCG` files. A `.PCG` starts `KORG`, then chunks of a four-letter id
and a big-endian length. An `MBK1` chunk is a bank: its count, its record size and its bank number, then the records;
the reader takes every `MBK1` of 604-byte records, which are MOSS programs.

A MOSS program is the Triton's own program settings followed by a Z1 voice. The name is its first 16 bytes, and the
Z1 program's bytes 25-408 (EG1 to the effect send) are its bytes 220-603, unchanged. Laid against the Z1's own copies
of the programs Korg converted, 146 pairs agree there apart from what Korg's programmer retuned by hand. The rest is
re-packed:
- Voice assign (Z1 byte 18) is in the MOSS program's byte 204: Hold in bit 7, the mode in bits 2-3, the key priority in
  bits 4-5 (2, 0 and 1 for the Z1's 0, 1 and 2). The retrigger controller, threshold, unison and detune are bytes
  216-219; unison off is kept as bit 2 alone, so with bits 0-1 clear only the Fixed/Dynamic bit is taken.
- Random pitch is byte 209; the scale is the instrument's own on a Triton, so a program reads as equal temperament.
- Filter routing is byte 506's bits 0-1.
- The modulation sources are the Triton's list: Pitch Bend and After Touch swap places, its joystick Y and X are the
  Z1's pad Y and X, its SW1 and SW2 (38, 39) are the Z1's 34 and 35, and the Triton's knobs and ribbon (29-36), which the
  Z1 programs never used, read as Off. Every byte holding a source is renumbered: the program's own, and those of the
  type each oscillator holds.

The rest - effects, arpeggio and the controllers' assignments - comes from Init, so a program plays dry.


## §19 The effects' settings (2026-12-18)
Effect 1, Effect 2 and the Master Effect each keep their settings in one block of the program (23, 23 and 18 bytes
from 411, 434 and 457), whose bytes mean what the slot's type (the select byte before the block) says. Like the
oscillator models' blocks (§10), each type's settings are parameters of their own, read only for the type the slot
plays; a save writes the select bytes first, so the block written is the type's.

## §20 The arpeggiator's settings (2026-12-20)
A program carries the arpeggiator's settings in bytes 483-488: the pattern (0-19); a byte of switches - Latch (bit 0),
Key Sync (1), Octaves less one (2-3), Keyboard (4) and Auto Run (5), which switches the arpeggiator on with the
program; the Velocity and Gate knobs (signed, -127..127, 0 the knob at 12 o'clock); the Resolution (0-5: 16T, 16, 8T,
8, 4T, 4); and the Speed (30-285, read as byte + 30), which the plug-in leaves to the host's tempo. With Prog Arp on
(the ARP page), loading a program sets the arpeggiator from them, Auto Run included, as the Z1 does with its Program
Auto Arpeggio setting on; saving writes the arpeggiator's settings back, Speed kept as it came.
