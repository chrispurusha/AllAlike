# 303Alike

A bass line synthesizer inspired by the Roland TB-303, its voice simulated from the TB-303's main board schematic:
the VCO, the ladder filter, the envelopes, the accent and the slide, part by part, sample by sample.

A SynthLib plug-in, VST3 and Audio Unit (`aumu A303 CPur`), mono, played from the host's MIDI. The voice is
`src/tb303Circuit.c` (notes in `Docs/code-notes/tb303Circuit.md`); the plug-in is `plugin/` (notes in
`Docs/code-notes/a303Plugin.md`); the sequencer, its randomizer and its editor are `plugin/monoSeq.c`,
`plugin/monoRand.c` and `plugin/monoSeqTab.c` (shared with 101Alike).

## Controls

The TB-303's own knobs, in its order: **Tuning**, **Waveform** (Saw / Square, a toggle), **Cutoff**, **Resonance**,
**Env Mod**, **Decay**, **Accent**, and **Volume** last. Two of this plug-in's own: **Soft Attack** (Off as the board
is, up to 20 ms: the VCA opens over that long instead of at once) and **Bend Range** (pitch bend's reach, 0 to 12
semitones). **Headroom** lowers the output in steps (-6 dB by default). Peak meters, a scope and a CLIP lamp show the
output.

The **CIRCUIT** tab has a dial for each of the voice's parts the schematic names (the slide's, the ladder's, the
envelopes'), from a quarter to four times the board's value; **BOARD** puts them back.

## Sequencer (SEQ tab)

A step sequencer of this plug-in's own design, locked to the host's position and tempo, every note on its sample at
any sample rate:

- Eight variations, **A** to **H**, of up to 16 steps; each step has a note, its octave, a gate (rest, note or tie),
  an accent and a slide. **PLAY** chains variations in turn; **EDIT** picks the one shown; **VIEW** shows 1 to 8 at
  once; right-click a variation for Cut, Copy, Paste and Clear; **ROT** and shift-click selection.
- **Sync** starts and stops it with the host; **START** runs it on its own. **Step** 1/8 to 1/32 with triplets,
  **Swing** 50 to 75 %, **Mode** Forward, Reverse, Ping-pong or Random, **Transpose** ±24 semitones.
- **Keys**: Play (the keys play the voice) or Transpose (a key moves the pattern by its distance from Root).
  **Ctrl Keys**: MIDI notes 0 to 7 play variation A to H, 9 starts and 11 stops.
- **DRAG MIDI** drags the pattern out as a MIDI clip.

The randomizer: **GEN** writes a variation (or the steps selected) afresh, **MODIFY** changes a few steps, **UNDO**
goes back up to 64. Notes come from the **SCALE NOTES** keyboard (with scale presets) between **Low Key** and
**High Key**, centred on **Root**; **Density**, **Accent**, **Slide**, **Ties**, **Octave** and **Spread** set how
much of each; **RANDOMIZES** picks which parts of a step it may change.

A sequenced accent and slide drive the voice's own accent and slide.

## Presets

Two rows at the top: sounds, and patterns (the sequencer's settings with the pattern). The **Presets** menu stores,
renames and removes them; a host's program change loads a sound. There are no factory presets yet.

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
