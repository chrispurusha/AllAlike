# tr909RimClap.c

The rim shot and the hand clap as circuits: each solved from the TR-909's service notes (voicing board 73133090,
p.11) by SynthLib's circuit solver (`SynthLib/Docs/code-notes/circuitSolver.c.md`), sample by sample at 96 kHz, in
the same way as the bass drum (`tr909Circuit.md`). Built 2026-12-21.

## 1. Devices and conventions

- Transistors 2SC2603 (NPN, beta 350, reverse 6), the VCAs' selected 2SC2603(S) (reverse 6.5), 2SA1115 (PNP, 370),
  and each half of Q38's 2SA798 as a 2SA1115; diodes 1SS133 (Is 1.45 nA, n 1.71). Op-amps M5218 at +-13.5 V. The
  same models as the bass drum's.
- Nodes that meet only junctions and capacitors have 1 G to ground (`OPEN_R`), the solver's rule.
- Neither voice has a knob but LEVEL, and LEVEL (VR19 100k B for the rim shot, VR20 50k B for the clap) is at full:
  the mixer after the jack does the rest.
- The rim shot's TRIG OUT (Q66/Q67) drives nothing audible and is left out; R392/R393 (1M) load nothing a sample
  could see.

## 2. The rim shot

One circuit (`tTcRim`'s `c`): its Newton work is a few junctions, and solving Q65's base exactly costs less than
splitting it.

- **Trigger**: TRIG (5 V through the latch's 600 ohm) into C111 0.018u; D89 passes the rising edge to R396 22k, onto
  R395 22k: a 2.1 V spike on the three resonators' (+). R399 22k turns Q63 on for the trigger.
- **Envelope**: IC48b makes 3.13 x the accent DAC (R397 4.7k, R406 10k); while Q63 conducts, D90 and R400 47k turn
  Q64 on and it passes that to C119 0.047u through R401 2.7k. R403 1M drains C119 into Q65's base. At a normal step
  C119 reaches 5.0 V.
- **Resonators**: IC48a, IC49a and IC49b, each with a bridged T in its feedback (C113/C112 0.01u with R407 470k and
  R394 2.2k; C116/C115 0.027u with R414 330k and R411 2.2k; C118/C117 0.0047u with R416 470k and R404 2.2k), the
  spike on each (+). As drawn they ring at 219, 493 and 1053 Hz, the second 11.7 dB and the third 24.0 dB under the
  first. The first and third reach the rails at a normal step.
- **Mix and VCA**: R408 12k, R415 12k and R417 into D91/D92 (antiparallel, to ground), then R423 12k and R418 680
  onto Q65's collector; C119 opens Q65 into IC50a's virtual ground. R417 is 3.3k on the late boards (from serial
  415300) and 12k before; this is the late board.
- **Output**: IC50a with LEVEL (VR19 100k) and C120 220p; IC50b's high-pass (C121, C122 0.01u, R420 220k, R422 22k,
  R419/R421 4.7k); R515 1k, C506 0.01u and the jack's two 12k.

`tr909rs_parts()` scales C112, C115 and C117 from the drawing's values (1 = as drawn), for the part dials of a plug-in:
each is the output-side capacitor of its T, so it moves the line's pitch and its Q together. At 4x and 1/4: C112 moves
the first line to 214 Hz / out of the band (the 1053 Hz line stays), C115 the second to 111 Hz / 428 Hz and shortens
the hit (-20 dB at 17-19 ms against 29), C117 the third to 764 Hz / 722 Hz.

**As built**, a normal hit: the peak 5.3 ms in; -20 dB at 29 ms, -40 dB at 47 ms; the lines decay with time
constants of 13.1 ms (219 Hz), 5.3 ms (493 Hz) and 2.4 ms (1053 Hz). Its first excursion is negative at the jack.

## 3. The hand clap

Three parts, solved in this order every sample; what one takes from a later one comes from the sample before.

- **gate**: IC26a makes 3.23 x the accent DAC + 1.5 V (R206 4.7k, R212 10k, R496 100k to -15 V): 6.9 V at a normal
  step. TRIG through 22k into Q35's base (R216 10k to ground); Q35 turns Q36 on (R210 22k, R211 10k), which puts IC26a's
  output on D52 (in sound) and, through the R213/R218 22k divider to -15 V, on n4, the comparators' trigger. Q38, a 2SA798 pair on R235 15k from
  IC26a, shares its current between IC30's control pin (a diode and 450 ohm over -15 V, `OTA_PIN1_R`) and -15 V: one
  base takes Q86's collector through R224 470k over R238 15k, the other the TM trimmer's tap (10k from -15 V to
  ground) through R494 47k over R230 2.2k.
- **env**: IC29, an AN6912 quad, as four switches. R219/R217/R214 4.7k make -5 V and -10 V. (a) compares n4 with
  -10 V and empties C62 0.027u (R229 1M), which (b) compares with -5 V: while C62 recharges, (b) holds the "window"
  node low; R227 2.7k, R228 5.6k, C64 0.001u (D55) kick Q86's base through R226 68k at each of (b)'s falling edges. (c),
  comparing the window with -5 V, lets R220 82k charge C65 (0.47u printed, 0.39u built: §7) through D54 while the window is low; (d) compares C65 (through R225 1M,
  C63 220p) with the window's divider and, R222 10k, R221 18k, drives Q86's base too. Q86 slams C65 towards -15 V
  through R223 330 and, through R224, swings Q38: each slam is a tooth of the clap.
- **sound**: the noise into IC26b's multiple-feedback band-pass (R208 47k, R209 10k, C42/C43 0.0047u, R207 150k);
  C56 0.022u, R202 39k and R201 1k into IC30's (-), a BA662 transconductance amplifier. D52 charges C59 0.1u from Q36;
  R233 470k into C61 0.1u (D53 holds it above -0.6 V), and R234 470k opens Q37. The reverb: C55 0.47u, R204 1k, C57
  0.47u, R205 3.3k and R203 47 onto Q37's collector; IC28a with LEVEL (VR20 50k), C58 0.001u from IC30; R518 1k,
  C507 0.01u and the jack's two 12k.

The comparators are ideal open collectors to -15 V (50 ohm on, `CMP_ON_R`) decided from the last sample's inputs:
with pin 3 at ground an input above -1.5 V reads -1.5 V (`CMP_VCM`), and an offset of -2 mV settles the ties. A
switch changes the env part's conductance only when it flips, so a steady sample costs a plain step.

IC30 is a current source, not a circuit element: its control current is (V(control) + 15) / 450 through the pin's
diode, its output that current times tanh(-V(-) / 2 Vt), entering as a source of that current times 82k behind R237
82k (the exact Norton equivalent), held to +-13.5 V. It takes its (-) from the sample before.

C59 and C61 sit in the sound part with Q37, the one transistor whose base they feed, so its base is solved with them
in the same sample.

**TM, the ADJUSTMENT** (`CP_TM`): the service notes set the trimmer for about 2 V p-p of a normal clap at MULTI OUT
(LEVEL at centre, a plug in the jack). Measured as the mean over 16 noise phases, the tap at 0.24 of its track from
-15 V gives 1.94 V p-p (0.242: 2.02). The setting is steep: the teeth's height moves several dB for each 0.01.

**As drawn** (before §7), a normal hit (8 noise phases): teeth at 0, 12.8, 25.4 and 31.6 ms, the fourth 3 dB under the first; the
fourth is a partial slam, because C64/R226's kick (about 76 us) is shorter than R223 C65 (155 us), as drawn. The tail
after the teeth decays with a 121 ms time constant; -20/-40/-60 dB at 194/546/1213 ms. The teeth stand 9.6 dB over the
tail (0-35 ms against 60-120 ms). Its strongest band in the teeth is 600 Hz-2.4 kHz, 1.0 kHz at the peak; in the tail
600-1200 Hz, 883 Hz at the peak.

## 4. Trigger, accent and velocity

- TRIG is 5 V for 2 ms (one panel scan) behind the latch's 600 ohm, as for the bass drum.
- `tr909rs_hit()` and `tr909cp_hit()` take the hit's gate, 0 to 36.5: the gate times 63/36.5 is the accent DAC's
  code, 5 V x code / 63 behind 2.69k (`tr909Circuit.md` §3). A gate of 12.25 is code 21, a normal step's.
- Under code 21 each voice plays code 21 at a softer level: the rim shot at (code / 21) to the 0.76 (`RS_SOFT`), the
  clap at 0.245 + 0.755 x code / 21 (`CP_FLOOR`).
- Over code 21 the circuits do it themselves, until their accent amplifier clips: the rim shot rises 1.7 / 3.0 / 3.9
  / 4.4 dB (rms over 50 ms) at codes 29 / 38 / 47 / 57 and stays there (IC48b clips from about code 54); the clap rises
  2.3 / 4.4 / 6.1 dB at codes 29 / 38 / 47 and stays (IC26a clips from about code 47).
- On the board both voices take the one DAC line, so a hit of one moves the accent of the other if it still rings.
  Here each holds the code of its own last hit: when both are struck in one step they get the same code, as they would.

## 5. Sleep, start-up and the restarts

- Start-up: each voice finds its operating point (`pc_dc`, three rounds for the clap's parts, each with the others'
  outputs) at code 21, then runs 50 ms (`SETTLE_S`) with the noise at its mean: 1.3 ms of work for the rim shot,
  2.3 ms for the clap.
- Asleep once the output has stayed under 30 uV (the rim shot) or 1 mV (the clap) for 0.5 s with the trigger over:
  `step` then returns 0 at once. The clap's noise leaks through Q37 for seconds after a hit (-75 dB at 1 s, -100 dB at
  5 s), so its threshold sits higher; it sleeps 1.8 s after a normal hit, the rim shot 0.6 s.
- The trapezoidal rule rings when a stiff current stops inside a step: a diode charging C59 from Q36 turns off with
  the charging current still in its history and overshoots by 2 V. So the clap's gate and sound parts are solved by
  backward Euler for three samples after each trigger edge (`CP_RESTART`), and the env part for three after a
  comparator flips. The rim shot needs only the one sample at each trigger edge that the solver's breakpoint gives;
  three made it worse against a 768 kHz solve.
- Against 768 kHz: the rim shot's difference is -37.9 dB rms; the clap's C59 peaks at 6.501 V in both, and its teeth
  land within 0.2 ms.

## 6. Level and cost

`RS_OUT` 0.0928 and `CP_OUT` 0.5256 (0.4527 before §7) scale the jack's volts to the mixer's: a normal hit's rms over its first 50 ms
is then -16.4 dBFS (the rim shot) and -19.7 dBFS (the clap). The clap's peak varies with the noise: 1.1-2.1 at full
accent.

Cost at 96 kHz, a hit every 500 ms: the rim shot 3.1 % of a core (1.05 Newton iterations a sample), the clap 5.7 %
(gate 1.06, env 1.01, sound 1.77). A minute of random hits, gates and part dials stays finite, under 46 iterations
in any sample.

## 7. Parts as real units have them (2026-12-21)

Published recordings of three TR-909s agree with one another and not with the drawn values: their teeth come at about
0.2 / 10.6 / 21.9 / 32.4 ms, a normal clap falls 20 / 40 / 60 dB in about 106 / 381 / 690 ms, and the pulses stand
about 15 dB over the tail (rms 0-35 ms over 60-120 ms). As drawn, the model gave 0.3 / 13.2 / 25.8 / 32.0 ms, 198 / 557
/ 1004 ms and 9 dB: a clap much longer than any unit's. Three values change, none of them a wire:

- **C65 0.39u** (`CP_C65_F`, printed 0.47u): the teeth after the first scale with it (R220 || 485k times C65); 0.39u, an
  electrolytic 17 % low, puts them at 0.3 / 11.5 / 22.7 / 32.0 ms. The fourth is the window's end (R229 C62), so it
  does not move.
- **C57 0.38u** (`CP_C57_F`, printed 0.47u): the reverb's low-pass (R204 C57) at the band's 960 Hz, its level up
  against the pulses; again an electrolytic's tolerance.
- **Q37's reverse gain 2** (`CP_Q37_BR`, 6.5 for the other selected transistors). The tail's length is Q37's: its base
  current is C61's voltage less V_BE, and how fast that VCA shuts follows its reverse gain, which the data sheet does not
  give. At 6.5 the tail ran 198 ms to -20 dB; at 2 it runs 88 (2.5: 120, 1: 61), with the pulses 16.5 dB over it.

TM stays at the service notes' adjustment (0.24, §3): with these parts 0.27-0.30 lifts the pulses 20-24 dB over the
tail. `CP_OUT` rose 1.3 dB to keep a normal hit's first 50 ms where it was (§6).

Still apart from the units: the fourth tooth is 9 dB under the second and third where theirs is level with them (C64
and R226's kick, about 70 us, ends before Q86 has taken C65 down; Q86's gain at 500 changes nothing), and over code 21
the accent rises 2 dB less than theirs.
