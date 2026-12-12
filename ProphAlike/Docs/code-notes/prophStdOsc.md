# prophStdOsc.c notes

The Standard oscillator, OSC 1, from the instrument's own arithmetic: the fixed point is checked word for word, and every control word against its law at every step (2026-12-12).

## §1 The waveform
The phase P is a wrapping 32-bit word, a cycle being 2^32. Near the wrap a saw is P x (1 - (1 - E)^4), where E is the distance to the wrap times the Edge word times 1024, clipped at 1.
- The second saw runs at P + Wave Form + 1/2 - 1/2 for SAW, or + Wave Form - 1/2 - 1/2 for PULSE, and is weighted by +1/2 or -1/2. The first saw plus the second makes a saw, a double saw or a pulse whose width is Wave Form.
- The ramp is offset - P^2 + (1/2 - |P2|)^2: a triangle for SAW, the pulse's integral for PULSE.
- The sine is (P - 1/2)(1 - |P - 1/2|).
- The output is sine x Q + ramp x R + wave x (saw1/2 + saw2), saturated.
- Wave Form glides one pole toward its word, once a sample (k1 0x00FFFFFF, k2 0x7F000000).

## §2 The words
- Wave Level: v/99 of full scale, halved for SAW.
- Ramp Level: v in 32767ths, written x.x; 50 is exactly a half.
- Wave Form: the same, signed, without the special case.
- Edge: a per-note table h times 662e - 2 below 50, 32768 at 50, 662e - 4 above. Edge 0 counts as 1.
- The note is the pitch to the cent, with the table indexed at its ceiling. The step 16530145 is the table's note 60.
- Above note 84 the ramp hands its share to the sine at 510.2122 per semitone, less 35.911, in 32767ths.

## §3 Fixed point
The steps follow the program. Products go through the multiplier's A port, with the low 8 bits gone and the result >> 15. The 48-bit accumulator is read out shifted and saturated. Shift 4 applies twice and then shift 2 for E, which is 1024 x Edge x distance.

## §4 Floating point
The same algebra with no truncation. It stays within 2e-3 of the fixed point.

## §5 Anti-alias
With Anti-alias on, the same words run at four times the rate with a quarter of the step, so the waveform is the instrument's sampled finer, then low-passed. Wave Form glides once per output sample.
