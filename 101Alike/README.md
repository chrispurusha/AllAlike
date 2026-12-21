# 101Alike

A monophonic synthesizer inspired by the Roland SH-101, its voice simulated from the SH-101's service notes: the
circuit diagrams, the parts list and the IR3109's data sheet, solved sample by sample.

A SynthLib plug-in, VST3 and Audio Unit (`aumu A101 CPur`), mono, played from the host's MIDI. The voice: the
MODULATOR, pitch and portamento, the CEM3340 VCO with band-limited edges, the sub-oscillator, the noise, the source
mixer, the IR3109 VCF and its control, the envelope and its triggers, and the BA662 VCA (`src/sh101Circuit.c`, notes
in `Docs/code-notes/sh101Circuit.md`); the plug-in is `plugin/` (notes in `Docs/code-notes/a101Plugin.md`). There
is no arpeggiator or sequencer yet: see `Docs/todo.md`.

## Controls

The SH-101's panel in the order the signal meets it:

- **MODULATOR**: Rate, Wave (Triangle, Square, Random, Noise)
- **VCO**: Mod, Range (16' to 2'), Pulse Width and its source (LFO, Manual, Env)
- **SOURCE MIXER**: Pulse, Saw, Sub and its mode (1 Oct, 2 Oct, 2 Oct pulse), Noise
- **VCF**: Freq, Res, Env, Mod, Kybd
- **VCA**: Env or Gate
- **ENV**: Trigger (Gate+Trig, Gate, LFO), A, D, S, R
- **CONTROLLER**: Tune, Portamento and its switch (On, Off, Auto), Transpose (L, M, H), the bender's VCO, VCF and
  LFO Mod

then **Headroom** (the output lowered in steps, -6 dB by default) and **Volume** last.

## MIDI

- One voice, the last key held plays; letting it go returns to a key still held. No velocity, as the keyboard.
- Pitch bend is the bender's lever; the mod wheel is the bender pushed forward (LFO Mod sets the depth).

## Building

`./do-plugin` builds both formats (universal, ad-hoc signed) and installs them into `/Library/Audio/Plug-Ins`;
`./do-plugin au` or `vst3` builds one, `--no-install` leaves the installed copies alone. The VST3 needs the VST3 SDK
at `~/Documents/vst3sdk` (or `$VST3_SDK`); SynthLib is expected beside AllAlike. The plug-in runs the voice at twice
the host's rate below 88.2 kHz, which adds 28 samples of latency; it reports them to the host.

GPLv3. See [LICENSE](../LICENSE).
