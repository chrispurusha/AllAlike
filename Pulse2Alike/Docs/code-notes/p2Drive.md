# p2Drive.c - notes

The drive is analogue, at the VCA after the filter ("Amplifier with saturation", the end of the chain). The
curve picks one of the instrument's circuits; Drive sets how hard it is driven. NONE passes the signal untouched,
and Drive then does nothing (measured: identical output at every Drive).

## 1. The curves
Each is: gain set by Drive, then a clipper with its own positive and negative ceilings, with a bias and a coupling
capacitor charged by its own output (which moves the clipping point as it is driven, the slope seen on the
captured flats), then a one-pole shelf. TUBE is lopsided (the manual's "asymmetrical", strong 2nd harmonic),
FUZZ symmetric and close to a square. Fitted cycle by cycle to 1 kHz sines through EXT at three levels and five
Drive settings (`tools/drive_fit.py`), within about 13% (TUBE) and 11% (FUZZ) of the peak. Checked against a saw
it was not fitted to: levels relative to NONE within 0.4-2.6 dB, FUZZ's odd harmonics within 2 dB; TUBE's 3rd
harmonic about 15 dB weak and FUZZ's even ones about 10 dB weak. **Approximate.**

## 2. Units
The curves were measured as the instrument's output at Volume 40. The engine's signal before the VCA maps onto
that by 0.888: the engine at Volume 40 is 7.9 dB below the instrument (the same saw: −22.0 against −14.1 dBFS),
times the VCA at 40 and the plug-in's output gain.

## 3. FX
Not in the manual: it selects the return of an effects board planned for the instrument and never made. With no
board, nothing comes back, and the instrument is silent (measured, with the external input and with the
oscillators, at every Drive). Anomalies on: silent, as the instrument. Off: as NONE.

The 0.888 is in the instrument's units and does not depend on the plug-in's output gain: when that gain rose to
match the instrument (p2Plugin notes §19), the engine's level before the VCA was unchanged.

## 3. FUZZ, refitted to the instrument's own oscillator (2026-10-19)
A triangle from osc 1 through the open LP24, captured with Drive Curve NONE (the input) and FUZZ at Drive 0, 16,
32, 64, 96 and 127, at osc levels 127 and 64 (`/Volumes/ext-ssd/Captures/Pulse2/drive_tri/`). The same structure as
§1, fitted cycle by cycle with the NONE take as the input in output units: 7% of the peak against 23% for the 1 kHz
EXT IN fit, which it replaces. Drive 16 is now a table point (P003 sits at 17).
Open, both seen in the same captures:
- below about -35 dB of input the instrument's FUZZ falls away faster than its input (osc level 16: -6 dB at Drive 0,
  where level 24 gains 2 dB) - an expansion this structure cannot make. The engine is 6-14 dB loud there, and P003's
  sustain (filter closed to 24) is there: P003 is 6-9 dB loud and 20 dB dark. Two expander forms (after the gain, on
  the raw input) did not fit; the shapes say the small-signal path is rounded, not gated.
- TUBE fits neither this structure nor an input-coupled one: its positive part narrows as Drive rises, a bias that
  moves with Drive, which the feedback coupling here cancels. TUBE keeps its 1 kHz fit.

## 4. What the level sweep showed, and the two ways forward (2026-10-19)
Captures: `/Volumes/ext-ssd/Captures/Pulse2/drive_sweep/` - osc 1's triangle through the open LP24 at 17 levels
(12-127) at note 48, and 5 levels at notes 72 and 84; each with Drive Curve NONE (the input) and FUZZ and TUBE at
Drive 0, 16, 32, 64, 127. `drive_dyn/` holds 3 s notes at quiet levels.
- Both curves limit hard: above about -31 dB of input the output sits at -25 to -27 dB (Volume 40).
- Both are static shapes: the loss at the top follows the harmonic number, not the frequency, at all three pitches
  (FUZZ at Drive 16: harmonic 3 down 1.4-3 dB, harmonic 17 down 5.5-10.5 dB), so the rounding comes from the curve,
  not from a filter. FUZZ is a symmetric soft clip whose tops dome (still following the triangle); TUBE is
  asymmetric, a pulse whose duty changes with Drive (harmonic 3 about 14 dB down, 5 only 3-5 dB at Drive 16).
- Quiet inputs come out disproportionately quiet (FUZZ Drive 0: 4-5 dB of output per dB of input below about
  -35 dB), but the waveform shows no dead zone at the zero crossings, so it is not a static curve. Over a 3 s note
  at level 18 the FUZZ gain settles from -5.8 to -3.0 dB against NONE in about 0.75 s; 0.7 s notes in the sweep read
  -6.7 dB for the same case - settling, and possibly drift between sessions or dependence on what played before
  (bias or coupling capacitors charging).
- Structures tried and rejected: a coupling loop around the clipper (cancels any bias); input coupling + bias +
  clipper; expanders after the gain and on the raw input; a diode-like dead zone (right levels, wrong shapes:
  steps at the zero crossings the instrument does not have); a 957 Hz output low-pass (a fit to one pitch; 20-30 dB
  wrong at notes 72 and 84). Fit tools: a C copy of the drive model driven from Python (scipy least squares), one
  aligned cycle per take, plus harmonic-spectrum scoring - spectra, not waveforms, decide, as phase is not heard.

Two ways forward (todo, top):
1. Pragmatic, for P003 now: keep the static FUZZ fit (§3) and add a level-dependent gain fitted to the sweep's
   output levels, so quiet inputs come out as quiet as the instrument's. Brings P003's sustain (6-9 dB loud) to
   within a couple of dB; does not reproduce the settling or the exact quiet-input shape. About half an hour, no
   new captures.
2. Thorough, both curves: model the quiet-input behaviour as what it appears to be - a slow settling (bias or
   coupling) - from long notes repeated at several quiet levels and Drives, with the settling's time constant and
   its dependence on the previous note; then fit the static curves as measured shapes (a table or spline per
   Drive, not a formula), FUZZ symmetric and TUBE asymmetric with its moving duty. Several hours, with the rig to
   itself for stretches.

## 5. Quiet inputs: the ceilings fall with the input's level (2026-10-20, way 1 of §4)
Against the level sweep (`tools/drive_level.py`, the model run on each NONE take beside the instrument's take), the
static curves match above about -31 dB of input RMS and the instrument falls away below it: at Drive 16-127 FUZZ
loses 1.3-1.6 dB more per dB of input, TUBE 1.7-1.8; Drive 0 is steeper. The instrument's quiet output is still
clipped (FUZZ's 3rd harmonic -16 dB at osc level 16, as loud as at 40), so the loss is not a gain after the curve:
the clipper's ceilings (and its bias) are lowered instead, by `trim - slope x (knee - level)` dB below the knee,
with knee, slope and trim per Drive point (fitted, C model driven from scipy). Note 48: FUZZ within 0.25-0.3 dB rms
at Drive 16-127, 0.9 at Drive 0; TUBE 0.4-1.7. The input's level is a meter on its power, 3 ms up and 60 ms down,
which reads 3.15 dB over a steady triangle's RMS at notes 48, 72 and 84 alike (subtracted).
Open: notes 72 and 84 lose less (2.6 dB rms with note 48's numbers) - the loss depends on pitch; the settling seen
over long quiet notes (§4) is not modelled; the 7th and 9th harmonics are short at every level (the static shape).
P003 (FUZZ 17, note 48) against its NONE: the instrument -0.5 dB, the plug-in +5.8 before, +2.2 now; FUZZ's added
250 Hz-1 kHz now +6 dB as the instrument's +7. Its remaining darkness is mostly upstream: P003 on NONE is already
about 10 dB darker in the plug-in than on the instrument above 250 Hz.

## 6. The curve's knee, fitted to harmonics (2026-10-20)
The clipper's tanh became `x / (1 + |x|^h)^(1/h)` (scaled by the ceiling): h near 1 is round, large h nearly square,
and tanh sits about h = 2.5. `tools/drive_shape.py` fits it with the gain per Drive, the ceilings, bias, coupling and
shelf to harmonics 1-15 of the level sweep (inputs above the §5 knee; notes 48, 72, 84) and the EXT IN sines (100 Hz
to 3 kHz, -20 and -10 dBFS), with the C model in `tools/drive_model.c`; then §5's loss is refitted on the new shape
over every level. Spectra decide, as in §4.
FUZZ: one hardness for both sides (12.5) - a free pair went lopsided to copy the even harmonics the sweep's triangle
brings in, and the sines show FUZZ makes none of its own. The ceilings and bias stay free: forced equal and zero, the
coupling loop loses its operating point and the fit falls apart (17 dB rms). Harmonic rms over all takes 11.4 dB with
the old shape, 4.3 with this one; on the sines at -20/-10 dBFS 2.6-4.9 dB against 4.7-10.6. Its one loss: at
-30 dBFS input the small remaining asymmetry gives even harmonics about 15 dB above the instrument's. P003 against
its NONE: level -1.1 dB (instrument -0.5); FUZZ adds +7.0 dB at 250 Hz-1 kHz (+7), +13.5 at 1-4 kHz (+24.5) and +9.5
at 4-16 kHz (+11.5) - it added nothing above 1 kHz before.
TUBE: each side its own knee (1.71 positive, 1.96 negative), every other constant shared: harmonic rms 10.9 -> 8.2 dB on
the fitted takes, and better than the old shape on most of the sines (worse at Drive 0 with -30 dBFS in). Its bias
sits near the fit's bound (0.495 of 0.5), so it stays **approximate**. A bias per Drive (the moving bias of §3) was
tried and rejected: the five went to the bounds with alternating signs (+1 +1 -1 +1 -1), the clipper saturated by the
bias and the coupling loop undoing it - 0.8 dB better on paper, nothing physical. §1's and §3's constants are
superseded by these; their measurements stand.
Fit files: `drive_shape.py <curve> shape`, then `loss`, then `sines` to compare with the old shape; the result is
written to $TMPDIR/p2_drive_shape_<curve>.json and copied into the tables by hand (Drive 96 interpolated).

## 7. The quiet-input loss was the output gate (2026-10-24)
§5's falling ceilings imitated an output gate that follows the oscillators' Level dials and the filter's opening
(p2Plugin notes §55), not the signal: through BP12 at Level 127 (the gate open), stepping the cutoff away from the
note to drop the drive's input from -28 to -45 dBFS, the instrument's TUBE stayed +1.3 to +0.2 dB and FUZZ +1.0 to
+3.8 dB against NONE - no loss, FUZZ if anything compressing upward. So §5's slope is off (`QUIET_LOSS`) and each
Drive's trim stays. That is also why §5's loss seemed to depend on pitch: it followed the dial, not the input.

## 8. Refitted to the waveform as well as the harmonics (2026-10-26)
§6's fits scored harmonic levels only, and those ignore phase. On the init-triangle takes of this date
(`/Volumes/ext-ssd/Captures/Pulse2/192k/drive_init_tri/`: osc 1 TRI at Level 127, LP24 open, Volume 40, C3, NONE and
both curves at Drive 0/64/127) CT heard what the spectra missed, and the averaged cycles confirm it: the engine's FUZZ
was the same waveform at every Drive (edges 16.8% of a cycle at 0, 64 and 127; the instrument's 12.9, 11.3, 9.8) and
5 dB quiet at Drive 0, its flats a straight ramp where the instrument's curve; TUBE's edges were too fast at high Drive
(3-5% of a cycle against 8-11%) and its flats tilted the wrong way (the instrument's top keeps rising).

`tools/drive_wave.py` fits the same model (`tools/drive_model.c`) to one averaged, aligned cycle per take plus the
harmonic residual, over every drive_sweep/ take at note 48 with the output gate open (osc Level 24 and up, 55 takes):
shape, gain per Drive and ceiling trim per Drive. Cycle error over those takes: FUZZ 16.3% of the peak -> 6.8%,
harmonic rms 4.43 -> 3.80 dB; TUBE 15.2% -> 10.1%, 8.01 -> 7.61 dB. FUZZ's knee came out round (hardness about 1, it
was 12.5). The bias runs to its bound on both: with the coupling loop around the clipper a constant bias is cancelled,
so it is not a physical value.

Checked on the init-triangle takes, which the fit did not see - cycle error before -> after: FUZZ 0 38.0 -> 6.9%
(level -17.9 -> -13.6 dB against the instrument's -13.0), FUZZ 64 17.1 -> 13.1%, FUZZ 127 14.7 -> 16.4% (1 dB
quiet); TUBE 0 11.4 -> 7.3%, 64 11.9 -> 9.5%, 127 28.1 -> 25.8%. And on the EXT IN sines (not fitted): FUZZ within
0.4-5.6 dB at -10 dBFS where it was 6.5-10.6, worse at -30 dBFS from Drive 32 up; TUBE better on most.

Still open: FUZZ's even harmonics grow with Drive on the instrument (H2 -37 -> -24 dB) and not in the model, which is
symmetric; TUBE's high-Drive waveform. Drive 96 is interpolated between 64 and 127.

## 9. The present structure is at its limit; the next model (planned 2026-10-26, for the week of 11-02)
**What was tried after §8** (`drive_wave.py <curve> asym|asym2`, on top of the §8 fit, the same 55 takes): a
negative-ceiling scale per Drive with a bias per Drive, and the same scale with the shelf's direct share per Drive.
TUBE 10.1% -> 9.7% / 9.9%, FUZZ 6.8% -> 6.9% / 6.8% (harmonics 3.80 -> 2.94-2.98 dB). The biases ran to their bounds:
the coupling loop around the clipper cancels any constant bias, so a bias cannot move the waveform's duty. None of
these was adopted; the engine is the §8 fit.

**What the measurements say the circuit does:**
- **TUBE at Drive 127 is a near-switch.** Averaged cycle at Level 127: the output jumps up as the input triangle passes
  about +25% of its peak and back as it falls through the same point, high for about 37% of the cycle, the jumps
  within 1/32 of a cycle; between them each side approaches its level exponentially (the shelf). Its top:bottom ratio
  falls from 2.4 at Drive 64 to 1.6 at 127 - the bottom clips deeper as Drive rises. The model makes a domed top, a
  bottom too shallow (2.3) and slower edges: one soft knee driven harder cannot become a comparator with an offset
  threshold.
- **FUZZ grows lopsided with Drive** (H2 -37 -> -26 -> -24 dB at Drive 0/64/127, odd harmonics matching), so something
  inside it moves with Drive, not just a gain in front of it.
- **The fits keep asking for a ceiling that moves with Drive** (the trims of §5-§8), and the fitted gains are roughly
  dB-linear in Drive above 16 (FUZZ 0.12-0.15 dB a step) with a floor at Drive 0.

**The plan.** Drive is treated as ONE control, linear in the dial, and everything that varies with Drive is a smooth
function of it - not a free value per measured Drive:
1. A gain stage of the kind analogue drive circuits use, an OTA: its gain exponential in the control, and it clips
   itself (a tanh) with a ceiling that scales with the same control - the moving ceiling the trims stood in for.
2. Then a fixed clipper per curve: TUBE asymmetric with a threshold offset (so high Drive becomes the near-switch,
   with the duty set by where that threshold sits on the waveform); FUZZ near-symmetric, with an asymmetry that the
   stage before it introduces as it is driven harder.
3. The coupling and shelf of §1 after it, unchanged in form.
4. Fit with `drive_wave.py` (cycles and harmonics together), a handful of parameters per curve instead of about 20,
   then check on the 10-26 init-triangle takes, the EXT IN sines and the quiet levels as §8 was; and publish the
   comparison page again for CT to listen.
5. If the fit cannot separate a moving bias from a moving gain: capture DC offsets and two tones through EXT IN at
   Drive 0/32/64/127 (the instrument's rig, design §5).

## 10. The coupling held at the clipper's rest; a cubic for TUBE (2026-11-06)
§9's OTA stage did not win (FUZZ mixed, TUBE worse). What the two-tone takes through EXT IN showed (findings
2026-11-06) pointed elsewhere: FUZZ is lopsided at quiet inputs, near symmetric in the middle, lopsided again loud -
an offset ahead of a clipper. The coupling loop used to pull the clipper's mean output to 0, which cancels any
offset (why §8's bias sat at its bound). Now it pulls it to the clipper's REST value, what it gives the bias alone,
so the bias acts: `coupled += k (clipped - rest)`, rest worked out when Drive or the curve change. TUBE also takes a
cubic ahead of the clipper, u + e u^3 / pos^2 (e = expand), an inflection for its odd products that dip with level.
Fitted (`tools/drive_fit2.py`, `drive_model.c` drive_run4/run5) to the 55 sweep takes' cycles and harmonics AND the
two-tone products at Drive 0/32/64/127, gain and trim per Drive, 96 between 64 and 127:
- FUZZ: cycles 6.8 -> 5.9 %, harmonics 3.77 -> 3.07 dB; bias -0.0125 (about a fifth of the knee).
- TUBE: 10.1 -> 9.5 %, 7.61 -> 7.30 dB; e 0.165, bias near 0 (starts at +-0.01/0.02 all fitted worse: 12-20 %).
Checked on what the fit did not see, against the §8 drive in the same engine:
- P003 (FUZZ 17): sustain level -15.1 -> -5.9 dB against the instrument, release -11.8 -> -7.4, bands 3.1/9.0/7.8 ->
  2.1/8.4/8.5, envelope 1.9 -> 1.7.
- The init-triangle takes: FUZZ 0/64/127 4.3/9.0/13.2 -> 6.8/8.4/10.7 %; TUBE 11.2/8.7/26.3 -> 13.4/7.3/26.2 % -
  better loud, worse at Drive 0.
- The whole engine reproduces the fit's two-tone products (through the side-chain, p2Plugin notes §65).
Still open: FUZZ's extreme lopsidedness at the quietest input (-7 dB even products at -36 dBFS; the model -26) -
more like a one-sided dead zone than an offset; TUBE's odd-product dips (not reproduced); TUBE on noise 3-5 dB quiet;
TUBE at Drive 127 (26 % on the triangle).

## 11. FUZZ's one-sided dead zone; what the quiet takes and noise say (2026-11-06)
FUZZ takes a one-sided dead zone ahead of the clipper, after §10's cubic: on one side (deadZone < 0: the positive one)
u (1 - exp(u / w)) - flat at 0, its full slope beyond about |w|. Refitted (`drive_fit2.py deadzone`, from §10's FUZZ):
cycles 5.9 -> 5.7 %, harmonics 3.07 -> 2.75 dB; w -0.0626, bias -0.020. P003: sustain -5.9 -> -5.3 dB against the
instrument, release -7.4 -> -6.3, envelope 1.7 -> 1.6; the init triangle 6.8/8.4/10.7 -> 6.1/9.1/12.0 % at Drive
0/64/127. In the engine since 2026-11-06.
What `192k/drive_quiet2/` then showed (findings 2026-11-06), still open:
- FUZZ at the quietest inputs is far more lopsided than any fit so far (single tone H2 -13/-8/-6 dB at -48 dBFS,
  Drive 0/17/64, gone within ~12 dB; the engine about -24). Fits with these tones added (weight 0.5) did not move
  them: the 55 sweep takes outweigh them about a hundred to one. Running overnight: weight 2, two starts.
- TUBE's gain on noise is flat in the instrument and falls 3.5-4 dB above ~500 Hz in the engine: the shelf
  (shelfDirect 0.49, 287 Hz) is wrong for broadband signals. Fits with the noise bands added did not move it either.
  TUBE with the shelf removed (direct share held at 1, fit4_1): noise bands 3.94 -> 1.46 dB rms, but cycles
  9.5 -> 11.3 % and harmonics 7.30 -> 7.65 dB - a trade, not yet ported.
Fit states and logs: `~/Captures/Pulse2/fits/` (fit3_*: the extra data at weight 0.5; fit4_*: tonight's).


## 12. Feedback around the clipper (hysteresis) for TUBE 127's switch: tried, not taken (2026-11-07)
TUBE at Drive 127 rises almost vertically at a threshold on the instrument, which suggests a stage with positive
feedback. Two forms were tried, from §10's TUBE (`tools/drive_model.c`):
- `drive_run7`: + h (last - rest) after the gain, so the loop gain is h at every Drive. Refitted from h 0.5/1.0/1.5:
  cycles 9.5 -> 9.7/9.8/31.6 %; the fit from 1.0 pushed h to 0.01. The two-tone products came out flat and too
  strong at every level.
- `drive_run8` (`P2_HYST_GAIN=1`): the feedback ahead of the gain (loop gain h x gain), so it latches only where the
  gain is high. Added to §10's fit, per Drive (0/16/32/64/127):
  h 0 8.8/8.8/9.1/10.2/10.8 %, h 0.1 8.8/8.7/9.2/10.5/10.5, h 0.2 9.1/9.4/10.4/12.0/11.8, h 0.4 10.8/13.1/14.7/14.8/12.8.
  It hurts Drive 64 before it helps 127, and 127 gains at most 0.3 points.
Neither form is taken. The switch at 127 is a small share of the error, which is spread over every Drive.
The FUZZ fits with the quiet tones at weight 2 (fit4_2b/2c) gave cycles 5.7/5.8 % and harmonics 2.88 dB against
§11's 5.7 % and 2.75. The quiet-input lopsidedness did not move (even products -24 dB in the model at -36 dBFS, -7 on
the instrument), so §11 stays.

## 13. The top ceiling per Drive (2026-11-07)
`topDb[]` scales the positive ceiling at each kDriveAt, the negative one left as it is. TUBE refitted with it from
§10 (`tools/drive_fit_ratio.py`: the cycles, harmonics and two-tone products, every value free): cycles 9.5 -> 8.9 %,
harmonics 7.29 -> 6.76 dB; per Drive 0/16/32/64/127 cycles 8.8/8.8/9.1/10.2/10.8 -> 5.9/8.1/9.0/10.7/10.9 %. topDb
-4.0 dB at Drive 0, +1.7..+2.7 above: the instrument's top half squashed at Drive 0 (§12's plot, a 0.07 dome where
the engine peaked at 0.09) is now reproduced. The cubic fell to -0.001: §10's inflection is not needed with it.
Through the whole engine (p2render ext=), the two-tone and noise checks are as they were. In the engine since
2026-11-07. Values at 96 lie halfway between 64 and 127.
FUZZ gains nothing from it (topDb within 0.35 dB, cycles 5.7 %), nor from a bias per Drive (the fit left it at 0), nor the coupling frequency per Drive (5.6 %).
FUZZ's error is nearly all at Drive 0 (17.5 %, against 2-4 % from 16 up): there the instrument's bottom is flat at
-0.053 at every level while its top grows (0.033 -> 0.046), and the engine's cycle leans in time. Scans of bias,
gain, coupling and either ceiling at Drive 0 reach 15.4 % at best. No library sound uses FUZZ below Drive 17, so this
is left open. Fits and plots: `~/Captures/Pulse2/fits/` fit5_* (1r: TUBE as ported), tube_r.png, fuzz0.png.

## 14. TUBE for noise as well as tones (2026-11-07, CT's choice)
CT heard P029's noise (TUBE at Drive 60) quieter than the instrument's: §13's shelf took 5-6 dB off broadband sound.
TUBE refitted from §13 with drive_quiet2's noise bands added (weight 1) and the shelf held open (`drive_fit_ratio.py`,
`P2_EXTRA=1 P2_NO_SHELF=1`, fit6_1b): noise bands 3.59 -> 1.36 dB rms; cycles 8.9 -> 10.7 %, harmonics 6.76 -> 6.93
dB (per Drive 0/16/32/64/127: 7.1/10.1/11.0/12.2/12.9 %). P029, noise alone, first 0.3 s: -3.0 to -7.0 dB against the
instrument above 250 Hz -> -2.2 to -3.7. In the engine since 2026-11-07.
§13's version, kept here (shape first; pos, neg, bias, couplingHz, shelfDirect, shelfHz, hardPos, hardNeg, expand,
deadZone; then at Drive 0/16/32/64/96/127 gainDb, trimDb, topDb):
    0.03572, 0.02551, -0.00394, 88.43, 0.5072, 274.4, 2.617, 6.354, -0.00125, 0.0
    {-5.86, 1.24, 5.25, 9.85, 12.01, 14.10}  {9.09, 7.11, 6.30, 6.00, 6.02, 6.04}  {-4.01, 1.68, 2.72, 2.05, 1.95, 1.86}
The shelf cannot be the instrument's: its gain on noise is flat. That tones want one and noise does not suggests
the gain depends on level or crest rather than on frequency - still to find.

## 15. TUBE's ceilings move (2026-12-22)
The averaged cycles at three pitches (notes 48, 72, 84) say what §14 left open. After each edge the output creeps to its
ceiling and then holds it to the next edge; the ceiling is about a third higher at note 48 than at 84; and yet noise
too quiet to clip passes flat. A shelf after the clipper cannot do all three. A clipper whose ceilings drift towards a
part of its own output can: they move only while it clips.
`y = ceiling + clip(u - ceiling)`, the ceiling following `y x follow`, faster up (2.4 kHz) than down (22 Hz), and a
coupling after it (31 Hz). The shelf is open for TUBE.
Fitted to the triangle sweep at three pitches and the EXT IN sines at 100 Hz to 3 kHz together. Mean waveform error
against §14: triangles 12.4 -> 5.9 %, sines 14.0 -> 7.8 %. Not fitted: noise at Drive 64 and 127 within 2.3 dB in every
band where it was 3.4; two tones 3.2/5.3/7.5 -> 2.5/3.6/8.3 dB (tones, even, odd products). Twelve factory sounds with
TUBE: third octaves 5.2/5.9 -> 4.7/4.9 dB (attack, sustain).
Worse: the harmonics of loud low sines (300 Hz at -10 dBFS 6.4 -> 8.0 dB), the odd products by 0.8 dB, P029's attack.

FUZZ was fitted the same way, with and without §11's dead zone. Its cycles improve (Drive 0 from 17-21 % to 9-12 %),
but the real sounds get worse, since quiet sustains sink: P003 another 7 dB, third octaves 4.0/5.1 -> 4.7/6.5 dB. So
FUZZ stays as §11 left it, its ceilings still.

A second try put the quiet one-tone and two-tone takes (-48 to -30 dBFS, Drive 0/17/64) into the fit at 2.5 times the
weight, from six starts. The quiet tones improve (23 -> 15 % at Drive 0) and the seven factory sounds with FUZZ get worse
again whichever start: third octaves 4.0/5.1 -> 4.6-4.8/5.9-6.2 dB (attack, sustain). So moving ceilings are not
FUZZ's mechanism, and better cycles do not make better sounds with this model: do not fit it to the same takes again.

What only Drive and the curve decide is worked out when they change, not every sample.

## 16. A change of curve starts the drive afresh (2026-12-22)
§15's moving ceilings are TUBE's alone: FUZZ's follow at a rate of zero, so whatever TUBE had left in `ceiling` stayed there for
good. Past the opposite ceiling, the clipper can no longer give the mean the coupling asks for, and `coupled` ran away: FUZZ fell
to silence, and TUBE after it, until the engine was reset. NONE does not use the state, so it still played. The state is now
cleared when the curve changes. `tools/do-drivecheck` switches curves at 400 moments and holds each to a fresh drive's level.

## 17. From no curve to one (2027-01-02)
With no curve chosen nothing here runs. A curve chosen after that starts from nothing, not from where the last one stopped.
