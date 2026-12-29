# sh101Circuit.c

The circuit voice: the SH-101 built from its service notes (the circuit diagrams of the synth board, OPH177-2, and the
control board) and the IR3109's data sheet, solved sample by sample at 96 kHz. The VCF, the envelope and the VCA are
the board's circuits (§3-§8); around them, the MODULATOR, the pitch, the VCO, the sub-oscillator, the noise and the
mixer, each from its circuit (§9-§19). Where the service notes leave a value out, the one taken is named, and it is
listed in `Docs/todo.md`.

## 1. What it is

Two layers. `tSh101Circuit` (`sh101c_*`) is the VCF, the ENV and the VCA: a caller that has its own oscillators can
use it alone, with the scales of §5. `tSh101Voice` (`sh101v_*`) is the whole monophonic voice around it: a panel
(§10), notes, the bender and the grip, and one sample out (§19).

The control board and the synth board number their parts separately, so a few designators appear twice (IC3, C9,
VR4, VR6); each section names the circuit it means.

The voice is plain C, allocates nothing and keeps no global state; any number of voices can run side by side. It is
written for 96 kHz; other rates work, with the filter's top closer to Nyquist below 88.2 kHz.

## 2. The parts

The ones a caller may change, in the signal's order, each by its designator (`sh101c_part()`): the IR3109's four stage
capacitors C48, C47, C50, C51 (240 pF), R130 (150k, pin 15's path into the VCA, §6), the envelope's capacitor C59
(4.7 µF), its fixed resistors R148 (220), R141 (270) and R164 (150) - release, attack and decay, §7 - and the
attack, decay and release pots VR22, VR23, VR25 (1M, "A" taper). A part changes the circuit as it would on the board:
a smaller C48 makes that stage faster, a larger C59 slower envelopes. The ids are kept; a new part goes at the end.

## 3. The filter

The IR3109 is four OTA integrators in a row, each on its capacitor, the fourth's output fed back to the first's input
(§6): a four-pole cascade with global negative feedback. Each stage is an OTA's tanh charging its capacitor. It is
solved as one zero-delay trapezoidal step a sample, prewarped at the stage pole, the tanh gains taken from the last
step (two triangular solves, `v = A + B u`, then the feedback closed for `u`).

`analyse_board()` finds, from the board's capacitors, the frequency where the four stages turn half round
(`peakRatio`, 1 for four equal caps) and the loop gain needed to oscillate there (`kOsc`, 4).

The control is in octaves above `fZero`, the stage pole at pin 9 = 0 V: 250 Hz with 68k and 240 pF, from the data
sheet (`POLE_AT_ZERO`). The data sheet gives -19 mV an octave at pin 9 and a range of -140 to +160 mV, fifteen octaves;
near the top of that range, between 34 and 40 kHz (`FADE_FROM`, `FADE_TO`), where the chip's stages stop being
integrators, the loop's gain is brought down to 0.9 of what it needs to sing (`LOOP_TOP`), so the model cannot sing
above the audio band. Only the part above that fades: the loop also holds the bass down at high Resonance, and fading
all of it (until 2026-12-21) made a resonant sound jump 8 to 21 dB whenever ENV or MOD pushed the cutoff up there.

The IR3109's own noise is what starts it singing from silence with the mixer off: a uniform noise of 0.35 mV peak
(0.2 mV rms) at stage 1's input (`NOISE_FLOOR_V`), about what the OTA's input noise is through its 68k / 560 ohm
network, a gain of about 123. From silence at full Resonance it reaches a tenth of its level in about 53 ms.

## 4. The envelope

The SH-101's ADSR (IC16 and TR31-TR37) is one capacitor, C59, charged and drained through a pot and a fixed
resistor; §7 has the board. A rising gate - a key, TRIG (§18) or the LFO - starts the attack. Pot moves are smoothed
over 3 ms (`SMOOTH_S`); `sh101c_pot(..., jump)` takes them at once. `tSh101Circuit` keeps two envelopes with their own
pots, so a caller can give the VCF and the VCA one each; the SH-101 has one, and the voice uses envelope 1 for the VCF,
the VCA and the pulse width.

## 5. The scales a caller sets

`sh101c_init()` sets these from the circuit; a caller with its own oscillators or its own units may change them after
it:

| Field | Default | What it is |
|---|---|---|
| `fZero` | 250 Hz | the stage pole at control 0 (§3) |
| `holdPeak` | false | true: control names the resonant peak, whatever the caps (the pole is divided by `peakRatio`) |
| `inScale` | 1 | volts at stage 1's input per unit of the filter's input |
| `outScale` | §19 | the output's units per volt summed at C53 |
| `dither` | 0.35 mV | the noise at stage 1's input, in the input's units (§3) |
| `envPeakV`, `gateOnV` | 5.165 V, 6.893 V | set by `sh101c_env_volts()`: the ENV's peak and the GATE level above the bus (§7, §8) |

`sh101c_env_volts()` also restarts TR28's solution and recomputes `iPeak`, so call it rather than setting the two
fields.

## 6. The filter's board

As the service notes draw it:

- The IR3109 runs from a single supply. Its caps, pin 1 and the four 560 ohm resistors (R115, R116, R120, R123) sit
  on the +5 V bus (the "•—" symbol, from IC2a, C46 decoupling it). Pin 15 rests at +5 V.
- Each stage is an OTA (a plain transistor pair) charging its 240 pF, with a buffer. Its input pin takes 68k from the
  stage before and 68k from its own output, with 560 ohm to the bus: an inverting one-pole lowpass of DC gain -1,
  the OTA seeing 560 / (68k + 2 x 560) of the two outputs' difference. In the outputs' volts its tanh is
  `SCH_GAMMA` = 2 Vt x 123 = 6.38 V, so the stages stay clean at the voice's levels.
- The mix enters pin 2 through C45, the mixer's resistors (R109-R112) being stage 1's input resistors (§15). Stage
  1's node also carries the mix and the resonance path, which makes it about 3 % slower (`SCH_FIRST`).
- The stages stop softly (`stage_limit()`): the buffers of stages 1 and 3 (resistor loads) at 2.52 V above the bus, of
  2 and 4 (current-source loads) at 3.8 V, every OTA about 1.1 V below it. The stages invert in turn, so the model's
  volts take the board's sign stage by stage. A loud mix (saw, pulse and sub together) reaches the floor; a single
  source does not.
- Resonance: VR18 (100kB, linear, the panel's RES) runs from pin 15 to connector pin 77, which on the synth board
  ends on the bus symbol, so its wiper rests at 5 V whatever the slider and TR26's bias never moves. TR26 is a phase
  splitter: its emitter (R131 10k) follows, its collector (R136 15k) inverts. At audio the collector's gain is R136
  over R131 || R132 with TR26's re, 1.59 (`TR26_AC_GAIN`; the DC operating point keeps 1.5), and TR27 follows it at
  0.99. Then C52, R129 5.6k, D30/D31 (anti-parallel to the bus) and R113 15k into pin 2. The loop gain is about
  1.59 x 68k / 20.6k x r, against 4 to oscillate: the SH-101 sings from RES about 0.75-0.78.
- The output: R130 150k from pin 15 and R132 150k from TR26's emitter meet at C53 into the BA662. With RES up the
  output gains TR26's copy, up to twice the level at full: the SH-101's compensation for the bass the resonance takes.

Each sample: TR26's emitter follows its base less a soft Vbe (`tr26_emitter`), its collector inverts and stops above
saturation (`tr26_collector`), the rest levels are subtracted (C52 and C53 block them), and the diodes' node is solved
by Newton's method (`clip_node`, 1S2473 as a 1N4148). The loop is closed in the same zero-delay step, with the
feedback's gain taken at the last sample's level.

Checked against ngspice (the stages as behavioural OTAs, 2SC1815s, the diodes): the loop oscillates from r = 0.785
there, and at pin 15 the singing grows with RES as there, to about ±0.55 V at full.

## 7. The envelope's board

- The envelope is C59 (4.7 µF) buffered by IC16b. Its zero is the +5 V bus.
- Each of A, D and R is a 1M "A" pot used as a rheostat between C59 and a fixed resistor (harness pins 86, 92 and 87,
  C59 on 88): attack VR22 to R141 (270) and TR34, a PNP switch to the ENV GEN's rail; decay VR23 to R164 (150) and
  TR35, an NPN switch into TR36, a PNP follower of the sustain pot through TR37; release VR25 to R148 (220) and TR31,
  an NPN switch to the bus through R163 (47).
- IC16a compares C59 with the top of VR24 (SUSTAIN, 100kB), which R158 82k feeds from the rail and VR24 takes to the
  bus. The peak is that node, 100/182 of the way from the bus to the rail; the attack charges toward the rail, so its
  target is 1.82 of the peak whatever the rail is (`SCH_ATTACK_TARGET`, 1.80 with TR34's saturation). Sustain is the
  pot's share of the peak, linear.
- R158 is drawn on the filled supply symbol, TR3's emitter, a base-emitter drop below IC1b's 15 V: 14.4 V. The peak is
  then (14.4 - 5) x 100/182 = 5.165 V above the bus (`sh101c_init()`).
- The switches only conduct one way: the decay only discharges C59 (TR36 can only sink), so raising SUSTAIN during a
  held note does not lift the level; the release only discharges.

The pots are a standard "A" curve, 15 % of the resistance at half travel (`SCH_TAPER`, 1.507 decades), the same for
all three. The latch that keeps IC16a in decay once the peak is reached is not on the scan (its output reaches
neither input), so the attack runs once a gate. Longest times: C59 through 1M, 4.7 s; shortest, the fixed resistors
with C59: attack 1.0 ms, decay 0.7 ms, release 1.3 ms.

## 8. The VCA

`sh101c_vca()`. On the board:

- The signal: R130 (pin 15) and R132 (TR26's compensation) meet at C53 and reach the BA662's pin 3 over R139 1k to
  the bus; pin 2 has R138 1k to the same line. That is 6.6 mV at the OTA per volt summed (`OTA_IN`), so the OTA's own
  tanh, at 2 Vt, bends the signal only slightly. Its output, into R140 47k, is buffered by the BA662's second half.
- The control: TR28, a PNP with its base on the bus, takes its emitter current through R133 12k from the ENV/GATE
  switch S6 (harness pin 80) and gives it to pin 1 (Iabc). Below a Vbe above the bus the VCA is shut, so the bottom
  tenth of the envelope is lost. `tr28_current()` solves the transistor's diode law each sample.
- ENV: the envelope (IC16b) through R197 3.3k and R133; its current at the peak, `iPeak`, is the VCA's full gain.
- GATE: TR30 switches the rail through R142 12k against R41 33k to the bus: (14.4 - 5) x 33/45 = 6.89 V above it,
  from 8.8k, with C57 .047 on the node; R41 pulls it back when the gate drops. The two modes give nearly the same
  level, by design. The gate opens to 61 % in 0.25 ms and shuts within 1.3 ms.
- The BA662's control bleed has no value on the board (the chip's offset) and is not applied.

### R196, Drawn or Board

The circuit diagram draws R196 (120k from the ENV GEN's rail) at the ENV line, where IC16b's output holds it and it
does nothing. Another reading of the board diagram puts it on S6's ENV contact, between R197 (3.3k) and R133: the
contact then sits a fraction of the rail above the ENV (the ENV x 120/123.3 plus the rail x 3.3/123.3, through 3.2k),
so TR28 opens a little lower and stays open longer as the ENV falls. The scan does not settle it; `r196Board` chooses,
false (as drawn) by default. Only S6 at ENV hears it.

## 9. The MODULATOR

`lfo_step()`, and `sh101c_lfo_hz()` for its rate in closed form. On the board IC3 runs on +15 and -5 V, centred on the
bus: IC3a integrates into C9 (0.1 µF), IC3b squares it, the square ±8 V about the bus (`SQUARE_V`).

- Rate: RATE (VR10, 100k "A") divides the square against the bus through R168 220 and feeds IC3a through R15 120k, so
  the current into C9 is the wiper's share of the square over R15 plus the wiper's source resistance
  (`sh101c_lfo_current()`).
- The thresholds: IC3b compares the triangle with node N. With the square high TR5 saturates and holds N at about
  0.04 V (`LFO_LOW_V`); with it low N is R35 from +15 V against R31 + R169 to the bus and R32 220k into TR8's base.
  R35 and R31 are not printed; 47k each is taken (`R35_R`, `R31_R`), which gives a top of 10.29 V, a rate of 32.5 Hz at
  full RATE (the specification's 30 Hz) and a square at IC18a as large as the triangle.
- Rate range: 0.0713 Hz at RATE 0 (R168 alone), 32.5 Hz at full. With WAVEFORM at NOISE, R31 is out of circuit, the
  top rises to 12.47 V and the LFO runs 21 % slower: it still clocks the random wave and the ENV's LFO trigger.
- The waves at IC18a, each through its own resistor against R188 47k (R169, R170, R188 as printed, 47k):
  - TRIANGLE: half the triangle's swing about the bus (R170): -2.48 to +2.64 V.
  - SQUARE: node N, through R31 (47k): the same swing, the square low while the triangle rises.
  - RANDOM: IC11a, twice the D/A's twelfth of a volt, a new code (0-63) on each rising edge of the square (the CPU's
    CLK), through R175 33k: -2.94 to +3.23 V.
  - NOISE: the noise of §14 through C61 (10 µF) with R173 / R174 (a 0.5 Hz high-pass) and R172 1k with C60 .01 (a
    16 kHz low-pass): about ±1 V.

Checked against a netlist on SynthLib's circuit solver (IC3a, IC3b as a comparator, TR5, TR8, the resistors above;
`pc_comparator`), at RATE 0 / 0.25 / 0.5 / 0.75 / 1:

| | 0 | 0.25 | 0.5 | 0.75 | 1 |
|---|---|---|---|---|---|
| `sh101c_lfo_hz()` | 0.0713 | 1.457 | 4.459 | 10.91 | 32.53 |
| the voice | 0.0713 | 1.457 | 4.459 | 10.90 | 32.52 |
| the netlist | 0.0715 | 1.455 | 4.453 | 10.89 | 32.50 |

The netlist's triangle runs 0.028 to 10.29 V.

## 10. The voice and its panel

`tSh101Panel` is the front panel in the signal's order: MODULATOR, VCO, SOURCE MIXER, VCF, VCA, ENV, then the
controller's (TUNE, PORTAMENTO, the bender's VCO, VCF and LFO MOD, TRANSPOSE). Pots are 0..1 as the slider stands;
switches are their positions, in the enums of `sh101Circuit.h`. `sh101v_panel()` turns them into what the circuit
sees (`tShvControls`: currents, conductances and gains, `controls()`), and the voice follows those over 3 ms, so a
panel can be set every block.

Most sliders are a pot from a source to the bus with the wiper into a resistor to a virtual earth at the bus
(`wiper_current()`): the wiper's Thevenin source, the pot's halves in parallel, into the resistor. That is what makes
the mixer's and IC18b's sliders slightly bowed rather than straight.

## 11. Pitch

- The key's CV (KCV): a twelfth of a volt a key, 0 V at C two octaves below middle C (`KEY_AT_0V`, key 36), so middle
  C is 2 V and A4 is 2.75 V. TRANSPOSE L / M / H adds -1 / 0 / +1 V; RANGE 16' / 8' / 4' / 2' is -1 / 0 / +1 / +2
  octaves at the VCO.
- A4 at 8', TRANSPOSE M and TUNE centred is `a4`, 440 Hz by default (the service notes trim it to 442 Hz).
- PORTAMENTO: VR2 (2M "A") as a rheostat into C10 (0.33 µF), up to 0.66 s a time constant; TR1 (2SK30A) shorts it
  when not gliding, about 500 ohm, 0.17 ms. `sh101v_note_on(..., glide)` says which.
- TUNE: VR9 (100k B) across ±2.5 V about the bus, through R90 4.7M into IC12b's R89 100k: ±64 cents.
- IC12b sums the modulation into the exponential converter: VCO MOD (VR11 100k "A" into R1 150k, against R3 100k: up
  to 2/3 octave a volt of the MODULATOR), the bender's VCO (VR4 100k B into R4 100k: an octave a volt) and its LFO
  MOD (§16). R89 100k with C35 680 pF puts a 2.3 kHz pole on all of them (`kC35`).
- The lever: `sh101v_bend()` takes -1..1; at its ends IC3b gives `bendVolts`, 1 V by default (the lever's travel is
  not printed), so the bender's VCO at full bends an octave.

Checked: 44 notes (keys 29 to 89, every range), the saw's fundamental within 0.001 cent of
`a4 x 2^(kcv + range - 2.75)`, 21.8 Hz to 5.6 kHz.

## 12. The VCO and the sub-oscillator

- The CEM3340 (IC13): exponential converter, then a saw from 0 to 10 V (pin 8), trimmed to a volt an octave (VR6);
  the model takes its law as exact (`a4 x exp2(...)`).
- Pulse: the chip's comparator is high while half the saw is below pin 5. TR24 inverts it with R92 68k to the rail,
  so the SH-101's pulse is low from the saw's reset until the saw reaches twice pin 5, then high: Thevenin 14.4 V
  through 68k high, about 0.01 V low (TR24 saturated).
- The sub: TR41 (R179 220k / R180 33k) clocks IC17, a 4013, at each reset of the saw. Q1 is an octave down; Q2,
  clocked by Q1, two. Each output drives 14.4 V or 0 V through R181 / R182 47k. SUB OSC (S5): 1 OCT square, 2 OCT
  square, or 2 OCT pulse, where D38 / D39 (cathodes joined at the contact) give the higher of Q1 and Q2 less a diode:
  a 25 % pulse two octaves down. VR15's bottom is drawn on the bus symbol, as the other mixer sliders'; with it on
  ground the pulse mode would be about 4 dB louder and the squares would only shift in DC.
- Band-limited edges: the voice sums the mixer's currents (§15), and every step in them - the saw's fall, the pulse's
  edges, the sub's flips - is smoothed by a residual: an integrated cubic B-spline less the step, over four samples
  (`blep_residual()`, `blep_add()`), at the step's fraction of the sample. The output is two samples late for it.
  Pin 5 moving past the phase between samples is taken as a step at the start of the sample.

Measured on the saw, pulse (30 %) and sub at full, through nothing else: the largest component that is not a harmonic,
below 20 kHz, is -82 to -89 dB under the strongest harmonic at 2.1 to 6.3 kHz (the same edges unsmoothed: -23 to
-32 dB). The whole voice with the filter open reaches -58 to -66 dB at 1-3 kHz notes on 2': the filter's and the VCA's
tanh making harmonics above Nyquist, which a 96 kHz step does not band-limit.

## 13. Pulse width

S4 picks what feeds the top of PULSE WIDTH (VR12, 100k B, its bottom on the bus): LFO (the triangle through R176 82k,
with R177 150k from the rail), MAN (R178 120k from the rail) or ENV (R190 18k from the ENV line). The wiper drives TR25,
a follower (Vbe 0.55 V), into R96 100k to pin 5, with R94 + VR4 to ground; VR4 is trimmed so the slider at 0 gives a
square, which makes R94 + VR4 128k. C37 (.01 µF) on pin 5 smooths it, 0.56 ms.

| | duty, high |
|---|---|
| PULSE WIDTH 0 | 50 % |
| 0.5, MAN | 26 % |
| 1, MAN | 2.0 % |
| 1, LFO | 50 % down to 0.7 % |
| 1, ENV | 50 % down to 0.9 % |

## 14. Noise

TR23's reverse-biased junction (a selected 2SC945) is the source, amplified by TR22 (R83 47k, R85 470k collector
feedback, a 2SC1815GR), into C31 .01 with R87 47k to the bus, then IC12a, gain 1 + R86 220k / R88 10k with C32 240 pF
across R86. TR22's output resistance with R87 on C31 puts a pole at 1.08 kHz (`tr22_pole()`); C32 a shelf from 3.0 kHz
down to unity gain. White noise through those two (`noise_shape()`).

The level: the service notes give none. NOISE at full is set to the saw's level at full through the mixer: the saw's
2.887 V rms through R111 against the noise's R109 (`NOISE_RMS_V`, 0.921 V rms at IC12a). The gain is found at init
from the shaping's own impulse response, so it holds at any rate.

Measured (10 s, IC12a's output, re 100 Hz): 0.923 V rms; -0.6 dB at 300 Hz, -3.4 dB at 1 kHz, -12 dB at 3 kHz,
-29 dB at 10 kHz, -39 dB at 20 kHz.

## 15. The source mixer

SAW (R111 470k), PULSE (R110 680k), SUB (R112 820k) and NOISE (R109 150k), each slider 100k B from its source to the
bus, all into pin 2 of the IR3109, whose 68k (R114) makes the current a voltage at stage 1. C45 (10 µF) couples it:
a high-pass on the summed current with the mixer's own conductance, about 0.2 Hz. At full, alone: the saw is 1.45 V
peak to peak at stage 1, the pulse 1.0 V and the 1 OCT sub 0.8 V.

## 16. The bender

The lever (§11) and the grip: pushing the lever forward is LFO MOD. The triangle reaches TR2 (a 2SC1583 pair) through
R13 100k / R7 2.2k, about ±0.11 V, so the pair's tanh shapes it a little. Its tail current is TR3's, through R25 68k
from the bender's C9 (0.47 µF), which charges through R22 1M while the grip is pressed (fade-in about 0.2 s, held near
5 V where TR3 saturates) and empties through R27 100 ohm when released. IC2a's output is about ±1 V at full
(`grip_step()`). The LFO MOD pot (VR6, 100k "A", loaded by R2 150k and R184 220k) sends it to the VCO (through R2)
and the VCF (through R184). `sh101v_mod_wheel()` is the grip: 0 released, above 0 pressed, and its value scales the
depth.

## 17. The VCF's control

IC18b sums, through its R192 33k, every control into one voltage, which R128 4.7k, R127 5.6k || (R126 1.8k + TH1, a
1k thermistor) and R125 820 divide into pin 9 (0.111, `pin9_share()`); -19 mV at pin 9 is an octave up. IC18b is an
IR9022, its output 2 V inside its supply: -3 to +7.4 V about the bus.

- FREQ: VR17 (100k B) from +15 V to ground, the wiper into R186 200k; R187 680k from +15 V; the KYBD path's offset.
  FREQ alone, KYBD at 0: the stage pole runs from 1.3 Hz to 28.8 kHz (the specification's 10 Hz-20 kHz range).
- ENV: VR19 (100k B) into R189 100k: at full, 10.0 octaves at the envelope's peak.
- MOD: VR20 (100k "A") into R191 100k: at full, ±4.9 octaves with the triangle.
- KYBD: the KCV through VR8, a rheostat, then VR21 (100k B) to TR42 (Veb 0.62 V) into R193 150k. VR8 is trimmed (the
  service notes' adjustment, an octave of the filter for an octave of the keyboard) so that KYBD at full is an octave
  a volt: VR8 is 0.78 of its value.
- The bender's VCF (VR5 into R185 100k) and LFO MOD (§16, R184 220k).

Checked, the filter singing at full RES with the mixer off, KYBD full, FREQ at half, keys 36 to 84: 161.9, 324.0,
648.7, 1300 and 2609 Hz; each octave of the keyboard is 1.2, 1.9, 3.2 and 6.1 cents over an octave of the filter.
The singing stands 1.6-2.4 % above the stage pole: the stages' tanh at the singing's level.

## 18. The envelope's trigger

S7 (ENV TRIG):

- GATE+TRIG: a new key while one is held drops the gate for 1 ms (TRIG), so the envelope attacks again from where it
  was. A key with nothing held attacks as in GATE.
- GATE: a key held over (legato) does not retrigger.
- LFO: the envelope's gate is the key's gate while the MODULATOR's square is low (its rising half), so a held key
  repeats at the LFO's rate; a new key restarts the LFO from the bottom of the triangle (CLK RST). Which half of the
  square opens it is not settled by the scan.

The VCA's GATE mode (§8) follows the key's gate, not the trigger.

## 19. The output

`sh101v_sample()` returns IC15's output (the BA662's buffer, R140 47k): 1.0 is 3 V there (`OUT_UNIT_V`). With the
filter open and RES at 0: the saw alone at full peaks at ±0.44 (0.25 rms); saw, pulse and sub ±0.77; all four sliders
full ±1.02 (0.51 rms); with RES full on top, ±1.8.

## 20. Checks and cost

An offline harness renders the voice and checks it; the numbers are in the sections above:

- pitch (§11), the pulse width and the sub's modes (§12, §13: the sub's spectra have the odd harmonics of a square at
  a half and a quarter of the pitch, and a 25 % pulse's missing every fourth), the LFO's rates against the closed form
  and a netlist (§9), the noise's level and spectrum (§14), the filter's tracking (§17), the envelope's times against
  C59's RCs (attack, decay and release at both ends and half travel, within a sample), the portamento's time constant
  against VR2 x C10;
- a minute of random panels, notes, bends and grips, then a minute of silence: no value that is not finite, no
  subnormal anywhere in the voice's state (the envelope's release, the diodes' node and every one-pole follower snap
  to their targets);
- cost: about 2-2.7 % of one core of the development Mac at 96 kHz (210-280 ns a sample).

## 21. The VCF's own envelope (2026-12-21)

Ours. The voice has two envelope circuits, `env[0]` and `env[1]` (§7); the instrument drives both from the ENV
sliders. With `vcfOwnEnv` set, `env[0]` takes the panel's `fAttack`..`fRelease` instead and drives the VCF's ENV
input alone; `env[1]` keeps the ENV sliders for the VCA and the pulse width's ENV source. Both are the same circuit
with the same law, so Own with the same settings as the ENV plays as Shared.

## 22. Master Tune and Bend Range

`sh101v_tuning()`: A's frequency (440 Hz on the board) and the bender's reach. The lever's swing at full Bend VCO
is the board's octave (§16: 1 V into 1 V/oct); `bendScale = semitones / 12` scales it, so 12 is the hardware.

## 23. Osc Reset

Ours. With it on, a note that starts from silence (no gate held) resets the VCO: the saw from its foot, the pulse
low and the sub-oscillator's dividers cleared, so every such note starts on the same phase. The jump from where the
waveform was is band-limited like any other edge (§12), so the reset does not click beyond the step itself. A
legato note keeps the phase.

## 24. A slide

`sh101v_slide()`: the voice glides to a key over a time of its own (`slideTau`) without new gate or trigger, the
envelopes left running. It replaces the portamento's time for that one move; the next `sh101v_note_on()` returns
to the portamento's.

## 25. Accent

Ours, for 101Alike's TB-303 Accent. `sh101v_accent()` sets the next note's amount and whether it is accented. An
accented note charges a sweep towards the ENV's level, rising in 47 ms and falling in 250 ms (a TB-303's accent
sweep, roughly), which adds up to `amount x 1.5` octaves to the VCF's control, and lifts the output by
`1 + amount x level` (up to 6 dB at the ENV's peak). An unaccented note lets the sweep fall.

## 26. A voice at rest (2026-12-22)

`sh101v_rest()` silences a voice at once for a plug-in that has handed its note to another: the filter, the VCA and both
envelopes go to their states at power-on. What runs whether or not a note sounds keeps running: the VCO and its dividers, the
LFO, the noise, the pitch CV and the panel.

## 27. A voice asleep (2026-12-29)

`sh101v_idle()` steps the MODULATOR and its noise alone, and puts the panel's smoothed controls at their targets. The oscillator, filter and
envelopes stay as they settled.
