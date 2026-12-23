# tiTone.c - the one-pole low and high pass

## 1. One filter, one grid, for everything that has a Low or High Pass
Noise Color, Saturation 11-14, the distortion's Low and High Pass, Delay Colour and Reverb Color are the same filter on
the instrument, read from one grid of 32 third-octave points, point k at 18.52 x 2^(k/3) Hz, the last held at 21609 Hz.
Each point holds b0 = t / (1 + t), t = tan(pi f / 44100), and a place 0..1 is read at 31 x place, b0 in a straight line
between two points.

- low pass: y = b0 (x + x[-1]) + (1 - 2 b0) y[-1]
- high pass: y = (1 - b0) (x - x[-1]) + (1 - 2 b0) y[-1]

The grid is always the 44.1 kHz one. At another rate the place is moved by -(3/32) log2(rate / 46875), three points an
octave, and held inside 0..1, so the corner stays put in hertz except where it runs into an end. A stage run at half the
rate adds 3/32. Until 2026-12-23 each user worked its corner out at the running rate, with offsets fitted at 44.1 kHz;
at 88.2 and 96 kHz the distortion's High Pass was 4 dB rms out, and is now 0.8.
