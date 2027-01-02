# sn2Plugin.c - the plug-in

## 1. The descriptor
SynthLib's format-free plug-in description, filled in for Sn2Alike: an instrument with one stereo output and MIDI in,
its class ids and Audio Unit codes (which may never change), the parameters of sn2Params.c and the editor's geometry.

## 2. Notes in a block
The host hands over a block's notes before the block, each with its sample offset. They are queued and the block is
rendered in pieces, up to each note and then the note, so a note starts at its own sample whatever the host's block
size. Up to 256 a block; past that a note plays at once rather than be lost.

## 3. The editor
SynthLib's panel view around sn2Draw.c, wired as Pulse2Alike's: the view syncs the parameter values into the panel
before every frame and every click, and an edit goes back to the host as a parameter change.

## 4. Filter 2's Cutoff when linked
With Link on, Cutoff 2 is an offset (sn2Voices notes §6), so its own dial would sit still while Filter 2's cutoff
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
A new instance plays A001, whichever comes first of its first audio block and its editor's first frame; a project's state cancels that, an offline render plays what it is given, and with no presets stored it stays on Init.

A program change selects a stored sound, with Bank Select picking the bank. If that sound is already loaded nothing happens, so edits survive a sequencer resending it. Otherwise the output fades down (`synthlibSwapFade`), the sound changes at the top of a block once it is silent, and the output comes back. Loads from the panel use the same fade.

## 12. Engine rate
The voices always run at SN2_ENGINE_HZ and SynthLib's resampler converts each host chunk to the host rate, so a sound does not change with the host and the plug-in reports the resampler's latency. A note starts at the nearest engine sample. ENGINE_FRAMES holds one HOST_CHUNK down to a host rate of about 2.5 kHz.

## 13. Tempo
The host's tempo, always - there is no tempo setting. 120 BPM until the host gives one; when it stops giving one
(a stopped transport, say), the last it gave. Delay Sync uses it.

## 14. The link to the instrument
Run about 30 times a second on the main thread from `synthlibIdle`, window or not (2026-12-24), so a project's sound reaches the instrument as it opens; from the panel's sync until then. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land. A changed sound goes whole, at most every 0.5 s, its extension 0.2 s later. Notes, bend, wheel and pedal are not sent: the instrument takes them from the host's own MIDI route, so a key sounds once (sent both ways, every note played twice - two voices beating in Poly; CT 2026-11-08). The output is chosen in the MIDI menu and kept for the machine.

## 15. A new sound starts with empty effects
The delay, chorus and reverb kept running across a change of sound, so a long delay left by one preset went on echoing under the next, near-forever if the new sound's feedback was high (A003 to A004, 2026-11-02). Loading a sound sets a flag, and the audio thread clears the effects before its next block - never the loading thread, which may be the main one. The swap is already faded to silence, so nothing audible is cut. The instrument does the same: its echoes stop on a program change (checked by ear 2026-11-02).

The clearing is done at the top of the block, before its notes are played (2026-12-22). It was done as the first stretch
was rendered, after them, so a note in the same block as a program change, or in a new instance's first, was silenced.

A state the host restores is a new sound too, and clears them the same way (2026-12-25). It did not, so a sound whose chorus stands still
(speed 0) kept the place where the last sound's sweep had left it, up to 12 dB from its own sound.

So do effects that come out of Effects Bypass (2027-01-02). Bypassed they do not run, and their echoes and reverb came back as they had been left.

## 16. Output headroom
The output is 6 dB under the instrument's own level (OUTPUT_HEADROOM 0.5, CT 2026-11-08, as Pulse2Alike's), so
the loudest programs stay under a host's full scale. It is applied after the output ceiling, so the instrument's
clipping is unchanged and only what the host receives is lower; `tools/sn2render` renders the engine itself and so
keeps the instrument's level for comparisons.

The GLOBAL page's Headroom dial (2026-12-13, owner, in every Alike; a -6 / 0 dB switch from 2026-12-02) sets that level
in eight steps: 0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level (SynthLib
synthlibHeadroom.h). It holds the step, so a project saved with the old switch reads it as 0 or -3 dB (owner: not
worth keeping). An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass
a host's full scale.

## 17. Wheel and bend at their own frame
Each wheel and pitch-bend value a block brings is played at its own frame (paramPoints, SynthLib synthlibCtlPoints.h):
the loop stops at each, sets it, and remakes the sound. Without it a host hands over only a block's last value and a
fast wheel or bend moves once a block - 3 to 10 ms apart in Live. As Nl3Alike (2026-11-16); the instrument's own
smoothing of them is not measured, so none is added.

## 18. Tails (2026-12-03)
Global, On by default (owner, 2026-12-15); Off is the instrument's behaviour (§15: a new sound starts with empty effects and the old
notes stop). With Tails On, a change of sound - a program change, a preset, a file - does not cut the old sound.
Every block keeps the sound, effects settings and gain it rendered with. A change of sound copies the whole voice engine and its effects
into the tail with them, lets every note go into its release (sn2Voices notes §25), and then clears the live voices as before.
The tail renders beside the new sound at the engine rate, mixed in after the effects, until it has stayed below -100 dB for
3 s, and is then dropped. A program change is on the audio thread and takes the tail there and then; a load from the
main thread asks the audio thread to take it and waits up to 100 ms before changing any value, so the tail never
holds half the new sound. No swap fade with Tails On: nothing is cut, and the new sound starts from empty voices.
A second change while a tail still plays replaces it. The replaced tail's next 240 engine frames are rendered there and then, fading, and played under the new sound (2027-01-02): cut dead it ticked. What the tail needs is allocated when the instance is made, never on the audio thread (sn2_voices_copy).

## 18a. The tail is moved, not copied (2026-12-11)
Taking the tail now also empties the live voices and effects there and then. Before this, a load from the main thread had the audio thread take the tail at the start of a block, but the live voices were only cleared once the new values arrived, a block or more later. Until then the old sound played twice, about 6 dB up, and was then cut dead: the tick heard at a change of sound with Tails On. A program change on the audio thread did not have the gap, but goes through the same path.

## 19. The arpeggiator (2026-12-07)
The keys go to the arpeggiator (sn2Arp.md) while ARP On is set, and its notes go to the voices. The block renders in
pieces, up to each arpeggiator note's own frame, so a step lands on its sample and not on a block boundary. Its clock
is the host's tempo. With the arpeggiator on, the sustain pedal latches it and holds no voice. Switching it off
stops its notes at once.

The host's Stop (2027-01-01) ends the arpeggio and forgets every key, Latch's included (SynthLib synthlibPlugin.h §32). Keys
played while the host is stopped arpeggiate as before.

## 19a. A change of sound stops the arpeggiator (2026-12-11)
A change of sound - a program change, a preset, a file - empties the arpeggiator: its held and latched keys go, and it starts again only from new keys. Before this it kept its keys and went on stepping, now playing the new sound, while every other note had stopped (§15) or gone into the tail (§18). The tail is now taken at the very start of a block, before the arpeggiator plans that block's notes, so no step already planned lands in the new sound.
## 20. The MPC build (2026-12-08)

AllAlike's `./do-mpc Sn2Alike` builds the plug-in for the Akai MPC and Force, with no editor (`SYNTHLIB_NO_EDITOR`). That leaves out the preferences, everything from `hardware_link()` to `sn2_create_view()` (the panel, the backdoor and the instrument link, which needs a MIDI port the MPC build does not have) and the `createView` callback. The sound, the presets and the state are the desktop build's. The SDK's host simulator reports about 1000 output samples below 1e-30 per pass. They are normal floats rather than denormals: the wrapper flushes denormals to zero, so they cost nothing.

Programs (2026-12-08): on the MPC the presets file is the user's `AllAlike Presets/<Plug-in>.syx` at the top of the drive (AllAlike's `Docs/mpc.md`; `./mpc-install <address> bank <Plug-in> [file]` puts one there), else `Content/Presets.syx` in the plug-in's own folder, which no build fills: every program is Init. Found from the library's path (SynthLib's synthlibPluginFiles). The Program parameter's text is the stored sound's name, which is what the MPC's preset list shows.

## 20a. Maths (2026-12-24)
The voices are floating point. The Maths parameter stays, unused and off the panel, so that parameter numbers, saved
projects and states read as before. A build may define `SN2_TWIN` and supply a second set of voices of its own (sn2Voices
notes §37), which the parameter then chooses.

## 21. The panel's taps (2026-12-12)

The voices are tapped as they leave the voice render, mono, before the effects; the output as it leaves the plug-in.
The panel draws the oscilloscope and one meter from the first, the left and right meters from the second (SynthLib
synthlibTap.c and meterView.c notes). Every note on and off goes through `note_heard()`, so the scope knows the
lowest key held.

## 22. Asleep while nothing sounds (2026-12-14)

With no voice sounding, no tail, and the output below TAIL_FLOOR for SLEEP_SECONDS (3 s, as long as the tail is held,
so a delay's gaps between echoes do not end it), `render_host()` writes silence and runs nothing else: not the voices,
the effects, the resamplers or the taps. Before this the plug-in cost about as much doing nothing as half a voice,
which on the MPC was 25% of the machine with no note held. A plug-in that has played nothing starts asleep. Notes and
the arpeggiator are handled outside `render_host()`, so the first note wakes it in the same block.

While asleep the free LFOs go on (sn2Voices notes §38, since 2026-12-29); the chorus LFO and the resampler's sub-sample phase stand still, so a note after a
pause meets them at a different phase than it would have. That phase was never something a player could choose - it
depended on how long they waited - and a build that never sleeps renders bit-identically to the one before.

Asleep, it still writes its silence to the panel's taps, or the oscilloscope would hold the last trace it was given (2026-12-15).

## 23. The host's transport (2026-12-16)
The descriptor asks for it (`wantsTransport`). Without that an Audio Unit installs no host callbacks and is given no
tempo and no song position at all, so everything synced to the host ran at the 120 default there; a VST3 host fills
in its process context either way, so the VST3 was right all along. Host tempo is required (owner, 2026-12-16).

## 24. Receive CCs (2026-12-16)
GLOBAL > HARDWARE > CC In, Off by default (SynthLib synthlibCcIn notes). The controller table in the instrument's
manual, about a hundred knobs (`kControllers`), each value taken as the byte a Single stores for that parameter
(`sn2_patch_from_controller()`). The rest of the panel goes out as NRPNs, whose table the manual never published, so
those knobs move nothing yet; nor do the arpeggiator, effects-morph and modulation-depth controllers the table lists
without a parameter here. The plug-in now has a MIDI mapping of its own, the controllers its parameters name first.

## 25. Pressure (2026-12-22)
Channel pressure is a hidden parameter that is not saved, played point by point as the wheel is. A keyboard that sends
polyphonic pressure moves the same one, from any key that is held; the instrument has channel pressure only.

## 26. The side-chain (2026-12-22)
One aux input, "Side-chain (In 1/2)", stereo and off by default: left is IN 1, right is IN 2, and a mono side-chain is
both. The voices run at their own rate, so SynthLib's synthlibInput converts it; it runs only while the sound (or a
tail) has an oscillator on an input. About 1.1 ms late at 48 kHz beyond the latency reported, as its own notes say.
The instrument's input Gain is a global, not a program's, and is not a parameter here: the host has the level.

## 27. Constant Gate (2026-12-22)
The program's own switch, PLAY > Gate: C3 is held for as long as the sound has it, so audio runs through the voice with
no key down. It goes to the voices and not to the arpeggiator. Velocity 100, a choice: the instrument's was not measured.
A C3 played and let go takes the held one with it, and it is struck again at the next block.

## 28. Settings turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders; an Audio Unit's window does. Most
only store a value the next block reads. The Voice Limit and Arithmetic, and Anti-alias, rearrange the voices themselves, and doing that under a
block being rendered could crash it. `sn2_set_param()` leaves a mark in `edits`, and `take_edits()` does the work at the
start of the next block.

## 29. What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `sn2_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.

## 30. The effect

Sn2Alike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.

## 31. Projects saved before a list grew
The host's part of a project holds each choice as a fraction of its list, so a list that grows moves every saved choice. Osc Shape
(three oscillators) and Chorus Type went from three entries to five after 1.1.1. The plug-in's own bytes end in a 1 since then;
without it, `sn2_lists_have_grown()` puts the four back on the entry they were saved on. Env Trigger and Same Note grew so that
their old values still land on the same choice. **Whoever lengthens another list adds it there, with the byte one higher.**
