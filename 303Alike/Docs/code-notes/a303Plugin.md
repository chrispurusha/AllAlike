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

SynthLib's panel (`synthlibPanelUi`) on a 900 x 532 canvas, with the preset rows, the meters and three tabs:

- 303: the TB-303's own knobs in its order, Tuning and Waveform (VCO), then Cutoff, Resonance, Env Mod, Decay and
  Accent (VCF); Soft Attack and Bend Range are this plug-in's own, in EXTRAS. The second row has PLUG-IN (Headroom)
  and OUTPUT (Volume, last); the room left of them is kept for DRIVE and DELAY.
- SEQ: the sequencer's and randomizer's controls (§6) over the pattern editor (monoSeqTab.md).
- CIRCUIT: the parts (§9).

## 6. The sequencer

monoSeq.c (monoSeq.md) runs inside process(): its parameters are a block from `kSeqFirst` (monoSeq.md §9), the
randomizer's from `kRandFirst` (monoRand.md §1). Each block, before the voice is run:

- the host's notes are offered to the sequencer (`mseqp_key`): control keys and transposing keys stop there
  (monoSeq.md §6); the rest go to the voice as in §2;
- the sequencer's events and the keys' are merged, each on its own sample.

A step's note-on is `play_note` with the step's accent as the voice's `accentOn` and the step's slide as its
`slide`, so a sequenced accent and slide are the voice's own, not velocity and overlap. A step's gate-off drops the
gate. The SEQ tab's grid edits the editor's copy; the audio thread picks it up at its next block.

## 7. Presets

SynthLib's preset store (`synthlibPresets`) with two lists, shown as two rows at the top:

- Sounds (`Presets.txt`): the 303 tab's parameters and the circuit's parts.
- Patterns (`Pattern Presets.txt`): Step, Swing, Mode, Transpose, Root, Low Key, High Key and the scale, with the
  pattern itself as the preset's extra (monoSeq.md §7).

There is no factory content: both lists open empty and fill as the user stores. A host's program change sets the
hidden Program parameter; a change (not the host re-sending the same value) asks the audio thread to recall that
sound slot, which it does when the store's lock is free; an empty slot changes nothing. The slot loaded is kept for
the rows to show; loading a saved state forgets it, as the state may be anything.

## 8. The saved state

The parameters are saved by the wrapper. The plug-in's own blob is the pattern (monoSeq.md §6) under the magic
`A3S2`; a project saved before the sequencer (`A3S1`) opens with a cleared pattern.

## 9. The circuit's parts

The CIRCUIT tab has a dial for each of the voice's parts (`eTbcPart`, tb303Circuit.md), grouped by where they sit:
SLIDE (C35, R93), VCF: LADDER (C18, C19, C24, C26, C25, VR4), VCF: ENVELOPE (C62, R138, VR6), ACCENT SWEEP (C13,
R46) and VCA: ENVELOPE (C42, R123). Each dial runs from a quarter to four times the board's value, the board's at
its centre:

    value = board x 4^(2n - 1)

shown in nF, uF, kohm or Mohm. BOARD puts them all back. A part is handed to the voice only when its dial moves, and
all of them again after the rate changes, since `tb303c_init` starts from the board's. The tab's colours are the
303 tab's, dimmed.

## 10. Meters

SynthLib's levels (`synthlibLevels`): the output's peak meters, a scope and a CLIP lamp drawn beside the title,
written from the main output after Volume and Headroom; the note the voice plays is passed along so the scope can
lock to its period.
