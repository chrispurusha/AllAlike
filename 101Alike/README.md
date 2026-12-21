# 101Alike

A monophonic synthesizer inspired by the Roland SH-101, its voice simulated from the SH-101's service notes: the
circuit diagrams, the parts list and the IR3109's data sheet, solved sample by sample.

A SynthLib plug-in, VST3 and Audio Unit (`aumu A101 CPur`), mono, played from the host's MIDI. The voice: the
MODULATOR, pitch and portamento, the CEM3340 VCO with band-limited edges, the sub-oscillator, the noise, the source
mixer, the IR3109 VCF and its control, the envelope and its triggers, and the BA662 VCA (`src/sh101Circuit.c`, notes
in `Docs/code-notes/sh101Circuit.md`); the plug-in is `plugin/` (notes in `Docs/code-notes/a101Plugin.md`); the
arpeggio is `plugin/a101Arp.c`, and the sequencer is 303Alike's (`../303Alike/plugin/monoSeq.c` and its
neighbours), compiled from there.

## Controls

The SH-101's panel in the order the signal meets it:

- **ARPEGGIO**: Off, Up, Up&Down, Down; Rate (1/4 to 1/32 with triplets, on the host's beat); Hold
- **MODULATOR**: Rate, Wave (Triangle, Square, Random, Noise)
- **VCO**: Mod, Range (16' to 2'), Pulse Width and its source (LFO, Manual, Env)
- **SOURCE MIXER**: Pulse, Saw, Sub and its mode (1 Oct, 2 Oct, 2 Oct pulse), Noise
- **VCF**: Freq, Res, Env, Mod, Kybd
- **VCA**: Env or Gate
- **ENV**: Trigger (Gate+Trig, Gate, LFO), A, D, S, R
- **CONTROLLER**: Tune, Portamento and its switch (On, Off, Auto), Transpose (L, M, H), the bender's VCO, VCF and
  LFO Mod

then this plug-in's **VELOCITY** (Vel VCF and Vel VCA, Off by default), **Headroom** (the output lowered in steps,
-6 dB by default) and **Volume** last. Peak meters, a scope and a CLIP lamp show the output.

The **CIRCUIT** tab has a dial for each of the voice's parts the schematic names (the VCF's capacitors, the
envelope's), from a quarter to four times the board's value; **BOARD** puts them back.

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

The SH-101 voice has no accent or slide input: a slide is a legato glide at the Portamento time, an accent is
velocity 120 (against 90), heard through Vel VCF and Vel VCA.

## Presets

Two rows at the top: sounds, and patterns (the sequencer's settings with the pattern). The **Presets** menu stores,
renames and removes them; a host's program change loads a sound. There are no factory presets yet.

## MIDI

- One voice, the last key held plays; letting it go returns to a key still held. Velocity only through VELOCITY.
- The **arpeggio** plays the keys held one at a time, the first at once, the rest on the host's beat; **Hold** or the
  sustain pedal keeps them going (with the arpeggio off, it holds the notes).
- Pitch bend is the bender's lever; the mod wheel is the bender pushed forward (LFO Mod sets the depth).

## Building

`./do-plugin` builds both formats (universal, ad-hoc signed) and installs them into `/Library/Audio/Plug-Ins`;
`./do-plugin au` or `vst3` builds one, `--no-install` leaves the installed copies alone. The VST3 needs the VST3 SDK
at `~/Documents/vst3sdk` (or `$VST3_SDK`); SynthLib is expected beside AllAlike. The plug-in runs the voice at twice
the host's rate below 88.2 kHz, which adds 28 samples of latency; it reports them to the host.

GPLv3. See [LICENSE](../LICENSE).
