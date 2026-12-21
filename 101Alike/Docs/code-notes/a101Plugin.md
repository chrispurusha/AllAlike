# a101Plugin.c

The plug-in around the circuit voice (`src/sh101Circuit.c`): parameters, keys, the oversampling, the output and the
panel. The code points here as `// notes §k`.

## 1. The panel into the voice

Each block the parameters are read into a `tSh101Panel` (sh101Circuit.md §10) and handed to `sh101v_panel()`, which
moves to it over 3 ms. Sliders are 0 to 1 as the slider stands, shown 0 to 10 as printed on the panel; switches are
their positions. Tune shows its ±64 cents (sh101Circuit.md §11) and the MODULATOR's Rate its rate in hertz
(`sh101c_lfo_hz()`). Pitch bend is the bender's lever (`sh101v_bend()`, -1 to 1), so Bend VCO and Bend VCF set how
far it moves the VCO and the VCF; the mod wheel is the bender pushed forward (`sh101v_mod_wheel()`) with LFO Mod
as its depth. The defaults are the voice's own resting panel (`sh101v_init()`), Porta Mode Auto.

## 2. Keys and portamento

One voice, last-note priority:

- A key pressed with no other held is a fresh note; one pressed while another is held is legato. ENV's trigger
  switch decides what legato does to the envelope (sh101Circuit.md §18).
- Releasing the newest key while an older one is still held returns to the older one, as a legato note.
- PORTAMENTO's switch: On glides every note at the Porta slider's time, Auto only legato notes, Off never
  (`sh101v_note_on()`'s glide, sh101Circuit.md §11).
- The keyboard has no velocity; velocity reaches the voice only through Vel VCF and Vel VCA (§12), Off by default.
- Hold (or the sustain pedal) with the arpeggio off keeps each key's note after the key is up, until Hold is let go
  (§10).

Notes are queued with their sample offset and played at that sample.

## 3. The internal rate

The voice is made for 96 kHz (sh101Circuit.md §10). It runs at twice the host's rate below 80 kHz (88.2 or 96 kHz
at 44.1 or 48) and at the host's rate from 88.2 kHz up. At twice the rate SynthLib's half-band low-pass
(`halfband.c`, the drum machines' too) takes it back down: flat to 20 kHz and 100 dB down from 24.1 kHz at 88.2 kHz
internal. Its delay, 34.5 host samples, is reported as 34. At 88.2 kHz and above there is no latency.

## 4. The output

The voice's output is 1.0 at 3 V on IC15 (sh101Circuit.md §19): the saw alone peaks near 0.44, all four sources
with RES full near 2.3. It is scaled by 0.8, by Volume (an audio-taper law, `(100^x - 1) / 99`, -4 dB at its
default of 9) and by Headroom (SynthLib's eight steps, -6 dB by default). With the defaults a note peaks around
-22 dBFS; the loudest panel at full Volume reaches about +1 dBFS at the default Headroom, which is what Headroom is
for. Volume moves through a one-pole of about 20 ms. Both channels carry the same mono signal.

## 5. The panel

SynthLib's panel (`synthlibPanelUi`) on a 900 x 532 canvas, with the preset rows, the meters and three tabs:

- 101: in the SH-101's order, ARPEGGIO, MODULATOR, VCO, SOURCE MIXER on the first row; VCF, VCA, ENV on the second;
  the controller's TUNE, PORTAMENTO (and its switch), TRANSPOSE and the bender's VCO, VCF and LFO MOD on the third,
  then VELOCITY (ours), Headroom and Volume last. The room left at the end of the second row is kept for effects.
- SEQ: the sequencer and randomizer, as 303Alike's (a303Plugin.md §6, monoSeqTab.md).
- CIRCUIT: the parts (§9).

## 6. The sequencer

monoSeq.c and monoRand.c, compiled from `../303Alike/plugin/` (monoSeq.md, monoRand.md), with the same parameters,
tab and key handling as 303Alike (a303Plugin.md §6). The SH-101 voice has no accent and no slide input, so:

- a step's slide is the voice's legato glide: `sh101v_note_on()` with legato and glide, at the Porta slider's time
  (a slide at Porta 0 is a legato change of pitch, no new attack);
- a step's accent is its velocity, 120 against 90 for the others (monoSeq.md §8), so it is heard only through Vel
  VCF and Vel VCA (§12);
- other notes glide as PORTAMENTO's switch says for a fresh note (On glides, Auto and Off do not).

## 7. Presets

As 303Alike's (a303Plugin.md §7): Sounds hold the 101 tab's parameters, the arpeggio's mode and rate, the velocity
amounts and the parts; Patterns hold the sequencer's and the pattern. No factory content; both lists open empty.

## 8. The saved state

The parameters are saved by the wrapper; the blob is the pattern under the magic `A1S2`. A project from before
(`A1S1`) opens with a cleared pattern.

## 9. The circuit's parts

As 303Alike's (a303Plugin.md §9), for `eShcPart` (sh101Circuit.md §2): VCF AND VCA (the IR3109's C48, C47, C50, C51,
and R130 into the VCA) and ENV (C59, R148, R141, R164, VR22, VR23, VR25), a quarter to four times the board's value,
shown in pF, nF, uF, ohm, kohm or Mohm. They are handed to the voice again after the rate changes.

## 10. The arpeggio and Hold

a101Arp.c (a101Arp.md). Each block, after the sequencer has taken its keys, every remaining key is told to the
arpeggio; with Arpeggio on the keys stop there and the arpeggio's notes play the voice (as fresh notes, through
PORTAMENTO's switch), each on its sample. With it Off the keys play the voice directly and Hold latches them: a key
let go while Hold is on is remembered and released when Hold is let go, or played again.

Hold is the Hold switch or the sustain pedal (a hidden parameter on MIDI CC 64), either one.

## 11. Meters

As 303Alike's (a303Plugin.md §10).

## 12. Velocity

The SH-101 has none; these are this plug-in's, both Off (0) by default. With `v` the note's velocity, 0 (velocity 1)
to 1 (127):

- Vel VCF lowers the VCF's Freq slider by `amount x 0.2 x (1 - v)` on its 0 to 1 travel, up to 2 on the panel's
  0 to 10 scale at the softest note and full amount (the slider spans about 14 octaves, so about 3 octaves). It is
  applied as the note starts, through the panel's 3 ms smoothing.
- Vel VCA lowers the output by `amount x 30 dB x (1 - v)`, through Volume's 20 ms one-pole.

Full velocity plays as if both were Off. The last note's velocity holds until the next note.
