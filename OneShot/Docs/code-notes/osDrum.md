# osDrum.c / osDrum.h

## 1. What a drum voice is
An analogue drum voice described as its circuit - resistors, capacitors, diodes, transistors and op-amps, at
their nominal values - and simulated by osCircuit, one time step at a time. The result is rendered once into
a sample, which the layer then plays like any other. Model picks the circuit.

## 2. The 808 kick
A bridged-T network round an op-amp rings at about 50 Hz when struck. The strike is the trigger pulse: 1 ms
at between 4 V (Accent 0) and 14 V (Accent 100%), shaped into a short spike by a capacitor and resistor into
the op-amp's plus input. The same pulse discharges a hold capacitor through two transistors, which in the
original turn on a third transistor across the network's damping resistor, R165; while it conducts the
resonator is damped and tuned higher, and as it lets go the pitch falls. That transistor is not simulated
(§6).
A second op-amp feeds the resonator's output back into its middle through the Decay pot and a large
capacitor, which sets how long it rings. Tone is a low-pass after it, whose resistor the Tone pot shunts.
The output's two coupling capacitors are two first-order high-passes near 7.5 Hz, applied after the circuit.

At nominal values it settles near 49.4 Hz and falls 20 dB in about 0.3 s with Decay at the middle.

## 3. Rate
The circuit runs at the smallest whole multiple of the host's rate that reaches 176.4 kHz (four times 44.1 or
48 kHz), so the trigger's edges and the rails' clipping are simulated well above audio, then comes down
through a windowed sinc cutting at 0.45 of the host's rate.

## 4. Tune
Tune names the pitch the drum settles at, 32 to 63 Hz; the circuit's own values give 49.4 Hz. It scales
the resonator's two 15 nF capacitors by 49.4 / Tune. The resonator rings at f = 1 / (2 pi C sqrt(R167 Rs)),
where Rs is R166 + R165 in parallel with the two feedback resistors (R161, R170). Scaling C moves the
pitch while leaving the damping alone, so the ring lasts the same number of cycles at any Tune: a low kick
rings longer in milliseconds, a high one shorter, as a tuned bridged-T does. Retuning by R165 instead would
change the damping too and shorten low kicks, the wrong way round.

## 5. Length
The render is given 0.5 s plus up to 2.5 s more with Decay, and is cut where it has fallen 80 dB below its
peak, with a 10 ms fade, so a short setting makes a short sample.

## 6. Sweep and the attack
How the transistor across R165 behaves sets the drum's falling pitch, and a general transistor model gets it
wrong: it conducts backwards in step with how far the resonator swings, which bends the pitch slowly over
the whole ring, while the drum's own pitch falls on a fixed timing whatever its level. So R165 itself is the
sweep: at the strike it is set so the resonator rings Sweep Hz above the settled pitch (counted at the scaled
capacitors of §4), and that excess dies away exponentially with Sweep Time as its time constant. The
transistor keeps one job: while the trigger's envelope (through R159, 100k) drives its base it is switched
hard on and shorts R165, so the first few milliseconds ring heavily damped and the strike comes out as a
click rather than the start of the sine. The defaults, +30.1 Hz and 21.2 ms with the click in, put the
first 25 cycles of a mid-Tune, mid-Decay kick within half a millisecond of the drum's, the first cycle
within 1 ms. Sweep 0 rings at the settled pitch after the click; both dials go well past the original.

## 7. Decay and Tone pots
The Decay pot (VR6) is a 500k track whose usable travel, matched to the drum's ring times from shortest
to longest, runs to 517k with a slight curve: R = 517k (1 - (1 - d)^1.18). That puts the -20 dB time within
about 5% of the drum's at every position. The Tone pot is reverse-log (a 10% taper), so most of its travel
leaves the output low-pass open and only the bottom of it darkens the kick.
