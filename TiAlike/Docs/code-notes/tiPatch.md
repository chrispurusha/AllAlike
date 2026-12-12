# tiPatch.c - Singles and the presets

## 1. A Single
A TI Single dump is one SysEx message of 524 bytes: `F0 00 20 33 01`, the device id, `10` (single dump), the bank
and program it is addressed to, 256 bytes and their checksum, 256 more and their checksum, `F7`. The first block is
page A (0-127, where parameter n is controller n) then page B (128-255); the name is page B 112-121. The second
block (pages C and D) is kept whole and not yet read.

Checksums: the first is the sum of every byte from the device id up to it, the second every byte from the device id
up to it (the first checksum included), each taken & 0x7F. Both were checked against every Single in 51 files.

An older Virus Single (267 bytes: one block and its checksum) is read as a TI Single whose second block is zeros.

## 2. Reading files
A `.syx` is scanned for F0..F7 messages. A `.mid` (a sound set) is walked track by track; a SysEx event (`F0`) may
be continued by `F7` events, which are joined to it. Any message that is not a Single is skipped, so a file of mixed
dumps yields the Singles in it, in file order.

## 3. What a Single drives
Only what is built plays from a Single (todo.md): Filter 1 and 2 Cutoff and Resonance (page A 40-43), Filter
Balance (48), the two filter modes (51, 52), the routing (53, low two bits), Filter Link (page B 32) and the
amplifier envelope's Attack, Decay, Sustain, Sustain Time and Release (59-63). Every other
parameter keeps its value when a Single loads. A value past a list's end (some older patches hold 64 in a mode byte)
shows as the list's last entry.

## 3a. Older Singles
A Single older than the current format (page A byte 0 below 12) is brought up to it as it arrives, the way the
instrument does when it loads one (tiUpgrade notes): ti_patch_upgrade() on every Single the plug-in loads, from a
file, a preset or a program change, and on the one a saved project holds. So the panel, the voices and anything
written back all see the current format, and saving such a Single writes it as format 12, as the instrument would.
Until 2026-12-06 the Single stayed in its own format and the voices and the panel read three settings where it had
them (Arp Mode in page B 1, Unison in page A 97-102, Ring in page A 38). Those reads went with the upgrade: only
tiUpgrade.c knows an older format now.

## 4. Writing one back
Over the Single it came from, so every byte the panel does not show survives a save. A carried parameter's byte is
rewritten only if the parameter changed, and the name only if it was edited - otherwise an out-of-range mode, or a
name with a character the panel cannot show, would be altered just by saving. Checked by reading and rewriting all
4679 Singles in 51 files: every one came back byte for byte bar its address.

A saved Single is addressed to the edit buffer (device 10 omni, bank 0, program 40), so sending the file to an
instrument plays it without storing it anywhere. With nothing to keep bytes from (after Init) the rest is zeros.

## 5. The presets
A001-W128: 23 banks of 128 (`TI_FACTORY_BANKS`, 2944 Singles), and any banks added after them (§6a), one `.syx` in `~/Library/Application Support/TiAlike/Presets.syx`,
each addressed to its own bank and program, as the instrument's banks are. Missing or short, the rest are Init.
Read again whenever the file's modification time changes, so a store from another instance shows; a store re-reads
first so it never drops another instance's.

## 5a. The presets on the MPC
The machine has no home folder of ours, so the MPC build finds its presets from where its library was loaded
(SynthLib's synthlibPluginFiles; the library is `<drive>/VST2 Plugins/<folder>/VST/`): first the user's own bank,
`AllAlike Presets/TiAlike.syx` (any case) at the top of the drive, then `Content/Presets.syx` in its own folder
(which no build fills any more, plugin notes §18); with neither the presets are Init. The first load makes
`AllAlike Presets` and a `Read Me.txt` in it; the user's folder is outside the plug-in's because an update replaces
that whole. AllAlike's `Docs/mpc.md` is the user's side of it (2026-12-08).

## 6. Importing
From a file, its Singles from A001 in file order; from a folder, every `.syx` and `.mid` in name order, one after the
other - so a folder of four bank files (A, B, C, D) lands as banks A-D. Import fills A-W and drops any banks added after them;
past W128 the rest are ignored, short of it the rest are Init.

## 6a. Banks past W (2026-12-11)
The presets are A-W and then as many more banks as have been added, up to 128 - one for each Bank Select value, so a
program change can reach any of them. After W come X, Y and Z, then AA, AB ... AZ, BA; a preset is labelled `AB017`.
The store is SynthLib's presetBanks (its notes), shared with Sn2Alike, Nl3Alike and ProphAlike; this file keeps the
format, the label and Import. A read from the instrument replaces the banks it read and keeps the rest, added ones
included.

## 7. The pages, and a new sound
`ti_patch_sound` hands the voices the four pages. A new sound starts from the instrument's own starting bytes rather than zeros.
