# pzEnvelope.h notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §2 A time law between measured points
The panel's time dials (attack, decay, release, the hold) do not map to seconds by a formula: each has a short table of
seconds at evenly spaced dial values, and a dial value between two table points is read by a straight line in the
logarithm of the time. A time therefore changes by the same ratio per dial step inside each span, and the span ends
meet exactly at the table points. Past the last point the last time holds. The attack and decay/release tables sit
every 16 steps up to 127; the hold's every 8 up to 126.

## §2a ProphAlike's times
The time law is not the Prophecy's: the program's own EGs are prophVoices §34 and §10 here.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §5 The floor of a release
A release is a decay that never arrives, so it is cut at a floor: once the level is below 1/65536 of full scale
(-96 dB, below what a 16-bit output can show) it is set to zero and the stage goes idle. The same floor ends a
sustain that is falling at its Sustain Rate (§8). Without it the envelope would run on in denormal numbers for ever and
the voice would never be given back.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §9 One Shot
With One Shot on, the key's release is ignored: when the key goes up the voice's envelopes are not sent to their
release (`let_go` in z1Voices.c skips them), so a note plays its own course whatever the key does. The three
modulation envelopes are shaped with no hold at all (a negative Sustain Time, which `hold_seconds` answers with zero),
so each runs its attack and decay and then goes straight into its own release instead of waiting for a key-up
that would not be heard. The modulators' amp envelope is likewise not forced to release.

## §10. The amp EG
The Prophecy's amp envelope: from Start Level, Attack to Attack Level, Decay to Break Point, Slope to Sustain Level,
held, then Release to nothing - straight segments, each over its time. Times are approximate (2 ms at 0, a decade
every 25 steps, 18 s at 99) and the segments' curves are not yet measured. A key restarts from Start Level.
