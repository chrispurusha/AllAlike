# uaFilter.c notes

## 1. What it is
A voice's filter, as an EOS bank sets it: E-mu's filter id, a frequency 0..255 and a Q 0..127. The 2-, 4- and 6-pole
lowpasses (ids 0x01, 0x00, 0x02) are modelled - about 80% of the voices in a hundred banks across the owner's
library (4-pole 47%, 2-pole 31%, 6-pole 2%). Every other type plays unfiltered until it is modelled.

All three are the same two-pole stage, once, twice or three times. The E5000's filters are Z-plane filters: a stage
is described by two frames, one for the frequency control at its bottom and one at its top, and moves between them
as the frequency control moves.

## 2. The frames
Each frame is a pair of bytes: X sets the stage's damping and F its frequency (§3). The lowpass has one pair of
frames for every step of eight in Q (`kLowpassFrames`); a higher Q lowers X in both frames, so the stage is less
damped, and raises the top frame's F a little. The stage moves between the frames in a straight line in X and F
(`morph`, 0..1, the frequency control over 255). That line, and how the frequency control is made from the
frequency, the key and the cords, are what the E5000 is to confirm (UltraAlike's todo).

## 3. The stage
A stage is the analogue two-pole lowpass `w0^2 / (s^2 + b s + w0^2)`, unity gain below its corner:
- F sets the corner, 31.42 steps an octave: `f0 = 1398.5 Hz x 2^((F - 0x80) / 31.42)`
- X sets the damping `b` absolutely, in hertz, not as a Q: 21 Hz at X 0x60, 61 at 0x80, 233 at 0xA0, 1015 at 0xC0,
  4053 at 0xE0, 6209 at 0xF0 and 8104 at 0xFF, in between on a straight line in log b; below 0x60 an octave every
  16 steps. The stage's Q is `w0 / b`, so a stage keeps its damping, not its Q, as it moves.

Measured on the hardware's stages: within 1.9 dB RMS over 73 single-stage settings. It is run as a topology-preserving
state-variable filter, prewarped at the corner, which follows the analogue law to the top of the audio band; a corner
past 0.49 of the sample rate is held there.

The law gives the instrument's own resonance: at Q 127 the peak is about 19 dB over the passband for the 2-pole and
36 dB for the 4-pole across the range, and at Q 0 the 4- and 6-pole bump a few dB at the lowest settings.

## 4. The passband's level
Resonance costs level: at Q 127 the passband is 11.5 dB lower for the 2-pole, 23.5 for the 4-pole and 36.5 for the
6-pole than at Q 0. Taken as a straight line in dB through Q until the E5000 says otherwise.
