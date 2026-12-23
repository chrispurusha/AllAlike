# p2Patch.c / p2Patch.h - notes

## 1. The sound dump
`F0 3E 16 <dev> 10 <bank> <prog> <128 sound bytes> <checksum> F7`, 137 bytes. The sound bytes are the instrument's
parameters in its own order (`gP2SoundBytes` maps each onto a plug-in parameter). Bytes 113-126 are the name.

## 2. The presets
P001-P500 live in one file, `~/Library/Application Support/Pulse2Alike/presets.syx` beside the prefs (design §7), held by SynthLib's
presetBanks as one bank of 500. The file is a valid multi-message `.syx`, each sound addressed to its slot. A slot it has no sound for
is INIT, and with no file one of 500 INITs is made. Single sounds come and go as their own `.syx` files (File menu);
`p2_patch_sounds_folder()` is only where the file browser starts.

## 3. Program numbers
100 sounds to a bank: bank select mod 5, programs above 99 clamped (findings, "program change").

## 4. Writing a dump
p2_patch_to_syx is the inverse of p2_patch_from_syx. The bytes the plug-in models come from the parameters, and
the rest from the dump the sound was loaded from, so a save does not lose what the plug-in does not model. With
no such dump (after Init) the others are zero and the dump is addressed to the edit buffer (7F 00). Checked
against the library: 406 of 407 files write back byte for byte. P500 holds 119 in its first sound byte, out of
that parameter's range, and is written clamped.

## 5. The cache is a seqlock per slot
presetBanks notes §2: the audio thread takes a copy of one sound, with no lock and no file access.

## 6. The presets file, written through
A slot's dump is addressed to it: bytes 5-6 are (n - 1) as two 7-bit bytes, as the instrument numbers a slot in
its own dumps (P206 is `01 4D`, P500 is `03 73`), checksum recomputed. INIT is every parameter at its default, named INIT, device byte 00.

A dump carries no voice count, so `voices.txt` beside `presets.syx` holds one for each preset (presetBanks notes §9). A store writes the
instance's Voices with the dump; an import or a backup puts every preset back to 1. Loading a preset - on the panel or by program change - sets
Voices from it, so a preset never stored with more plays one voice. A host project restores its own Voices, as it does the rest of
the sound.

## 7. Import and export
Each sound of a `.syx` goes to the slot it is addressed to, the first to claim it, or, when it is addressed to the edit buffer
(`7F 00`), to the slot after the last one placed. In a folder, `NNN Name.syx` goes to slot NNN - the format of the instrument's backup in `iCloud Drive/Patches/Pulse2` and of an export.
Slots with no sound become INIT. Exporting writes the 500 as one file, or as 500 `NNN Name.syx` files.

## 8. P500, the random sound generator (2026-11-06)
On the instrument P500 is not a stored sound: recalling it makes a new random one, named RANDOM (six recalls
read back, `192k/p500_random/`: every sound byte below 112 different each time; a program change to the program
already showing does nothing, as §20 of p2Plugin has it). p2_random_sound makes it the same way:
- each of bytes 0-111 drawn uniformly in its own range, a 7-bit draw repeated until it fits;
- byte 112 = 1, the name RANDOM, the rest 0;
- one more draw, r: Volume, Amp Velocity, Filter Keytrack and Filter Velocity into 64-127, Drive 64-127, osc 1
  Level 32-127, Drive Curve FX made NONE; r bit 0: the noise's level ORed onto osc 2's, the noise 0, Arp Swing 64;
  bit 1: Glide Rate 0, Arp Swing 64; bit 2: osc 1 Semitone 64, or 76 if bit 7; bit 3: osc 2 Semitone 64; bit 4:
  osc 3 Semitone 64; with the arpeggiator on, Amp Attack under 64;
- the generator is seed x 1103515245 + 12345, the top half signed. Each instance has its own seed, the same each
  run, so an offline render repeats; the instrument's own seed is not known, so the sounds are its kind, not its
  sequence.
Both recalls (a program change on the audio thread, the Presets menu on the main thread) go through it; the dump
it made is the sound's base for a save and for the edited mark (P500* only once edited). The slot's stored INIT
is never played.
