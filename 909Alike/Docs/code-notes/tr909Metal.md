# tr909Metal.c

The hi-hats, crash and ride, from the TR-909's service notes (voicing board 73133090: p.5 "DIGITAL VOICE
GENERATORS", p.11 grid C-F 4-26, p.12 the multi-jack board). Each plays a sample memory through a clock, a counter, a
latch and a 6-bit D/A, then an analogue VCA, filter and output stage. The memories' contents are not here: the
caller hands each circuit its codes (§3), and with none it is silent. Everything else is plain code, no solver: the
logic is exact, the analogue stages after the D/A are linear but for one transistor, which gets a closed-form
Ebers-Moll law and a scalar Newton solve. Built 2026-12-21.

## 1. Three circuits, not four

The board has one hi-hat circuit, not two: one ROM (IC69), one counter, one D/A, one VCA and one envelope capacitor
(C135) play both the closed and the open hat, and the CLOSED/OPEN line latched with each trigger picks which part of
the ROM is read and which DECAY paths charge C135. A closed hit during an open one is just a new hit on the same
circuit: it restarts the counter in the closed region and empties C135, so the open hat stops where the closed one
starts. That is the choke; there is nothing else to it.

So `tr909metal_init()` takes `TR909METAL_HATS` (1 is taken as 0), `TR909METAL_CRASH` or `TR909METAL_RIDE`, and an
engine with a closed-hat and an open-hat voice drives one hats circuit from both: `tr909metal_hit(m, gate, true)` for
a closed hit, `false` for an open one. Its output is the one jack; `tr909metal_closed()` says which hit it is
sounding, for an engine that wants to give the two hats their own level or pan.

The crash and the ride are the same circuit part for part except the envelope resistor (R432 270k, R439 470k) and
the jack board's mix resistors.

## 2. The clocks

- Each is a two-gate CMOS astable (TC4011UBP): R from gate A's output to the timing node, the capacitor from gate
  B's output to the node, and a series resistor from the node into gate A's input. The hats: R492 12k, R493 33k, C160
  470p; the crash: R443 6.8k plus TUNE (VR25 10k B, a rheostat), R442 10k (33k before serial 392600), C131 470p; the
  ride the same with R441, VR27, R440, C130. Gate B is gated by RUN, so the clock stops with the counter. Two
  flip-flops (IC73, IC60, IC56) halve it: the sample clock is half the oscillator.
- The period, for a threshold at half the supply: each half is r C ln((V_DD + V_D) / (V_DD / 2)) plus, while the
  timing node is past the gate's input diode, the faster part through r in parallel with the series resistor; and
  each of the two edges takes C V_DD / I for gate B to swing the capacitor, with I = 1.7 mA, a 4011UB's typical
  output current near half supply at 5 V. Without the edges the hats' oscillator would run at 82 kHz; with them it
  runs at 66.6 kHz, the notes' "about 60 kHz", a sample clock of 33.3 kHz.
- TUNE: the sample clock is 25.9 / 29.5 / 34.5 / 41.4 / 51.9 kHz at 0 / 25 / 50 / 75 / 100 %, nearly linear in the
  period. The clock is recomputed whenever a knob moves, and a sounding hit follows it.
- `tr909metal_clock()` multiplies the sample clock by a ratio, 1 the board's. The board has no such control (the
  hats have no TUNE); it is there for an engine that offers one.

## 3. The counters and the sample memories

- The memories are 32768 words of 6 bits each (HN61256P mask ROMs: C43 the hats, C42 the crash, C44 the ride), read
  by a 15-bit counter (a 4040 and a 4520) that the trigger resets through 100p and 100k. `tr909metal_rom()` takes the
  caller's codes, 0..63, in the counter's order: code `n` is the one the latch takes when the counter reads `n`.
  Codes past `length`, or with no memory, read as 32, the middle of the D/A.
- The hats' memory is split as p.5's address table draws it: the open hat reads 0000h-5FFFh, the closed hat
  6000h-7FFFh. CLOSED is ORed (D196-D199) onto the two top address lines, so a closed hat's counter starts at 0 but
  reads from 6000h. IC72a stops the counter when bit 13 is set and either bit 14 or CLOSED is: at 6000h counted for an
  open hat (24576 samples), 2000h for a closed one (8192).
- The cymbals run all 32768 and stop when bit 15 sets.
- The latch (a 4174 with its reset tied high) keeps the last code between hits; at power-on it is taken as 32. Each
  sample-clock period the counter steps and the latch takes the word it addresses. From a stopped clock the first
  latch is taken one and a half periods after the trigger, once the flip-flops are out of reset; on a hit while the
  clock runs the oscillator keeps its phase, and the first latch comes half a period to one and a half periods later.
- RUN falls when the counter stops: the clock stops and the VCA shuts (§6). An open hat then lasts 0.74 s, a closed
  one 0.25 s, a cymbal 0.95 s at TUNE's middle.

## 4. The D/A and the VCA

- RA9 (RA10, RA12; RM0621) is a binary-weighted array, 5k ... 160k, from the latch's six outputs to one node. Each
  output has about 450 ohm of its own (a 4174 at 5 V: 0.88 mA at a 0.4 V drop), in series with its resistor, so the
  top bit carries a little less than half: code 32 sits 2.4 % under code 31. The array is taken as its Thevenin
  equivalent: 5 V times the conducting outputs' share, behind 2.69k.
- It drives C157 10u (C127, C128) into R482 22 ohm (R431, R438) to ground. The coupling capacitor is a state; the
  current into the node is (D/A volts - capacitor volts - node volts) / 2.69k, about +-0.9 mA at full scale, +-20 mV
  across the 22 ohm.
- The VCA is Q85 (Q71, Q69), a selected 2SC2603(S), collector on that node, emitter at an op-amp's virtual ground
  (IC67b; IC51b), base fed with the envelope's current (§5, §6). It works saturated, with V_CE the node's +-20 mV,
  so it is a conductance its base current sets, and an exponential: by Ebers-Moll with beta 350 forward and 6.5
  reverse, I_E = I_B (1 + 1/b_F - e^(-v/V_T)) / (1/b_F + e^(-v/V_T)/b_R). Positive swings pass more than negative
  ones, and the rectified part follows the envelope as a slow pedestal. The node is solved by Newton on this law
  from the last sample's value (one to three steps); the transistor takes up to a tenth of the node's current.
- R483 47k (R425, R424) turns the emitter current into volts, -47k x I_E, within the M5218's +-13.5 V.
- The latch holds each code for a whole clock period, a staircase whose steps fall between the output's samples.
  Each code the latch holds goes through the VCA exactly, and the VCA's current is then weighted by a triangle two
  output samples wide: each held stretch shares itself between the sample it lies in and the next, by how far into
  the sample it lies. Against the same circuit run at 768 kHz and band-limited, the 96 kHz output's level is within
  0.06 dB to 10 kHz, -0.3 dB at 10-15 kHz and -0.8 dB at 15-20 kHz (the triangle's droop), and what no level and
  delay explains (mostly images of the clock folded back from above 48 kHz) is 60-78 dB down below 4 kHz, 50 dB at
  8-10 kHz and 34-39 dB down at 18-20 kHz. A plain average over each sample left 4-5 dB more of it at the top. The
  images of the sample clock below 48 kHz (33 kHz less the audio band) are the staircase's own and stay, as far as
  the filter (§7) passes them. The coupling capacitor takes the plain average.

## 5. The envelopes

- **Hats.** The envelope is a current into IC67a's (-) input, held at +5 V: (5 V - V(C135)) / R453 220k, 22.7 uA
  at most. Q74 holds C135 (1u) empty while TRIG is high (2 ms), so every hat starts at full gain for 2 ms. C135 then
  charges toward +5 V through R453, through R452 100k and OH DECAY (VR23 1M A, as a rheostat) always, and through
  R451 10k and CH DECAY (VR21 100k B) while Q72/Q73 pass the CLOSED line. So the current falls as a pure
  exponential with tau = C135 x the parallel resistance: 69-183 ms for an open hat over OH DECAY, 8.7-69 ms for a
  closed one over CH DECAY and OH DECAY together (OH DECAY lengthens the closed hat too). The A taper is the same
  law as the bass drum's DECAY: 15 % of the track at half travel.
- **Cymbals.** The counter's bits 9-14 drive a second array, RA11 (RA13), through R432 270k (R439 470k) into IC52b's
  (-), held at +5 V: (5 V - its volts) / (R432 + 2.69k), 18.3 uA (crash) or 10.6 uA (ride) at the start, falling in
  64 steps of 512 samples to nothing at the end, whatever the clock. The steps are sudden (IC52b's loop is a few
  microseconds), and the 31-to-32 step of the array shows here too.

## 6. Accent and mute

- The envelope's current goes into one side of a matched PNP pair (Q84, 2SA798; Q70, Q68) whose emitters IC67a
  (IC52b) sets so that side carries it; the other side's collector is the VCA's base current. So the base current is
  the envelope's times exp((V_B1 - V_B2) / V_T), with V_B2 on +5 V through 100 ohm (R490, R429).
- V_B1 sits on a network: the hats' R489 150 ohm to +5 V, R481 4.7k from the accent DAC (IC8), R488 2.2k from RUN;
  the cymbals' R428 220 ohm, R426 4.7k (IC9), R427 2.2k (the ride's R433, R435, R437). With RUN high and the DAC at
  its top, V_B1 is at +5 V and the gain is 1; each code down lowers it, about 0.50 dB a code for the hats and 0.52 dB
  for the cymbals, so a hit at code 21 is 20-21 dB under one at code 63. With RUN low, R488 (R427) pulls V_B1 down
  0.3-0.45 V: 100 dB or more down, the mute.
- The accent DAC is 5 V x code / 63 behind 2.69k, loaded by the networks: solved as two linear nodes each sample.
  A hit's gate (0 to 36.5, the engine's) is code x 36.5 / 63, held until the next hit. There is no separate law for
  soft hits: the anti-log pair's own law runs down to code 0 (-9.1 dB at code 2.8 against code 21).
- **The cymbals share IC9.** One latch drives both networks, so a hit on either sets the accent both hear, and each
  network loads the shared node: with the other cymbal running its network pulls the node up: 1.6 dB more
  gain at code 21. `tr909metal_pair()` links a crash and a ride for this; unpaired, each keeps its own accent and takes the other
  as stopped.

## 7. Filter, LEVEL and the jack

- Two unity-gain Sallen-Key low-passes with emitter followers: 5.6k, 5.6k, C148 1200p, C149 1000p, Q80 (25.9 kHz,
  Q 0.55), then 5.6k, 5.6k, C150 2700p, C151 390p, Q81 (27.7 kHz, Q 1.32); the cymbals' C136-C139 and C144-C147 are
  the same values. Each a biquad by the bilinear transform, warped to be exact at its own corner.
- The hats: C134 0.01u (from serial 415300; 10u before) and R444 22k into IC65b, with LEVEL (VR22 50k B) as its
  feedback at full: -2.27 x above a 723 Hz high-pass. The cymbals: C132 (C133) 10u and R445 (R446) 22k, 0.72 Hz,
  LEVEL VR24 (VR26). LEVEL itself is the engine's.
- The jack board: R521 1k and C508 0.01u (R524/C509, R527/C510), the mix resistors to the mixer's virtual grounds
  (hats 15k and 8.2k, crash 12k and 10k, ride 8.2k and 15k): a divider and a pole near 19 kHz.

## 8. Level and sleep

`kOut` scales the jack's volts to the mixer's: a normal hit (code 21, every knob at half travel) then has an rms over
its first 50 ms of -31.7 dBFS (closed hat), -32.0 (open), -29.7 (crash) and -30.8 (ride). A voice sleeps once its
counter has stopped and the jack has stayed under 30 uV for 50 ms: 0.27 s after a closed hit, 0.78 s after an open
one, 1.7-2.5 s after a cymbal (the 0.72 Hz coupling carrying the pedestal's end). Asleep, `tr909metal_step()`
returns 0 and costs nothing. There is nothing to run in: `tr909metal_init()` takes a few microseconds.

## 9. As built

Every knob at half travel and a normal hit unless said.

- Sample clocks: hats 33.3 kHz; cymbals §2.
- Closed hat, the last time a 30 ms power average is within -20 / -40 dB of its peak, at CH DECAY 0 / 25 / 50 / 75 /
  100 %: 36 / 76 / 95 / 105 / 111 ms and 58 / 120 / 140 / 147 / 151 ms (OH DECAY at half); with OH DECAY at 0:
  35-98 ms to -20 dB; at full 37-121 ms.
- Open hat at OH DECAY 0 / 25 / 50 / 75 / 100 %: 141 / 174 / 206 / 240 / 276 ms and 275 / 328 / 399 / 473 / 541 ms.
- Crash at TUNE 0 / 25 / 50 / 75 / 100 %: 979 / 858 / 742 / 616 / 490 ms to -20 dB; ride 805 / 708 / 610 / 517 /
  420 ms.
- Accent, rms re code 21: codes 2.8 / 5.5 / 13.5 / 36.3 / 63 give -9.1 / -7.7 / -4.7 / +8.3 / +20.1 dB on the hats,
  -9.5 / -8.1 / -4.9 / +8.7 / +21.2 on the cymbals.
- Positive over negative peaks in the first 20 ms (the VCA's exponential):
  1.3 closed, 1.5-1.7 open; crash 1.4-2.0 and ride 1.8-2.1, their pedestal included (it passes their 0.72 Hz
  coupling).
- Cost: 0.8-0.9 % of a core per circuit with a hit every 500 ms (80-90 ns a sample awake).

## 10. Stopping (2026-12-21)

`tr909metal_stop()` silences a circuit at once: RUN low, asleep, the jack at 0. It stands for a new hit on the hats
played some other way (a render made ahead), whose counter restart would have cut the ringing hat as quickly. It leaves the output's gain
alone and the filters empty. Until 2026-12-30 it set that gain to 0, which nothing but `tr909metal_init()` puts back: once a hat had
played from a sample set, the circuit's own hats were silent, so moving a hat's knob dropped them until new renders were made.

## 11. Decay (2026-12-21)

The crash's and ride's envelope is the counter's top six bits (§5), so its length is fixed by the clock. The Decay
extra stretches it: with factor f the envelope's code is count / (512 f) in place of count / 512, so the same 64 steps
take f times as long, capped at the last code. Longer than the board's (f > 1) the sample memory runs out first, so
over the last eighth of the memory the code is pushed on towards the end, and the cymbal still fades to nothing before
the counter stops. At f = 1 it is the board's law exactly. `tr909metal_decay()` sets f; 1 is the board's.
