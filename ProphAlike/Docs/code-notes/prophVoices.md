# prophVoices.h notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §9

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §14

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §17

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §17a The low-pass's sum (2026-12-13)
The history is a ring of 48, summed from its oldest sample. Indexing every tap with `% 48` cost an integer divide a
tap; the sum now reads the ring as two straight runs, the oldest to the end and then the start, in the same order, so
the output is byte-identical (40 random settings as four-note chords, Anti-alias On and Off). About 14% faster with
Anti-alias On.

## §18

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §19

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §20

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §21

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §22 Releasing every note
For Tails (prophPlugin notes §18): every sounding voice goes into its release, whatever holds it - the sustain pedal, the keys
still down, a mono voice's held notes - so the old sound plays out and starts nothing new.
