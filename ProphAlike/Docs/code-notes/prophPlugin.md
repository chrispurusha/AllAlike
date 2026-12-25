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

A load hands the host the parameters the new sound carries as edits, so the host's undo and automation see the
change of sound. Only those whose value changes: ProphAlike has close to 600 program parameters, most of them in the
blocks of the oscillator models a sound does not use, and a host takes each edit on its own - sending all of them
made Next visibly slow (2026-12-21, as Z1Alike, Nl3Alike, Sn2Alike and TiAlike since 2026-12-18).

## §7

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §13

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §14

The link to the instrument: the changed sound goes whole, at most every 0.5 s. Run about 30 times a second on the main thread from `synthlibIdle`, window or not (2026-12-24), so a project's sound reaches the instrument as it opens; from the panel's sync until then. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land. Only the instance that listened to the instrument stops the listening, for it is shared by all.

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
into the tail with them, lets every note go into its release (prophVoices notes §22), and then clears the live voices as before.
The tail renders beside the new sound at the engine rate, mixed in after the effects, until it has stayed below -100 dB for
3 s, and is then dropped. A program change is on the audio thread and takes the tail there and then; a load from the
main thread asks the audio thread to take it and waits up to 100 ms before changing any value, so the tail never
holds half the new sound. No swap fade with Tails On: nothing is cut, and the new sound starts from empty voices.
A second change while a tail still plays replaces it; the replaced one's next 5 ms are rendered there and then, fading,
and mixed in under the new sound (`tail_drop()`, 2026-12-22: it was cut, a tick). The tail also keeps the chord headroom
(§22) it was heard with, without which a polyphonic sound jumped up as it was handed over, and lets go only the notes
still held.

The instance holds two voice sets and swaps them (2026-12-16): at a change of sound the live set becomes the tail as
it is, and the other set, its voices switched off, becomes live with the held keys, smoothing and DC blocker carried
over (prophVoices notes §46). Until then the tail was a copy of the live set, 19 MB of voices with their Comb and
Pluck lines, made on the audio thread inside one block: about a millisecond warm and more on the first change, enough
to miss a small block's deadline and drop the output to zero for it - a pop on Next or a program change.

The tail keeps the old sound's effects (2026-12-15, owner: "the effects should be part of the tail"). The effect stage
(prophFx: wah, chorus/flanger and delay or reverb, EQ, pan) is moved into the tail with its lines and filters as they
are, and the new sound starts from an empty one. The tail runs it with the old sound's settings, and the parts that
move - wah sweep, chorus LFO, pan modulation - are read from the tail's own voices, so they keep moving as before.
Checked: a held note on program 0, released, then a change to program 40 renders within 0.1 dB of no change at all
over the next 3 s; before, the tail played dry and came out 6-8 dB off.

## §19 The MPC build (2026-12-08)

AllAlike's `./do-mpc ProphAlike` builds the plug-in for the Akai MPC and Force with no editor (`SYNTHLIB_NO_EDITOR`): no preferences, panel or instrument link. Programs (2026-12-08): on the MPC the presets file is the user's `AllAlike Presets/<Plug-in>.syx` at the top of the drive (AllAlike's `Docs/mpc.md`; `./mpc-install <address> bank <Plug-in> [file]` puts one there), else `Content/Presets.syx` in the plug-in's own folder, which no build fills: every program is Init. Found from the library's path (SynthLib's synthlibPluginFiles). The Program parameter's text is the stored sound's name, which is what the MPC's preset list shows.

## §20 The panel's taps (2026-12-12)

As Sn2Alike's: the voices before the effects, and the output, with every note through `note_heard()`.

## §21 Asleep while nothing sounds (2026-12-14)

As Sn2Alike's sn2Plugin notes §22: no voice sounding, no tail, and the output below TAIL_FLOOR for SLEEP_SECONDS (3 s),
and `render_host()` writes silence and runs nothing else - before this an idle ProphAlike cost half what a held note
did. A plug-in that has played nothing starts asleep; the first note wakes it in the same block. Asleep, it still writes its silence to the panel's taps, or the oscilloscope would hold the last trace it was given.

## §22 A chord's headroom (2026-12-16)
As Pulse2Alike (its p2Plugin notes §57, the owner's choice there): above one voice the mix is scaled by the voice
limit to the power -1/4 (-3 dB at 4, -4.5 dB at 8, -7.5 dB at 32), so a chord leaves some headroom. It follows the
setting, not the notes sounding; in mono, or at a limit of one, nothing changes - the instrument's level. It is
applied after the effects, which run once on the voices' sum (the distortion included, so a chord intermodulates in
it as through one circuit) and see the voices at full level.

## §23 The arpeggiator (2026-12-16)
`arp_block()` runs at the start of each block, before anything renders: the block's notes go through the
arpeggiator (prophArp notes) and the block's events become its notes plus the ones it did not take, in time order.
It takes a key down inside the selected pattern's scan zone while it is on, and the release of a key it took; any
other note passes straight to the voices. Its clock is in MIDI clocks: the host's song position x 24 while the host
plays (a jump - a loop, a locate - moves everything it holds by the same amount), otherwise free-running at the last
tempo. That needs the host's transport, which a descriptor has to ask for (`wantsTransport`): without it an Audio Unit
is given no tempo at all, so the synced delay ran at 120 there too.

The ten pattern records are the instance's, saved after the rest of the state (`STATE_WITH_ARP`); an older state
gets the factory patterns. The pattern's settings and the selected step are parameters that are not saved
(`kArpEdits`): an edit writes the byte, and choosing another pattern or step reads them back and tells the host.
Switching the arpeggiator off ends its notes; the keys still held do not then sound until played again. It plays only when the plug-in is mono - Mode MONO, or a voice limit of one - as on the instrument, which is
monophonic, and as Pulse2Alike's (owner, 2026-12-16): above that it is off whatever its switch says, and the keys play
the voices as usual. Its notes then go through the mono voice, so a legato step runs into the next on the one voice, as on the instrument.

## §24a The effects' modulation (2026-12-16)
Every Effect Balance (Distortion, Wah, Chorus, Delay, Reverb) has a source and an intensity, and so has the Chorus
Depth. Measured at three sources, intensities and settings: `balance' = b + f(i) x 100 x
s`, held to 0..100, where f(i) is the intensity's fraction (i x 32767 / 99 over 32768, 50 exactly a half) and s the
source, 0..1 (a controller's value / 127). The depth is the same as a fraction of 1. The balances are worked out once
a block from the latest voice's sources.


## §25 Effects Bypass (2026-12-19)
The GLOBAL page's Effects switch takes the five effect balances (Distortion, Wah, Chorus/Flanger, Delay, Reverb) to 0
after their modulation (§24a), for the sounding program and for a tail alike; the program's EQ, pan and output level
stay, as they are not effects with a balance. The switch was on the page but reached nothing until then.

## §26 The performance knobs (2026-12-22)
A knob is a parameter of the plug-in (Knob 1-5 on the PE page) and answers CC#19-23. Turning one sets the parameters it
is assigned to (patch notes §11), as on the instrument: their dials move, the host hears of each, and the program is
edited. A turn is a knob standing away from where it last acted (`knobAt`, in its 0-127 steps), looked at once a block and acted
on when a second block still finds it so. Loading a program sets `knobAt` with it, and the project and undo carry it, so
neither turns a knob: a dial moved by hand after its knob stays as it was left. (A project is restored one parameter at a
time and its own state last; a knob acting at once would have overwritten the dials restored before it.) The knobs and
their controllers carry SYNTHLIB_PARAM_META, as an Audio Unit must declare a parameter that moves others.

## §27 The front panel's keys (2026-12-22)

The drawn panel's keys are pressed on the editor's thread: a `tSynthLibKeyRing` takes them, and the audio thread plays them at the
start of its next block, on the plug-in's own voices.

## §28 Settings turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders; an Audio Unit's window does. Most
only store a value the next block reads. The Voice Limit, Arithmetic and Anti-alias rearrange the voices themselves, and
doing that under a block being rendered could crash it. `proph_set_param()` leaves a mark in `edits`, and `take_edits()` does
the work at the start of the next block.

## §29 What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `proph_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.

## §30 The effect

ProphAlike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.

## §31 Projects saved before a list changed
The host's part of a project holds each choice as a fraction of its list. Scale Type had sixteen places up to 1.1.1 and has
eleven now, so a state with no knob positions (§26, from the same time) has it put back on the scale it was saved on.
