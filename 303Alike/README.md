# 303Alike

A bass line synthesizer inspired by the Roland TB-303, its voice simulated from the TB-303's main board schematic:
the VCO, the ladder filter, the envelopes, the accent and the slide, part by part, sample by sample. Not affiliated with or endorsed by Roland.

A SynthLib plug-in, VST3 and Audio Unit (`aumu A303 CPur`), mono, played from the host's MIDI. The voice is
`src/tb303Circuit.c` (notes in `Docs/code-notes/tb303Circuit.md`); the plug-in is `plugin/` (notes in
`Docs/code-notes/a303Plugin.md`); the sequencer, its randomizer and its editor are `plugin/monoSeq.c`,
`plugin/monoRand.c` and `plugin/monoSeqTab.c` (shared with 101Alike).

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).

## Controls

Four tabs: **303**, **SEQ**, **CIRCUIT** and **GLOBAL**.

- **303**: the TB-303's own knobs, in its order: **VCO** (Wave, a toggle, and Tuning), **VCF** (Cutoff, Resonance,
  Env Mod, Decay, Accent) and **VCA** (Volume). Under them:
  - **CONDITION**: **Condition**, how worn the unit is (New is the board exactly; turned up, every part strays from
    its value by its tolerance and the tuning drifts; each instance is a unit of its own, saved with the project),
    **VCF Trim** (TM3, the cutoff's trimmer, 63 kohm as trimmed) and **Soft Atk** (Off as the board is, up to 20 ms).
  - **DRIVE**: Overdrive, Distortion, Metal, Fuzz, Drive or Compressor, with **Tone** and **Depth** (0 off).
  - **DELAY**: Delay, Pan Delay, Chorus, Stereo Chorus, Flanger or Delay+Chorus, with **Time**, **Level** (0 off)
    and **Sync** to the host's tempo.
- **CIRCUIT**: a dial for each of the voice's parts the schematic names (the slide's, the ladder's, the envelopes'),
  from a quarter to four times the board's value; **BOARD** puts them back.
- **GLOBAL**: **Headroom** (the output lowered in steps, -6 dB by default), **Smooth** (the cutoff glides as it is
  turned), **Effects** (Off bypasses DRIVE and DELAY), **Bend** (pitch bend's reach, 0 to 12 semitones), **Ctrl
  Keys** and **Master** (A from 420 to 460 Hz).

Peak meters, a scope and a CLIP lamp show the output. The Help menu has a page for playing, the panel, Condition, the
effects, the sequencer and the randomizer.

## Sequencer (SEQ tab)

A step sequencer of this plug-in's own design, locked to the host's position and tempo, every note on its sample at
any sample rate:

- Eight variations, **A** to **H**, of up to 16 steps; each step has a note, its octave, a gate (rest, note or tie),
  an accent and a slide. **PLAY** chains variations in turn; **EDIT** picks the one shown; **VIEW** shows 1 to 8 at
  once; right-click a variation for Cut, Copy, Paste and Clear; **ROT** and shift-click selection.
- **Sync** starts and stops it with the host; **START** runs it on its own. **Scale** (the step) 1/8 to 1/32 with
  triplets, **Shuffle** 50 to 75 %, **Mode** Forward, Reverse, Ping-pong or Random, **Transpose** ±24 semitones.
- **Keys**: Play (the keys play the voice) or Transpose (a key moves the pattern by its distance from Root).
  GLOBAL's **Ctrl Keys**: MIDI notes 0 to 7 play variation A to H, 9 starts and 11 stops.
- **DRAG MIDI** drags the pattern out as a MIDI clip; with **CC 102** on, each slide carries controller 102 too, for
  hardware that glides only with it.

The randomizer: **GEN** writes a variation (or the steps selected) afresh, **MOD** changes a few steps, **UNDO**
goes back up to 64. Notes come from the **SCALE NOTES** keyboard (with scale presets) between **Low Key** and
**High Key**, centred on **Root**; **Density**, **Accent**, **Slide**, **Ties**, **Octave** and **Spread** set how
much of each; **RANDOMIZES** picks which parts of a step it may change.

A sequenced accent and slide drive the voice's own accent and slide.

## Presets

Two rows at the top: sounds, and patterns (the sequencer's settings with the pattern). The **Presets** menu stores,
renames and removes them; a host's program change loads a sound. There are no factory presets yet.

**Tails** on **GLOBAL** (off by default) lets a note still sounding when the preset changes end in its old sound, with
its echoes; the next note plays the new preset. Off, the sounding note turns into the new preset.

## MIDI

- One voice, the last key held plays.
- **Slide**: press a key while another is held and the pitch slides to it, the envelopes running on. Overlap two
  notes to slide.
- **Accent**: velocity 100 or more plays the note accented; the Accent knob sets how much.
- Pitch bend, by GLOBAL's Bend.

## Building

`./do-plugin` builds both formats (universal, ad-hoc signed) and installs them into `/Library/Audio/Plug-Ins`;
`./do-plugin au` or `vst3` builds one, `--no-install` leaves the installed copies alone. The VST3 needs the VST3 SDK
at `~/Documents/vst3sdk` (or `$VST3_SDK`); SynthLib is expected beside AllAlike. The plug-in runs the voice at twice
the host's rate below 88.2 kHz, which adds 34 samples of latency, and the drive another 15 while Effects is On; it
reports them to the host.

GPLv3. See [LICENSE](../LICENSE).
