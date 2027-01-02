# osPlugin.c

## 1. The sample across threads
The main thread loads a sample whole, then swaps it into an atomic pointer and bumps a generation counter. The
audio thread reads the generation, then the pointer, at the start of each block; when the pointer has changed it
fades out every voice. After the block, if no voice still plays anything but the current sample, it stores the
generation it read as acknowledged. The main thread keeps each replaced sample, tagged with the generation of its
replacement, and frees it once that generation is acknowledged - so nothing is freed while a voice might read it,
and the audio thread never allocates, frees or touches a file. Retired samples are also freed on destroy.

## 2. State
OSS2 since 2026-11-11: the four layers' paths. OSS1 - one path, a project from before the layers - loads into layer
1 and empties the others.

`OSS1` and the sample's path (2048 bytes). Parameters are saved by SynthLib's wrapper. A path that no longer loads is
kept and shown as Missing, so re-saving the project does not lose it.

## 3. Reset
Reset (the panel's button, or File > Reset Controls..., after a confirm) sends every parameter's default through
`synthlib_plugin_param_edited()`, so the host records it as an edit like any other and can undo it. The sample stays.

## 4. The resampled copies
The instance owns an samplerCache and its thread. That thread reads only the current sample: it marks it in `borrowed`,
then checks it is still current, and `free_acknowledged` never frees the marked one - so whichever comes first, the
swap or the mark, the sample is not freed while it is read. Each block the audio thread asks for the root key's pitch
when it changes (sample, direction, Tune, rate, Key Track), so with Key Track off the copy is usually ready before the
first note.

## 5. Stretch
The multiple is Stretch, times Base BPM over the host's tempo with Sync on. The host's tempo is taken from the
transport each block and kept when the host stops sending one; 120 until it first does. The envelope's times are
multiplied by the same amount (owner, 2026-11-11), so the envelope keeps its place against the sample. The look-ahead
(§4) asks for a new copy when the sample, pitch, direction, rate, Protect or the Stretch, Sync or Base settings
change - not when only the host's tempo does (samplerCache §8).

Material (2026-12-26) is what the sample is stretched as: Auto, Drums, Solo, Tonal or Pad (synthlibStretch notes §4). It is part of a copy's key, so a change
builds a new one. Projects from before it open on Auto.

## 6. Layers
Four layers, each all a one-sample instance was: its own sample (with its own retire list, §1), its own settings and
eight voices of its own, so Mono, stealing and Gate act within a layer. They share the one cache and its thread - a
copy is keyed by the sample's load, so layers never mix theirs up - and `borrow` looks for the serial in every layer.
A note goes to every layer whose Low..High takes it (default the whole keyboard); a note off to all. Every layer
renders into the same block on the audio thread, between the same events, so the stack is sample-locked and
predictable (owner, 2026-11-11). Play (button, Space, menu) sends the shown layer's root key through every layer it
reaches; a click on the waveform plays the shown layer alone at its root key, whatever its range.
Checked through the VST3 (vst3host --bus-test, middle C held): layer 1 alone -38.3 dBFS, layer 2 alone -39.9, both
-36.1 (their power sum), and layer 2 set to start above the note -38.3 again.

## 7. Mute
A layer's Mute (a parameter, so it automates and saves): the layer takes no notes, Play included, and what it is
playing fades out over 3 ms (the voices' steal fade). Checked: layers 1 and 2 on middle C -36.1 dBFS; layer 2 muted
-38.3, layer 1 alone.

## 8. Clear
Empties a layer: its path goes, and its sample is retired as a replaced one is (§1), so a voice still playing it
fades out and the memory is freed once the audio thread lets go. Its settings stay - Reset is for those. Not a
parameter, so the host cannot undo it; the panel asks first.

## 9. Effects
Each layer's voices are rendered into a buffer of their own, put through the layer's filter and saturation (layerFx)
and added to the output; a layer with both off goes straight in, as before. Settings are read once a block; the
effects glide to them. Checked through the VST3 (middle C held): plain -38.3 dBFS; High Cut 200 Hz -49.5 (12 dB) and
-57.1 (24 dB); saturation at +24 dB gain -16.2 / -15.0 / -16.3 (Classic / Drums / Tape).

## 10. Oversampling
One switch for the instance, not a layer - every layer must be equally late to stay in step. Saved in the state
(OSS3: OSS2 and four bytes of flags; OSS2 and OSS1 open with it off). It is in force - every layer 23 frames late, 23
reported - only while some layer with a sample has saturation on (`oversampling_in_force`, used by both the audio
thread and `latencySamples`). The audio thread compares it each block; when it changes - the button, a layer's
saturation switched or automated, a sample loaded or cleared - it starts every layer's effects afresh and tells the
host to read the latency again (`synthlib_plugin_latency_changed`, which posts to the main thread). Checked: switch on
with nothing saturating, a note sounds from frame 389 as with it off; with a layer saturating, from 411.

## 11. Automation
Every parameter is read once a block, so automation takes effect from the next block. What a copy depends on - the
sample, Reverse, Tune, Fine, Keys and Root (the step), the host's rate, Stretch, Sync, Base and Protect - is compared
each block with what was last asked for, and a change asks for a new copy (§4): a sweep asks every block, the cache
builds only the newest (samplerCache §6), and notes meanwhile play live, or stretched notes the nearest copy (samplerCache §8).
These are taken when a note starts: a sounding note keeps its pitch, stretch, Start, End and Delay. The envelope,
Volume, Pan, the filter and saturation are read each block and shape sounding notes too, gliding where a step would
click. A bounce builds what it needs before each note (samplerVoice §12), so it does not depend on how fast the cache is.

## 12. Tails (2026-12-03)
Controls > Tails, for the whole instance and saved with the project (a flag beside Oversampling's in the state's
flags byte; a project from before reads it Off). Off, a new sample in a layer ends what the old one was playing
with a short fade (§1). On, every note the old sample is playing goes into its release instead, Gate or not
(samplerVoice notes §14), and plays out under the new sample's notes. Each voice already holds its own sample and
resampled copy, and §1 keeps a replaced sample in memory until no voice plays it, so the old sample is freed once
its last release ends. A note's release follows the layer's settings as they now are.

## 13. The Sample list (2026-12-14)
One parameter outside the four layers (id OS_LAYERS x OS_LAYER_STRIDE, last in the table): the plug-in's program
change, hidden and not saved - the layers' paths in the state are what a project keeps. Its 128 entries are the audio
files of one folder and of the folders directly inside it ("Kicks/Kick.aif"), sorted ignoring case, skipping names
that start with a dot (a Mac-written drive's `._` files). Its text is the file's name, which is what the MPC's program
list shows; an entry with no file reads "-".

The folder: on the MPC (the editor-less build) always `AllAlike Samples/OneShot` at the top of the plug-in's drive,
made with a read-me the first time; on the desktop, the folder of layer 1's sample, so a host's program change steps
through it as Prev/Next do. The list is read again when that folder changes, or when it is two seconds old and asked
for again, so files copied in turn up without a reload.

A program change reaches `setParam` on the audio thread, which only records the index. A loader thread, polling
every 20 ms, reads the file into layer 1 through `load_sample()`. Loading takes `loadLock`, so the loader, a state
restore and the editor's Load, Prev/Next and Clear never install a sample at once (§1's retired list has one writer at
a time); the list has its own lock, never held with it. Choosing the sample already loaded does nothing.

## 14. The MPC build (2026-12-14)
AllAlike's `./do-mpc OneShot`: no editor (`SYNTHLIB_NO_EDITOR` leaves out the panel, menus and preferences).
Samples go on with `./mpc-install <address> samples <folder>` (Docs/mpc.md).

## 15. The first sample, before a host sets Sample (2026-12-14)
The Sample parameter starts at the first file in the list and shows its name, but a sample was loaded only when a host
set the parameter - and the MPC does not set a parameter to the value it already has, so a new instance stayed silent
until the owner stepped to the next sample and back. The loader's first pass now loads the sample the parameter shows,
once, if the first layer has none. It checks and loads under `loadLock`, the lock a restored state loads under too, so
a sample a saved project brings is never replaced; a state restored afterwards replaces the first sample as it would any other. On the desktop
the list is the first layer's own folder, empty while it has no sample, so nothing changes there.
The list is read before `loadLock` is taken, not under it: on the desktop `list_root()` takes `loadLock` itself to
read the first layer's path, and the first version, holding it across the list, deadlocked the loader thread - a host
then hung restoring or removing the plug-in (found by `auval`, 2026-12-14, before any release).

## 16. Body layers (2026-12-15)
The loader thread (every 20 ms) renders a Body layer's body whenever its controls, the host's rate, Anti-alias or
Precision change, or when the installed sample is not the body it made. It scales the body by Body Level and installs
it like a sample. The audio thread notices a body replacing a body and does not release or fade the playing notes:
they finish on the old one and the next hit takes the new one, so turning a dial never glitches. When Source goes back
to Sample, the layer's file is read again. A sample loaded into a Body layer, or Clear, makes it a Sample layer.

## 17. The Global stage
`global[]` holds the Global tab's normalized values. `global_stage()` runs on the sum of all layers after each segment
between events: osMaster's Punch, Clip, Shelf and EQ (skipped when neutral), then the Global saturation through its
own layerFx state (`masterFx`), then Level. Punch is triggered by every note-on and audition. With 2x Oversample on, the
Global saturation oversamples too and adds its own LAYER_FX_LATENCY to the layers' (`os_latency()`).

## 18. Oversampling phase
`minimumPhase` is the instance's choice of filter for the 2x oversampling (layerFx §6, §7). It is saved as flag 4 in the
state and as `oversample phase` in a preset. A state from before the flag loads as Linear. With Minimum, `os_latency()`
reports 0 for the layers and for the Global saturation, and a layer that is not saturating is not delayed. Changing
the phase resets every layerFx state and tells the host the new latency, as a change of Oversample does.

## 19. A layer's Drive wave
`wavePath` and `wave` hold the single cycle a Body layer's Drive Mode Wave mixes in (osBody §12). `load_wave()` reads
the file on the calling thread and swaps it under `waveLock`. `update_body()` holds that lock while it makes the body
from the wave, so a wave is never freed mid-render, and it makes the body again when the wave's serial changes. The
project state is OSS4: OSS3 and the four wave paths. OSS3 and older load with no waves. Presets carry it as
`layer N wave` (osPreset §5). A wave that can't be read is dropped, and the load reports it.

## 20. A Drum layer's sample
Made on the loader's thread like a Body's (§16), from osDrum at the host's rate, and remade when any Drum
control, the Source or the rate changes - not Anti-alias or Precision, which the circuit does not use: it
always runs oversampled. A render takes about half a second of one core for a second of sound, so a dial
dragged on a Drum layer is heard a moment after it stops.

### 20a. Its strikes
A drum hit softer is not the same sound turned down, so a Drum layer holds more than one render: the sample itself is
the whole strike (velocity 127), and its takes (SynthLib samplerSample notes §9) are strikes 16 apart below it, down to
15. A 909 kick has three of each, because its noise never repeats (osDrum notes §11); the player never picks the
same one twice running. A note plays the strike nearest its velocity, with its peak set between the peaks of the two
strikes it lies between, so the level climbs without steps. The Velocity dial says how much of the note's velocity
reaches the circuit; at 0% every note is the whole strike.

Nothing is rendered until it is asked for: a note asks for the strikes it needs, and the loader makes one a pass, once
the dials have been still a moment. Until then the whole strike stands in, turned down by the square root of how much
less hard the note strikes. That is only near the real level, so a bounce of a drum that has not been played yet has
its first few hits that way. A stretched layer plays the whole strike only. The MPC build has one variation.

## 21. Auditioning a preset
With Play on Load on, a preset loaded from the panel (Load..., < Preset, Preset >) plays its stack once, like
a sample stepped to. It cannot play at once: the preset's controls reach the layers through the host a block
later, and a Body or Drum layer is then made on the loader's thread. So the request waits on the loader: a
few passes for the edits to arrive, then the first pass in which nothing new was made.

## 22. Levels
What leaves the plug-in, after Volume, goes into SynthLib's tap (`meterView.h`), which the panel's scope and output meters
read. A clip sets a flag the panel takes and holds for a moment, so the lamp can be seen.

## 23. Making, for the panel
`making` is set on a layer for as long as the loader is rendering its Body or Drum sample, and cleared on every
way out, so the panel can say a new sample is on its way (osDraw notes §30). A note played meanwhile plays the
previous sample.

## 24. Init
Every layer is cleared and its controls set to their defaults, its Drive wave dropped; the Global tab's controls
go to their defaults, Oversample and Minimum Phase off and Tails on, as `os_create` leaves them. The controls go
through the host as edits, as Reset's do, so a host records them.

## 25. The preset's path in the state
The preset last loaded or saved belongs to the instance and is saved with the project, so a reopened project shows
its name and < Preset / Preset > step through its folder. It follows the OSS4 layout under the same magic: a build
from before it reads the blob and ignores the tail, and a project from before it is shorter and names no preset.

## 26. The host's transport (2026-12-16)
The descriptor asks for it (`wantsTransport`). Without that an Audio Unit installs no host callbacks and is given no
tempo and no song position at all, so everything synced to the host ran at the 120 default there; a VST3 host fills
in its process context either way, so the VST3 was right all along. Host tempo is required (owner, 2026-12-16).

## 27. Undo
SynthLib's undo stack takes the plug-in's state around each click, so a sample loaded, a wave loaded, a layer cleared
or a preset loaded is undone with its paths (SynthLib synthlibUndo notes §6). The tab shown is saved in the state too
but is no edit: `undo_ignore_tab()` marks its byte, so switching tabs makes no step and an undo leaves the tab alone.

## 28. The browser's preview (2027-01-01)

The panel writes a path, the loader reads it, and the audio thread takes it over an atomic pointer and hands back the one before for
the loader to free. It is read at its own rate through the sampler's interpolator, past every layer and effect, at the Global
Level. A new file, or Stop, fades the old one over 5 ms.
