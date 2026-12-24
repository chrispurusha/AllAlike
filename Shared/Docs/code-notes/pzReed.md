# pzReed.c / .h

The reed behind ProphAlike's and Z1Alike's Reed oscillator: the breath, the reed that opens and closes on the pressure
across it, and the bell. The bore between them is each product's own - one line with two taps in ProphAlike, two sections
in Z1Alike - as are the controls' laws (prophReedOsc and z1ReedOsc notes).

## §1 Numbers
As pzFixed: a sample is 24 bits, a gain or a filter's state 32, a sum clipped only when it is stored. The reed and the bore
are one loop, so the order of storing and the rounding are part of the sound.

## §2 The words
`tPzReedTone` is what the instrument type sets and `tPzReedWords` adds what the controls and the pitch do. `keep` is one
less `lowPass`, held beside it because the two round apart.

## §3 The reed
- **Following:** the breath and the reed's strength run after the pressure and the reed by 1/128 a sample.
- **Across:** the wave arriving from the bore, plus the breath, plus noise times its level times the breath.
- **Filter:** a state-variable filter on that, tuned near the note: `low += tune x band`,
  `high = across - low + damping x band`, `band += tune x high`. `tune` is `f + filterBend x f^2`.
- **Opening:** x = `open` + strength x high. Below `knee` it is x + `curve` (1/2 + x/2); at the knee and above
  1 + 16 (`top` + `slope` (x - `knee`)), clipped.
- **Out:** the opening times the pressure across.

## §4 The junction
`pz_reed_crossing()` is the junction's share of the difference between the wave back from the near tap and the bell's
reflection. Added to the reflection it is the wave that reaches the reed; Z1Alike also adds it to the near tap's wave for
the section that runs on to the bell.

## §5 The bell
A one-pole low-pass on the wave at the bore's end, times `reflection`, turned back to the junction.

## §6 Between two samples
The bore is read on a line between two neighbours. In fixed point the difference of the two is kept in 24 bits, so two
samples more than full scale apart wrap round.

## §7 Floating point
The same in doubles, clipped to -1..1 where the fixed point clips.
