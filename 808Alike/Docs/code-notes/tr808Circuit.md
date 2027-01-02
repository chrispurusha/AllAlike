# tr808Circuit.c

The circuit voices: each instrument built from the TR-808's service notes and solved sample by sample by SynthLib's
circuit solver (`SynthLib/Docs/code-notes/circuitSolver.c.md`). The plug-in plays them in place of its other voices
when the CIRCUIT tab's Voice is Analogue. The bass drum, the snare, the three toms, the rim shot and the hand clap are
built (2026-12-20); the cowbell, the cymbal and hats, the claves and the maracas (2026-12-21, §20-§24). Every part is
as the service notes draw it; the part dials on the CIRCUIT tab act on them, the bass drum's and the toms' as ratios on
the drawn values, the snare's (Board and its ten parts) as values.

## 2. The bass drum's netlist

Service notes p.9, checked on a 300 dpi scan. Nodes in `tr808Circuit.c`'s enum, parts named as drawn.

- **Gate**: Q39 on the instrument's data line (R152 22k, R153 10k), and Q40 (PNP, emitter on the common trig, R154 10k,
  R155 4.7k). R154 is 10k from lot 6 on (22k before).
- **Attack**: Q41 (R157 8.2k, R158 2.7k) discharges C38 .1u, charged through R156 1M. Q42 follows C38 into R160 22k.
  Q43 (R159 100k) shorts R165 while it conducts. C39 .033u, D52 and R161 1M take the retrigger into the centre of the
  bridged T.
- **Pulse shaper**: C40 .015u in parallel with R163 100k, into R162 4.7k at IC12a's + input. D53 clamps it at -0.7 V.
- **Bridged T** around IC12a: C41 and C42 .015u, R167 1M from output to - input, R166 6.8k and R165 47k from the centre
  to ground.
- **Decay**: IC12b. R164 47k from the T's output, R169 47k in parallel with VR6 (500k B, a rheostat) and C43 33u,
  R168 22k at its + input, and R170 470k back to the T's centre.
- **Tone**: R171 220, then VR5 (10k C, a rheostat) with R172 10k across it, and C45 .1u to ground.
- **Level**: C47 .47u into VR4 100k, here a fixed load: the mixer holds the Level knob. Then C49, R177 82k, R176 100k,
  and Q44 as a follower (R173 6.8k to -15 V, C48 220p), C50 1u, R174 100k, R175 1k, into the mixer's 22k (R5).

Rails are +-15 V. Both op-amps are 4558s, swinging to 13.5 V.

## 3. The trigger

The common trig is a 1 ms pulse: about 4.3 V on a step without accent, up to about 14 V with full accent. The data line
is held at 5 V for 2 ms around it.

The plug-in's gate, a hit's strength, is taken as that trig in volts: 4.0 V is a normal step, and full velocity about
16 V. Above 4 V the gate is used as the trig, and the circuit's own law carries the accent.

Below 4 V the real circuit hardly fires: nothing under 1.5 V, and little until 2.3 V. A real 808 never trigs that low,
so a softer note plays a normal step with its output scaled, by a law for each voice (`kGainPower`, `kGainFloor`):

- **Bass drum**: the cube root of gate / 4.
- **Snare**: gate / 4 itself, so a 0.5 V gate plays 18 dB under a normal step.
- **Toms**: (gate / 4)^1.2: 0.3, 0.5 and 2.25 V give 0.046, 0.081 and 0.51 of a normal step.
- **Rim shot**: (gate / 4)^1.1.
- **Cowbell, cymbal and hats**: 0.56 + 0.44 gate / 4 (`kGainFloor`; the open hat 0.55), §20-§23.
- **Clap**: (gate / 4)^0.15, which hardly falls: 0.73 of a normal step's level at 0.5 V.

## 4. Asleep

A voice stops being solved once its output has stayed under 30 uV (-90 dB against the volts the circuits swing) for
0.5 s, and wakes on its next hit. It was 1 uV until the toms (2026-12-20): their noise gate's transistor closes
slowly, about 12 dB/s at the end, which left them awake past 4 s. Now the bass drum sleeps after about 2.1 s, the
snare 2.2 s, a tom 3.1-3.4 s.

The clap's is 2 mV (about -86 dBFS rms after its scale), and it sleeps about 2.1 s after a hit. Its noise leaks
through Q70 for a long time: C139 and C138 drain only through Q70's base, so the leak is still -100 dBFS 10 s on
(§17). Under 30 uV it never slept in a pattern.

## 5. Level

The jack's volts are scaled into the plug-in's output by one constant per voice, set on a normal step:

| Voice | Scale |
|---|---|
| Bass drum (`BD_OUT`) | 0.19 |
| Snare (`SD_OUT`) | 0.30 |
| Toms (`TOM_OUT`), the same for all three | 0.300 |
| Rim shot and claves (`RS_OUT`) | 0.505 |
| Clap and maracas (`CP_OUT`) | 0.1360 |
| Cowbell (`CB_OUT`) | 0.1377 |
| Cymbal (`CY_OUT`) | 0.0974 |
| Open hat (`OH_OUT`) | 0.0646 |
| Closed hat (`CH_OUT`) | 0.0827 |

## 6. Tune and pitch

The real bass drum has no Tune; the plug-in's is an addition to the board. It scales C41 and C42 together by
1.5 / (1 + x), x from 0 to 1, which moves the pitch linearly in hertz from two thirds of the centre's to four thirds.

At Tune's centre the drum settles at 49.5 Hz.

## 7. The glide (2026-12-20)

The drum's pitch falls in its first ~150 ms. The circuit gets this from Q43, which sits across R165 at the bridged T's
centre:

- **The attack.** While Q42 is off (5.35 ms from the trig: C38 recharging through R156), Q42's collector drives Q43's
  base through R159. Q43 saturates and shorts R165. The centre's resistance drops from R165 + R166 to R166, so the
  T rings x2.81 higher (the square root of 53.8k / 6.8k). This is the first short cycle, about 167 Hz.
- **The glide.** When Q42 comes back on, C39 drives the node behind D52 about 12 V negative. It recovers through R161
  over some 30 ms, pulling the centre negative meanwhile. That biases Q43's collector junction towards conduction,
  which shunts R165 and lifts the pitch until it lets go.

Q43, a 2SC945, conducts through its collector junction on the swing as well as on the offset. A louder hit therefore
holds the pitch up longer: at full accent it is still 50 Hz after ten cycles. Switching the junction off in a test left
almost no glide, so this junction is the mechanism. Whether a real 808 glides longer on accents depends on the real
transistor's reverse junction, which the model here only guesses at (Ebers-Moll, the same saturation current both
ways, BR 6). The transistor is kept as drawn.

Pitch per cycle (time:Hz) on a normal step, mid Tune:

| 15 ms | 33 ms | 53 ms | 73 ms | 94 ms | 114 ms | settled |
|---|---|---|---|---|---|---|
| 61.1 | 56.3 | 52.9 | 50.7 | 49.7 | 49.5 | 49.5 |

Cost: 5.1 % of a core while the drum sounds, 1.8 Newton iterations a sample.

## 8. The bass drum's decay (2026-12-20)

Decay, dB/s from -6 to -36 dB, on a normal step:

| Decay | 0 | 51 | 102 | 153 | 204 | 255 |
|---|---|---|---|---|---|---|
| dB/s | -466 | -168 | -87 | -53 | -34 | -22 |

VR6 is as drawn, a linear rheostat. With it at 0 only the bridged T's own damping is left. At Decay half and full the
drum falls to -20 dB at 0.30 and 0.87 s, and to -60 dB at 0.9 and 2.7 s.

When Q43 lets go of R165 at 5.35 ms, the bridged T's capacitors keep their charge through the change, so the T's
output grows x1.54 as its resistance rises (ngspice agrees).

## 9. The snare's netlist

Service notes p.9 (the "portion changed" box gives the later parts). Nodes in `tr808Circuit.c`'s second enum.

- **Gate**: Q45 on the data line (R180 22k, R181 10k) and Q46 (PNP, emitter on the trig, R182 10k, R183 4.7k), as the
  bass drum's. Q46's collector is S.
- **Lower resonator**, IC14a: S into its + input through R189 100k in parallel with C57 .0068u, R190 680 to ground.
  Bridged T: C58 from the - input to the centre, C59 from the centre to the output, R196 680 to ground, R197 820k from
  the output to the - input.
- **Upper resonator**, IC14b: S through R191, R192 220 to ground. C60, C61, R195 2.2k, R198 1M, as the lower.
- **Tone**: VR8 (100k B) between C63 .047u from the lower and R200 then C65 .047u from the upper. Its wiper goes
  through R204 100k into IC13a.
- **Snappy**: VR9 (10k B) from S, R199 1k below it. Its wiper drives Q47's base through R186 33k. Q47's collector is fed
  from +15 V through R193 100 and R187 330, C55 47u holding it. Its emitter charges C51 .47u. The envelope runs down
  R184 15k (C52 .1u) and R185 15k to node G (C53 .001u).
- **The noise gate**: D54 from G into Q48's collector (C54 .0027u), Q48's emitter on R188 100. Q48's base is biased by
  R194 2.2M from +15 V and takes the white noise through C56 .022u. The noise pumps C56 so that Q48 conducts only on
  its peaks, and each one pulls G down through D54: the envelope comes out chopped by the noise.
- **The noise's high-pass**: C66 .0018u from G, R201 22k bootstrapped from Q49's emitter, C67 .0018u to Q49's base (R202
  47k to ground). Q49 follows, R203 22k to -15 V, into IC13a through C69 .01u and R205 27k.
- **Mixer**, IC13a: R206 47k at its + input; R210 470k, C70 220p, and VR7 (Level) with C68 33u in its feedback. VR7 is
  fixed at 100k (the mixer holds the knob). R207 1k into the mixer's 33k.

The parts that changed between revisions (C58, C59, R196, R197, C60, C61, R195, R198, R191, R200) come from the
CIRCUIT tab's Board and part dials, through `tr808c_snare()`, in farads and ohms. With the Rev 2 parts the resonators
ring at 173.3 and 335.5 Hz.

The circuit's snappy shuts below Snappy 48: Q47 needs about 0.6 V from VR9. It grows faster than the tone with accent,
about 5 dB more at full accent, because its envelope passes through Q47's base junction and D54. With accent it also
opens at Snappy 0, since R199 leaves a twelfth of the trig on VR9's wiper.

Against ngspice (a sine in place of the noise) the jack is within 0.02 V rms of 0.27 from 3 ms on. The only difference
is the trig's edge, which ngspice takes in 10 ns and C57 differentiates.

Cost: about 10 % of a core while the snare sounds, twice the bass drum's. Q48 is biased on and Q49 follows, so two
transistors are always in the solve, and the noise keeps Newton at four iterations a sample. A voice wakes on any knob
or part change too.

## 10. The white noise

The noise generator (p.8: Q35's junction in breakdown, IC24a) is trimmed to 130 mV rms at TP4 (TM4). From lot 6, R130
1M has C202 22p across it, a pole at 7.2 kHz. Here it is a sum of four uniform random numbers (near enough Gaussian)
through that pole, scaled to 130 mV rms. It feeds C56 every sample.

## 13. The toms' netlist

The three toms are one circuit from page 9 of the service notes, with three sets of parts:

| | C73 | R225 | R224 | Ca | Cb | Cb2 | Ca2 | C72 | C74 | C75 | C81 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Low | .0068u | 4.7k | 1.5k | .056u | .012u | .047u | - | .039u | .047u | .018u | .047u |
| Mid | .0027u | 6.8k | 2.2k | .027u | .012u | .027u | .0082u | .033u | .033u | .015u | .039u |
| High | .0027u | 5.6k | 1.5k | .027u | .0056u | .022u | - | .033u | .027u | .01u | .033u |

- **The gate** is the bass drum's and snare's: 22k / 10k into a transistor, its collector through 10k and 4.7k into a
  PNP and R215.
- **The kick** goes through C73, D56 (anode to ground) and 22k into the bridged T's + input, across R225 to ground
  (R224 in parallel only for the conga).
- **The bridged T**: Ca from the op-amp's - input to the centre, Cb and Cb2 from the centre to its output (Ca2
  beside Ca on the mid tom), 820k from output to - input. The centre goes to ground through R231 1k and the Tuning
  pot's lower half, and to its upper half through two germanium diodes (1S188FM) back to back: a large swing turns them
  on, which lowers the pot's resistance and raises the pitch while the drum is loud (6.5 % at its first peak on an
  accent). An inverter (33k / 33k) and R230 820k from it back to the centre undamp the T.
- **The noise**: the noise generator's pink noise (page 8: R133 22k, C32 .039u, R132 22k, C33 .018u and a follower,
  fed with §10's white noise) through a transistor gate whose base is held by C72 and R218 2.2M, so the noise dies
  with C72 (to 0.6 V in about 0.4 s); C74, R223, R222 and C75 then shape it.
- **The mixer** sums the inverted tone (R233 100k) and the noise (R232 100k) through C81, gains it 470k / 47k with
  C83 .001u, and the LEVEL pot (at full), C82 33u, R238 1k and the mix's 33k take it to the jack.
- **The conga switch** takes out Cb2 (and Ca2), puts R224 across R225 and grounds the noise: about twice the pitch
  and no noise (the low conga 192 Hz). A hit marked alternate (`tr808c_hit()`) sets it, and the next plain hit clears
  it.

Against ngspice (a sine in place of the noise, 4 V and 16.3 V triggers): pitch within 0.5 Hz and decay within 1 dB/s
on all three toms and the conga, C72 within 1 mV, the noise gate within 4 mV.

Decay (the extra) multiplies the T's 820k and divides R231 and both halves of the Tuning pot, which keeps the pitch and
multiplies the T's Q; it multiplies R230 too (2026-12-21). Before that the undamping stayed as it was while the T's own
damping fell, and the two crossed: at x2 and over the tom rang on for good. Now the tail follows the factor (to -20
dB: x0.25 0.25, x0.5 0.49, x2 2.4, x4 4.5 times the default's) at every Tuning. A lower Q rings quieter for the same
kick (-12 dB at x0.25), so under x1 R233 is multiplied by the factor too, which holds the tone's level and leaves the
noise's. Tuning sets the pot's halves to 500 (1 - x) and 500 x.

Cost: 3.1-3.6 % of a core while a tom sounds, 1.2 iterations a sample.

## 16. The rim shot (2026-12-20)

The netlist is the service notes' p.9, the claves' parts left out (SW11 at RS), checked part by part on crops of the
300 dpi scan.

| Stage | Parts |
|---|---|
| Gate | R297 22k, R303 10k, Q59; R298 10k, R299 4.7k, Q60; R300 22k |
| Envelope | D61, R107 1k, C24 .47u; R108 10k, D63 into Q62's collector |
| Swing VCA | Q62, emitter grounded, R321 2.2M from +15 V to its base, C120 10u from the mix |
| 455 Hz | C111 .01u, R307 100k, D62, R301 47k, R302 10k; IC21's bridged T C116, C115 .0047u, R315 5.6k, R316 1M; R318 220k to the mix |
| 1.7 kHz | C114 .001u, R306 22k, D64, R310 33k, R311 10k; IC20a's bridged T C119, C117 .0022u (C118 .0022u across C117), R312 1k, R308 820k; IC20b inverts it, R314/R309 33k, and R320 22k to the mix, R317 10k to ground |
| High-pass | C121, C122 .0047u, R322 10k from Q63's emitter, R325 330k, Q63, R323 22k to -15 V: 589 Hz, Q 2.9 |
| Output | R324 150k (unprinted), C125 .01u, R326 10k, R331 47k, IC19a with R330 470k, C153 22p and C126 33u + LEVEL (VR16 100k, at full) |
| Mute | Q61 from C112 .022u, R304 47k to -15 V, pulls Q74's gate to -15 V; R305 1M, C113 .047u, R327 470k from the output |

Q74 (2SK30A-Y) is a conductance across C126 and LEVEL, set each sample from its gate a sample late: 2 beta (vgs - Vto),
Vto -0.9 V, beta 2.5 mA/V^2. A trigger shuts it, and it conducts again some 130 ms later.

Against ngspice (circuitSolver.c.md §5) with a real JFET in the deck, at a 4 V trigger: the gate, C24 and IC21 agree;
Q74's gate settles at -15.01 V against -14.996; the jack's peaks per 5 ms 1.807 / 0.711 / 0.146 V against 1.759 /
0.665 / 0.160, and its bands from 300 Hz to 20 kHz within about 1 dB. That needed the restart at the trigger's edges
(circuitSolver.c.md §6): before it, Q74's gate rang to -20.4 V.

IC21 through D62 decays in 3.3-4.7 ms, and the 1.7 kHz resonator in 2.3-2.4 ms. Q62's base clamps the mix, so the
swing VCA is open for about 17 % of the first 15 ms. The level is set in §5, soft hits in §3; the accent is the
circuit's own.

Cost: about 7 % of a core while a rim shot sounds, up to 32 iterations a sample at the trigger's edges.

## 17. The hand clap (2026-12-20)

Service notes p.9, checked on crops of the 300 dpi scan. Two circuits, solved one after the other each sample: the
envelope (`cpEnv`) and the sound (`cp.c`).

| Stage | Parts |
|---|---|
| Gate (in both) | Q28 (R103 22k, R104 10k), Q29 (R106 10k, R105 4.7k), R360 27k and R361 22k to -15 V |
| Pulse | Q69, D68, C143 1u, R362 330k: the trigger held about 30 ms |
| Comparators | IC23 (AN6912): C on the pulse against the ladder (R351-R353 4.7k, TM3 2.2k trimmer with R370 47k, R364 2.2k) with R350 1M and C140 .027u; B and A make the sawtooth with R355 2.7k, R354 5.6k, C141 .001u, D70, R365 82k, D71 and C144 .47u; D with R356 1M, C142 220p and R359 10k ends it |
| Q73 | R358, R357 68k, R367 330 onto C144; R368 470k, R371 15k |
| Exponential pair | Q72 and Q71 (PNP), R366 15k from +15 V, R374 10k, a diode, and the BA662's control pin, 450 ohms over -15 V |
| Noise | IC21b's band-pass: R332 27k with C127 1.8n, R333 10k, C129 and C128 4.7n, R334 100k |
| OTA | BA662 into an 82k load, its input from R372 39k / R382 1k off C136 .022u; IC22 buffers it, C150 .001u, R378 100k |
| Reverb | Q69 again, D69, C139 .018u, R348 1M, C138 .047u, R349 1M into Q70's base; the noise through R342 15k, R346 680 and C137 .033u; Q70 with R369 330, R200 10k to -15 V, R363 10k, C146 .018u, C152 4.7n, R376 47k |
| Output | IC19b, R373 47k, R375 470k, C149 220p, LEVEL (VR17 100k, at full) with C145 33u, R296 1k, the jack's 33k |

C140 is printed .0027 but the notes give the pulse as 30 ms, which needs .027. R200 is the late boards' change. C144,
the electrolytic the sawtooth recharges, is 0.40 uF, not the printed 0.47 (2026-12-20): see the timing below.

The AN6912's four comparators are open collectors: each a conductance to -15 V (`ePcG`), 0.02 S when its + input is
under its - input, off 0.5 mV the other way, set from the last sample's voltages, with a -2 mV offset. Inputs above
-1.5 V read as -1.5 V, the part's common-mode limit. The BA662 is computed between the two circuits: its control
current from the pair's node, (V + 15) / 450, and its output that current times tanh of its input over 2 Vt, into
82k. A trigger's edges restart the envelope's solve (circuitSolver.c.md §6).

The sawtooth slams C144 three times and D's window closes at 31 ms; the closing edge kicks Q73 and gives the last slam
and the long tail. With C144 as printed the bursts started at 0, 13.5 and 26 ms, which the owner heard as a clap not
quite right. At 0.40 uF they start at 0, 12 and 23 ms (2026-12-20).

TM3 is C.P. OFFSET, the service trim: through R370 47k into Q71's base, beside the accent's R362, it sets the floor
between the bursts and how much the accent adds, not their spacing (as this note said before 2026-12-20). It is 0.65
here (its wiper -9.75 V); trimmed lower, the clap accents harder and rings longer.

Against ngspice (circuitSolver.c.md §5), the comparators as voltage-controlled switches and the sound circuit fed the
same noise and OTA output: C144's slams at 1.46, 14.38, 27.33, 31.82 ms against 1.42, 14.18, 27.00, 31.80; C144, the
window and o14 within 0.2 V rms; the control current within 2 % except one slam a sample apart; the jack's rms 0.3789
V against 0.3769, within 0.5 % over each of 0-10, 10-40, 40-100 and 100-300 ms.

The level is set in §5, soft hits in §3. The accent is the circuit's own, +5.0 dB from a plain step (4.3 V) to a full
one (14.2 V). A hit falls to -40 dB in 236 ms.

Two parts no drawing has hold nodes still while every junction on them sleeps: OPEN_R from Q69's emitter to its
capacitor (in both circuits) and from the pair's diode node to -15 V. Without them the sleeping junctions woke and
slept each round, up to 120 iterations a sample.

Against the same solve at 768 kHz (2027-01-02, without noise, a 4.3 V and a 14 V trig): C143, C139 and C138 peak within
1 mV, and the slams land within 0.2 ms. Its diodes do not overshoot after a trigger's edge as the 909 clap's did; the
one sample's restart is enough here.

`tr808c_decay()` scales R368 and R371, C144's slow discharge, but the clap has no Decay extra yet, nor has the rim
shot (whose R316 it would scale).

Cost: about 9 % of a core while a clap sounds, 1 envelope and about 2 sound iterations a sample; it sleeps about
2.1 s after a hit (§4).

## 20. The cowbell (2026-12-21)

From the voicing board (service notes p.13), checked part by part.

- **The oscillators** are IC1's Schmitt inverters, each a resistor from output to input and a capacitor to ground. They
  are not solved: each is a square from 0 to 4.7 V, high for 0.48 of a period, its period 0.483 R C (the HD14584's
  typical thresholds at 5 V), its edges band-limited over two samples. TM1 and TM2 are trimmed for the notes' 1.85 and
  1.25 ms: 24.1k beside R44 150k on C6 .022u (540 Hz), 43.8k beside R45 100k on C5 .018u (800 Hz).
- **The narrowed trig**: IC2a takes the common trig through R19 100k, and through R18 3.3k, D1 and R20 15k, gains it
  1 + 100k/3.3k, and swings to 12.8 V on B1. A 4.3 V trig gives about 6.8 V, an accent clips.
- **The gate** is Q1 (22k / 10k from the data line) and Q5 on the narrowed trig, into C9 .47u through R122 1k and D2.
  R82 33k and C34 1u across C9 share its charge in about 10 ms, the notes' "abrupt level decay at the initial trailing
  edge".
- **Two swing VCAs**: each square through 33k / 2.2k and 10u into a transistor's base (470k from B1, 100 in the
  emitter), the envelope into each collector through 100k and a diode. The 10u couplings must sit where the squares'
  rectified drive leaves them, or the cowbell plays 12 dB down: `cb_settle()` runs the squares into it for 2 s at
  start.
- **IC2b's band-pass**: each VCA through 10k and .0022u into its centre, 2.2k to ground, .0033u to the output, .01u
  and 470k round the op-amp: about 860 Hz, Q 6.
- **LEVEL** (5k A, at full) divides after C75 and R116 8.2k, then .022u and 22k into IC6a's follower, R163 1k and the
  mix's 47k.

CB Tune is an addition to the board: it moves each oscillator by a ratio (x0.5 at 0, x2 at 255), and IC2b's four
capacitors by the inverse of the two ratios' geometric mean, so the band-pass moves with them (`tr808c_cb_tune()`). The
level rises 2 dB from Tune 0 to 255 (C76 and R117's 330 Hz high-pass stays).

A hit falls to -20 dB at 93 ms and to -40 dB at 243 ms. An accent lengthens it: to -60 dB of its peak in 390 ms from a
plain step, 410 at 6 V, 440 at 8 V, 460 at 14 V (2027-01-02). Levels: CB_OUT 0.1377 (§5). The accent adds 6.7 dB. A soft hit
keeps 0.56 + 0.44 gate/4 of a normal step's level, so it plays a 0.2 V gate at 57 %, which a real IC2a would not fire
(§3).

## 21. The metal source and its partitions (2026-12-21)

The cymbal and both hats take IC3's two bands of IC1's six squares (service notes p.13). Each of the three has its own
copy of the source, stepped with it, so its Tune extra (varispeed) moves its metal with it, and a sleeping voice costs
nothing. The squares are §20's: o1 and o2 the cowbell's, with its four part dials but without CB Tune (the cymbal and
hats do not follow CB Tune); o3-o6 at 0.483 R C from R43 220k / C4 .018u, R42 680k / C3 .01u, R41 560k / C2 .01u,
R40 560k / C1 .018u (523, 304, 370, 205 Hz). The six 120k into R53 1k are solved as one source, their mean x 1k/21k
behind 952 ohms, which is exact. IC3b is a bridged T at about 7.1 kHz (C11 .001u, R55 22k, C15 and C16 .0033u, R58
560, R59 82k), IC3a at about 3.4 kHz (C10 .0033u, R52 33k, C13 and C14 .0068u, R56 560, R57 82k). On a wake the source
runs 5 ms first, so the bands have rung up.

These voices are too large for one solve (the cymbal has 22 junctions and 28 capacitors, the solver 20 and 24) and
would cost more as one. Each is solved in parts, each part a circuit of its own, in signal order: the envelopes, then
the VCAs, then the output. A part takes another's node as a source: the same sample's where it runs forward, the
sample before's where a VCA loads its envelope back (through 22-39k into 1.5n, 3-6 samples' time constant, so the
sample's delay stays stable). The solver takes eight inputs since (it took four; circuitSolver.c.md §10).

Each gate is the cowbell's (§20: 22k / 10k, an NPN, 22k, a PNP on the narrowed trig with 4.7k), each envelope part has
its own IC2a. Each swing VCA is a transistor whose base the band reaches through .022u, biased by 1M + 1M from B1,
with 100 in its emitter, and whose collector the envelope reaches through a diode.

Cost. The swing VCAs swing in and out of conduction with the band, so Newton takes 4-5 iterations a sample there; their
tolerance is 100 uV (`METAL_TOL`, `tol` in the solver; 10 uV elsewhere), worth about 8 %. Between hits an envelope
only falls, so a VCA part whose output has stayed under 0.1 mV for 5 ms is no longer solved until the voice's next hit
(`part_step`). With a hit every 250 ms: the closed hat 7 %, the open hat 11 %, the cymbal 21 % of a core; all eleven
voices in a dense soak 95 % (2026-12-21). The first set of Newton changes tried (a fresh Jacobian from the second
iteration) gave 10 % and was not kept.

## 22. The cymbal (2026-12-21)

- **Envelopes**: the gate (Q2/Q6, R83 22k) drives Q19 through R84 10k, fed from C35 47u behind R86 and R85 100, and
  its emitter charges three envelopes through D6, D7 and D8. The high band's: C38 1u, R87 22k and C37 2.2u, R94 39k to
  its VCA. The middle's: C40 1u, R88 33k and C39 .47u, R90 33k. The low band's: C41 1u, drained by R93 470k and DECAY
  (VR2 2M B, a rheostat), followed by Q20 into R105 33k, C45 2.2u and R104 22k, and through R92 33k / R89 10k and R91
  33k onto the middle's. Q19's emitter meets only junctions, so 10M holds it to ground while they sleep, or the solver
  never sees Q19 forward.
- **VCAs and high-passes**: Q16 and Q17 on the high band, Q18 on the low. The high band through C47 .0015u, D5, C36,
  then C49 .0033u / R106 6.8k and IC5a's Sallen-Key (.001u, .001u, 18k, 18k, gain 1 + 39k/22k); the middle through
  C50, D11, C43, then IC5b (gain 2). The low through D12, then C48 and C59 .0015u, R124 22k bootstrapped, R127 82k and
  Q25 (R126 22k to -15 V), then C58 .01u, R123 100k, C57 .0033u and R121 10k.
- **TONE** (VR4 20k B): its wiper grounded, 20k x Tone from IC5a's side to ground, 20k x (1 - Tone) from R125 2.2k on
  the others'. R119 22k and R129 15k into C90 .01u and IC6b: 470k, 220p and LEVEL (VR6 100k A, at full) with C78 33u
  in its feedback, R166 1k, the mix's 47k.

A hit falls to -20 dB at 244, 512 and 785 ms with Decay at 0, its centre and 255. CY_OUT 0.0974 (§5); the accent is the
circuit's own.

## 23. The hats (2026-12-21)

- **The open hat's envelope**: the gate (Q3/Q7) feeds R131 22k / R130 10k to Q21 and R135 10k to Q24, which charges
  C62 .47u from the local rail (R136 100, C61 47u) through R137 470. R139 1M leaks it; Q29 buffers it (R140 33k, R143
  33k) into the VCA through R144 33k.
- **DECAY** (VR3 2M B, a rheostat) is a timer: Q21 empties C60 10u at the trigger, C60 charges through VR3 and R132
  100k from B3, and at a V_BE Q22 (R133 10k) empties C62 through R134 100k. Decay sets when the fall starts.
- **The choke**: the closed hat's envelope turns Q23, beside Q22, on through R173 330k. The open hat's part takes that
  envelope from the closed hat's, solved first in the same sample.
- **The closed hat's envelope**: its gate (Q4/Q8, R13 22k) through R141 33k to Q28, which charges C63 .47u through R138
  470 from its own copy of R136 and C61 (on the board the two hats share them), into the VCA through R142 33k. Its
  Decay extra multiplies C63.
- **VCAs, high-passes, outputs**: Q27 / Q30 on the high band, then a bootstrapped high-pass (the open hat's .0015u, the
  closed hat's .001u; 2.7k, 68k, Q26 / Q31 with 22k to -15 V), 470p into IC7a through 39k / IC7b through 33k (470k,
  220p, LEVEL 100k A at full and 33u), 1k, and the mix's 56k / 47k.

The closed hat falls to -20 dB at 46 ms; the open hat at 89, 408 and 552 ms with Decay at 0, its centre and 255.
OH_OUT 0.0646, CH_OUT 0.0827 (§5); soft hits as §3.

## 24. The claves and the maracas (2026-12-21)

The board's SW11 and SW12 turn the rim shot into the claves and the clap into the maracas. Here each is a circuit of
its own beside the voice it replaces, played by the alternate keys (75 and 70, General MIDI's claves and maracas), so
the two can sound together; the pair shares the voice's level, pan and output scale (`RS_OUT`, `CP_OUT`) and its
soft-hit law (§3).

- **Claves** (`cl_build`): the rim shot's gate, Q61 and Q74's mute and IC19a, as §16. The rim shot's envelope (D61,
  R107, C24, R108, D63, Q62) and IC21's input (C111, R307, D62, R301, R302) are kept, as they load t during the
  trigger; IC21 itself and Q63 are left out, as nothing of theirs reaches the output at CL. IC20a's bridged T without
  C118, R313 from IC20b into its centre: 2524 Hz (the notes' 2500), straight into IC19a through R319 220k.
- **R313**: the printed 390k makes the loop grow until it rails; 420k decays over about 66 ms, 450k 19 ms, 500k 10 ms
  (-22 dB at 25 ms, the notes' table's "decay 25 ms"), 680k 4.5 ms. 500k, as the notes' table asks. Part tolerances
  decide on a real board.
- **Maracas** (`ma_build`): the clap's gate without its R360/R361 (SW12 moves Q29's collector), D67 into C135 and R345
  (15 ms), Q67, R341 and D66 into C134, Q66 drawing through R337 from x; the white noise through R335 and C130
  modulates Q65, whose current reaches x through D65; C131 and R338, Q68's bootstrapped high-pass (about 10.6 kHz,
  C132, C133, R339, R340, R347), C151 and R377 into IC19b as the clap's. x, Q65's collector and the gate's output meet
  only junctions and capacitors, so each has 1 G to ground.
- **Sleep**: Q65's noise leaks about -100 dB to the jack between hits, so the maracas sleep under the clap's floor
  after 50 ms quiet (`MA_QUIET_S`).
- **No Decay**: the plug-in has no Decay extra for the rim shot or clap, so neither takes one. IC20a's bridge (R308)
  is not the one to scale: x2.5 turns the loop into an oscillator.

The claves fall to -20 dB at 26 ms and -40 dB at 44 ms; the maracas to -20 dB at 27 ms, 38 ms accented. Across
velocity the claves sit 1.5 dB under the rim shot (the table's 2.5 against 3 Vpp: 1.6). Cost with a hit every 250 ms:
the claves 5 %, the maracas 7 %.

## 25. Asking whether a voice still sounds (2026-12-21)

`tr808c_awake()` answers whether a voice (or, with `alternate`, the claves, maracas or conga on its key) is still
sounding: whether `tr808c_sample()` would do any work for it. A caller rendering a hit ahead of time runs the voice until
it falls asleep, and one that plays such renders can tell whether the circuit's own voice is still ringing.

## 26. One noise source, stepped once a sample (2026-12-21)

The board has one white-noise generator feeding the snare, toms, clap and maracas. Until 2026-12-21 each voice that drew
noise stepped the generator and its R130/C202 pole itself, so when two or three of them sounded together the pole ran
two or three times a sample and the noise each heard came out brighter and different from a voice heard alone. Now
`tr808c_frame()` steps it once a sample, before the voices, and each voice reads `noiseNow`, as the 909's circuit does
(`tr909Circuit.md` §1). A caller must call it once a sample while any voice may sound, or the noise stands still.

## 27. Sounding, and settled (2026-12-22)

`tr808c_sounding()`: awake and over its floor within the last 30 ms, longer than half a cycle of the lowest drum or the gaps in the
clap. `tr808c_settle()` puts every voice to sleep with its quiet time run out, so that a value set later wakes it for one sample, not
half a second.

## 28. In OneShot (2026-12-23)
`tr808c_init_bass()` builds the bass drum and nothing else, for OneShot's Drum source, which then uses only voice 0.
