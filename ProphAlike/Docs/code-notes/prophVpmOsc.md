# prophVpmOsc.c / .h notes

The VPM oscillator, on OSC 1 or OSC 2 as the OSC Set has it: a carrier whose phase a modulator pushes. Its laws are
fitted to a Prophecy.

## §1 A sample
- The modulator is a phase of its own, read as a sine, saw, triangle or square, or it is the other oscillator (§6).
- The carrier's reading point is its phase, plus the modulator times its level, plus the oscillator's own last output times
  Feedback, wrapped.
- Table Shape folds the cycle: the reading point is multiplied by `folds` and wrapped, so that several cycles of the carrier's
  wave fit into one of the note's.
- A window, full over the middle of the cycle and nothing at its ends, joins one folded cycle to the next.

## §2 The controls
- The modulator's pitch is the carrier's moved by Semi Tone, Fine Tune, Key Track and its modulation, up to a top note.
- Key Track turns about key 67 and moves the modulator an octave at most either way: at 99 it goes two semitones a key, at
  -99 it stands still.
- Table Shape is 1.125 folds at 0 and 16 at 99.
- The levels are plain levels. They and the folds glide (pzParts notes §3).

## §4 Modulation
The carrier's level, the folds and the modulator's level are each moved by an EG or LFO and by a source, times their
intensities, before the dial becomes a level. The pitch source moves the modulator by 128 semitones at full. An EG selector
is 1..6 for EG1..EG4, Pitch EG and Amp EG; an LFO selector is 7..10.

## §4a Int. KTrk
The modulator's EG intensity follows the key: `EG Int + KTrk (key - 67) / 12`, held to -99..99.

## §6 The other oscillator, and the rate
OSC 1's modulator hears OSC 2's last sample, OSC 2's hears OSC 1's of the same frame. VPM runs at the host's rate with
Anti-alias on or off, and aliases as the instrument does.
