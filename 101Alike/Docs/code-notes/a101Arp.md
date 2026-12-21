# a101Arp.c

101Alike's arpeggio. The SH-101's owner's manual gives the instrument's: an ARPEGGIO switch with UP, U&D and DOWN, the
keys held played one at a time, and HOLD keeping them going after the keys are let go. It is written here from that
description. The instrument steps it from its own clock (the MODULATOR's rate, or an external clock); this one steps
on the host's beat at a rate chosen from a list, the plug-in's own choice. The code points here as `// notes §k`.

## 1. The order

The keys held are kept in the order pressed (`key[]`, 16 at most, the oldest dropped). Each step plays one of them,
taken from the keys sorted low to high:

- Up: low to high, round again.
- Up&Down: low to high and back, each end once (`2n - 2` steps for `n` keys; one key just repeats).
- Down: high to low.
- Off: the keys play the voice directly; the arpeggio still follows them, so switching it on with keys held starts
  at once.

The step count runs on as keys come and go, so adding a key mid-run does not restart the run.

## 2. Timing

Rate is 1/4, 1/8, 1/8T, 1/16 (the default), 1/16T or 1/32. A note lasts half its step.

The first note sounds on the sample its key went down, not at the next grid point: waiting for the grid would make
the instrument feel late. When several keys go down on that same sample (a chord, delivered one key at a time), the
first note is chosen again as each arrives, so the run starts from the lowest (Up, Up&Down) or highest (Down).
After the first note:

- with the host playing, the steps fall on the host's grid of that rate from ppq 0; the first note ends at half a
  step or at the next grid point, whichever comes first;
- with the host stopped, the arpeggio keeps its own clock at the host's last tempo, a step after the first note.

## 3. The clock

As the sequencer's (monoSeq.md §2): each event's time is a ppq, and it plays on the first sample at or after it,
`ceil((t - ppq_at_block_start) / ppq_per_sample - 1e-6)`. A host loop wrapping inside the block starts a second
segment; a relocation (more than 1.5 samples from the expected position), the host starting, or a change of Rate
re-aligns the next step to the grid and keeps what is left of the sounding note.

Checked offline through 101Alike's own process(): Up with the host playing, Up&Down at 1/8T with the host stopped,
Down with Hold, at 44.1, 48 and 96 kHz, two tempos, random and fixed block sizes, every event on the sample the law
gives.

## 4. Hold

With Hold on (the parameter, or the sustain pedal), letting keys go keeps them in the run. A key pressed while some
are still down joins the run; a key pressed after all were let go starts a new run, as the instrument's HOLD does.
Turning Hold off drops the keys already up.
