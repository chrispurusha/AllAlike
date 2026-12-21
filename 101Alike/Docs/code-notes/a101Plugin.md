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
- The keyboard has no velocity: a note's velocity is ignored.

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

SynthLib's panel (`synthlibPanelUi`), in the SH-101's order: MODULATOR, VCO, SOURCE MIXER on the first row; VCF,
VCA, ENV on the second; the controller's TUNE, PORTAMENTO (and its switch), TRANSPOSE and the bender's VCO, VCF and
LFO MOD on the third, then Headroom and Volume last.
