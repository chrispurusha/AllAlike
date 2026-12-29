# prophFilter.c / .h notes

What the Prophecy's Cutoff, Resonance and Input Trim ask of the shared filter (pzFilter notes), fitted to a Prophecy.

## §1 Rate
The voices run at 48 kHz, as the instrument's do.

## §2 Resonance
Resonance does three things at once, each a curve of r = Resonance / 99:
- the damping is `(1 - r)^2`, down to a floor that keeps 99 just short of ringing for ever;
- the input is turned down from about 78 along a quarter sine, to 0.06 at 99, which holds the level;
- the cutoff rises, to 2.41 times at 99, slowly at first.

## §3 Types
THRU, LPF, HPF, BPF and BRF, all from the one core.

## §4 Modulation
EG, LFO, source and key tracking are summed in Cutoff steps and move the dial's own value (pzFilter notes §3) as semitones. Cutoff
0, closed on its own, counts as a very low cutoff once anything modulates it. A result under `MODULATED_LEAST` closes
the filter; none goes past `CUTOFF_MOST` before the Resonance's rise.

## §9 Level in and out
- Filter 1's input is the mixer's sum: OSC 1 and OSC 2 at half, their shaped paths, the noise, the sub and the feedback, each at its
  mixer level. A full mixer level is a quarter of full scale at the filter (`FILTER_IN`), and the sub's an eighth.
- `FILTER_OUT` stands for the stages after the filter, calibrated so that program A000 with Filter 1 at THRU plays at the
  instrument's own level at velocity 100.

## §10 Input Trim
A plain level on the filter's input, on top of the Resonance's.
