# pzDistortion.c / .h notes

The Distortion both products share, at 48 kHz on a -1..1 sample.

## §1 The high-pass
A one-pole at 120 Hz, in the distorted side only.

## §2 The drive
Gain 0..99 is 16 to 256 times, and the result is clipped.

## §3 The bow
The clipped wave is bent, `4 f x (1 - |f x|)^3` with f 0.203, which rounds the clipped tops. Level scales it.

## §4 Tone
A shelf whose corner rises from 100 Hz an octave every 14 steps. Above the corner the sound is 24 dB down, so a higher Tone
lets more of the highs through.

## §5 The peak
12 dB at 12.3 kHz, Q 4.2: the edge on top.

## §6 Balance, and rest
A crossfade from the plain sound to the distorted one. `pz_distortion_sounding()` is false once the balance has come to rest at
0, so the effect can be left out.
