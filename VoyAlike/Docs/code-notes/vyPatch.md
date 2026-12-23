# vyPatch.c / vyPatch.h - notes

## 1. The sound dump
`F0 7D 56 59 01 <slot: 2 bytes> <category> <name: 25> <count: 2 bytes> <count x 3 bytes> <checksum> F7`. The Pulse 2's 128
bytes, used until 2026-12-17, had no place for over 40 of the Voyager's settings, so a stored sound lost them. Now each parameter that belongs to a sound is
written by its id, its 0-1 value as 21 bits in three 7-bit bytes, and the rest are marked absent. New
parameters go at the end of the enum, so an older file reads as the sound it was. Open Patch also reads the Voyager's own single
presets and Panel Dumps, and the old format.

## 2. The presets
P001-P128 live in one file, `~/Library/Application Support/VoyAlike/sounds.syx` beside the prefs (design §7):
128 sound dumps back to back, slot n at byte (n - 1) x VY_DUMP_LENGTH, so the file is itself a valid multi-message `.syx`.
It is read once per process into a cache that a program change reads, so a program change does no file access.
Every slot always holds a sound: one the file does not have (no file, a short one, or bytes that are not a sound
dump) is INIT, as an empty slot on the instrument is. Reading never writes the file; the first store creates it.
Single sounds still come and go as their own `.syx` files (File menu); `vy_patch_sounds_folder()` is only where the
file browser starts.

## 3. Program numbers
100 sounds to a bank: bank select mod 5, programs above 99 clamped (findings, "program change").

## 4. Writing a dump
(The Pulse 2 format, kept for reading old files.)
vy_patch_to_syx is the inverse of vy_patch_from_syx. The bytes the plug-in models come from the parameters, and
the rest from the dump the sound was loaded from, so a save does not lose what the plug-in does not model. With
no such dump (after Init) the others are zero and the dump is addressed to the edit buffer (7F 00). Checked
against the library: 406 of 407 files write back byte for byte. P500 holds 119 in its first sound byte, out of
that parameter's range, and is written clamped.

## 5. The cache is a seqlock per slot
The main thread writes a slot (a save into the library, Reload Patch Library), and the audio thread reads it on
a program change. Each slot has a generation, odd while it is being written. The reader copies the dump and keeps
the copy only if the generation was even and unchanged: no lock, and no torn sound.

## 6. The presets file, written through
A slot's dump is addressed to it: bytes 5-6 are (n - 1) as two 7-bit bytes, as the instrument numbers a slot in
its own dumps (P206 is `01 4D`, P500 is `03 73`), checksum recomputed. A store puts the dump in the cache and then
rewrites that slot's 137 bytes in place in the file (`pwrite`); if the file is missing or not 68,500 bytes, the
whole cache is written instead, through a temporary file renamed over it, so a failed write never leaves half a
file. Every store and every read notes the file's modification time; `vy_presets_refresh()` re-reads the file when
that time has moved, which is how one instance sees another process's store. Within a process the cache is shared,
so every instance sees a store at once. INIT is every parameter at its default, named INIT, device byte 00. With
no presets file, the first read makes one of the 500 INITs.

A dump carries no voice count, so `voices.txt` beside `sounds.syx` holds one: a line `NNN V` for each of the 500,
and a preset with no line (a hand-edited file) is 1. With no file, one is made with every preset at 1. A store writes the
instance's Voices with the dump; an import or a backup puts every preset back to 1. Loading a preset - on the panel
or by program change - sets Voices from it, so a preset never stored with more plays one voice. A host project
restores its own Voices, as it does the rest of the sound. The counts are cached beside the dumps (atomic bytes, so
the audio thread's program change reads them) and re-read when the file's modification time moves.

## 7. Import and export
A `.syx` file of any length is read dump by dump: each goes to the slot it is addressed to, or, when it is
addressed to the edit buffer (`7F 00`), to the slot after the last one placed. Bytes that are not a sound dump are
skipped one at a time until one starts. A folder is read as `NNN Name.syx` files, NNN the slot - the format of the
instrument's backup in `iCloud Drive/Patches/Pulse2` and of an export. Either way the slots with no sound become
INIT, and nothing is stored until the panel's confirm. Exporting writes the 500 as one file, or as 500 `NNN Name.syx`
files with the name's trailing spaces dropped and `/` and `:` made `-`. Checked: the 407-sound library imported,
exported as a file and as a folder and re-imported, identical each way (2026-10-23).

## 8. (Removed 2026-12-16)
The Pulse 2's P500 random sound generator. The Voyager has none, so VoyAlike has none either (owner).

## 9. A 14-bit dial from a byte
The inherited sound format holds one byte per control. For a dial whose range is wider than 127 (the 14-bit Cutoff,
Resonance and Wave), the byte covers the whole range in 127 steps, so a sound keeps its settings in proportion. The
Voyager's own panel dump, with its full 14 bits, replaces this when VoyAlike reads it.

## 10. The Voyager's presets and Stored slots (2026-12-16)
Presets 1-128 are the Voyager's own, read once from the sounds folder (vyVoyager notes §2) and kept at full
resolution beside the dump cache. A slot the user Stores in the plug-in is a Pulse-format dump in sounds.syx, and
plays instead of the Voyager's; a slot still INIT there is not a stored one. A slot is INIT when its name and every value it carries are
INIT's, compared as decoded sounds: comparing the bytes (until 2026-12-21) took every INIT written before a parameter
was added for a stored sound, since the dump's parameter count and length moved, and all 128 INITs then played in
place of the Voyager's presets. Program changes and the panel read the
full-resolution values; the comparisons that mark a sound edited use dumps made from them. Import, Export and the
hardware backup are still the Pulse 2's and are to be redone for the Voyager.

The sounds folder (2026-12-22) is iCloud Drive's `Patches/Voyager` where that exists, otherwise `Voyager` in the plug-in's
own folder beside prefs.txt, so it works for a user without the first.

## 11. Added banks

Beside the Voyager's own 128 presets, every All Presets Dump (`F0 04 01 00 01`, 18734 bytes) in the sounds folder's
`Banks` folder is read once, in name order, as banks 2-16. Each is kept whole and its presets decoded on demand, on any
thread, by the same field table as the Voyager's own bank. They are read only: Store Preset to an added preset is
disabled, Store Preset to... offers 1-128 only, and the presets file still holds 128 slots. Preset numbers run on past
128 (129 is bank 2's first), shown as `2:001`; Bank Select n with program p plays bank n + 1's p + 1, and a Bank
Select past the last bank plays the Voyager's own. The Load Preset browser shows banks of 128 once any is added.

## 12. The file was presets.syx
The file of the old format is left where it was, unread: its sounds lacked the settings in §1. The new one is `sounds.syx`.
Since the dump holds every setting in full, §9 applies only to files in the old format.
