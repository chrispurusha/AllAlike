# prophPlugin.c notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §2

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §4

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §7

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §13

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §14

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §16

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

The GLOBAL page's Headroom dial (2026-12-13, owner, in every Alike; a -6 / 0 dB switch from 2026-12-02) sets that level
in eight steps: 0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level (SynthLib
synthlibHeadroom.h). It holds the step, so a project saved with the old switch reads it as 0 or -3 dB (owner: not
worth keeping). An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass
a host's full scale.

## §17

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §18 Tails (2026-12-03)
Global, Off by default, which is the instrument's behaviour (§15: a new sound starts with empty effects and the old
notes stop). With Tails On, a change of sound - a program change, a preset, a file - does not cut the old sound.
Every block keeps the sound, effects settings and gain it rendered with. A change of sound copies the whole voice engine and its effects
into the tail with them, lets every note go into its release (prophVoices notes §22), and then clears the live voices as before.
The tail renders beside the new sound at the engine rate, mixed in after the effects, until it has stayed below -100 dB for
3 s, and is then dropped. A program change is on the audio thread and takes the tail there and then; a load from the
main thread asks the audio thread to take it and waits up to 100 ms before changing any value, so the tail never
holds half the new sound. No swap fade with Tails On: nothing is cut, and the new sound starts from empty voices.
A second change while a tail still plays replaces it.

## §19 The MPC build (2026-12-08)

AllAlike's `./do-mpc ProphAlike` builds the plug-in for the Akai MPC and Force with no editor (`SYNTHLIB_NO_EDITOR`): no preferences, panel or instrument link. Programs (2026-12-08): on the MPC the presets file is the user's `AllAlike Presets/<Plug-in>.syx` at the top of the drive (AllAlike's `Docs/mpc.md`; `./mpc-install <address> bank <Plug-in> [file]` puts one there), else `Content/Presets.syx` in the plug-in's own folder, which no build fills: every program is Init. Found from the library's path (SynthLib's synthlibPluginFiles). The Program parameter's text is the stored sound's name, which is what the MPC's preset list shows.

## §20 The panel's taps (2026-12-12)

As Sn2Alike's: the voices before the effects, and the output, with every note through `note_heard()`.

## §21 Asleep while nothing sounds (2026-12-14)

As Sn2Alike's sn2Plugin notes §22: no voice sounding, no tail, and the output below TAIL_FLOOR for SLEEP_SECONDS (3 s),
and `render_host()` writes silence and runs nothing else - before this an idle ProphAlike cost half what a held note
did. A plug-in that has played nothing starts asleep; the first note wakes it in the same block. Asleep, it still writes its silence to the panel's taps, or the oscilloscope would hold the last trace it was given.
