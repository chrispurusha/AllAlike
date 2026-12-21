# a303Plugin.c

The plug-in around the circuit voice (`src/tb303Circuit.c`): parameters, keys, the oversampling, the output and the
panel. The code points here as `// notes §k`.

## 1. The knobs into the voice

Each block the parameters are read into the voice's inputs (`tTbcIn`, tb303Circuit.md §1):

- Cutoff, Resonance, Decay and Accent are the knobs' positions, 0 to 1, shown 0 to 10.
- Env Mod is VR5, an "A" (audio taper) pot: its wiper travels `(100^x - 1) / 99` of the track at knob position `x`,
  about 9 % at mid-travel.
- Tuning is ±12 semitones, passed as octaves. Pitch bend is ± Bend Range (0 to 12 semitones, 2 by default), also in
  octaves.
- Waveform toggles Saw and Square.
- Soft Attack is `tb303c_soft()` (tb303Circuit.md §10): 0 (Off, as the board is) to 20 ms.
- The tolerances (the square's width, added noise, cutoff and resonance offsets) are left at the board's nominal.

## 2. Keys, slide and accent

One voice, last-note priority, as the TB-303 is played from a keyboard or a sequencer:

- A key pressed with no other held starts a note: the gate rises and the envelopes start.
- A key pressed while another is held SLIDES to it: the gate stays high and the CV goes through the slide's RC
  (tb303Circuit.md §1). This is how a slide is played from MIDI: overlap the notes.
- Releasing the newest key while an older one is still held slides back to the older one.
- A key pressed right after the gate fell drops the gate for 0.5 ms first, so two notes that only touch still start
  the envelopes again.
- Velocity 100 or more plays the note ACCENTED (`accentOn`); the Accent knob sets how much. 100 is this plug-in's
  own choice: a light touch plays normally, a firm one accents, and a sequencer writing accents as velocity 127
  against 100 or less gets what it means.

Notes are queued with their sample offset and played at that sample.

## 3. The internal rate

The voice runs at twice the host's rate below 80 kHz (88.2 or 96 kHz at 44.1 or 48), and at the host's rate from
88.2 kHz up. When it runs at twice the rate, SynthLib's half-band low-pass (`halfband.c`, the drum machines' too) takes it back
down: flat to 20 kHz and 100 dB down from 24.1 kHz at 88.2 kHz internal. Its delay is 34.5 host samples, reported to the
host as 34. At 88.2 kHz and above there is no latency.

## 4. The output

The voice's own output (tb303Circuit.md §8) peaks near 0.19 with the knobs at noon and near 1.0 with Resonance,
Env Mod and Accent full on an accented note. It is scaled by 1.8, by Volume (an "A" law like Env Mod's, -4 dB at
its default of 9) and by Headroom (SynthLib's eight steps, -6 dB by default). With everything at its default a note
peaks around -20 dBFS; the loudest settings at full Volume reach about -1 dBFS at the default Headroom. Volume
moves through a one-pole of about 20 ms so it does not click. Both channels carry the same mono signal.

## 5. The panel

SynthLib's panel (`synthlibPanelUi`), in the order the TB-303's own knobs are in: Tuning and Waveform (VCO), then
Cutoff, Resonance, Env Mod, Decay and Accent (VCF), Volume last. Soft Attack and Bend Range are this plug-in's
own and sit in EXTRAS on the second row, with Headroom under PLUG-IN.
