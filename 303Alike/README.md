# 303Alike

A bass line synthesizer inspired by the Roland TB-303, its voice simulated from the TB-303's main board schematic:
the VCO, the ladder filter, the envelopes, the accent and the slide, part by part, sample by sample.

A SynthLib plug-in, VST3 and Audio Unit (`aumu A303 CPur`), mono, played from the host's MIDI. The voice is
`src/tb303Circuit.c` (notes in `Docs/code-notes/tb303Circuit.md`); the plug-in is `plugin/` (notes in
`Docs/code-notes/a303Plugin.md`). There is no sequencer yet: see `Docs/todo.md`.

## Controls

The TB-303's own knobs, in its order: **Tuning**, **Waveform** (Saw / Square, a toggle), **Cutoff**, **Resonance**,
**Env Mod**, **Decay**, **Accent**, and **Volume** last. Two of this plug-in's own: **Soft Attack** (Off as the board
is, up to 20 ms: the VCA opens over that long instead of at once) and **Bend Range** (pitch bend's reach, 0 to 12
semitones). **Headroom** lowers the output in steps (-6 dB by default).

## MIDI

- One voice, the last key held plays.
- **Slide**: press a key while another is held and the pitch slides to it, the envelopes running on. Overlap two
  notes to slide.
- **Accent**: velocity 100 or more plays the note accented; the Accent knob sets how much.
- Pitch bend, by Bend Range.

## Building

`./do-plugin` builds both formats (universal, ad-hoc signed) and installs them into `/Library/Audio/Plug-Ins`;
`./do-plugin au` or `vst3` builds one, `--no-install` leaves the installed copies alone. The VST3 needs the VST3 SDK
at `~/Documents/vst3sdk` (or `$VST3_SDK`); SynthLib is expected beside AllAlike. The plug-in runs the voice at twice
the host's rate below 88.2 kHz, which adds 28 samples of latency; it reports them to the host.

GPLv3. See [LICENSE](../LICENSE).
