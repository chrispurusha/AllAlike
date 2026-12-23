# tr909Circuit.c

The circuit voices: each drum solved from the TR-909's service notes (voicing board 73133090, p.11) by SynthLib's
circuit solver (`SynthLib/Docs/code-notes/circuitSolver.c.md`), sample by sample at 96 kHz. Built so far: the bass
drum (2026-12-21).

## 1. Devices and the noise

- Transistors 2SC2603 (NPN, beta 350, reverse 6) and 2SA1115 (PNP, 370), the VCAs' selected 2SC2603(S) (reverse
  6.5); diodes 1SS133 (Is 1.45 nA, n 1.71), from the parts list and the data sheets. Op-amps M5218 at +-13.5 V.
- The noise generator: IC32/IC33, two 4006s as 36 stages, IC31c's XOR of stages 13 and 31 into stage 1 (x^31 + x^13
  + 1), the output at stage 36, on +15 V; IC31a/b's astable at about 320 kHz. Every power-on fills it with ones. Each
  96 kHz sample takes the clocks' average, which is all a voice after its coupling capacitors sees. It runs whether a
  voice listens or not.
- `tr909c_frame()` steps it once a sample, before any voice, and every voice reads that sample's value: the board has
  one generator, so the voices hear the same noise at the same moment, however many play.

## 2. The bass drum (2026-12-21)

Four parts, solved in this order every sample, each a circuit of its own: what one part takes from a later one comes
from the sample before (through 100k-470k into a transistor's base, so it stays stable).

- **env**: TRIG (5 V through the latch's 600 ohm and R1 22k) into Q1; Q2 lifts n2 to +15 V for the trigger and
  about 0.3 ms after (D4, R3, R4, R11/C6). Through C1 and R12 the trigger turns Q7 on (in vco). IC11b makes 3.13 x
  the accent DAC; Q5 passes it to ENV2 (R41, C12 0.033u) while Q1 conducts. C7 (via D6, R20) holds Q3 on, Q3 holds Q4,
  and Q4 passes the accent to ENV1: R35, D9 into C8 0.33u, with D8's knee onto R36/R22. DECAY (VR5 1M A) and R58 drain
  C8; R54 470k takes it to Q12. ENV3: D7, R21 into C9 0.33u, drained by R57 and TUNE (VR2 100k A) and by R26 into
  IC12a's virtual ground.
- **vco**: IC12a makes -(0.4545 C9 + 1.5 V); IC12b passes it, or its inverse while Q10 grounds its (+); IC13a
  integrates it through R59 47k into C14 0.033u; IC13b compares the triangle with +-4.48 V (R49, R50) and drives Q10.
  The reset: Q7 into Q11 (R47), which empties C14 through R51, and through R48 and D12 holds the comparator high, so
  every hit starts the triangle at 0 V rising. The shaper: R52 10k into D10/D11.
- **click**: Q8's collector (R14, C5) falls for the trigger and jumps back at its end; that edge rings Q9's
  Sallen-Key (C2, R7, R15, R16, C4, C3, R8 to -15 V; about 5.3 kHz) into C11 and R44. The noise through R10/R9, C15,
  R46 and C13 (a 339 Hz low-pass) into R45.
- **vca**: R53 2.2k and R43 47 put about +-12 mV on Q12's collector, which ENV1 turns into a current into IC11a; the
  click and noise sum (R56 330, ATTACK VR3 500 B, R55 47) into Q6, which ENV2 does the same with. IC11a with LEVEL
  (VR4 100k B) at full, R500 1k, C500 0.01u and the jack's two 12k.

Nodes that meet only junctions and capacitors (n1, the ENV1 junction, Q7's collector) have 1 G to ground. IC13b is a
comparator in the solver (`circuitSolver.c.md` §11), so the VCO flips within the sample its triangle crosses. The VCO
has no DC point: at start-up the voice runs 0.5 s before its first hit (0.06 s of work). Asleep after 0.5 s under
30 uV at the jack; the VCO then stops, and the first half millisecond of the next hit carries a blip whose size
depends on where it stopped, as a real 909's does on where its VCO had run.

`tr909c_bd_parts()` scales C14, R59, C9 and C8 from the drawing's values, for a plug-in's part dials.

**As built** (a normal hit, every knob at half travel unless said):

- Pitch: the end pitch is 54.0-54.3 Hz over TUNE, the drawn parts'. The sweep at 20 ms: 83 / 103 / 140 / 148 / 198 Hz at TUNE 0 / 25 / 50 / 75 / 100 %.
- Decay: -20 dB at 77 / 95 / 131 / 186 / 277 ms over DECAY 0 / 25 / 50 / 75 / 100 %, -40 dB at 87 / 114 / 169 / 268
  / 406. DECAY is the parts list's A taper (15 % of the track at half travel). The tail falls faster than an
  exponential: Q12 stops passing once C8 nears a V_BE.
- The click comes 2.3 ms in, at the trigger's end. ATTACK changes it 2.3x (7.3 dB) from end to end: R55 and R56 limit
  how far the 500 ohm pot can move it.
- Cost: 9.4 % of a core with a hit every 500 ms (it never sleeps at that rate); env 1.2, vco 1.4, click 1.5 and vca
  1.8 Newton iterations a sample.

## 3. Velocity

`tr909c_hit()` takes the hit's gate, 0 to 36.5; 36.5 is the accent DAC's top code, 63, and a gate of 12.25 is code 21,
a normal step's. So the gate times 63/36.5 is the DAC's code, 5 V x code / 63 behind 2.69 k (the DAC's 4174 outputs
and resistor array). Under code 21 the board's VCAs would close (Q12 passes nothing under about code 10), so a softer
hit plays code 21 at (code / 21) to the 0.85. From code 21 to 63 the circuit itself rises 7.7 dB.

## 4. Level

`BD_OUT` 0.1566 scales the jack's volts to the mixer's: a normal hit's rms over its first 50 ms is then -13.9 dBFS
with every knob at half travel.

## 5. The other voices

`tr909Circuit.c` is the 909's circuit as a whole: the noise generator, the bass drum, and the dispatch to the voices
kept in files of their own, each with its notes: the snare (`tr909Snare.c`), the three toms (`tr909Tom.c`), the rim shot and the hand clap (`tr909RimClap.c`), the hats, crash and ride (`tr909Metal.c`). A voice's number is
its place on the panel: 0 bass drum, 1 snare, 2-4 low, mid and high tom, 5 rim shot, 6 hand clap, 7 closed hat, 8 open hat, 9 crash, 10 ride; `tr909c_has()`
names the ones built: all eleven since 2026-12-21. Each takes the same gate (§3) and returns its sample at the output's scale (§4); the clap hears
the one noise generator (§1).

**The hats and cymbals (2026-12-21).** The closed and open hat are one circuit on the board, with one ROM, counter, VCA and
jack, so they are one `tTr909Metal` here: `tr909c_frame()` steps it once a sample, and its sample goes to voice 7 or 8 by its
CLOSED line as the last hit left it. A closed hit on a ringing open hat restarts the counter and empties C135, which is
the choke. Both DECAY pots reach both hats, as on the board. The crash and ride share their accent latch
(`tr909metal_pair()`). Their sample memories are the caller's: `tr909c_metal_rom()` hands each its 6-bit codes, and
without them they are silent. Their pitch is their sample clock, so `tr909c_clock()` takes a tune (`tr909c_clocked()`
says which voices) rather than the voice being resampled. `tr909c_decay()` lengthens or shortens the crash's and ride's
envelope (tr909Metal.md §11).

The accent's range above a normal hit (code 21) is narrowed for these four, `METAL_ACCENT` 0.39: the anti-log pair as
drawn gives about +20 dB at code 63 over code 21, a hit 12 dB louder than any other voice's full accent, and clipping.
Narrowed, code 63 is about +8 dB. Below code 21 the circuit is untouched.

## 6. Asking whether a voice still sounds (2026-12-21)

`tr909c_awake()` answers whether a voice is still sounding. For the closed and open hat it answers for the one the hats
circuit is playing (its CLOSED line), since they are one circuit. A caller rendering a hit ahead of time runs the voice
until it sleeps, calling `tr909c_frame()` before each sample as the engine does.

`tr909c_stop()` silences the hats at once (`tr909Metal.md` §10), for a caller that plays a hat some other way: on the
board any hat's hit restarts the counter and cuts the one ringing.

## 7. Sounding, and settled (2026-12-22)

`tr909c_sounding()`: awake and over its floor within the last 30 ms, longer than half a cycle of the lowest drum or the gaps in the
clap. `tr909c_settle()` puts every voice to sleep with its quiet time run out, so that a value set later wakes it for one sample, not
half a second.

## 8. In OneShot (2026-12-23)
`tr909c_init_bass()` builds the noise and the bass drum and nothing else, for OneShot's Drum source, which then steps it with
`tr909c_bass_sample()`.
