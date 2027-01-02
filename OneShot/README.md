# OneShot

A layered sample player as a VST3 and Audio Unit instrument, built on SynthLib (macOS, arm64 + x86_64).

Four layers per instance, each with its own key range: a sample held in memory, a Body (a kick body synthesised from
its own controls), a Perc (hats, snares, claps and other percussion synthesised from tuned partials and shaped
noise) or a Drum (an analogue drum voice simulated part by part - the 808 and 909
kicks, from 808Alike and 909Alike). Meant for drum and percussion hits - one instance per pad in a Drum Rack, with ordinary effect
plug-ins after it. Not yet: the other drum voices, a category browser, OGG, and keeping the sample inside the project.

```
./do-plugin              # both formats, installed to /Library/Audio/Plug-Ins/VST3 and .../Components
./do-plugin vst3         # one format
./do-plugin --no-install
```

The VST3 half needs the VST3 SDK at `~/Documents/vst3sdk` (or `$VST3_SDK`); `./do-plugin au` does not.
Run `./do-uncrustify` after editing.

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).

## The panel
- Top row: **CLIP** lights when the output reaches full scale. **< Preset / Preset >** step through the `.oneshot` presets
  in the folder of the last one loaded or saved, **Load Preset...** opens one; its name follows. **Play** (or Space)
  plays every layer; **Auto-play** (also Controls > Play on Load) plays each sample or preset as you step to it. At the
  right, an oscilloscope and the output's left and right meters.
- Under the layer tabs, the shown layer's row: **< Sample / Sample >** (and the arrow keys) step through the other
  samples in the same folder, wrapping; **Load Sample...** opens SynthLib's file browser (WAV PCM 8/16/24/32, float, and
  AIFF/AIFC); **Reset** returns every control to its default, keeping the sample. A click on the waveform plays the layer.
  A Perc, Drum or Body layer has no sample, so only Reset shows.
- Under each layer's tab: **Source** - Sample (the layer plays a sample), Drum (an analogue drum voice simulated part by part: the 808 or 909 kick, with Gain, the original's own dials and its circuit's parts; BOARD puts the parts back), Perc (percussion from partials and noise) or Body (a kick body synthesised from its own controls) - then **Mute**, **Clear**.
- Perc: Tone (Freq, Sweep, Time, Partials, Stretch, Bright, Decay, Damping), Noise (Seed, Low, High, Ring, Darken), Noise
  Shape (Bursts and Spacing for a clap, Attack, Decay, Tail, Tail Time) and Mix (tone against noise, Level).
- Body: Sweep (Start, End, Sweep, Curve, Shape Classic/Hard, Chirp, Deep), Wave (Phase, Low Cut, Drive Mode, Drive), Body
  (Attack, Hold, Decay), Fade (Cut, Time, Width under a click layer; Level). Made again on the loader thread when a control
  changes, so a hit costs what a sample costs; a change is heard from the next note.
- **Browse** shows folders and sounds in place of the controls: click a sound to hear it, double-click it to load it, or
  drag it to a layer's tab. Sound files can also be dropped on the panel from elsewhere, several at once for several layers
- **Global** tab: Punch, Clip, High Shelf, EQ Gain and Freq, Level on all layers together; Anti-alias (On: bodies made at 4x)
  and Precision (32-bit rounds body settings to 32-bit floats, 64-bit keeps doubles).
- Pitch: Tune (±24 st), Fine (±50 ct), Keys (play at the note's pitch from Root), Root (C3 = 60).
- Play: Mode (One Shot ignores the note off, Gate releases at it), Voices (Mono, the default, cuts the last hit; Poly overlaps), Reverse
  (backwards; Start and End count in the order it plays).
- Trim: Delay (0-2 s before a note sounds, microsecond steps at the bottom - for lining up layers), Start (0-2 s into
  the sample, fine at the bottom), End (0-100% of its length, shown as a time), Snap (Start and End to the nearest zero
  crossing; Off fades in and out over 1 ms instead). The waveform shows Start to End, with a sliver either side.
- Velocity (how far velocity moves the level). On a Drum layer a softer note is the circuit struck less hard, not the same
  hit turned down, and the 909 kick is a little different every time, as its noise makes it.
- Output: Pan, Volume (-57..+6 dB in 0.5 dB steps; default -6 dB).
- Stretch: the length x0.25..x4 with the pitch kept; Sync stretches it from the sample's own tempo (BPM) to the host's
  as well; Protect (default 5 ms) keeps the start untouched while the rest takes up the change, and its Snap (default On)
  moves Protect's end to the nearest zero crossing. While stretching, Tune
  and Keys change the pitch but not the length, and the envelope's times stretch with the sample.
  Material says what is stretched: Auto (judges the sample), Drums, Solo, Tonal or Pad. Time-stretching is
  SynthLib's own.
- Layers: four, on the tabs under the sample bar, each its own sample with every control below and a key range (Low,
  High; default the whole keyboard). A note plays every layer whose range takes it, all in step. Under each tab, Mute silences its layer and Clear empties it (its settings stay). Play sounds the stack
  at the shown layer's root key; a click on the waveform, that layer alone.
- Filter (per layer): Low Cut and High Cut, 20 Hz-20 kHz; LC Vel and HC Vel (-8 to +8 octaves: how far velocity
  moves each; the dial is the hardest hit's cutoff); Slope Soft (Low Cut 12 dB/octave with a gentle knee, High
  Cut 6 dB/octave), 12 or 24 dB/octave.
- Saturation (per layer): Classic (soft), Drums (hard clip) or Tape (with Warmth and HF), Gain and Output.
  The 2x Oversample button on its heading (or Controls > Oversample Saturation 2x) makes it cleaner. Beside it, Linear
  (linear-phase filters: 0.5 ms latency on the whole instance, which the host compensates) or Min Phase (no latency; a
  few samples of phase shift, mostly in the highs). Controls > Minimum Phase Oversampling does the same.
- Double-click any dial to put it back to its default.
- Envelope (Shift-drag any dial for fine steps; Attack has 1000, 195 of them in its first 5 ms): AHR (Attack, Hold, then Release to silence - the usual one-shot drum envelope) or AHDSR, with a curve on
  Attack, Decay and Release (-100..+100; Decay and Release default to +50). Hold at its top is Inf: the whole sample
  plays, which with Attack 0 is the default, so a loaded sample sounds as it is. Decay and Sustain are AHDSR's and
  greyed in AHR; AHDSR's Release needs Gate mode. In Gate mode a note off always starts the Release. The envelope is
  drawn over the waveform.

The project saves the sample's path, not the sample.

## Docs
- `Docs/todo.md` - what is next; `Docs/to-test.md` - built but not yet tried in a host.
- `Docs/code-notes/<file>.md` - the longer comments, numbered; code points there as `// notes §k`.
- `tools/osTest.c` - offline check of the loader and the voice; `tools/osAliasTest.c` - the interpolator's aliasing; `tools/osCacheTest.c` - the resampled copies; `../Shared/tools/layerFxTest.c` - the filter slopes and saturation aliasing (see their headers).
