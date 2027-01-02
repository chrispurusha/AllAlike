# nl3Plugin.c - the plug-in

## 1. The descriptor
SynthLib's format-free plug-in description, filled in for Nl3Alike: an instrument with one stereo output and MIDI in,
its class ids and Audio Unit codes (which may never change), the parameters of nl3Params.c and the editor's geometry.

## 2. Notes in a block
The host hands over a block's notes before the block, each with its sample offset. They are queued and the block is
rendered in pieces, up to each note and then the note, so a note starts at its own sample whatever the host's block
size. Up to 256 a block; past that a note plays at once rather than be lost.

## 3. The editor
SynthLib's panel view around nl3Draw.c, wired as Pulse2Alike's: the view syncs the parameter values into the panel
before every frame and every click, and an edit goes back to the host as a parameter change.

## 4. Filter 2's Cutoff when linked
With Link on, Cutoff 2 is an offset (nl3Voices notes §6), so its own dial would sit still while Filter 2's cutoff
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

## 8. Starting up and changing sound
A new instance plays 1:1, whichever comes first of its first audio block and its editor's first frame; a project's state cancels that, an offline render plays what it is given, and with no presets stored it stays on Init.

A program change selects a stored sound, with Bank Select picking the bank. If that sound is already loaded nothing happens, so edits survive a sequencer resending it. Otherwise the output fades down (`synthlibSwapFade`), the sound changes at the top of a block once it is silent, and the output comes back. Loads from the panel use the same fade.

## 12. Engine rate
The voices always run at NL3_ENGINE_HZ and SynthLib's resampler converts each host chunk to the host rate, so a sound does not change with the host and the plug-in reports the resampler's latency. A note starts at the nearest engine sample. ENGINE_FRAMES holds one HOST_CHUNK down to a host rate of about 2.5 kHz.

## 13. Tempo
The host's tempo, always - there is no tempo setting. 120 BPM until the host gives one; when it stops giving one
(a stopped transport, say), the last it gave. Delay Sync uses it.

## 14. The link to the instrument
Run about 30 times a second on the main thread from `synthlibIdle`, window or not (2026-12-24), so a project's sound reaches the instrument as it opens; from the panel's sync until then. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land. The instrument takes a whole sound into its edit buffer for the NEXT note only - a note already sounding keeps the old one (measured 2026-11-16: Osc Mix sent three ways under a held note, no change; each fresh note followed). So a change made only to knobs the instrument has a controller for (45 of them, each 7 bits, the CC value the knob's - measured by sending every CC and reading the slot back) goes as those controllers on the Hardware MIDI Channel, at once, and a sounding note follows it - and since 2026-11-20 the
switches too (15 of them: waveforms, Osc Mod type, LFO waveforms and destinations, Mod Env destination, slope, Env/KB
Sync, glide mode, vibrato source, mono priority, octave shift), each position sent in the middle of its share of 0-127
((2p + 1) x 64 / n, as measured), and Filter Type as one 12-position switch over the single modes then the multi
modes (CC 44). Vibrato Amount is sent the same way, as 101 positions: the instrument stores it 0-100 and divides its
controller (55) into 101 shares, CC v storing floor(v x 101 / 128) (measured 2026-12-10). (2p + 1) x 64 / n misses
36 of those narrow shares, so a position is sent as the middle of the values that land on it - first = ceil(p x 128 /
n), last = ceil((p + 1) x 128 / n) - 1 - which gives the same values as before for every switch. All 101 steps sent this way read back exact from the slot (2026-12-10). Every controller sent is logged; any other change sends the sound whole, at most every 0.5 s. Notes, bend, wheel and pedal are not sent: the instrument takes them from the host's own MIDI route, so a key sounds once (sent both ways, every note played twice - two voices beating in Poly; CT 2026-11-08). The output is chosen in the MIDI menu and kept for the machine.

## 15. A new sound starts with empty effects
The delay, chorus and reverb kept running across a change of sound, so a long delay left by one preset went on echoing under the next, near-forever if the new sound's feedback was high (A003 to A004, 2026-11-02). Loading a sound sets a flag, and the audio thread clears the effects before its next block - never the loading thread, which may be the main one. The swap is already faded to silence, so nothing audible is cut. The instrument does the same: its echoes stop on a program change (checked by ear 2026-11-02).

The Nord Lead 3 has no effects (2026-11-07): of the shared `pzEffects.c` only the output's ceiling is used. Its own copy of
that file, `nl3Effects.c`, was removed 2027-01-02; its chorus, delay, reverb and the rest no longer ran here.

The clearing is done at the top of the block, before its notes are played (2026-12-22). It was done as the first stretch
was rendered, after them, so a note in the same block as a program change, or in a new instance's first, was silenced.

A state the host restores is a new sound too, and clears them the same way (2026-12-25). It did not, so a sound whose chorus stands still
(speed 0) kept the place where the last sound's sweep had left it: in Sn2Alike up to 12 dB from its own sound.

## 16. Output headroom
The output is 6 dB under the instrument's own level (OUTPUT_HEADROOM 0.5, CT 2026-11-08, as Pulse2Alike's and
Sn2Alike's), so the loudest sounds stay under a host's full scale. It is applied after the output ceiling, so the instrument's clipping is unchanged; `tools/nl3render` renders the engine itself
and so keeps the instrument's level for comparisons.

The GLOBAL page's Headroom dial (2026-12-13, owner, in every Alike; a -6 / 0 dB switch from 2026-12-02) sets that level
in eight steps: 0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level (SynthLib
synthlibHeadroom.h). It holds the step, so a project saved with the old switch reads it as 0 or -3 dB (owner: not
worth keeping). An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass
a host's full scale.

## 17. A non-finite sample (2026-11-16)
If the voices ever return a sample that is not a finite number, the block is zeroed before the effects and the
resampler see it and every voice is cleared (Unison's rings included), with a log line - otherwise one bad value
stays in the filters and delay lines and the plug-in is silent until reloaded, as it was at 1:4's full mod wheel
before osc notes §8a. It is a net, not the fix: a log line means something to chase.

## 18. The wheel steps to a new value
The instrument reaches each new wheel value in 8 equal steps about 0.9 ms apart, 6.5 ms in all, whatever the size of
the move - measured on it: a cutoff morph and a pitch morph each moved in 8 steps for wheel
jumps of 32, 8, 87 and 127. So the plug-in does the same before anything reads the wheel: the value the engine hears
steps from where it was to the host's, the host block ends at each step, and each step remakes the sound and every
voice's morphed sound - morphs, the wheel's pitch and vibrato all follow it alike. A wheel arriving in 7-bit steps
from a controller is interpolated step by step; a first message far from 0 after a load still lands in 6.5 ms, as
on the instrument.
Each wheel, bend and pressure value is also played at its own frame within the host's block (paramPoints, SynthLib synthlibCtlPoints.h): without it a host hands
over only a block's last value, so a fast wheel reached the engine as one jump a block - 3 to 10 ms apart in Live -
where the instrument steps from every controller message as it comes (owner: rapid moves smoothed less than the
instrument's, 2026-11-16).

**A slow turn glides (2027-01-01, owner: the wheel steps audibly).** 6.5 ms is shorter than the time between two values of a
wheel turned slowly, so each was heard as a step of its own; the instrument does the same. Here a value at most 2.5/127 from
the one heard is taken as a turn in progress and reached in 50 ms; one further off in the time since the last value, between
6.5 and 50 ms, so a jump is still the instrument's 8 steps. The ripple at the rate the values arrive, a wheel turned evenly
from 0 to 127:

| | 8 ms a value | 16 ms | 30 ms |
|---|---|---|---|
| cutoff morph | 0.004 -> 0.007 dB | 0.073 -> 0.002 | 0.126 -> 0.004 |
| level morph | 0.001 -> 0.001 | 0.025 -> 0.001 | 0.044 -> 0.001 |
| resonance morph | 0.003 -> 0.004 | 0.006 -> 0.000 | 0.017 -> 0.001 |

Channel pressure is not smoothed.

## 19. Polyphonic pressure
Many keyboards send polyphonic key pressure (0xA0), which a VST3 host delivers as an event, not through the channel
pressure parameter IMidiMapping maps - so aftertouch did nothing from such a keyboard (owner, 1:16's vibrato,
2026-11-16). The instrument has one pressure, so each key's pressure is taken as it, at its own frame, through the same
controller points as the wheel (§18).
Only a key actually sounding is taken, as G2Alike does: in Mono a key still held underneath would otherwise fight the
one being played.

## 20. Tails (2026-12-03)
Global, On by default (owner, 2026-12-15); Off is the instrument's behaviour (§15: a new sound starts with empty effects and the old
notes stop). With Tails On, a change of sound - a program change, a preset, a file - does not cut the old sound.
Every block keeps the sound, and gain it rendered with. A change of sound copies the whole voice engine
into the tail with them, lets every note go into its release (nl3Voices notes §48), and then clears the live voices as before.
The tail renders beside the new sound at the engine rate, mixed in before the output stage (the instrument has no effects), until it has stayed below -100 dB for
3 s, and is then dropped. A program change is on the audio thread and takes the tail there and then; a load from the
main thread asks the audio thread to take it and waits up to 100 ms before changing any value, so the tail never
holds half the new sound. No swap fade with Tails On: nothing is cut, and the new sound starts from empty voices.
A second change while a tail still plays replaces it. The replaced tail's next 240 engine frames are rendered there and then, fading, and played under the new sound (2027-01-02): cut dead it ticked. Each tail voice keeps the morphed sound it had.

## 21. The MPC build (2026-12-08)

AllAlike's `./do-mpc Nl3Alike` builds the plug-in for the Akai MPC and Force, with no editor (`SYNTHLIB_NO_EDITOR`). That leaves out the preferences, everything from `link_position_value()` to `nl3_create_view()` (the panel, the backdoor and the instrument link, which needs a MIDI port the MPC build does not have) and the `createView` callback. The sound, the presets and the state are the desktop build's.

Programs (2026-12-08): on the MPC the presets file is the user's `AllAlike Presets/<Plug-in>.syx` at the top of the drive (AllAlike's `Docs/mpc.md`; `./mpc-install <address> bank <Plug-in> [file]` puts one there), else `Content/Presets.syx` in the plug-in's own folder, which no build fills: every program is Init. Found from the library's path (SynthLib's synthlibPluginFiles). The Program parameter's text is the stored sound's name, which is what the MPC's preset list shows.

## 22. Aftertouch (2026-12-08)

GLOBAL's Aftertouch, after Headroom, Off/On, default On: Off reads pressure as 0 everywhere a sound takes it (`pressure()` in nl3Params.c: the vibrato source and the aftertouch morph). Added because the MPC's pads send pressure as soon as they are touched, so a sound with pressure in it jumps straight there (CT 2026-12-08). A plug-in setting, not part of the sound; appended so no saved id moves.

## 23. The panel's taps (2026-12-12)

The voices are tapped as they leave the voice render (at the engine's rate, before the tail and the effects stage),
and the output as it leaves the plug-in. The panel draws the oscilloscope and one meter from the first, the left and
right meters from the second (SynthLib synthlibTap.c and meterView.c notes). Every note on and off goes through
`note_heard()`, so the scope knows the lowest key held.

## 24. Asleep while nothing sounds (2026-12-14)

As Sn2Alike's sn2Plugin notes §22: no voice sounding, no tail, and the output below TAIL_FLOOR for SLEEP_SECONDS (3 s),
and `render_host()` writes silence and runs nothing else. The mod wheel's stepping still counts the time down. Idle
cost on the MPC was 14% with no note held. The voices' LFOs go on (nl3Voices notes §57, since
2026-12-29); other free-running phases stand where they stopped; a build that never sleeps renders bit-identically to the one before.

Asleep, it still writes its silence to the panel's taps, or the oscilloscope would hold the last trace it was given (2026-12-15).

## 25. The host's transport (2026-12-16)
The descriptor asks for it (`wantsTransport`). Without that an Audio Unit installs no host callbacks and is given no
tempo and no song position at all, so everything synced to the host ran at the 120 default there; a VST3 host fills
in its process context either way, so the VST3 was right all along. Host tempo is required (owner, 2026-12-16).

## 26. Receive CCs (2026-12-16)
GLOBAL > HARDWARE > CC In, Off by default (SynthLib synthlibCcIn notes). With it On the instrument's knobs and
switches play the plug-in through the controllers Link sends them on (§14), the other way: a knob takes the value as
it is, a switch the position whose share of 0-127 holds it, controller 44 the single or multi filter mode. The
plug-in now has a MIDI mapping of its own, the controllers its parameters name first, as before.

## 27. The front panel's keys (2026-12-22)

The drawn panel's keys are pressed on the editor's thread: a `tSynthLibKeyRing` takes them, and the audio thread plays them at the
start of its next block, on the plug-in's own voices.

## 28. Settings turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders; an Audio Unit's window does. Most
only store a value the next block reads. The Voice Limit and Arithmetic, and Anti-alias, rearrange the voices themselves, and doing that under a
block being rendered could crash it. `nl3_set_param()` leaves a mark in `edits`, and `take_edits()` does the work at the
start of the next block.

## 29. What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `nl3_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.

## 30. The effect

Nl3Alike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.

## 31. Projects saved before the chord was read right
Up to 1.1.1 the chord's count and notes were taken from the program one bit out, and the project saved them so. The project holds
the program too, so one without the 1 at the end of the plug-in's bytes has them read from there again (`nl3_chord_again()`).
