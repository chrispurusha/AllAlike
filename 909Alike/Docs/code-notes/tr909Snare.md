# tr909Snare.c

The snare drum, solved from the TR-909's service notes (voicing board, p.11, the top left: grid P-R 1-12) by
SynthLib's circuit solver (`SynthLib/Docs/code-notes/circuitSolver.c.md`), sample by sample at 96 kHz. Devices and
the noise generator are those of `tr909Circuit.md` §1, plus the 2SD1469 (§2). Built 2026-12-21.

## 1. Eight parts, in signal order

Every sample solves these in turn, each a circuit of its own. What a part takes from a later one is that part's
value from the sample before; every such path enters a transistor's base through 22k-1M, or is a node the later part
barely loads, so it stays stable.

| Part | Holds | Takes from |
|---|---|---|
| `line` | TRIG, Q39, Q40 and the PULSE line; D56, C66 (ENV1), TUNE and the V_DD divider; D62/D63 into R275/R274 | the VCOs' comparators and Q44/Q45's bases |
| `vco[0]`, `vco[1]` | IC37 / IC38 with IC36's inverters, R261 / R264, C69 / C71, Q44 / Q45 | `line` |
| `gate` | Q41 and the gated accent; ENV2 (C82, C79), ENV3 (C83, C70), ENV5 (C73); Q46, Q49 | `line`; the VCAs' bases |
| `hold` | Q42, C68, D60, ENV4 (C67, D59), TONE, R254, R297 | `line`; Q48's base |
| `noise` | R286/R285, C85, R302, IC40a's low-pass and IC39a's high-pass (§4) | the generator |
| `snappy` | C80/R299/R298 into Q48, R278/R279 into Q47, Q43, IC39b with SNAPPY and C77 | `noise`, `hold`, `gate`, `line` |
| `out` | the shapers' 1.5k / 2.2k, R289 / R303, Q50 / Q51, C78, R294, IC40b with LEVEL, R503, C502, the jack | everything above |

The first version had the trigger, the line and both VCOs in one circuit: every comparator flip rebuilt a
37-unknown matrix, and that alone cost 7% of a core. Apart, a flip rebuilds an 11-node one.

Eight circuits make `tTcSnare` about 770 KB: keep it in static or allocated memory, never on a stack.

## 2. The accent and the envelopes

- IC34b makes (1 + 10k/4.7k) x the accent DAC, clipped at the M5218's 13.5 V; IC34a makes -0.1 x that, for R254.
  Both are computed, not solved: nothing loads them enough to matter.
- Q41 (R257 100k to D58, D58 to Q39's collector) passes the accent onto the gate line while Q39 conducts. The line
  charges ENV2 (D67, C82 0.047u; R295 220k, C79 0.01u, R293 220k to Q51), ENV3 (D68, C83 0.1u; R291 220k, C70 4700p,
  R290 22k to Q50) and ENV5 (D64, C73 470p, R280 220k to Q47).
- Q46 and Q49 (R281 / R292 100k from PULSE, R282 / R296 22k) hold C70 and C79 at ground for the trigger, so the drum
  VCAs stay shut until it ends, while ENV2 and ENV3 charge. Q43 does the same for Q47's base.
- Q42 (R256 1M, C68 6800p from the accent, D61 to Q39's collector) charges ENV4 (C67 0.47u) through D60, and stays on
  after the trigger while C68 lets its base rise: ENV4 climbs at about 3 V/ms. TONE (VR7 500k B) and R254 drain it
  towards IC34a; D59 clamps it at a diode below ground; R297 220k takes it to Q48.
- The 1SS133's reverse leakage (about 11 nA at 13 V) is a 1G resistor across D58, D61 and D60, and the gate line has
  1G to ground. Without them Q41 and Q42's bases and the line float and the solver has no answer at rest; a shunt to
  ground instead would turn the PNPs on.
- The gate line and Q42's collector meet only junctions. 12 pF and 8 pF there (a collector and three diodes, a
  collector and one) give Newton a finite step where the junctions cross over; without them those parts took up to
  92 iterations on a sample.
- Q47 and Q48 are 2SD1469s: Is 50 fA, beta 260 (rank R, 180-390), reverse beta 50, the last from the data sheet's
  6 mV saturation at 1 mA / 0.1 mA.

## 3. The trigger, the rails and the two VCOs

- TRIG (the 4174 latch's 5 V for one 2 ms scan, through its 600 ohm and R239 22k, R242 10k) turns Q39 on; Q39 pulls
  Q40's base (R244 10k, R246 22k) and Q40 lifts PULSE to +15 V through R245 100. PULSE carries the three mutes'
  dividers (122k / 3) and R258 / R267 1M to Q44 / Q45.
- ENV1: D56, R247 47k into C66 0.01u, drained through R248 470k. V_DD is IC35a's follower of the divider R287 100k,
  TUNE (VR6 10k B), R284 10k, with R249 100k from the wiper and R248 from ENV1; IC35b makes V_SS = -V_DD. At rest
  V_DD is 1.875 V at TUNE's centre; the trigger lifts it to 4.1 V and it falls back as C66 drains, which bends both
  pitches down over the first 20 ms.
- Each VCO: a comparator (IC37a / IC38a, +-14 V lightly loaded) with R260 / R262 100k, thresholds at about +7.0 V
  and -3.8 / -4.7 V on the triangle; IC36's three paralleled inverters, swinging between V_DD and V_SS through
  about 200 ohm (three 4069UB channels at these supplies, an estimate), into R261 / R264 47k and the integrator
  IC37b / IC38b with C69 0.01u / C71 6800p. Q44 / Q45 (R263 / R268 10k) empty the capacitor while PULSE is high, so
  every hit starts both triangles from the same place.
- The inverters are a comparator op-amp whose swing is V_DD. The swing is a source's value, which the solver reads
  every step, so it follows V_DD without a rebuild. R259 / R270 and the inverters' input clamps are left out: their
  current is IC35's to supply.
- During the trigger, D62 / D63 and R275 / R274 10k pull each comparator's (+): that part sits in `line`, each VCO
  taking the far end as an input, and the comparator's output comes back as half its volts through 50k.
- CIRCUIT's dials scale C69 and C71 (`tr909sd_parts()`): x1.065 on C69 lowers VCO1 at TUNE's centre from 180.7 to
  174.2 Hz; x0.8 / x1.2 on C71 moves VCO2 from 264 to 329 / 216 Hz.

As built (velocity 80; the triangles' zero crossings 30-300 ms; the strongest line 2-20 ms):

| TUNE | 0 | 64 | 128 | 192 | 255 |
|---|---|---|---|---|---|
| VCO1, Hz | 121.2 | 151.3 | 181.0 | 211.0 | 240.0 |
| VCO2, Hz | 177.2 | 220.9 | 264.9 | 308.0 | 352.1 |
| VCO2 / VCO1 | 1.462 | 1.460 | 1.463 | 1.460 | 1.467 |
| VCO2 re VCO1 at the jack, dB | -11.3 | -11.1 | -10.7 | -10.9 | -10.9 |
| first 20 ms, Hz | 175 | 215 | 242 | 257 | 286 |

The drum's decay (below 1 kHz, SNAPPY at 0) to -20 / -40 dB: 60-65 / 135-160 ms across TUNE and velocity.

## 4. The noise, its filters and the snappy

- The generator's 0-15 V through R286 10k / R285 3.3k, C85 0.015u and R302 220k into IC40a's Sallen-Key low-pass
  (R301, R300 22k, C84 220p, C81 3300p: 8.5 kHz, Q 1.94), then IC39a's high-pass (C76, C75 2200p, R276 6.8k, R277
  47k: 4 kHz, Q 1.31). The filters are linear and solved at twice the rate, which keeps the trapezoidal rule's
  warping of the 8.5 kHz peak small.
- Path A: IC40a's output through C80 0.022u, R299 4.7k onto R298 47 ohm, Q48 opened by ENV4. Path B: IC39a's output
  through R278 2.2k onto R279 47 ohm, Q47 opened by ENV5. Their emitters meet at IC39b's virtual ground; SNAPPY
  (VR9 10k B, a rheostat) and C77 10p are its feedback. Its output stays under 4.2 V at every setting, so it is
  solved as a linear amplifier.
- When the snappy's output has stayed under 0.1 mV for 5 ms with ENV4 and ENV5 under 0.4 V, `hold`, `noise` and
  `snappy` stop until the next hit: the difference from running them is under -86 dB of the peak.

As built (velocity 80; above 2 kHz): the snappy's decay to -20 / -40 dB by TONE 0 / 64 / 128 / 192 / 255: 85/100,
135/155, 170/200, 190/230, 205/260 ms; SNAPPY does not move it. Its level 20-60 ms after the hit, re the first 50
ms' rms, by SNAPPY 64 / 128 / 192 / 255: -17.4 / -11.7 / -8.6 / -6.7 dB at TONE 0, -16.2 / -10.5 / -7.5 / -5.6 dB
from TONE 64 up. Above 16 kHz the output falls away (§5).

## 5. The shapers, the drum VCAs and the output

- Each triangle goes through R283 / R305 10k into a diode pair to ground (D65/D66, D69/D70), and from there through
  R288 1.5k / R304 2.2k onto R289 / R303 47 ohm, the collector of the VCA Q50 / Q51 (2SC2603(S)), whose base is fed
  from C70 through R290 22k / from C79 through R293 220k. The emitters meet at IC40b's virtual ground with the
  snappy (C78 0.47u, R294 47k); LEVEL (VR8 50k B) is at full. Then R503 1k, C502 0.01u and the jack's two 12k: a
  15.9 kHz low-pass.
- The shapers' node is solved on its own, a one-node Newton outside the solver, against the VCA collector's value
  from the sample before (47 ohm to ground, so it barely moves). That halved `out`'s iterations and is closer to a
  tightly solved circuit than the shapers inside it at the tolerance of §8 (-80 against -66 dB).
- The VCO tones leak through the shut VCAs for seconds. The voice sleeps once the jack has stayed under 0.25 mV for
  0.3 s, about 3.7 s after a hit, and a hit on a sleeping voice differs from the first after start-up by -80 dB.
- Start-up: each part's operating point in signal order, from the inputs the parts before it give, then 50 ms run
  in. The jack is silent from the first sample. A change of a knob or a CIRCUIT dial wakes the voice so the circuit
  settles to it; an unchanged value does not.

## 6. Velocity and accent

The step's gate (0-36.5) sets the accent DAC's code, gate x 63 / 36.5; a normal step is code 21, 1.67 V. From code
21 up the DAC drives IC34b as the circuit does; IC34b clips at 13.5 V above about code 54, so the loudest hit is
7.7 dB over a normal one (6.6 dB at code 47). Below code 21 the circuit is driven at code 21 and the output scaled
by (code / 21)^1.1, which follows the level the circuit itself gives at those codes to within 0.4 dB from code 2.8
to 16 (1.8 dB under it at code 1.4).

As built, rms over the first 50 ms re velocity 80 (`kTr909Velocity`'s gates): velocity 10 -26.1, 20 -19.4, 40 -12.8,
60 -5.7, 70 -2.4, 90 +2.8, 100 +5.0, 110 +6.6, 127 +7.7 dB.

## 7. Level

`SD_OUT` 0.1223 scales the jack's volts to the engine's units: velocity 80's rms over the first 50 ms is 0.1497
(-16.5 dB), the level the engine gives this voice. The first 50 ms have a DC of -0.50 x their rms, the VCAs' base
current stepping in as the trigger ends. A velocity 127 hit peaks at 1.07.

## 8. Cost

`out` is solved to 0.1 mV (`OUT_TOL`) instead of the solver's default, which is -90 dB from the tight answer and
saves a third of its iterations; looser tolerances elsewhere cost more accuracy than they saved. Iterations a
sample: `line` 1.34, each VCO 0.47, `gate` 0.48, `hold` 1.04, `noise` none (linear), `snappy` 2.0-2.2, `out` 1.0.

On an M-series core at 96 kHz: about 10.2% with a hit every 0.5 s, 12.9% with one every 0.25 s, 5.8% with one every
5 s (the voice asleep a quarter of the time); each part carries about 1% of fixed cost whatever it holds. Start-up
4-7 ms.
