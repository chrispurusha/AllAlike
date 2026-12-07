# Validation against the reference

How TiAlike is checked against reference renders of the instrument. The renders and tools live outside this repo; this
is what they do and what to watch for.

## Comparing
- **One setting at a time** on a plain Single (one oscillator, filter half open), every parameter at five points, then
  each family of modes on a base that lets it act. Scores per window: level, envelope, harmonics (amplitude and phase
  against the fundamental), octave bands, cents.
- **Whole presets**: every Single of a bank ranked by octave-band difference over the attack and the held part; the
  worst then "blamed" by putting each setting back to the Init Single's, one at a time, to see which closes the gap.
  A blamed setting is where to look, not yet the cause: confirm with a controlled test on both sides.
- **Exact arithmetic**: where a law is known exactly (the envelopes, the arpeggiator's patterns), the engine's own
  values are compared number for number, not by ear or by spectrum.

## Diagnosis switches
- **LFO phase**: a free-running LFO's phase at a note depends on when the Single was loaded. Renders are lined up so
  the LFO stands where the reference's does (half a cycle in at the first note), or every LFO is set to Keytrigger on
  both sides, so LFO phase drops out of the comparison.
- **Long notes** for presets that evolve: windows out to 2.5 s rather than the first second.
- **Effects and arpeggiator** off or on, to separate the voice from what follows it.

## Traps
- The reference's renders can hold short runs of exact silence; analysis windows longer than ~80 ms skip them, and a
  median over short windows is used. Never filter TiAlike's own silences the same way - they are real.
- A pitch finder can lock on the wrong fundamental (FM, sync): measure at the known harmonics instead.
- A renderer that delivers MIDI a block at a time gathers keys a few milliseconds apart into one moment; arpeggiator
  timing is checked with every key at its own time.
- Something that starts when a Single loads (free LFOs, the arpeggiator's first step) looks different on a note played
  straight after loading than on a later one.
- Osc 2's Detune drifts at random below 93, so with two oscillators sounding the phase between them wanders
  differently on each side and the harmonics follow it. Set Detune to 0 for any check with two oscillators (ring,
  balance, FM, sync) unless the drift itself is what is being checked.
- Near-silent windows (a tail 90 dB down) can score badly without being audible: check the level.

## Parity map, stage by stage (2026-12-06)
Each stage of one voice compared with the instrument's own words at the same point, sample by sample, and fixed at the
first stage that differs. Where a stage stands, and what is not yet certain. The open items are in the todo.

**Exact or matching**
- Envelopes, LFO words, the arpeggiator's patterns: number for number (earlier sessions).
- Patch Volume's modulation: one value for the part, from the newest voice, after the distortion (2026-12-07, two notes at two velocities; voices notes §7).
- A modulated Sustain: the filter envelope sits at the modulated sustain at every update, with no slope (2026-12-07,
  envelope notes §6). The amplifier's envelope is taken to do the same, not yet traced.
- The Classic oscillators at moderate pitch: the same wave, the same way up (Init, note 48: correlation 0.997, residue
  -23 dB, a fixed scale between the two).
- The Classic emphasis before the filters: exact on the instrument's own input (voices notes §7h).
- Filter 1 and Filter 2: coefficients and outputs identical to the word (Init, B094).
- DC through the filters, and the DC blocker on the summed voices: the instrument's own coefficients, and the summed bus after it matches (Init 0.988, a synced saw 0.984; voices notes §7).
- The Overdrives (Distortion Curves 20-24): every filter, the shaper and the Intensity and Tone laws, against the
  instrument's own buffers stage by stage (2026-12-07, effects notes §2b).
- Which way up each oscillator model is: Classic, Wave PWM, HyperSaw, Osc 3, Wavetable, Grain and Formant all match
  (voices notes §7f).

**Matching, with open points**
- The emphasis: rate, pitch modulation into its threshold, Osc 3, the sub with no Classic oscillator, the off-Classic
  ring, Split's second side, Punch - placed by analogy, not by trace (voices notes §7h).
- The ring product's own DC block (about 4 Hz): ours has one; not yet seen in the instrument.

**Differs, located**
- The Classic saw above about note 100: the instrument's is already darker before the emphasis (15 dB down at note 120
  against note 48; ours is flat). The oscillator's own band limit.
- Grain Simple and Formant Simple start half a cycle away from the instrument's.
- Analog Boost: in the instrument a first-order shelf on the summed voices right after the DC blocker (Init: +3.4 dB at
  DC, -0.3 dB at the top). Ours has it in the effects after the distortion (tiEffects notes §5); its dip above 1 kHz is
  not reproduced.
- B094: the instrument's output has a broadband floor about 95 dB below its peak above 6 kHz.
- The analogue ladder at high drive (PyroFlow G085): the instrument keeps 20-70 dB more top end above 1 kHz.

**Not yet compared stage by stage**
- The non-Classic oscillator paths (Wavetable, Wave PWM, HyperSaw, Grain, Formant): the instrument adds them after the
  emphasis in passes of their own, and makes further passes on the words before the filters that are mapped but not
  yet compared with ours.
- Noise: its own pass after the emphasis, not compared.
- Saturation, the rectifier and the analogue filter modes between the filter sections.
- The summed voices and every effect: compared at the output only.
- Unison (W127, 14.2): needs each voice tapped, not voice 0 alone.
- FLOAT against FIXED: D011 and G001 still differ at some stage after the filters.
