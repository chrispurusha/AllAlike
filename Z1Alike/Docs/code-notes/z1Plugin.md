# z1Plugin.c notes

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

A load hands the host the parameters the new sound carries as edits, so the host's undo and automation see the
change of sound. Only those whose value changes: Z1Alike has 1652 parameters, most of them in the blocks of the models
a sound does not use, and a host takes each edit on its own - with all of them, Next in Ableton took visibly long
(2026-12-18).

## §7

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §13

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §14 Link
With Link on, the instrument follows the sound: about 30 times a second, window or not (`synthlibIdle`, 2026-12-24), the current sound is built as a Single, and when it
differs from the last one sent, sends it whole to the Z1's edit buffer (z1Hardware notes §2), at most every 0.5 s, so a
dial being turned reaches the Z1 two times a second and its final position always does. A whole program is 666 bytes, a
fifth of a second of MIDI, so sending each change as its own parameter message would gain little. Bend, wheel, pedal
and notes reach the Z1 from the host with the notes, not from Link. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

A change of sound clears the effects and the old notes at the top of the block, before its own notes are played
(2026-12-22): done while rendering, it silenced a note arriving in the same block as the program change.

A state the host restores is a new sound too, and clears them the same way (2026-12-25). It did not, so a sound whose chorus stands still
(speed 0) kept the place where the last sound's sweep had left it: in Sn2Alike up to 12 dB from its own sound.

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
Global, On by default; Off is the instrument's behaviour (§15: a new sound starts with empty effects and the old
notes stop). With Tails On, a change of sound - a program change, a preset, a file - does not cut the old sound.
Every block keeps the sound, effects settings and gain it rendered with. A change of sound copies the whole voice engine and its effects
into the tail with them, lets every note go into its release (z1Voices notes §22), and then clears the live voices as before.
The tail renders beside the new sound at the engine rate, mixed in after the effects, until it has stayed below -100 dB for
3 s, and is then dropped. A program change is on the audio thread and takes the tail there and then; a load from the
main thread asks the audio thread to take it and waits up to 100 ms before changing any value, so the tail never
holds half the new sound. No swap fade with Tails On: nothing is cut, and the new sound starts from empty voices.
A second change while a tail still plays replaces it; the replaced one's next 5 ms are rendered there and then, fading,
and mixed in under the new sound (`tail_drop()`, 2026-12-22: it was cut, a tick). Only notes still held are let go.

The tail keeps the old sound's effects (2026-12-15, owner: "the effects should be part of the tail"). The effect stage
(z1Fx: wah, chorus/flanger and delay or reverb, EQ, pan) is moved into the tail with its lines and filters as they
are, and the new sound starts from an empty one. The tail runs it with the old sound's settings, and the parts that
move - wah sweep, chorus LFO, pan modulation - are read from the tail's own voices, so they keep moving as before.
Checked: a held note on program 0, released, then a change to program 40 renders within 0.1 dB of no change at all
over the next 3 s; before, the tail played dry and came out 6-8 dB off.

The instance holds two voice sets and swaps them (2026-12-16): at a change of sound the live set becomes the tail as
it is, and the other set, its voices switched off, becomes live with the held keys and smoothing carried over (voices
notes §47); the DC blocker is the effects' (effect notes §22). A copy of the live set, made on the audio thread inside one block, was large enough to miss a
small block's deadline and drop the output to zero for it - a pop on Next or a program change.

## §19 The MPC build (2026-12-08)

AllAlike's `./do-mpc Z1Alike` builds the plug-in for the Akai MPC and Force with no editor (`SYNTHLIB_NO_EDITOR`): no preferences, panel or instrument link. Programs (2026-12-08): on the MPC the presets file is the user's `AllAlike Presets/<Plug-in>.syx` at the top of the drive (AllAlike's `Docs/mpc.md`; `./mpc-install <address> bank <Plug-in> [file]` puts one there), else `Content/Presets.syx` in the plug-in's own folder, which no build fills: every program is Init. Found from the library's path (SynthLib's synthlibPluginFiles). The Program parameter's text is the stored sound's name, which is what the MPC's preset list shows.

## §20 The panel's taps (2026-12-12)

As Sn2Alike's: the voices before the effects, and the output, with every note through `note_heard()`.

## §21 Asleep while nothing sounds (2026-12-14)

As Sn2Alike's sn2Plugin notes §22: no voice sounding, no tail, and the output below TAIL_FLOOR for SLEEP_SECONDS (3 s),
and `render_host()` writes silence and runs nothing else - before this an idle Z1Alike cost half what a held note
did. A plug-in that has played nothing starts asleep; the first note wakes it in the same block. Asleep, it still writes its silence to the panel's taps, or the oscilloscope would hold the last trace it was given.
Asleep, the voices' LFOs still run (`z1_voices_idle()`), as the Z1's do between choosing a program and playing it
(z1Voices notes §58): a few hundred additions a block.

## §22 No chord headroom (2026-12-17)
From 2026-12-16 the mix was scaled by the voice limit to the power -1/4, as Pulse2Alike does, to leave a chord some
headroom. The Z1 does no such thing: in takes of one, three and six notes, two unison voices each, every note's
fundamental stayed within 1 dB of the lone note's. Its voices sum at full level, so the plug-in's do too.

## §23 The arpeggiator (2026-12-16)
`arp_block()` runs at the start of each block, before anything renders: the block's notes go through the
arpeggiator (z1Arp notes) and the block's events become its notes plus the ones it did not take, in time order.
It takes a key down inside the selected pattern's scan zone while it is on, and the release of a key it took; any
other note passes straight to the voices. Its clock is in MIDI clocks: the host's song position x 24 while the host
plays (a jump - a loop, a locate - moves everything it holds by the same amount), otherwise free-running at the last
tempo. That needs the host's transport, which a descriptor has to ask for (`wantsTransport`): without it an Audio Unit
is given no tempo at all, so the synced delay ran at 120 there too.

The 20 pattern records are the instance's, saved after the rest of the state (`STATE_WITH_ARP`); a state from before
2026-12-20, which held the Prophecy's ten 128-byte records, gets the Z1's factory patterns. The pattern's settings,
the selected step and its ten Tones are parameters that are not saved (`kArpEdits`, a Tone a bit of its byte): an
edit writes the byte, and choosing another pattern or step reads them back and tells the host. Switching the
arpeggiator off ends its notes; the keys still held do not then sound until played again.

Since 2026-12-20 it plays in Poly as well as Mono - the Z1's arpeggiator is polyphonic - and the mono-only rule is gone.
Keyboard passes the keys it takes to the voices too (`arpPassed` remembers which, so their release follows). With Prog
Arp on, a program brings its arpeggiator settings, and a saved program carries them (z1Patch notes §20).

## §25 Effects Bypass (2026-12-17)

The GLOBAL page's Effects switch sets every program effect's balance to 0 (Distortion, Wah, Chorus/Flanger, Delay,
Reverb); the program's EQ, pan and output level stay, as they are not effects with a balance. It works on a kept tail
too. It reached only the older effects section before, which no longer plays (fx notes §4), so it did nothing, and the
GLOBAL page's Delay and Reverb switches, which also reached only that section, are off the page.
Since 2026-12-18 the program's effects are the Z1's own (z1Effect notes): the switch turns Effect 1, Effect 2 and
the Master Effect off and leaves the pan and the 2-band EQ (z1Effect notes §18).

## §24a The effects' modulation (2026-12-16)
Every Effect Balance (Distortion, Wah, Chorus, Delay, Reverb) has a source and an intensity, and so has the Chorus
Depth. Measured at three sources, intensities and settings: `balance' = b + f(i) x 100 x
s`, held to 0..100, where f(i) is the intensity's fraction (i x 32767 / 99 over 32768, 50 exactly a half) and s the
source, 0..1 (a controller's value / 127). The depth is the same as a fraction of 1. The balances are worked out once
a block from the latest voice's sources.
The Prophecy's effects this described no longer play (2026-12-18); the Z1's effects' modulation is z1Effect notes §3.

## §28 The front panel's keys (2026-12-22)

The drawn panel's keys are pressed on the editor's thread: a `tSynthLibKeyRing` takes them, and the audio thread plays them at the
start of its next block, on the plug-in's own voices.

## §29 Settings turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders; an Audio Unit's window does. Most
only store a value the next block reads. The Voice Limit, Arithmetic and Anti-alias rearrange the voices themselves, and
doing that under a block being rendered could crash it. `z1_set_param()` leaves a mark in `edits`, and `take_edits()` does
the work at the start of the next block.

## §30 What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `z1_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.

## §31 The effect

Z1Alike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.

## §32 Projects saved before a list changed
The host's part of a project holds each choice as a fraction of its list. Scale Type had sixteen places up to 1.1.1 and has
eleven now. The plug-in's own bytes end in a 1 since then; without it, Scale Type is put back on the scale it was saved on.

## §33 The output's ceiling (2026-12-29)
Twice full scale at 0 dB Headroom, so full scale at the default -6 dB. It was 0.97675, ProphAlike's, and cut the peaks of loud
chords the Z1 plays clean: Frozen Planet (B116, its EQ's bass at +25) with keys 36 and 72 held has a crest factor of 12.6 dB on
the Z1 and had 8.3 here, a click at each peak. The Z1's own limit is not known: six keys at velocity 127 reach the
converter's full scale, 5.8 dB above the old ceiling, before the Z1 gives in.

## §34 The sound is built when a value moves (2026-12-29)
`build_sound()` reads every parameter and works out each model's settings: 17 us, and it ran for every block, 0.6 % of a core at
128 frames whether or not anything played. `kept_sound()` builds it again only when a value has moved since the last block; the sound is
the same to the last bit. It depends on `values` alone: anything else it should follow must go into the comparison.
