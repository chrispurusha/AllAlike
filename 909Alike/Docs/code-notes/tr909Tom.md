# tr909Tom.c

The low, mid and high toms, solved from the TR-909's service notes (voicing board, p.11) by SynthLib's circuit solver
(`SynthLib/Docs/code-notes/circuitSolver.c.md`), sample by sample at 96 kHz. Devices and the noise generator are
those of `tr909Circuit.md` §1. Built 2026-12-21. Designators below are the mid tom's unless said.

## 1. One circuit, three sets of capacitors

The three toms are the same circuit: three VCOs (IC21-style integrator and comparator, reset by Q30), VCO1 through a
clipper (Q23, C38) and VCO2/VCO3 through plain diode shapers into three VCAs (Q26, Q27, Q28), three envelopes, and
a share of the TOM NOISE circuit into VCO3's VCA. Every resistor is the same in all three; only these differ:

| | VCO1 / VCO2 / VCO3 | clipper | ENV1 | ENV3 | ENV2 (both) | jack's pan pair |
|---|---|---|---|---|---|---|
| low | C18 22n, C19 33n, C20 12n | C24 0.01u | C22 0.22u | C25 0.056u | C21, C23 0.68u | R507 8.2k, R508 15k |
| mid | C32 18n, C33 27n, C34 10n | C38 6.8n | C36 0.15u | C39 0.056u | C35, C37 0.47u | R510, R511 12k |
| high | C97 15n, C102 22n, C103 8.2n | C101 5.6n | C99 0.15u | C106 0.047u | C98, C100 0.47u | R513 15k, R514 8.2k |

`tr909tom_parts()` scales the three VCO capacitors from these values, for part dials; a VCO's pitch goes
as 1 / C.

## 2. Four parts, in signal order

Every sample solves these in turn, each a circuit of its own. What a part takes from a later one is that part's
value from the sample before; every such path enters a transistor's base through 100k-1M, or is a node the later part
barely loads, so it stays stable.

| Part | Holds | Takes from |
|---|---|---|
| `trig` | TRIG (5 V, 600 ohm, R154/R155) into Q25; Q24 (R151-R153) lifting line A; IC23b's accent; Q29, D42 onto G; ENV1 (D29, C36, R168), ENV3 (D43, C39, R174), ENV2 (D30, C35, DECAY, R171, R161, C37, R169, R170); TUNE, IC20a (VDD), the pitch envelope (D37/C30, D36/C31) and IC20b (VSS); the tom noise's gate (D2, R196, R197, Q34, D44, C54, R198) | the lowest triangle; the VCAs' bases; Q33's base |
| `vco` | the three VCOs: D35, R123, R124, R133, Q30, R132, R134 and the integrator | line A; the comparators and inverters (§3) |
| `shape` | VCO1's clipper (R164, D38/D39, R163, Q23, R162, C38 charged from line A through D31) and R165; VCO2's R166, D40/D41, R167; VCO3's R181, D46/D47, R176 | the triangles, line A; the VCAs' emitters |
| `vca` | the tom noise (R190, C161, IC27b's Sallen-Key high-pass, C53, R195, R199, Q33, R194, R193, IC27a), R177; Q26/Q27/Q28 with R159/R160/R175; IC23a with LEVEL (VR15 50k B) at full; R509 1k, C504 0.01u and the pan pair | `shape`, the envelopes, the noise generator |

- Line A and G meet only junctions and capacitors between hits, so each has 1 G and 47 pF (wiring and junctions) to
  ground. Without the 47 pF a floating line A could jump on a Newton step and charge C38 with it.
- Between hits line A's loads are the three VCOs' D35/R123/R124, which `trig` holds as one (three in parallel, to the
  lowest triangle), and the three R133 into Q30's base-emitter junction, also as one. Without them line A floated up
  to the triangles and held all three VCOs in reset.
- Op-amps that never come near their swing (IC20a/b, IC27b, IC23a) are solved as linear ones; the accent (IC23b), the
  integrators and IC27a keep their +-13.5 V. Newton stops at 0.1 mV.
- The VCOs have no DC point, so `tr909tom_init()` runs the tom 0.1 s before anything plays (9-15 ms of work).
- Asleep after 0.5 s under 0.3 mV at the jack (about -80 dB on a normal hit), 1.3-1.5 s after a hit at any DECAY.
  The tail is long because ENV3's capacitor can only empty through Q28's base once D43 is off: the circuit's own
  -70 to -90 dB tail, which the floor cuts.

## 3. The VCOs

Each VCO is an integrator (C32, R134 47k) fed by two 4069UB gates supplied from VDD and VSS, and a comparator
(IC21a, R128/R130 100k, so +-7 V on a +-14 V output) driving the gates through R131. The comparator and gates are not
in the solver: they are a two-level voltage source, set in code each sample.

- The gates' channel resistance, about 1 kohm x volt over their supply (VDD - VSS), sits in series with R134; it is
  folded into the source as 47k / (47k + R_channel).
- A crossing is placed within its sample: the comparator's input is interpolated to find where in the last sample it
  crossed (f, 0 to 1), and the next sample's source is (f - 1.5) x old + (2.5 - f) x new, which puts the right charge
  into the integrator over the trapezoidal rule's two samples. The VCOs' pitch then holds to 0.1-0.3 % from 48 kHz to
  192 kHz.
- The reset: while line A is high, D35 and R123 hold the comparator high and R133
  turns Q30 on across C32 (through R132), so every hit starts each triangle near 0 V.
- TUNE: R172 68k, VR13 10k (B) and R173 10k from +15 V; IC20a follows the wiper (VDD, 1.70 to 3.41 V); IC20b gives
  VSS = -(VDD + 0.0455 V(C30) + 0.213 V(C31)) through R127 100k, R121 2.2M and R122 470k, R125 100k. So a VCO runs
  at 1 / (2 x 7 V x C x R' x (1/VDD + 1/|VSS|)), and TUNE moves it 2.0x from end to end. The zener D34 (RD18JB2) is
  left out.
- The pitch envelope: line A charges C30 (0.1u, through D37) and C31 (0.047u, D36); they drain through R121 and R122,
  with time constants of about 220 ms and 22 ms, so a hit starts about 1.29x above the settled pitch.

## 4. Shapers, VCAs, envelopes and the tom noise

- Each triangle goes through 10k into a pair of 1SS133 to ground and then 2.2k into its VCA's emitter (47 ohm to
  ground). VCO1's has Q23 as well: while C38 (charged from line A through D31) holds its base up through R162, it puts
  R163 1k beside R164 on the triangle's positive half, driving the diodes harder.
- ENV1 (C36) opens Q26 (VCO1) through R168 470k; ENV2 (C35 into C37 through R161) opens Q27 (VCO2) through R170 and
  adds to Q26 through R169; ENV3 (C39) opens Q28 (VCO3 and the noise) through R174. All three are charged from G,
  which Q29 sets to the accent's level while Q25 conducts.
- DECAY: VR14 500k (B) with R171 56k drains C35, so it sets ENV2's length; ENV1 and ENV3 are fixed.
- The tom noise: the board has one TOM NOISE circuit for the three toms, gated by any tom's TRIG (D1-D3) and G
  (D26, D44, D45). Here each tom carries its own copy, driven only by its own TRIG and G, so a hit on one tom does not
  put a burst into another's ENV3 window. The noise through R190/C161 and IC27b's high-pass (C51, C52, R191, R192)
  reaches IC27a two ways: always through R194, and through C53, R195 and Q33 (with R199 47 ohm) while C54 (charged
  from G through D44) empties into Q33's base through R198 and R200. Q34 holds Q33 off for the trigger, so the burst
  starts at the trigger's end and lasts about a millisecond.
- C54 and R194 are as first drawn, 0.0022u and 47k. The notes change them to 0.0047u and 100k from serial 426700:
  a burst twice as long, and 6 dB less noise between bursts.

## 5. Velocity

As the bass drum's (`tr909Circuit.md` §3): the gate times 63/36.5 is the accent DAC's code, 5 V x code / 63 behind
2.69 k into IC23b (3.17 x + 0.68 V). Under code 21 a softer hit plays code 21 at (code / 21) to the 0.78. From code 21
to 63 the circuit rises 7.3 dB; IC23b reaches its swing at about code 51, so the top codes add nothing.

## 6. Level

The `out` column of `kTom` scales the jack's volts to the mixer's: a normal hit's rms over its first 50 ms is then
-13.1 (low), -12.6 (mid) and -12.6 dBFS (high), with both knobs at half travel.

## 7. As built

A normal hit, both knobs at half travel unless said.

- Settled pitch, VCO1 / VCO2 / VCO3 at TUNE 0 / 25 / 50 / 75 / 100 %:
  - low: 58.5 / 73.2 / 87.9 / 102.7 / 117.4 Hz; 39.0 / 48.8 / 58.6 / 68.4 / 78.3; 107.2 / 134.2 / 161.1 / 188.0 / 215.0.
  - mid: 71.5 / 89.5 / 107.5 / 125.4 / 143.4; 47.7 / 59.7 / 71.7 / 83.6 / 95.6; 128.7 / 161.0 / 193.3 / 225.6 / 257.7.
  - high: 85.8 / 107.4 / 128.9 / 150.5 / 172.1; 58.5 / 73.2 / 87.9 / 102.7 / 117.4; 156.9 / 196.2 / 235.7 / 274.8 / 314.1.
- Pitch 5-35 ms into the hit, at TUNE 50 %: low 113.6 / 74.9 / 206.1 Hz, mid 138.5 / 93.5 / 248.8, high 163.5 /
  113.6 / 303.5.
- Decay, the last time a 30 ms power average is within -20 / -40 dB of its peak, at DECAY 0 / 25 / 50 / 75 / 100 %:
  - low: 183/259, 239/360, 291/432, 319/497, 331/551 ms.
  - mid: 126/181, 169/249, 196/302, 218/347, 239/380 ms.
  - high: 128/181, 171/252, 206/305, 216/350, 237/380 ms.
  Below -30 dB the tail falls faster than an exponential: the VCAs stop passing as their envelopes near a V_BE.
- Cost: 13.2-13.5 % of a core per tom with a hit every 500 ms (it never sleeps at that rate); Newton iterations a
  sample: trig 1.1, vco 0.2-0.6, shape 1.5-1.7, vca 2.1.
