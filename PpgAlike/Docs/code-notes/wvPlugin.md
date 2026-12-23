# wvPlugin

## 1. Parameters
The first ones are the engine's settings by the same numbers. New ones go at the end. Presets are our own.

## 2. The ROM
One for the process: every instance picks up a new choice at its next block. An old one is never freed, since an audio thread may be reading it. The path is kept in the
preferences, not in a project. `PPGALIKE_ROM` overrides it, for tests.

## 3. Units
Times come from the ROM's tables, so without one the dials show their numbers.

## 4. A change of preset (2026-12-22)
A preset is fifty values, and written under sounding voices each made them jump: waves, filter, loudness and pitch, the wavetable at once. So there are two engines. With Tails on, the default, the one playing keeps the old
preset's values, lets its held notes go and plays them out; the other takes over, silent, and gets the new values. The old notes are then sample for sample what they would have been with no change. A key still down does not start again.
A program change comes on the audio thread and takes the tail with the first value that differs, so an empty slot stops nothing. A load from the panel asks the audio thread for it and waits, up to 100 ms, before any value moves
(`slpb_set_around()`). A tail ends when its last release has, or after 3 s under -100 dB (some presets release for two minutes); one that another change replaces, or that ends with Idle Bleed on, plays its next 5 ms fading.
Tails off: SynthLib's swap fade, 5 ms down, the change in silence, up again 20 ms later, and the notes carry on in the new sound. Tails is not part of a preset.

## Banks
Load lists every bank by letter, as the other AllAlikes do (`synthlibPresetBar`), with its name beside each preset; Prev and Next go through them all. The Bank parameter, which has no control on the panel, is the bank loaded from last:
a host's program changes choose within it, and a host may set it.
Starter is ours, then come the files of the `Banks` folder in the plug-in's settings folder, by name, read once a process (`wvBanks.c`). A file is what a list stores (`slot`, `name`, then a line a parameter), so a User Presets.txt
serves as one. User is last, so that while it is empty, and so not listed, the letters have no gap. A number and a space in front of its name only sort it. Presets stored over a bank go in a file of their own beside `User Presets.txt`, never into the bank's.
The Bank parameter has 32 places whatever is there, so a project's choice of a bank before the added one does not move; one that is missing falls back to Starter.

## 5. The front panel's keys (2026-12-22)

The drawn panel's keys are pressed on the editor's thread: a `tSynthLibKeyRing` takes them, and the audio thread plays them at the
start of its next block, on the plug-in's own voices.
