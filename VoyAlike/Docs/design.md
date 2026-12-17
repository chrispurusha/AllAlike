# VoyAlike - design

Living design note, started 2026-12-16. A reproduction inspired by the Moog Voyager, measured on the owner's
instrument: every law here comes from captures of it, and the captures check it.

## §1 Where it starts

Pulse2Alike's skeleton: its panel, presets, state, menus and engine, renamed. Every part is replaced by the
Voyager's as it is measured; until then the code notes in `code-notes/` describe what was inherited. The hardware
link finds no instrument (`vyHardware` notes §1) until it can talk to the Voyager over MIDI (panel dumps, its
14-bit controllers).

## §2 The instrument

Three oscillators, noise, an external input and a mixer; two filters (Dual low-pass with Spacing, or high-pass and
low-pass); two envelopes; an LFO and two modulation busses; glide. No distortion stage of its own: the only
non-linear parts to model are the mixer's overload and the filter's own saturation. Its controls are 14-bit
(MSB/LSB controller pairs, 0..16383), and a Panel Dump carries the same values.

## §3 The rig

- MIDI: the Mac to the Elektron TM-1, the Voyager on channel 8.
- Audio: the Voyager's outputs to the Fireface's inputs 5 and 6 (0-indexed 4, 5), captured at 192 kHz.
- Test signals: the Fireface's output 1 into the Voyager's EXT IN; the mixer's External on, the oscillators and
  noise off, a held note keeping the amplifier open.
- A neutral panel, sent as a Panel Dump before a session: both filters 4-pole, keyboard tracking, envelope amount,
  wheel and pedal amounts to zero, the amplifier envelope a plain gate. The pole count has no controller - only
  the dump sets it.

## §4 Measurements

The filter first (§5), then the mixer's overload, the oscillators, the envelopes, the LFO and the modulation.

## §5 The filter

Exponential sine sweeps through EXT IN, divided by what was sent.

- §5.1 **Cutoff law (2026-12-16, resonance 0, note 60, keyboard and envelope amounts 0).** Exponential: the
  frequency 12 dB down - where four equal poles put their corner - is 180 Hz at Cutoff 8192 and moves 1.19 octaves
  per 2048 steps (0.30 an octave per 512): 960 Hz at 12288, 3.96 kHz at 15872, within a few percent over
  7168-15872. Below about 6000 the measured corner flattens towards 30-50 Hz, where the rig's own low end (EXT IN,
  the Fireface) meets it; the law below there is unproven (read from self-oscillation on 2026-12-17: vyFilter notes §12). The -3 and -24 dB points sit at 0.47 and 1.7 x that
  corner, where four equal poles would put them at 0.44 and 1.73: four poles' shape, near enough, with a slightly
  softer knee. Cutoff 16383 does not open the filter at note 60: 5 dB down at 4 kHz, 45 dB at 16 kHz.
- §5.2 **Resonance (same day, Cutoff 8192 and 12288).** The bass falls as resonance rises, the ladder's way: the
  passband drops 3.6 dB at 2048, 6.6 at 4096, 10.8 at 8192, 13.6 at 12288 and 16.5 at 16383. The peak over the
  passband grows +1.2, +4.2, +7.8, +11.4, +14.7, +17.4 dB at 2048-12288, and its frequency rises towards the
  corner (Cutoff 8192: 71 Hz at 2048 to 147 Hz at 10240, against a 180 Hz corner). Between 12288 and 13312 it
  breaks into self-oscillation - the "peak" then is the filter's own tone, about 160 Hz at 8192 and 880 Hz at
  12288, 0.9 of the corner. Both cutoffs behave the same, so the resonance law does not depend on the cutoff.
- §5.3 **Level.** Linear to within 0.3 dB from -24 to -6 dBFS into EXT IN with the mixer's External at 8192. At
  0 dBFS the passband compresses 1.5 dB; with Resonance 12288 the peak compresses 3 dB at -6 dBFS and 8 dB at
  0 dBFS while the rest stays within 0.3 dB - the resonance saturates first. Whether the mixer or the filter
  saturates needs takes at other External levels.
- §5.4 **Repeatability.** The same take an hour apart, and at the start and end of a 50-take session, agree within
  0.04 dB rms.
- §5.5 **Built (2026-12-16).** `src/vyFilter.c`: a four-pole ladder fitted take by take - corner
  `2^(7.343 + 1.276 x - 0.0162 x^2)` Hz with `x = (Cutoff - 8192) / 2048`, feedback 0.668 per 2048 steps of
  Resonance, one drive of 0.65 at the loop input and in each stage (vyFilter notes §2-§4). Against the 29 sweeps
  from 6144 up it is 0.35 dB rms at the median, 1.09 at worst (Cutoff 6144, where the rig's low end shows). The
  cutoff and resonance dials are scaled onto the Voyager's 14-bit values; the levels into and out of the filter,
  the keyboard tracking and the modulation are still the inherited engine's.
- Still to measure: the keyboard and envelope amounts, Spacing, the high-pass/low-pass mode, the pole switch
  (1, 2, 4), the External level and the mixer's overload, self-oscillation's own pitch and level.

## §7 The oscillators

Measured at Mixer Out (Fireface input 7), the oscillators alone, 192 kHz (2026-12-16).

- Pitch: 8' at note 60 is 128.27 Hz, the Voyager's own convention. Tracking holds within 1.4 cents from 16 Hz to
  1 kHz. Osc 2's Frequency spans -7.2 to +7.3 semitones, linearly.
- Wave: continuous, not a set of waves - triangle at 0, a rising ramp from about 5500, a square near 11776, then a
  pulse narrowing to 7% at 16383. Every shape is the same across notes and octaves. VoyAlike draws the cycle from
  straight-line laws in the 14-bit Wave (vyVco notes §1-4): 0.56 dB rms per harmonic at the median against 33
  settings, worst at the pulse's narrow end.
- Level: about Level^1.1 (-6.3 dB at 8192, -13.1 at 4096, -20.6 at 2048). Mixer Out is AC coupled at 10.5 Hz.
- Noise falls about 4.7 dB per octave above 500 Hz.
- Still to measure: osc 3's own triangle (h2 -16 dB, lopsided), edge times (15-30 us), the overload of the mix.

## §8 The filters are a stereo pair

The Voyager has two filters, one per side, which play as a low-pass pair in LP/LP mode, their corners set apart by
Spacing. The laws of §5 are from the left side at Spacing 8192. The other mode is HP/LP (vyPlugin notes §78).

Spacing moves the left filter only (Filter In, Cutoff 10240, 2026-12-16). The right stays at the Cutoff (399 Hz in
every take). The left moves by about 0.71 x (Spacing - 8192) in Cutoff's own 14-bit steps: +1.64 octaves at 12288,
+3.24 at 16383. At 8192 it sits 3% (0.05 octave) under the right. Below 8192 the left corner falls where the rig's
low end is unresolved (§5), so those fits are not yet trusted. VoyAlike still runs one filter into both sides.

## §9 The amplifier envelope (2026-12-16)

A steady 1 kHz tone into EXT IN, through the mixer and the open filter, its amplitude demodulated (an earlier round
through Filter In agrees). The panel was read back after sending: the instrument held exactly the values sent.

- Release is exponential, close to straight in dB, over the whole dial. Time to -6 dB: 1-2 ms at 0-2048, 6 ms at
  4096, 20 ms at 6144, 68 ms at 8192, 0.22 s at 10240, 0.67 s at 12288, 2.1 s at 14336, 6.6 s at 16383 - about
  x3.2 per 2048 above 4096. With the Release switch Off, Release 16383 behaves like 8192: read across the whole
  dial on 2026-12-17, Off is a law of its own, x1.61 per 2048 (vyVoyager notes §10).
- Attack above 8192: 10-90% in 0.12 s at 9216, 0.24 s at 10240, 0.89 s at 12288, 3.0 s at 14336, 10.5 s at 16383
  (x3.4 per 2048). Its curve is between a straight line and an RC charge ((t50-t10)/(t90-t10) = 0.44).
- Attack at or below about 7680 does not get faster: 10-90% in about 75 ms every time (repeatable through the
  mixer), with a curve nearer an RC charge (0.34). **Not so in the presets (2026-12-17):** across the bank at Attack
  0 the Voyager rises 10-90% in 2-5 ms wherever the filter is not slower (P016, P023, P058, P094, P097, P108), so
  the floor belongs to how these takes were made (the tone through EXT IN and the mixer), not to the envelope.
- Decay (to sustain 0) speeds up in dB, as if it heads to a level below silence. Time to -6 dB: 49 ms at 7168,
  82 ms at 8192, 0.24 s at 10240, 0.76 s at 12288, 7.7 s at 16383. At or below 6144 the tone never comes up: the
  envelope is gone before the amplifier has risen, which fits the attack's floor.
- Sustain is close to linear in amplitude: 8192 holds at -5.2 dB (0.55 of full), 4096 at -11.0 dB (0.28).
- The note-on thump grows with a fast attack: 0.05-0.24 at Attack 0, 0.003 from 7168 up (§6).

## §10 The LFO (2026-12-16)

Oscillator 1 at 128 Hz on the outputs, the LFO on pitch through the pedal bus (with no pedal plugged in the bus is
on; the mod-wheel bus over MIDI CC 1 barely moved the pitch), the pitch tracked.

- Rate: 2.677 Hz x 2^(1.073 (Rate - 8192) / 2048) - 0.133 Hz at 0, 52.3 Hz at 16383 - within 0.02 octave rms over
  nine settings. Built (vyLfo notes §1).
- Shapes: the triangle and the square as expected.
- Depth: about 740 cents peak to peak at pedal Amount 2048, the same at every rate.
- KB sync restarts the cycle near the same rising point each note; the three takes differ by up to 170 cents, within
  the uncertainty of when the note-on lands - the round trip is to be measured for this.
- To do: the bus amount law, the other destinations, S&H and the smoothed S&H.

## §11 HP/LP (2026-12-16)

Swept through Filter In at Cutoff 12288 and 14336, Spacing 0 to 16383: the low-pass stays at the Cutoff, as in DUAL
LP, and Spacing moves a high-pass in series from below 30 Hz (0) to near the Cutoff (16383), following the Cutoff
as it moves. The high-pass is shallow: about 12 dB down at most, with a 3 dB rise at its corner. Built
(vyFilter notes §9), within 0.26-0.5 dB rms of every take.

## §12 Presets (2026-12-16)

The plug-in's presets 1-128 are the user's own Voyager dumps (iCloud Drive Patches/Voyager), read at full
resolution; see vyVoyager notes. Envelope times are carried over through the measured laws (§9).

## §13 Glide (2026-12-16)

Played on preset 25 (Glide on, Normal Glide, Glide Rate 11572), notes 48 and 60 apart: the Voyager glides between
separate notes, about 150 ms for the octave, and the first note after a program change glides from the last pitch.
Overlapping, it stays on the lower note while both are held (low-note priority) and goes to the other when the
lower is released. KB Mode Lower Key, as preset 25 has it, is built (vyPlugin notes §79). The rate, measured across
the dial, is a constant rate in pitch, 123.6 st/s at 8192 halving every 1.06 x 2048 steps (vyPlugin notes §80).

## §6 The note-on thump

The Voyager thumps at note-on, as the Pulse 2 does (2026-12-16, oscillators and noise off, nothing into EXT IN,
Volume full): the output steps negative and decays back through zero within about 45 ms, with a small overshoot.
It grows as the filter closes - 0.0060 (-44.5 dBFS) at Cutoff 0, 0.0049 at 8192, 0.0013 (-58 dBFS) at 16383 - so it
is not only the amplifier's control leaking, as on the Pulse 2. Every take starts its test signal well after the
note-on so the thump has died. To measure on its own (cutoff, resonance, volume, the amplifier envelope, through
the QU-24 too, since the Fireface's inputs take off much of a thump's low end), then reproduce it behind a Thump
switch as Pulse2Alike does.

Built 2026-12-17 (vyPlugin notes §103): measured with every source off, the thump is the VCA's control leaking out,
at note-on and note-off alike. The Voyager was not on the QU-24 that day, so it was fitted through the Fireface.
