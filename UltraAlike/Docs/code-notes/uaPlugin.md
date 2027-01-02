# uaPlugin.c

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

## 12. Bank presets
A layer plays either a sample or a preset of an E-mu Emulator X bank (`.exb`, read by SynthLib's `emuBank.c`),
never both. Loading a `.exb` opens the bank and its first preset; Prev/Next then steps the presets (uaDraw §18).
The bank is shared by every program made from it (`tUaBankRef`, counted on the main thread), and a program - a
preset's zones - is retired like a replaced sample, freed once the audio thread no longer plays it; the bank and
its samples go with the last program. The project keeps the bank's path in the layer's slot and its preset in
`UAS4`'s extra words.
A preset's notes play through the bank voices (uaBankVoice), with the layer's Tune, Velocity, Volume, Pan, envelope,
keys and effects; the layer's sample controls (Start, End, Stretch, Reverse...) do not apply. Play holds the root
key for a second and lets go, since a looped preset would otherwise sound for ever.

## 13. One preset or sample an instance
The four layers came from OneShot and are not the instrument's (owner, 2026-11-14): an EOS sampler layers inside a
preset (its voices) and across presets (links), not with four independent samples. UA_LAYERS is now 1, so the
layer machinery stays but holds one: parameter ids are unchanged (the first layer's were the plain ones), their names
lose the layer number, Mute is hidden, and the project format is `UAS5` (its length follows the layer count; no
project from before exists to carry over). The tabs, Mute and Clear are off the panel (uaDraw §21).

## 14. Polarity
Inverted flips the whole output, after every layer is summed.

## 15. A preset's envelope on the dials
Making a program converts every zone's amplifier envelope to rates and levels (uaEosEnv §5) and keeps the first zone's
as the dials' reference. A preset chosen in the editor (Load..., Prev, Next) puts that on the AMP ENVELOPE dials
through the host; a project reopened does not, so edited dials keep their edit. The preset line counts from P000.

## 16. A loose sample is a one-voice preset
Loading a sample also makes a program around it - one zone over every key and velocity, its envelope the dials' - so it
plays through the bank voices, as the E5000 plays a sample through a voice. The program borrows the sample's data and
is retired with it; the sample stays installed for the waveform. The sample player (samplerVoice, samplerCache) is not used.

## 17. The sustain pedal
CC 64 drives a hidden parameter (its `midiControl` is SYNTHLIB_MIDI_SUSTAIN, which both wrappers map), not saved, so a
project never reopens with the pedal down. Down is 64 and above. Read once a block: a lift releases what the pedal
held (uaBankVoice §9) before the block's notes play.

## 18. Output headroom
The output is half the engine's level, 6 dB down, as in every Alike (AllAlike feature status, "Output headroom"), so
a loud preset or a chord stays under full scale in the host. It is the last step, folded into Polarity's sign. The
engine and its offline harnesses keep the instrument's own level for comparisons with the E5000.

The GLOBAL page's Headroom dial (2026-12-13, owner; was a -6 / 0 dB switch from 2026-12-02) sets that level in
eight steps: 0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level. Its stored values are
the step numbers, so a project saved with the old switch reads its 0 or 1 as 0 or -3 dB (owner: not worth keeping).
An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass a host's full
scale.

## 19. Bend, wheel and pedal at their own frame
Each pitch-bend, mod-wheel and sustain-pedal value a block brings is played at its own frame (paramPoints, SynthLib
synthlibCtlPoints.h): the loop stops at each, sets it and remakes the layer's play settings - the pedal's lift
releasing what it held there, not at the next block. Without it a host hands over only a block's last value, so a
fast bend moved once a block. As the other Alikes (2026-11-16).

## 20. Prev / Next past a bank's end
Within a bank, Prev and Next step its presets. Past either end they move to the neighbouring bank in the folder tree,
by name, depth first: the rest of the bank's own folder, then up a level and on into the next folder (Emulator X
banks sit in folders of their own and are found the same way; a bank's SamplePool and hidden folders are passed
over). Stepping back from a bank's first preset opens the previous bank at its last preset, forward from its last
opens the next at its first. A bank that will not load is passed over (up to 64 in a row). The walk stops at the
drive's root and looks into at most 20,000 folders in one step, so it never sweeps a whole drive; when it finds
nothing, the step wraps round within the bank as before. An SFZ is a bank of one preset, so Prev / Next walks a folder
of SFZs.

## 21. Tails (2026-12-03)
Controls > Tails, for the whole instance and saved with the project (a flag beside Oversampling's; a project from
before reads it Off), as OneShot's. Off, a new sample or preset ends what the old one was playing with a short fade
(§1). On, every note the old one is playing goes into its release instead (samplerVoice notes §14, uaBankVoice notes §14)
and plays out under the new one's notes. The voices hold their own sample or preset, and §1 keeps a replaced one in
memory until no voice plays it.

## 24. A preset's modulation on the dials
Choosing a preset in the editor puts its first voice's modulation on the FILTER, ENV, LFO and CORDS dials through the
host, as its envelope on the AMP ENVELOPE ones (§15), and then sets the hidden Mod Dials Set parameter: the voices use
the dials only from then on (uaModDials §1). A restored project whose flag is clear - one saved before these dials,
or before any preset was chosen - gets its preset's values put on them at once; one with it set keeps its edits.
Without the flag a reopened project played with every dial at its default, which turned every cord Off.

## 25. The MPC build: the Bank list (2026-12-14)
The MPC build has no editor, so a bank is chosen by a hidden Bank parameter flagged as the host's program list, as
OneShot's Sample list (osPlugin notes §13, §15). It lists, in name order and the first 128, the SFZ, E4B and EXB banks,
WAV and AIFF files in `AllAlike Samples/UltraAlike` at the top of the drive the plug-in is on, and in the folders one
level down - so a bank's own sample folder, a level further, is not listed. Its text is the file's name, which the
MPC's program list shows. A loader thread loads the one asked for, at its first preset, and puts a bank's envelope on
the dials as the editor's load does; a new instance loads the first entry if nothing has given it a sample. A state
restored and the loader both load under `loadLock`, so a saved project's bank is never replaced by the first entry.
A bank's further presets are not reachable yet. Measured on the Mac (2026-12-14): the example banks take one to five
seconds to load, so a note played straight after loading one is silent.

## 26. The host's transport (2026-12-16)
The descriptor asks for it (`wantsTransport`). Without that an Audio Unit installs no host callbacks and is given no
tempo and no song position at all, so everything synced to the host ran at the 120 default there; a VST3 host fills
in its process context either way, so the VST3 was right all along. Host tempo is required (owner, 2026-12-16).

## 27. Master Tune, and one GLOBAL page (2026-12-22)
Master Tune sets A4 from 420 to 460 Hz in 1 Hz steps, 440 by default, as on the other Alikes. It adds to every
layer's tuning, so it moves loose samples and banks alike and a sounding note follows it.

The GLOBAL page is the plug-in's, not a layer's. Until now its dials edited the shown layer while Headroom and
Polarity were read from the first, so they did nothing from the other three. The page now always edits the first
layer's copy, and every layer plays by it: Anti-alias, Pan Bug, Polarity, Headroom, Voices, Steal, Same Note, Tune.
The voice limit is still counted per layer.

## 28. The instrument's two effects (2026-12-22)
After a layer's voices and before its older filter and saturation (§9). A preset's algorithms, settings and main sends go
to the EFFECTS dials as its modulation does (§24). A preset set to Master uses the instrument's own master effects,
which no bank holds, so it plays dry. The sends to the three sub outputs are read and not used.

## 29. Projects saved before a list grew
The host's part of a project holds each choice as a fraction of its list. After 1.1.1 the filter types went from 4 to 23, and the
cords' sources and destinations from 25 and 40 to 58 each, in a new order. The plug-in's own bytes end in a 1 since then; without
it, `lists_have_grown()` moves each saved choice to where it is now. Its tables are of the old lists and never change.
