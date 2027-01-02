# tiPlugin.c - the plug-in

## 1. The descriptor
SynthLib's format-free plug-in description, filled in for TiAlike: an instrument with one stereo output and MIDI in,
its class ids and Audio Unit codes (which may never change), the parameters of tiParams.c and the editor's geometry.

## 2. Notes in a block
The host hands over a block's notes before the block, each with its sample offset. They are queued and the block is
rendered in pieces, up to each note and then the note, so a note starts at its own sample whatever the host's block
size. Up to 256 a block; past that a note plays at once rather than be lost.

## 3. The editor
SynthLib's panel view around tiDraw.c, wired as Pulse2Alike's: the view syncs the parameter values into the panel
before every frame and every click, and an edit goes back to the host as a parameter change.

## 4. Filter 2's Cutoff when linked
With Link on, Cutoff 2 is an offset (tiVoices notes §6), so its own dial would sit still while Filter 2's cutoff
moved with Filter 1's. The panel shows the dial at Filter 2's cutoff instead - it turns with Cutoff - and the text
gives that cutoff and the offset, "72 (+8)". Dragging it sets the offset, so the pointer moves by the offset curve's
slope: finely near the centre, coarsely towards the ends. Above 127 the pointer stays at the end.


## 5. The sound beyond its parameters
Each instance holds the sound's name, the Single it came from (whose bytes a save keeps), the file and its place in
it, and the preset. They go into the project after the parameters as `TIS1`: name, whether there is a Single, the
Single, the path, the index and the preset. A project saved before has no record and starts as Init. Volume and the
voice limit are the instance's, not the sound's: a Single neither sets nor saves them, and Init leaves them.

## 6. Loading
Every parameter a sound carries goes through the host as an edit, so the host sees the change (automation, undo) and
the processor gets it - as Pulse2Alike loads. Only the parameters whose value changes:
a host takes each edit on its own, and sending every one made Next slow (2026-12-18, as Z1Alike).

## 7. Edited
A preset shows as `A012*` once a parameter it carries or its name differs from what is stored in that slot. Checked
on each editor frame; the presets file itself at most once a second.

## 8. The Single the voices read
The host's values written over the Single they came from, redone only when something changed. A mono output hears both sides. A project from before a parameter existed takes that parameter from its Single.

## 9. Link
With Link on, the sound is compared with what the instrument was last given, and the difference sent. Run about 30 times a second on the main thread from `synthlibIdle`, window or not (2026-12-24), so a project's sound reaches the instrument as it opens; from the panel's sync until then. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land. A sound that could not be sent is tried again. Notes, bend, wheel and pedal are not sent: the instrument takes them from the host's own MIDI route, so a key sounds once (sent both ways, every note played twice - two voices beating in Poly; CT 2026-11-08). Link takes the machine's one hardware lock; if another instance has it, this one stays idle. The local engine keeps sounding unless Engine is Off.

## 10. Program changes
A program change selects a stored sound: Bank Select picks the bank, as on the instrument. If that sound is already loaded nothing happens, so edits survive a sequencer resending the same program. Otherwise the output fades down (`synthlibSwapFade`) and the sound changes at the top of the next block once it is silent, because a host may deliver the change on the audio thread. Loads from the panel use the same fade, and the effects are emptied behind it (§12).
A project's state cancels a change still waiting for its fade, or the stored sound would land on top of the project (found by the MPC SDK's host simulator, 2026-11-21).

## 11. A new instance
A new instance plays A001, whichever comes first of its first audio block and its editor's first frame, so a panel opened before audio runs shows the sound it will play. A project's state cancels this, and with no presets stored it stays on Init.

## 12. A new sound starts with empty effects
The delay, reverb, chorus and the other effects kept running across a change of sound, so a long delay left by one Single went on echoing under the next (2026-11-02, as Sn2Alike before it). Loading a sound sets a flag, and the audio thread empties the effects (`ti_effects_reset`, tiEffects §15) before its next block - never the loading thread, which may be the main one. The swap is already faded to silence, so nothing audible is cut. Whether the instrument stops its echoes on a program change has not been checked. The voices are stopped at the same moment (2026-11-12, owner: a note held across a change of sound went on with the new sound and clipped): a held key stays held, so its release lands and a running arpeggiator goes on with the new sound from its next step, but no note carries over. The order matters: a load flags the swap before it marks the sound changed (both atomic), and the audio thread stops the notes and empties the effects before it takes in the new sound. The other way round, a block could fall between the two and play the old note with the new sound - unheard under the fade, but loud enough to light the clip lamp (A061 to A112 with a note held, CT). The swap is flagged before the first value changes, not after the last, since the host's own copies of the new values can arrive while they are being written; and the clip lamp only counts blocks the swap fade leaves open, as it reports what leaves the plug-in.

A state the host restores is a new sound too, and clears them the same way (2026-12-25). It did not, so a sound whose chorus stands still
(speed 0) kept the place where the last sound's sweep had left it: in Sn2Alike up to 12 dB from its own sound.

## 13. The rate
The voices run at the host's rate when the instrument runs at it too - 32, 44.1, 48, 64, 88.2 or 96 kHz, the rates
its audio interface offers - and write straight into the host's buffers. At any other rate (176.4 or 192 kHz, say)
they run at the nearest of those in the same family (88.2 or 96 kHz), and SynthLib's resampler converts their output.

## 14. Output headroom
The output is 6 dB under the instrument's own level (OUTPUT_HEADROOM 0.5, CT 2026-11-08, as Pulse2Alike's and
Sn2Alike's), so the loudest sounds stay under a host's full scale. It is applied after the voices' own limit and with Master, so the instrument's clipping is unchanged; `tools/tirender` renders the voices itself
and so keeps the instrument's level for comparisons.

It is one gain on both sides, so the offset is the same at every pan: a comparison in a host against the instrument
or another reproduction of it hears ours 6.02 dB down whatever the Panorama, and must put -6 dB on the other side to
compare. Master cannot make it up (127 is unity). Checked 2026-12-01 at Panorama 0, 64 and 127 with tirender against
the reference: within 0.7 dB on the panned side, so the 6 dB in a host is this and nothing else.

The GLOBAL page's Headroom dial (2026-12-13, owner, in every Alike; a -6 / 0 dB switch from 2026-12-02) sets that level
in eight steps: 0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level, 0 dB being `tools/tirender`'s (SynthLib
synthlibHeadroom.h). It holds the step, so a project saved with the old switch reads it as 0 or -3 dB (owner: not
worth keeping). An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass
a host's full scale. The voices' own limit is unchanged.

## 15. User wavetables
Each instance owns two user tables, Osc 1's and Osc 2's (tiOsc notes §5a). The main thread builds one and swaps it in
atomically; the audio thread hands both to the oscillators at the start of every block. The table it replaced is kept
until a block has begun since the swap - the audio thread may still be inside one with it - and then freed; if many
loads come faster than the blocks, the oldest kept one is freed first.

Loading a table makes it heard at once: the oscillator's model becomes Wavetable if it was Classic or HyperSaw, and
its Wave becomes 100.

A project keeps the tables themselves, not the files: after the rest of the state, each loaded table as `TIU1`, the
oscillator, its name, the file's path (for Prev/Next and the browser's starting folder), the frame count and cycle,
and every frame's built cycle as 16-bit samples. A table rebuilt from those is the same within 16-bit rounding
(-95 dB). A project without them - saved before user tables existed - loads with none.

A Single keeps only the Wave byte, 100: sent to the instrument or saved as a `.syx`, it carries no table.

## 16. Controllers at their own frame
Each value a block brings for the performance controllers - bend, pressure, wheel and the rest through Sostenuto -
is played at its own frame (paramPoints, SynthLib synthlibCtlPoints.h): the loop stops at each and sets it. Without
it a host hands over only a block's last value and a fast wheel or bend moves once a block - 3 to 10 ms apart in
Live. As Nl3Alike (2026-11-16); the instrument's own smoothing of them is not measured, so none is added.

## 17. Polyphonic pressure (2026-11-16)
Many keyboards send polyphonic key pressure (0xA0), which a VST3 host delivers as an event, not through the channel
pressure parameter IMidiMapping maps, so aftertouch did nothing from such a keyboard. Each key's pressure is taken as
the channel's, at its own frame, through the controller points (§16). Pressure POLY and MPE give each note its own
(§20).
Only a key actually sounding is taken, as G2Alike does: in Mono a key still held underneath would otherwise fight the
one being played.

## 18. The MPC build (2026-11-21)
AllAlike's `./do-mpc TiAlike` builds TiAlike for the Akai MPC and Force (its flags in that script's table) through SynthLib's VST2 wrapper
(`synthlibPluginVst2.c`). Those
machines show no plug-in window - their screen is laid out from JSON skins - and have no MIDI port to the instrument,
so the build defines `SYNTHLIB_NO_EDITOR`, which leaves out everything from the panel's clip hold to
`ti_create_view()` (the panel, the instrument link, the backdoor) and the descriptor's `createView`. SynthLib's
`hardwareLink` sends nothing there.
The MPC build defaults to 8 voices (`TI_DEFAULT_VOICES`), not 16: the MPC Live and Force are 32-bit Cortex-A17s, and Akai's
guide asks for a whole instrument under about 15% of one core. `do-mpc` ends by running the SDK's host simulator and
validator on the result.
AllAlike's `./mpc-install <address or mounted drive> TiAlike` puts the build on the machine: over the network through the SDK's
`mpc_remote.py` (developer mode on), or by copying onto a USB stick or SD card; either way it first lists what is already
in `VST2 Plugins`.
The MPC build packs no presets: every program is Init. A bank goes in the MPC's `AllAlike Presets/TiAlike.syx`
(tiPatch notes §5a), put there by the user (AllAlike's `Docs/mpc.md`) or by `./mpc-install <address> bank
TiAlike [file]`; SynthLib's wrapper lists it as the plug-in's programs, named through the Program parameter's text (§10). The
owner's own banks go there for his comparisons and are never packed, committed or released (CT 2026-12-08).

Since 2026-12-08 the MPC sees a spare parameter 0 that does nothing, ahead of the plug-in's own (SynthLib's
synthlibPluginVst2.c notes §10): the MPC nudges parameter 0 on every prepare. The MPC's parameter indices are one
more than the plug-in's own order.


## 19. Tails (2026-12-03)
Global, On by default (owner, 2026-12-15); Off is the instrument's behaviour (§12: a new sound stops the old one's notes and echoes).
With Tails On, a change of sound - a program change, a preset, a file - does not cut the old sound. The loader sets
the ring-out's `wanted` (SynthLib synthlibTails notes §3) before any value changes; at its next block the audio thread copies the whole voice engine, effects
included, into `tail` with the sound it was playing, lets every note go into its release (tiVoices notes §5b), and
then clears the live voices as before. The tail renders beside the new sound, at the same rate, until it has stayed
below -100 dB for 3 s (long enough to cover the gap between delay repeats), and is then dropped. No swap fade with
Tails On: the old notes are not cut, and the new sound starts from empty voices, so there is nothing to hide. A second
change while a tail still plays replaces it with the newer one. A rate change drops it. The copy is about 3 MB (§25),
once per change of sound.

## 20. Pressure: Channel, Poly or MPE (2026-12-08)
The instrument has one pressure (its matrix lists only Chan Pressure). GLOBAL > PLUG-IN > Pressure chooses what a
voice's Chan Pressure reads (tiVoices notes §40):
- CHANNEL, the default: as §17 - polyphonic pressure folded into the one value.
- POLY: each key's polyphonic pressure goes to that key's voices, as an event at its own frame (`tTiEvent.pressure`).
- MPE: every note-on carries its channel; channels 2-16 each have a hidden pressure and bend parameter
  (`kTiParamMpePressure`, `kTiParamMpeBend`, 15 each, unsaved) so a host can deliver them apart. `ti_midi_mapping()`
  maps those channels' pressure and bend to them whatever the mode - a VST3 host asks for the mapping once - and the
  engine folds them back into the one channel value outside MPE, so a keyboard on channel 5 plays as before.

**Aftertouch (2026-12-08).** GLOBAL's Aftertouch, beside Pressure, Off/On, default On: Off reads every pressure - channel, the key's own, an MPE member's - as 0, at the one place a voice takes it (`voice_pressure()`, tiVoices notes §40). Added because the MPC's pads send pressure as soon as they are touched, so a sound with pressure in it jumps straight there (CT 2026-12-08). A plug-in setting, not part of the sound; appended to the parameters so no saved id moves.

## 21. The panel's taps (2026-12-12)

The voices are tapped inside the voice render, just before the effects (distortion to reverb; tiVoices notes §42),
through a callback the plug-in sets, so the voices know nothing of SynthLib's tap; the output is tapped as it leaves
the plug-in. A tail copied from the voices drops the callback - the panel shows the new sound. The panel draws the
oscilloscope and one meter from the first, the left and right meters from the second. Every note on and off goes
through `note_heard()`, so the scope knows the lowest key held.

## 22. Asleep while nothing sounds (2026-12-14)
As Sn2Alike's sn2Plugin notes §22: with no voice sounding, the arpeggiator off and holding no notes, no tail, and the
output below TAIL_FLOOR for SLEEP_SECONDS (3 s), `render_host()` writes silence and runs nothing else. The
arpeggiator is the difference: here it runs inside the voices' render, so while it is switched on the plug-in never
sleeps, or a latched pattern would stop. A plug-in that has played nothing starts asleep; a note wakes it in the same
block, since notes reach the voices before `render_host()`. The LFOs go on (tiVoices notes §48, since 2026-12-29); other free-running phases stand still. A sound changed while asleep takes no tail: the old one has nothing left
to play out, and the program the plug-in loads as it starts would otherwise have kept it awake for the tail's 3 s.

Asleep, it still writes its silence to the panel's taps, or the oscilloscope would hold the last trace it was given (2026-12-15).

## 23. The host's transport (2026-12-16)
The descriptor asks for it (`wantsTransport`). Without that an Audio Unit installs no host callbacks and is given no
tempo and no song position at all, so everything synced to the host ran at the 120 default there; a VST3 host fills
in its process context either way, so the VST3 was right all along. Host tempo is required (owner, 2026-12-16).

## 24. Receive CCs (2026-12-16)
GLOBAL > HARDWARE > CC In, Off by default (SynthLib synthlibCcIn notes). The instrument sends page A's parameters as
the controller of the same number, so each controller lands as that byte of a Single would
(`ti_patch_from_controller()`). The controllers the parameters already name (MPE, the wheel, the pedals) come
first.

## 25. The side-chain (2026-12-22)
One aux input, stereo, off by default (an instrument with a main input is refused by hosts); a mono one is heard on both
sides. The block's input is copied before the output is cleared, as a host may hand over the same buffers for both. When
the voices run at a rate of their own SynthLib's synthlibInput converts it, a little over a millisecond late.
A sound that uses the input never sleeps (§22): Static, the Atomizer and a held carrier sound with no key down.
The Atomizer's line is 2 MB and is the last thing in the voices, so a tail (§19) copies it only for a sound that plays it.

## 26. Settings turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders; an Audio Unit's window does. Most
only store a value the next block reads. The Voice Limit and Arithmetic rearrange the voices themselves, and doing that under a
block being rendered could crash it. `ti_set_param()` leaves a mark in `edits`, and `take_edits()` does the work at the
start of the next block.

## 27. What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `ti_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.
Its Channel is for this alone: the sound goes to the edit buffer whatever the channel.

## 28. The effect

TiAlike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.
