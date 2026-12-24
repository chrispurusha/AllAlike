# pvDco.c notes

The digital part of an oscillator counted out of a 12 MHz clock, used by Pulse2Alike and VoyAlike. Pitch is in 256ths of
a semitone, 0 being MIDI note -36, up to 196 semitones (`0..0xC400`); a pitch outside that is held at its ends.

## §1 The base periods
The period of each semitone of the bottom octave, in two-tick units, is `floor(24 MHz / f)`, with `f` the
equal-tempered frequency of MIDI note `i - 36`. Pulse2Alike's `tools/dcocheck` checks the law against the frequencies
captured from the instrument (its design §2.1).

## §2 The period law
`(base - slope * frac / 256) >> (octave + 1)`. The period, not the frequency, is interpolated between semitones,
which is Pulse2Alike's design §2.1's 0.7 cent. Integer arithmetic throughout, so the reproduction lands on whole-tick
periods, which is what the captured pitches agree with.

## §3 The pulse width
Pulse2Alike's design §2.2: the pulse is high for ((W + 512) * W >> 15) / 65536 of the cycle, W = PW << 8 (at most
`0x7E00`, 49.2%), the same at every pitch - measured to 0.001 either way at PW 40-127 on C4 and F#4 (findings, "pulse
width", 2026-10-23). Osc 3's SQR (`PV_WIDTH_SQUARE`) is an exact half cycle, measured to 0.0003: its even harmonics sit
62-87 dB down on the instrument, which a 49.2% pulse could not do.
