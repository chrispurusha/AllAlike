# prophModOsc.c / .h

The MOD oscillator: OSC 2 whenever the OSC Set puts MOD in slot 2 (Sets 4, 7 and 9: Std+MOD, Comb+MOD, VPM+MOD) -
it is never in slot 1. The fixed-point path is the instrument's arithmetic word for word; the floating-point path is
the same algebra in doubles.

## §1 The program

All three types run every sample; Modulation Type picks which is heard.

- **Ring:** a carrier phase steps at the oscillator's pitch; the carrier is that phase (Saw), `4p(1 - |p|)` (Sin) or
  that times 16, saturated (Squ). It is multiplied by the input, and the product `r` is shaped `4r(1 - |r|)`.
- **Cross:** linear FM. The carrier's phase steps by the pitch plus the input times the depth; the depth glides
  1/128 of the way to its word a sample. Carriers as for Ring.
- **Sync:** the slave's phase steps at the pitch and restarts at zero when the master crosses zero upward. Two
  softeners keep the restart from clicking: an edge factor `1 - (1 - min(1, 256 e |m|))^4` from the master's last
  sample `m`, which scales the phase, and a fade `1 - (1 - min(1, 256 f (1 - |p|)))^4` near the ends of the phase.
  Saw is the scaled phase times the fade, halved; Tri is a half less the scaled phase's size.

Checked against the instrument on three traces of 594 samples (one per type), every word of state exact; the C
fixed point equals that, sample for sample, over 216,000 samples covering every type, input, carrier and wave.

## §2 The words

- Step: the oscillator's own pitch, as every other model's.
- Cross Modulation Depth: the 15-bit dial word, its EG and source added before the law as everywhere (vpmOsc §4).
- Sync's edge word is `7724 t` and its fade word `k t`, `t` Sync Modulator Shape's 15-bit value (0 acts as 1) and
  `k = floor(((128.125 - pitch) / 8)^4)`, the pitch as a MIDI note: the fade narrows as the pitch rises and is gone
  above note 128. The instrument computes `k` from its own pitch value; from the step this law is within 0.5%, and
  off by one or two at the very top.

## §3 The glide

Only the Cross depth glides, 1/128 of the way a sample. The fixed point floors at every step, so it settles a few
parts in a million below its word; the floating point settles on it.

## §4 Inputs

Input Select: OSC 1's sample of the same frame, the feedback bus, or the noise. Sync with a
Standard OSC 1 follows its phase rather than its sample, so the slave restarts once per OSC 1 cycle whatever the wave;
with a VPM or Comb OSC 1 it follows the sample itself (read on the reference for both, 2026-12-17), so a deeply
modulated VPM restarts the slave many times a cycle. With F.B. or Noise it follows that signal's upward zero crossings. The instrument's feedback bus comes from its mixer, which ProphAlike
does not have yet: F.B. is the voice's last filtered sample, the nearest it has.

## §5 Floating point

Within -40 dB of the fixed point everywhere but Cross into a Saw carrier (-24 to -29 dB): the depth's settling
difference (§3) moves the phase by a few thousandths, and the Saw's edges land a fraction of a sample apart.
