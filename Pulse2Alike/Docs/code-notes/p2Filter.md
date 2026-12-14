# p2Filter.c / p2Filter.h - notes

The filter as measured (design §3a, findings 2026-10-17): one resonant 4-pole loop, the mode choosing a mix of
its signals. Checked offline by `tools/do-filtercheck`.

## 1. The cutoff law
The pole frequency is the measured self-oscillation frequency, `23.93 Hz × 2^(cutoff / 11.977)`. Above about
23.6 kHz it bends over smoothly (the ceiling seen above cutoff 118). In an ideal loop the self-oscillation
frequency equals the pole frequency, so the plug-in rings exactly where the instrument does. The small-signal fit
preferred poles 5.6 % higher (`beta` = 1.056). That disagreement is open: the fit trades it against its free
output mixes.

## 2. The feedback
k against resonance, from the measured bass loss (`20·log10(1 + k)`). The bass loss is linear, so these are
the reliable numbers, unlike the peak heights, which compress. k reaches 4 at resonance 97, where the
instrument starts to oscillate, then rises 0.0867 per step - refitted with the stages' saturation (§9) to the
self-oscillation's level from 97 to 127.

## 3. The output mixes, shelf and top poles
From the free-mix linear fit (`tools/filter_fit.py`, 0.46 dB rms over every sweep): each mode is a weighted sum
of the input, the loop input and the four stage outputs. The shelf (+2.9 dB below about 200 Hz) and the 42.5 kHz
pole sit outside the loop. The fit also found a 5.7 kHz pole; it belongs to the EXT IN path the sweeps went through,
not to the filter: a saw from the instrument's own oscillator, filter open, is flat to 7.4 kHz (CT's recording, then
saws at four levels), and the pole had cut the engine's 3.7 dB at 3.7 kHz and 5.4 dB at 5.5 kHz. Removed 2026-10-19.
The noise keeps it as its own colour (p2Plugin notes §34). EXT IN captures only supplement oscillator captures now.

## 4. The saturation
Two places: `tanh(1.438·u)/1.438` at the loop input, and each stage's own (§9). Until 2026-10-24 the loop input's
`tanh(3.1·u)/3.1` was the only one; it dulled a loud triangle (its 3rd harmonic -25.7 dB where the instrument's is
-18.9) and squashed the noise the same at every frequency and cutoff, which the instrument does not.

## 5. The loop solve
Zero-delay: the TPT one-poles let stage 4's output be written as `G^4·u + S`, with S from the stage states.
So the loop input is solved exactly (`u = (x − k·S) / (1 + k·G^4)`) before the saturation, with no one-sample
delay in the feedback to detune the resonance.

## 6. The stopband
The first fit of the output mix (sweeps at -45 dBFS) could not see far below the cutoff, and left small weights on
the input and the first stage. They set a floor: far above a low cutoff the response stopped falling (LP24 about
48 dB down), where the instrument's goes on past 100 dB. A saw through LP12 and LP24 at cutoffs 0-127
(`tools/filter_mix_fit.py`, `lowcut/`) refitted just those weights; the later stages', which carry the resonant
shape, are as before. Weighted error over all the harmonics: LP12 3.5 -> 2.1 dB. LP24 5.1 -> 3.7. Removing LP24's leak outright
made P001/P013/P014 10-17 dB darker than the instrument: it does leak, only less than the first fit said. LP12's level low
down fell 0.9 dB, which it had been loud by. This was the plug-in's sustain being brighter than the instrument's at
low notes in P004/P007/P008/P009/P012 (CT).

LP12's whole mix is then scaled by 0.902 (-0.9 dB): with the filter open it measured 0.8-1.0 dB louder than the
instrument against LP24 (which matches within 0.2 dB), at oscillator levels 60 and 127 and at Volume 31 and 40.

## 7. LP24's mix, fitted to the noise (2026-10-19)
The instrument's own noise generator through the filter (`/Volumes/ext-ssd/Captures/Pulse2/noise_stopband/`: LP12
and LP24, cutoff 0-60 and open, resonance 0 and 41, note 60), each spectrum relative to its own open take, so the
noise's colour and the rig drop out. A linear model of the loop (four matched one-poles, feedback k, the six taps,
the shelf and the 42.5 kHz pole) was fitted by least squares on third-octave dB, bands under -55 dB of the open
level counting only when the model rose above them (the rig's floor).
- LP24: the leak (the input against the loop input) is real - without it no mix fits - but it is a near
  cancellation, -0.173 against +0.172, which the loop's saturation breaks if the loop input is taken after it (the
  engine came out 10-14 dB high in the stopband). So LP24's leak took the loop input before the saturation - replaced, §10. The
  engine is within about 3 dB of the instrument at every cutoff and resonance measured (it had a notch and a
  10 dB bump moving with the cutoff); P013 within 1 dB.
- LP12 keeps the mix of §6: a fitted LP12 mix matched the noise better but leant on the same kind of cancellation,
  and with real patches - three oscillators, the routed mix gain - the saturation broke it (P006's sustain 21-26 dB
  bright, several patches 4-5 dB). Its stopband stays about 2.5 dB high at 1-2.5 kHz at cutoff 0 (P006's noise,
  open).

## 8. The leak does not see the routing gain
With osc 3 routed away from MIX the instrument's mix reaches the filter 1.8 times as hot (p2Plugin notes §37) - but
only what passes through the filter rises. P006's noise alone with the filter shut (`p006_noise_steps/`): LEVEL2
against MIX raises the instrument's output +5 dB up to 250 Hz, +3.7 at 500, +1.7 at 1 kHz, +0.5 at 2 kHz, while its
stopband levels off near -45 dB - a leak floor, carried around the gain. The engine's leak terms (input and loop
input) therefore take the input without the routing gain (`leakScale`); P006's late noise went from +3.3 dB at
1-4 kHz to within ~1 dB in every octave, with nothing else in P006 moved, and nothing changes with osc 3 on MIX.

## 9. Ladder stages (2026-10-24)
Each stage is `g (tanh(5.185 x) - tanh(5.185 y)) / 5.185`, a transistor ladder's stage, with tanh(y) linearised about
the stage's state for the zero-delay step. Below a stage's pole its output follows its input and the two terms
cancel, so a loud signal passes clean; noise near or above the pole sees only the input term, whose slope a loud
oscillator has moved. That is the measured squash of the noise by an oscillator: rising with frequency, deeper as
the cutoff closes, easing with resonance, set by the oscillator's level and not its pitch (findings 2026-10-24).
Fitted with the loop input's drive (§4) and the slope above 97 (§2) to the squash takes, the triangle's harmonics
and the self-oscillation's level and pitch (`tools/filter_sat_fit.py`, `curve_fit.py`): squash 2.1 -> 1.3 dB rms,
the triangle's harmonics 8.5 -> 3.1, the self-oscillation level -3.7 -> 0.0 dB, and its pitch now falls ~0.6
semitone from resonance 100 to 127 as the instrument's does. tanh against x/(1+|x|^p)^(1/p) (a little better, 2.5x
the CPU) and x/sqrt(1+x^2) (a little worse).

Saturation in the stages slows the oscillation, so the pole is set 1.062 above the oscillation law (§1) - which lands
the self-oscillation on the law at every cutoff, as TUNE FILTER sets the instrument's, and matches the 6.3 % the
10-17 sweeps measured on their own (§1's open question, settled).

## 10. LP24's leak from the input (2026-10-24)
LP24's leak was `-0.173 x + 0.172 u` with u the loop input `x - k S`: nothing at resonance 0, but `-0.17 k S` as the
resonance rises - a cut of stage 4 (6.7 dB at resonance 127) that pulled LP24's resonant peak 2-12 dB under the
instrument's, took 6 dB too much bass at resonance 92 and quietened the self-oscillation. Taken from the input alone
(`-0.001 x`, identical at resonance 0), LP24 is within 1-2 dB of the instrument at resonance 41-80, as LP12 already
was, and filtercheck's bass loss passes (-9.29 against -9.1).

## 11. The stages' pole limit
At 1x oversampling a stage's pole near Nyquist made the trapezoidal step ring at Nyquist, which the saturation
turned into broadband noise (an open saw at note 96: +3.8 dB off-harmonic against -28). The stages' pole is held
under 0.33 of the rate they run at: at 2x and 4x it never binds (the filter tops out at 25 kHz), at 1x the widest-open
filter's top octave is ~1.5 dB darker at 10 kHz.

## 12. The leak terms removed (2026-12-07)
The last leak terms - LP24's `-0.00099 x` and `0.00074 y1`, LP12's `-0.00068 u` and `0.00144 y1` - are zero. A
sustained saw at note 48, the test sound with only the cutoff moved, taken on the instrument at cutoffs 0-127
(`48k-qu/live20-1207/cut_*`): with the terms, both modes' deep stopband (cutoff 0-24) came out up to 15 dB bright in
the upper harmonics; without them, LP12 is within about 1 dB harmonic by harmonic over the whole range (a flat
-1 dB at the low cutoffs, -0.2 open). LP24 improved at cutoffs 8-32 but stayed 5-20 dB bright there - settled in §13. The October finding that removing LP24's leak made P001/P013/P014 10-17 dB
dark was about the large `-0.173 x + 0.172 u` leak of §10, not these. P013 (LP24) and P014 (LP12) still match their
takes.

## 13. LP24 is stage 4 alone, with a leak floor (2026-12-08)
LP24's output was `-0.052 y2 + 0.239 y3 + 1.54 y4`. The y2 and y3 taps fall only 12 and 18 dB an octave, so they
overtake y4 at 5-6 times the cutoff and flatten the slope: against the saw takes of §12 the engine's harmonics there
were 5-24 dB bright at cutoffs 16-48. The instrument's go on falling at 24 dB an octave until they reach a floor
about 85-88 dB under the open level, with the input's own spectral shape - a leak of the input, far smaller than the
old `-0.00099 x` (-65 dB). LP24 is now `0.00005 x + 1.72746 y4`, the same gain at DC. Harmonics 1-24, both sides
clipped at the rig's floor (-40), rms over cutoffs 0/8/16/24/32/48: 2.9 3.0 4.9 5.6 7.6 7.1 -> 1.4 1.2 2.0 2.1 3.3 3.4 dB.
- Resonance: the resonant response against resonance 0 (`resonance_response.py`, cutoff 64, resonance 41-92) is
  unchanged within 0.1 dB, and filtercheck passes; the taps only mattered far above the cutoff.
- Sounds: P013's held spectrum 1.8 -> 0.2 dB rms, P018 5.7 -> 3.4; of 29 library/patch sounds on LP24 at cutoff 60 or
  below, none worse by more than 0.5 dB, five better (073 by 3.3, 103 by 2.4). Levels do not move.
- Not settled: the instrument's own noise through LP24 at cutoffs 0-30 (`noise_stopband/`) keeps 100-500 Hz only
  18-30 dB under its open level, the same at cutoffs 0, 10 and 20 - a path the cutoff does not touch. No mix of the
  filter reproduces it (October's, the 12-07 one and this one all 10-40 dB dark there), and the saw takes show no
  such floor, so it is the noise's own route, not the filter's.

## 14. G and k kept while cutoff and resonance hold (2026-12-14)
`p2_filter_set()` runs every sample, and working out G (a `tan()` and a `pow()`) and k each time was the largest
single cost of a held note. Each is now worked out again only when the cutoff or resonance it came from has changed;
`gFrom`/`kFrom` start as NaN, which equals nothing, so the first set always works them out. The values are the same
numbers either way: the MPC build's float output over a held note and its release was bit-identical, and a held note
took about 16% less time (15.2 to 12.8 us a block, Mac). A cutoff moved by an envelope or LFO every sample gains
nothing.
