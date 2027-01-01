# tpSynth

## 1. Parameters
Ids 0 to 125 are the sound's own numbers. Voices (15) and Master Tune (21) sit in two unused ones and belong to the instance, not to a
sound. LFO Sync is hidden: the clocked rates at the top of Rate do its job.

## 2. Presets
List 0 is ours and the user's; the others are the files found in Banks when the plug-in loads, in name order. A saved state names its
bank, so adding a bank does not move it. A program change stays in the bank in use. The banks are shown first and list 0 last.

## 3. Oversampling
Held to 384 kHz inside whatever the host's rate.

## 4. Tempo
The host's, 120 until it says, and the last one kept. An LFO set to restart on Beat or Play follows the transport.

## 5. Polarity
The voice is modelled as the instrument's individual output 1 gives it, which is upside down: a triangle with Reset on starts at its top
and falls, and most kicks set off downward. Normal, the default, turns the whole output the right way up; Inverted leaves it as the
instrument has it, for layering with a recording of one. UltraAlike's switch means the same. The instrument's main outputs are not checked.

## 6. The instance's own
From Pan on, the parameters belong to the instance, not to a preset: they are the instrument's mixer, beat and pad settings.

## 7. The sliders, the whole beat and what is new at the end
The parameters from `kWidePitch` on came after the first projects were saved, so they stand last; an old state leaves them at rest. The
sources of the four note effects default to what they were before they could be chosen. A slider at 0 is not touched, and a strip lets go to
0 unless its Latch is on. Beat FX move the eight whole-beat values while the slider is held (see tpWide).

## 8. Threads
The host may set the sample rate or reset from another thread while a block runs, so both only leave a request (`asked`, `quiet`) and the next
block carries it out. Latency is worked out from the parameters, not read from the engine. A program change and a recall may race: only the one
that takes the pending slot first acts. `tools/do-test threads` runs two instances with their audio, editor and host threads under the thread
sanitizer.

## 9. How hard, mute and solo
The velocity curves are formulas of ours, four as on the instrument and in its order: 1 asks the hardest blow, 4 the lightest. With x the blow over
`top`, to `power`, the velocity is 127 x / (x + bend (1 - x)). They and Fixed Level act on what is
played, never on a beat's hits, whose velocities are already chosen. The panel's pads apply them themselves, so that 16 Levels stays exact.
Mute and Solo silence the beat and the keys, or the beat alone (the instrument's Seq+Live and Seq Only). Solo counts the instances soloed in this
process: one sound is one instance, so they are each other's pads. A host that runs each plug-in in a process of its own keeps them apart. Solo
is not saved, as a forgotten one would silence a project. Sliders 3 and 4 are the strips with FX3 or FX4 lit; they reach the note and beat
effects, not the sound's own slots, as on the instrument.
