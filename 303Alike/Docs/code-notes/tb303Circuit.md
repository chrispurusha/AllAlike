# tb303Circuit.c

The TB-303's voice built from the main board's schematic (the service notes), part by part, and solved sample by
sample. It is a direct model of the board's stages, not a netlist for SynthLib's circuit solver. The plug-in plays it in
place of its other voice when the CIRCUIT tab's Voice is Analogue.

## 1. Inputs and pitch

The voice reads its inputs (`tTbcIn`) each sample: CV (1 per octave, 4.75 = 440 Hz), gate, slide, accent, the
knobs' positions (cutoff, resonance, accent, decay, 0 to 1), Env Mod as VR5's wiper along its track (an "A" law of
the knob), octave offsets for tuning and bend, and tolerances: the square's width factor, added noise, and offsets
to the cutoff and the resonance. Decay is the knob's position, which the circuit turns into a resistance (§9).

Pitch is 440 Hz at CV 4.75 (key 69), true down the keyboard. Until 2026-12-20 it folded up an octave at a time below
CV 2 (key 36); it no longer does. A note with SLIDE on reaches its CV through the slide's RC, R93 into C35 (22 ms at
the board's values); without slide the CV is set at once.

The oscillator is the board's output stage (§8): the saw a ramp with a polyBLEP reset, the square Q8 solved as a
transistor. The width tolerance shifts Q8's switching point, and the noise tolerance is added here.

## 2. The parts

| Part | Board | Role |
|---|---|---|
| C35, R93 | 220n, 100k | the slide's RC |
| C18, C19, C24, C26 | 18n, 33n, 33n, 33n | the ladder's caps, bottom to top |
| C25 | 100n | the resonance feedback's coupling (with C27) into Q21's bases (§8) |
| VR4 | 50k | the resonance pot: its range, and the second gang in the accent sweep (§5) |
| C62, R138, VR6 | 1u, 68k, 1M "A" | the MEG: the cap, the fixed decay resistor, the Decay pot |
| C13, R46 | 1u, 47k | the accent sweep |
| C42, R123 | 1u, 1.5M | the VCA's envelope: its cap and decay resistor |

`tb303c_part()` sets any of them, in ohms and farads. The parts' ids are kept; a new one goes at the end.

## 3. The ladder

Four stages, each a cap C_k charged by its rung: C_k dv_k/dt ∝ T(v_{k-1} - v_k), v_0 the input less the feedback, T
a tanh at 2 Vt (§8). The rate of a stage is ωc × 33n / C_k, so the 18n bottom stage runs nearly twice as fast as the
others. Each rung is loaded by the one above (`SCHEMATIC_LOADING` 1): the textbook diode ladder, as the schematic and
SPICE have it, whose poles spread so far that its corner sits at a tenth of its resonant peak. Above the corner the
slope eases in: 11, 16, 21, then 24 dB per octave. The transistor-level ladder matches it within 0.4-0.6 dB from 2 to
80 uA of tail current.

Solved per sample by the trapezoidal rule with each rung's tanh as a gain frozen at the last sample's voltages
(zero-delay: the feedback is solved with the step, not a sample late).

At start-up `analyse_board()` takes the ladder's linear response with the board's caps and finds where the loop turns
half round and its gain there, the oscillation threshold. Both come from the board's caps, not the dials', so a
changed cap really moves the peak and the resonance's reach.

## 4. The envelopes

A gate that rises without slide fires the start pulse (§9), which charges C62 (the MEG) and, through C41 and Q32, pulls
C42 down to open the VCA (§8). The MEG then decays through R138 and VR6 (§9); C42 recovers through R123 (1.5 s), closing
the VCA slowly while the gate is up, and the gate switch shuts the VCA when it drops (§8).

A slid note takes its own accent; the envelopes run on.

## 5. The accent sweep

VR7 (50k B, linear, the Accent knob) feeds D24, R46 47k and VR4's second gang. Its pin 1 is on R46, pin 3 on C13, and
its wiper drives R72 100k into the cutoff's summing node at Q10, where Env Mod's VR5 drives R63 220k. So the
resistance from R46 to the wiper grows with Resonance, and the wiper's resistance to C13 shrinks. At Resonance 0 the
sweep follows the MEG; at full Resonance C13 sits on the wiper and charges through R46 and the pot's 50k, so accents in
a row build up.

The sweep rests at VQ9, as C13 does on the board, and VR7's wiper is loaded by R119 + R120 once past D27
(`accent_wiper()`, which the VCA's accent current uses too). D24 then needs about 3.9 V, so Accent below about a third
gives no sweep. The wiper's swing at full Accent: 2.79 V at Resonance 0, 1.21 V at full.

## 6. The cutoff's calibration

`CUTOFF_MID_OCT` 8.637318 is the ladder's octaves above 1 Hz at CUTOFF's middle with the MEG settled and Env Mod at 0
(about 398 Hz): where the board's TM3 trimmer would set it (§8). The converter (§8) moves the cutoff from there.

`PEAK_TRIM` 1.10: the rungs' tanh sets the peak below the linear analysis's.

VR3, the Cutoff pot, is an "A" pot taken as a tenth of its track at the middle (`audio_taper()`).

## 8. The schematic's model (2026-12-20)

The ladder, the loop, the VCO's output stage, the converter and the VCA from the schematic, simulated part by part
and as a whole loop in SPICE, and each stage checked on the service notes' own drawing (page 5).

- **Units.** The model's unit is 32.2 mV at Q12's base (`LADDER_UNIT_V`, the VCO's volts through R62 220k and R70
  2.2k). Every rung's tanh and Q21's are at 2 Vt, 51.7 mV, in those units (`TWO_VT_UNITS`).
- **The VCO's output stage** (`schematic_vco()`). The saw is Q28's source, falling from 10.85 to 5.6 V. The square is
  Q8 solved as a transistor (`q8_collector()`, four sub-steps a sample): its base on R35 100k || C10 + R34 10k from
  the saw, its emitter on R45 22k from 12 V held by C11 1u, its collector on R36 10k to the 5.333 V bus. C11 sags
  while Q8 conducts, so the duty follows pitch: high for 61 / 54 / 49 / 45 / 41 % of a cycle at C1 to C5, 3.2-3.5 V
  peak to peak against the saw's 5.25. Both reach Q12 through C17 and R62 220k into R70 2.2k, 52 mV for the saw.
  Aliasing on a held square, filter open: 58 / 53 dB under the harmonics at C4 / C5.
- **The ladder's ends.** Q12's current follows its two bases alone, not their difference from the first rung, and Q22
  terminates the top through its own tanh. SPICE of the open ladder (2-80 uA) puts the oscillation threshold at
  16.2-17.0, this form at 17.0.
- **The loop.** The feedback comes from the take-off pair Q21 through Q19, C14, VR4, C15, Q18 and R94, C23, then R97
  10k and R98 2.2k into Q12's other base. R110 and R111 are 22k: that puts the filter's output at 5.6 V, inside the
  service notes' 5.2-5.8 V at TP6 (with 2.2k it sits at 10.6 V), and gives Q21 a gain of 92. The scan prints R110 and
  R111 as 2.2k; the x0xb0x's parts list has 22k, and so does TP6's voltage.
- **The feedback's couplings.** C25 and C27 couple the ladder's top into Q21's bases through R113/R114 100k, but each
  base also looks into the pair's own r_pi, about 24k at Q21's 0.22 mA a side: 19.3k in all, an 82 Hz corner, not the
  bare 100k's 16 Hz (`SCH_FEEDBACK_R`). The 16 Hz corner made the loop wobble below 7 Hz. Q21's bases load C26 by
  2 x 19.3k as well. The feedback's other DC blocks are in the loop: C23 into R97 and R98 (13 Hz), C14 into VR4
  (4.8 Hz) and C15 into Q18 (1.6 Hz) (`kFeedbackHz`). Below 12 Hz the output stays 55 to 92 dB under the note.
- **VR4A's wiper** is loaded by R99 and R122, 50.5k (`loaded_wiper()`), so half travel gives 0.40 of the feedback, not
  0.50; it feeds both the loop and the VCA.
- **Resonance's reach.** `SCHEMATIC_RES_MAX` 0.9 of the oscillation threshold at full Resonance, under the loop's
  oscillation edge. The strongest harmonic at Resonance 255 over 0 (held key 36, Cutoff 0 / 64 / 128 / 192):
  +17.2 / 17.9 / 20.0 / 24.7 dB. The worst period doubling is -45 dB (0.95: -38, 1.0: -27).
- **TM3.** The service notes trim it with Cutoff centred, Saw, Resonance full, Env Mod, Decay and Accent at zero, on
  low C, for a 2 +-0.5 ms ring at TP6. SPICE's loop rings at 2.0 ms with 7.7 uA in the ladder, and the VCA's input
  high-passes move that by under 0.05 ms. `SCHEMATIC_TM3_OCT` raises the cutoff 0.5 octave to the nominal 2.0 ms ring.
  SPICE's TP6 there: 5.43-5.89 V, against the drawing's 5.2-5.8 V.
- **The cutoff converter** (`converter_octaves()`). VR3's wiper (an "A" law, 12 V to R47 10k on VQ9) drives a current
  through R73 and TM3 into Q10/Q11, set at VQ9 = 3.27 V by Q9 and R64/R65 halving the bus; Env Mod's VR5 (from the MEG,
  pin 1 through R61 10k to VQ9) through R63 220k and the accent sweep through R72 100k (§5) move their base node over
  R71 2.2k, scaling that current exponentially; R69 and Q11 cap it near 0.53 mA. The cutoff pot's travel is 3.32
  octaves. The MEG rests below VQ9, so Env Mod pulls the resting cutoff down, 0.3 octave at its minimum and 1.8 at full
  (service notes p.8), and the sweep at full Env Mod spans 5.3 octaves.
- **The VCA's input**, as drawn: R121 220k + C21 from VCF OUT (C14, the top of VR4A) and R122 100k + C22 from VR4A's
  wiper, both into pin 3 of the OTA (IC15) over R124 2.2k; pin 2 has only R125 to the bias. Q21's collectors each swing
  92 x 2 Vt x tanh of its input. That is high-passed at 156 and 72 Hz, into the OTA's own tanh at 2 Vt. The VCA hears
  more of the filter as Resonance rises, up to x3.2, making up the ladder's passband loss, so resonance costs about
  2 dB of level.
- **The VCA's control current.** The gate gives 48 uA through D35, R133, R131 and Q31 as C42 lets it, falling to
  nothing once C42 is within two drops of the rail. On an accented note the MEG (C62, 11.07 V after the start pulse)
  passes the Darlington's two drops, VR7, R119, C36 and R120, and loses two more drops through D27 into Iabc: the accent
  enters the control current, not the VCA's input. Its peak comes within about 3 ms and falls faster than the MEG, to
  nothing after 90-200 ms.
- **The gate switch** (`gate_switch()`). GATE reaches the VCA through Q36: R143 10k from the gate line into its base,
  R142 10k and C72 10u from the base to the rail, R147 22 in the emitter, R145 10k on the collector. C72 has to
  charge before Q36 conducts, so the VCA opens late; that replaced an instant gate (and its 1 ms release), whose step
  on a retriggered note clicked. Against SPICE of the same parts: first note 10 % / 90 % at 5.57 / 6.12 ms (SPICE
  5.45 / 6.09), retriggers 2.23 / 2.78 ms (2.17 / 2.81), release to 10 % 13.4 ms (13.4). The click above 3 kHz at the
  onset went from -53 to -84 dBFS.
- **The VCA's attack.** The gate's start pulse (Q38's collector, the one that charges C62) passes D36 and R134 22k into
  C41 0.1u, which drives Q32 (R130 100 in its emitter). Q32 pulls C42 down through R132 100 once C41 passes a Vbe, and
  C41 keeps it on after the pulse, since it can only discharge through Q32's base. `vca_attack()` steps C41 and C42 in
  volts, Q32 by its diode law. SPICE and the model agree: nothing for 0.25 ms, then 13 %, 54-55 %, 86-87 % and 98 % of
  the current at 0.5, 0.75, 1 and 1.5 ms, whatever the pulse's width; 97.5 % (SPICE) and 98.4 % (model) at 50 ms.
  That is from rest. On a retrigger C42 is still low (R123 1.5M x 1u, 1.5 s), and the gate, through Q36, restores
  D35, R133 and R131's current at once: the voice goes from 0.02 to 0.41 of the note's peak in under 0.1 ms, a tick at
  every note start (owner, 2026-12-20). Reports of real TB-303s differ, some clicky and some not. It is kept.
- **The output.** C38 into VR8, a 3.2 Hz high-pass (`SCH_OUT_HP_HZ`), then `SCHEMATIC_GAIN` 1.200, the output's scale.

Cost: about 5 % of a core on the saw and 9 % on the square.

## 9. The schematic's MEG (2026-12-20)

The main envelope follows the board (`schematic_meg()`).

- The start pulse: the gate's edge through C54 (.047u) turns Q38 on for about C54 x R148, 0.47 ms (`SCH_PULSE_S`).
  Its collector charges C62 through D37 and R152 100 toward 11.07 V (`MEG_PEAK_V`), and drives C41 as in §8 (SPICE
  gives the VCA's attack the same for pulses of 0.5 to 2.2 ms).
- The decay: C62 discharges through R138 68k and VR6 (1M "A", its wiper tied to pin 3: a rheostat) into three diodes
  in series, D28, D27 and D26, with R117 22k feeding D26 from the 5.333 V bus. The diodes hold C62 up: the current
  fades as C62 nears about 0.7-1.1 V, so the decay is not a plain exponential to zero. On an accent IC12 (pins 3-4)
  shorts VR6, leaving R138 alone: the TB-303's accent forcing the shortest decay. `stack_current()` solves the diodes
  by Newton each sample (the same diode law as the SPICE runs), warm-started from the last.
- What the cutoff sees is the Darlington Q41/Q40's output, two drops under C62 and floored at zero by Q39's load, so
  the sweep runs out while C62 still holds about a volt. Env Mod's scale is unchanged at the peak.
- VR6 is a standard "A" pot, 15 % of its resistance at half travel (`A_TAPER_DECADES`).

Against SPICE of the same network (MEG output, from the peak), Decay 0 / 64 / 128 / 192 / 255: to 1/e 72 / 118 /
227 / 483 ms / 1.075 s (SPICE 72 / 119 / 227 / 484 ms / 1.075 s); to 10 % 0.170 / 0.276 / 0.524 / 1.101 / 2.415 s
(SPICE 0.171 / 0.277 / 0.526 / 1.106 / 2.416). The service notes give 200 ms and 2.5 s to 10 % at the pot's ends.

## 10. Soft attack (2026-12-21)

An option, off by default: `tb303c_soft()` gives the VCA's control a rise time constant (a third of the time given),
so the VCA opens over about that long; it falls as the board's, and 0 leaves the voice exactly as built.

Why: the gate switch (§8) holds the VCA shut until C72 has charged, 2-3 ms after the gate on a retriggered note and up
to 7 ms after an accented one, then opens it in about 0.5 ms, from -58 to -14 dB. Wherever that lands on the wave it
clicks, on some notes more than others. A softening timed from the gate misses it, since the opening comes later. On
16th notes at 120 BPM, the worst note's treble above 5 kHz in its first 10 ms, over its treble at 15-30 ms, is +34 dB
as built and +25 / +21.5 / +20 dB with 1 / 2 / 5 ms; at CUTOFF 0, each note's start over the strongest transient of
the rest of the note goes from 6.1 dB (median) to about 2 dB from 2 ms. The same softening on the MEG's rise changed
nothing measurable and blunted the sweep's start, so the MEG charges as the board's.


## 11. TM3 (2026-12-21)

The cutoff converter's input resistance is R73 (100 kohm) in series with TM3, the trimmer the service notes set the
cutoff with. Its trimmed value is taken as 63 kohm, which is what the converter's calibration (§6) assumed as a
single 163 kohm; the two are now separate so the trimmer can move (`tb303c_tm3()`, a303Plugin.md §12). The
calibration is computed with TM3 at its trim, so the voice plays as before until the trimmer is moved. The split
of 163 kohm into 100 + 63 is ours, to be checked against a board.
