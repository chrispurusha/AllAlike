# prophSubOsc.c / .h

The sub oscillator, beside OSC 1 and OSC 2 in every OSC Set. The fixed-point path is the instrument's arithmetic word
for word; the floating-point path is the same algebra in doubles.

## §1 The program

A phase steps by the sub's word each sample, a cycle being 2^32. Four waves are formed from it every sample and
Wave Form picks one:

- Saw: the phase itself.
- Sine: `4p(1 - |p|)`, the product shifted up twice and saturated (the MOD oscillator's sine).
- Triangle: `2(|p| - 1/2)`.
- Square: the triangle times 256, saturated - so it flips where |p| crosses a half, a quarter cycle from the saw's wrap.

The chosen wave goes to the mixer at half scale (its word shifted down 9, where the oscillators' go down 8).
Checked against the instrument on all four waves, every frame exact; the C fixed point equals that over 400,000
samples at five pitches.

## §2 The words

The step is the source oscillator's own step (OSC 1 or OSC 2, Pitch Source) times `2^((semitone + fine/100)/12)`.
Semitones are exact; Fine is within half a cent of hundredths of a semitone.
