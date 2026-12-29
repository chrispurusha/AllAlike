# prophStdOsc.c / .h notes

The Standard oscillator: a saw or pulse with a ramp beside it, on OSC 1 or OSC 2. Its laws are fitted to a Prophecy.

## §1 The waveform
- A saw is the phase with its corner softened: near the jump it eases to nothing, `pz_ease_twice()` of the distance to the
  jump times a slope.
- A second saw runs beside it, Wave Form away. Added, the two make a saw or a double saw; subtracted, a pulse
  whose width is Wave Form.
- The ramp is the difference of two parabolas: a triangle with SAW, the pulse's own sloping version with PULSE.
- The sum is held to full scale.

## §2 The controls
- Edge scales the slope of the corner. The slope also grows with every octave below a top pitch, to the fourth power, so the
  corner stays much the same length in time. Edge 0 plays as 1.
- Wave Level and Ramp Level are plain levels; Wave Form is a share of the cycle.
- High up, from about key 84, the ramp hands over to a sine, a little more each octave.

## §3 The glide
Wave Form glides (pzParts notes §3), so that a modulated pulse width does not step. It moves once an engine sample, also with
Anti-alias on.

## §5 Anti-alias
With Anti-alias on, the wave is worked out at four times the rate, with a quarter of the step, and low-passed. Off, it
aliases as the instrument's does.
