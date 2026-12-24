# ProphAlike design

ProphAlike is a SynthLib instrument plug-in inspired by the Korg Prophecy. This initial placeholder was made from
the AllAlike instrument skeleton. Its current oscillator, filter and envelope are scaffolding only; none of their
laws or sound should be treated as a Prophecy model.

## Product shape

- One instrument per plug-in instance, hosted as VST3 or AUv2.
- The GUI, parameter handling, state and plug-in wrappers use the existing AllAlike and SynthLib conventions.
- The engine will be replaced incrementally as Prophecy behaviours are measured and fitted.

## Research and validation

The Prophecy hardware is the authority for audio captures and checks. Measurements should record the patch state,
MIDI events, sample rate, capture path and analysis method alongside each result. The engine will be developed from
those observations and validated against repeatable hardware captures.

The current code is a temporary host and UI scaffold. Its inherited oscillator, filter, envelope, effects, patch handling and hardware controls have not been validated against the Prophecy. Replace or remove each part before relying on it.

The first playable version (2026-11-21) has pages for Osc 1, Filter 1 and the Amp EG beside Global, named and ranged as the Prophecy's own controls. Filter 1 is the instrument's state-variable filter (code-notes/prophFilter.md), its fixed point checked against the instrument, with Cutoff, Resonance and the five types. The oscillator is still the skeleton's band-limited saw and square, and the Amp EG has the Prophecy's eight controls with approximate times. The skeleton's other pages stay hidden until rebuilt around the Prophecy's signal structure.

The fitted engine should offer both a fixed-point path that rounds and clips as the instrument does and a floating-point path for comparison. The fixed-point path must preserve each stage's rounding and overflow behavior rather than only matching the final coefficient values. Following the other AllAlike plug-ins, arithmetic mode and anti-aliasing are per-instance Global settings, held by the host and excluded from patch data. The choice is Maths (FLOAT/FIXED) in the Global page's PLUG-IN section, beside Anti-alias, as in the other plug-ins. So far only Filter 1 has both paths, and they differ by about -120 dB on a held note; the oscillator and envelopes gain theirs as they become the instrument's.

## First engine milestone

Choose a simple voice configuration and establish its clean signal path, note and velocity response, oscillator
behaviour, filter response and envelope timing. Fit each stage from captures, then check combinations and repeat
the measurements on the hardware. Keep measurement findings in this document or numbered code notes; keep
`Docs/todo.md` as a one-line-per-item task list.

## Status (2026-11-21)

### Done
- **Filter 1** (`code-notes/prophFilter.md`): the instrument's state-variable filter - one structure giving THRU, LPF,
  HPF, BPF and BRF - in fixed point, checked against the instrument over a cutoff change and at Resonance 99, and in
  floating point (within -95 dB of the fixed point below full scale).
  Cutoff target at all 100 steps, the 128-sample cutoff glide, Resonance as damping plus input-gain compensation plus a
  cutoff lift (known at 0, 10 .. 90, 99), the gain and damping glides.
- **Maths** (FLOAT/FIXED, Global, per instance) and the existing Anti-alias switch.
- **Osc Reset** (OFF/ON, Global, per instance, 2026-12-19): ON restarts a retriggered voice's oscillator phases, sounding or not, declicked (`code-notes/prophVoices.md` §49); OFF, the default, as the Prophecy.
- Engine at 48 kHz, the instrument's voice rate.
- Panel pages OSC, FILTER, AMP EG, GLOBAL with the Prophecy's own control names and ranges.

- **OSC 1, the Standard oscillator** (`code-notes/prophStdOsc.md`, 2026-12-12): saw, double saw, pulse, ramp and the
  high-note sine, in fixed point (checked against the instrument) and floating point. Wave, Edge,
  Wave Level, Ramp Level and Wave Form follow the instrument's laws, checked at every step.
- **The Reed oscillator, OSC 1** (`code-notes/prophReedOsc.md`, 2026-12-15): a waveguide reed - breath pressure and noise, a state-variable filter on the pressure difference, a two-region reed, one delay line read at two fractional taps into a scattering junction and a low-passed bell reflection. The fixed point is checked against the instrument, in all 13 instrument types.
- **The Comb Filter oscillator, OSC 1 and OSC 2** (`code-notes/prophCombOsc.md`, 2026-12-15): two combs in series
  with allpass interpolation, the loop low-pass and the noise, in fixed point (checked against the instrument) and floating
  point. Every Comb control follows the instrument's laws, Feedback's EG and source modulation
  included (the sources the engine does not have yet give nothing).
- **The VPM oscillator, OSC 1 and OSC 2** (`code-notes/prophVpmOsc.md`, 2026-12-15): phase modulation of a
  windowed, shaped carrier table, in fixed point (checked against the instrument) and floating point; every control
  by the instrument's laws, its modulation included.
- **The pitch section, OSC 2 Standard and the remaining modulations** (2026-12-16, voices notes §33-§40,
  modulators notes §8-§8a, plugin notes §24a): Pitch EG, bender ranges and steps, After Touch bend, Frequency Offset,
  Pitch Slope, scales, the program's portamento, EG time key tracking and velocity, resonance, effect balance and
  Chorus Depth modulation - each measured.
- **The MOD oscillator, OSC 2** (`code-notes/prophModOsc.md`, 2026-12-15): Ring, Cross and Sync in fixed
  point (checked against the instrument) and floating point. F.B. is the voice's last filtered sample until the mixer's
  feedback bus exists.
- **The sub oscillator and the mixer's Output1** (`Shared/Docs/code-notes/pzSubOsc.md`, voices notes §21, 2026-12-15):
  the sub checked against the instrument; OSC 2's program level and tuning; the level after Filter 1 calibrated to the
  instrument's. Program
  A000 with the stages still missing switched off matches the instrument within about 1 dB on every harmonic.
- **EG 1-4 and LFO 1-4** (`code-notes/prophModulators.md`, voices notes §22, 2026-12-15): the instrument's time,
  rate and pitch-intensity tables, the EG's curve and the LFO waves; routed to OSC 1 and OSC 2 pitch and to every
  oscillator model's mod-source selectors.
- **Filter 1's modulation** (voices notes §23, filter notes §11, 2026-12-15): EG, LFO and source modulation and key
  tracking in Cutoff steps, the EGs' velocity controls of level and time. A000 with Filter 2 and the effects still
  switched off matches the instrument's spectrum through the note.
- **Filter 2, the routing and Amp 1/2** (voices notes §24, 2026-12-15): the three routings as the instrument's
  source selects, square-law amps with key tracking, Mod.EG and Mod.Source, and an A.EG on the same law as EG 1-4.
- **Wah, Chorus and Delay** (`src/prophFx.c`, fx notes, 2026-12-15): the program's own effects, checked against the
  instrument - the wah exact, the delay and chorus by its laws. They always run; the older effects section is out of the
  path. One voice by default, as the instrument.
- **Distortion and Reverb** (`Shared/pzDistortion.c`, `Shared/pzReverb.c`, `src/prophFx.c`, fx notes §8-§13, 2026-12-16):
  in fixed point, checked against the instrument, with its law for every control. Across the 323 extra presets the
  envelope gap with Reverb fell from 8.7
  to 3.3 dB, and the distortion presets' level gap from 6.2 to 3.7.
- **Arpeggiator** (`src/prophArp.c`, prophArp notes, prophPlugin notes §23, 2026-12-16): the instrument's ten patterns in 128-byte records, with its laws for each - key order, octaves, the step patterns' four types, the random generator, gate to the next onset, ties, the controller law - checked note by note. Host tempo and song position; the patterns are saved with the instance; an ARP page edits the selected one.
- **2-band EQ and output pan** (fx notes §6-7, 2026-12-15): two peaking bands after the delay, and an equal-power pan
  with its modulation, by the instrument's laws; the stereo sides follow the instrument.
- **The whole program on the panel** (`code-notes/prophParams.md` §19, §20, 2026-12-15): all 594 program parameters on
  16 pages, loaded and saved; the OSC 1 and OSC 2 pages show the models the OSC Set chooses; what the engine does not
  play yet is drawn dimmed.
- **Programs from SysEx** (`code-notes/prophPatch.md`): the instrument's current-program dumps load, carrying what the
  engine models.

### Placeholder
- The other oscillator models (Brass, Reed, Pluck): a program with one on OSC 1 keeps OSC 1's controls; OSC 2 and the sub oscillator are the skeleton's.
- The amp EG: the Prophecy's eight controls with straight segments and approximate times.
- The stages after Filter 1 (amplifier, output); the mixer and Filter 1's input are the instrument's (filter notes §9, §10).
- Cutoff between Cutoff steps (modulation): linear interpolation of the 100-step table.

### Next, in order
1. Compare the factory programs with the reference (both banks load), then the stages after the filter.
2. The amp EG's times and segment curves.
3. Filter 2 and the filter routing; Input Trim; Cutoff key tracking, EG and LFO modulation at fine resolution.
4. The mixer, the amp stage before it, the output stage.
5. The other oscillator models, the LFOs and EGs, the effects.

