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
for. Volume moves through a one-pole of about 20 ms. Both channels carry the same mono signal until the reverb
(§17) makes them differ.

## 5. The panel

SynthLib's panel (`synthlibPanelUi`) on a 900 x 532 canvas, with the preset rows, the meters and six tabs:

- 101: in the SH-101's order, MODULATOR (Rate, Wave, Env Trig), VCO (Mod, Range, PW, PW Mod), SOURCE MIXER (Square,
  Saw, Sub Osc, Sub Type, Noise) on the first row; VCF (Freq, Res, Env, Mod, Kybd) and VCF ENV (§15) on the second;
  VCA (Mode and the instrument's ENV, A D S R), PORTAMENTO (Mode, Time) and OUTPUT (Volume, last) on the third.
- ARP: ARPEGGIO (Arpeggio, Type, Step, Hold) and SCATTER (Type, Depth) (§10, §16).
- SEQ: the sequencer and randomizer, as 303Alike's (a303Plugin.md §5, §6, SynthLib monoSeqTab.c.md), with Seq (§6)
  first.
- EXTRAS: TB-303 (§13), VELOCITY (§12), AMP and EFFECTS (§17).
- CIRCUIT: VOICE (BOARD), VCF: IR3109 and ENVELOPES: ADSR with R196 (§9).
- GLOBAL: PLUG-IN (Headroom, Osc Reset, Effects), PLAY (Bend Range, the bender's Bend VCO, Bend VCF and LFO Mod,
  TRANSPOSE, Ctrl Keys), TUNING (Master, Tune) (§14).

Two-option controls are toggles. A control that does nothing as set is grey (`panel_lit`): the PORTAMENTO Time when
its Mode is Off or TB-303 Slide is on, the Mode when Slide is on; the arpeggio's controls when Seq is on; VCF ENV's
ADSR when it is Shared; Scatter's Depth when its Type is Off; the effects when Effects is Off, and Delay Time and
Sync while the Delay is 0. The preset rows start at x 416 (`BAR_X`), clear of the sixth tab.

## 6. The sequencer

SynthLib's monoSeq.c and monoRand.c (their notes monoSeq.c.md, monoRand.c.md), with the same parameters,
tab and key handling as 303Alike (a303Plugin.md §6). The SH-101 voice has no accent and no slide input, so:

- a step's slide is the voice's legato glide: `sh101v_note_on()` with legato and glide, at the Porta slider's time
  (a slide at Porta 0 is a legato change of pitch, no new attack);
- a step's accent is its velocity, 120 against 90 for the others (SynthLib monoSeq.c.md §8), so it is heard only through Vel
  VCF and Vel VCA (§12);
- other notes glide as PORTAMENTO's switch says for a fresh note (On glides, Auto and Off do not).

Seq, first on the SEQ tab, gives the sequencer the voice. Off (the default), the sequencer is silent whatever its
Sync and START say, and the keys and the arpeggio play; On, it plays and the arpeggio is off (its controls grey).

The host's Stop (2027-01-01) also lets go of every key the plug-in holds (SynthLib synthlibPlugin.h §32). Hold's and the arpeggio's
included; and the sequencer switched off ends its note.

## 7. Presets

As 303Alike's (a303Plugin.md §7): Sounds hold the 101 tab's parameters, the arpeggio's mode and rate, the velocity
amounts and the parts; Patterns hold the sequencer's and the pattern. No factory content; both lists open empty.

## 8. The saved state

The parameters are saved by the wrapper; the blob is the pattern under the magic `A1S2`. A project from before
(`A1S1`) opens with a cleared pattern.

Since 2026-12-21 the arpeggio is two parameters, the Arpeggio switch and its Type, where it was one list (Off, Up,
Up&Down, Down). A project saved before opens with the arpeggio off and its old entry read as a Type; few users,
so it is not converted.

## 9. The circuit's parts

As 303Alike's (a303Plugin.md §9), for `eShcPart` (sh101Circuit.md §2): VCF: IR3109 (C48, C47, C50, C51, and R130
into the VCA) and ENVELOPES: ADSR (C59, R148, R141, R164, VR22 A, VR23 D, VR25 R), a quarter to four times the
board's value, shown in pF, nF, uF, ohm, kohm or Mohm. They are handed to the voice again after the rate changes.

R196 (Drawn or Board) says where R196 sits (sh101Circuit.md §8); Drawn, the schematic's, is the default. It matters
only with the VCA's Mode at ENV and is grey otherwise.

## 10. The arpeggio and Hold

a101Arp.c (a101Arp.md). Arpeggio switches it on; Type is Up, U&D, Down, or one of the three over two octaves
(a101Arp.md §1), Step its rate. Each block, after the sequencer has taken its keys, every remaining key is told to the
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

- Vel VCF Env (VELOCITY's VCF Env) scales the VCF's Env slider by `1 - amount x (1 - v)`, 0 to 10 on the panel.

Full velocity plays as if all three were Off. The last note's velocity holds until the next note.

## 13. TB-303

Two of a TB-303's habits, ours, Off at first:

- Slide: a key pressed while another is held glides to its pitch in a TB-303's slide time (22 ms, R93 x C35) and
  does not attack again; a key on its own plays as usual, and letting a key go back to one still held slides there
  too. PORTAMENTO is grey while it is on, since the slide replaces it.
- Accent: a note with velocity over 100 is accented: the voice's accent (sh101Circuit.md §25) opens the filter by
  up to 1.5 octaves along a sweep that rises in 47 ms and falls in 250 ms, and lifts the level by up to 6 dB. The
  knob is how much.

A sequenced step's accent (velocity 120) is heard through Accent, too.

## 14. GLOBAL

Headroom (§4); Osc Reset, which starts the VCO's cycle afresh on a note played from silence (sh101Circuit.md §23);
Effects (§17); Bend Range, 1 to 24 semitones, 12 at first, the hardware's reach with Bend VCO at 10 (sh101Circuit.md
§22); the bender's Bend VCO, Bend VCF and LFO Mod, TRANSPOSE and Ctrl Keys, which were on the 101 tab's CONTROLLER;
Master, A from 420 to 460 Hz, 440 at first; and Tune, the instrument's own fine tune.

## 15. VCF ENV

The SH-101 has one envelope, for the VCA and the VCF together. VCF ENV is ours: Shared is the
instrument; Own (the default since 2026-12-21, owner) gives the VCF an ADSR of its own (sh101Circuit.md §21), A 0, D 4, S 6, R 2 at first, and leaves the
instrument's for the VCA and the pulse width.

## 16. Scatter

ARP's SCATTER varies the arpeggio's rhythm (a101Arp.md §5): Type Off, Rests, Octaves, Ratchet, Accents or Long, and
Depth, how many of every eight steps it touches, half at first.

## 17. The effects

SynthLib's `fxTone`, `fxCrusher`, `fxDelay` (as `eFxDelayVoiceMono`, the echo type) and `fxReverb` (SynthLib
fxModules.md), on EXTRAS as AMP (Tone) and EFFECTS (Crusher, Reverb, Delay, Time, Sync), every knob 0..255. The order
is the voice, Tone, Crusher, the Volume (with velocity and Headroom), the Delay, and the Reverb, which hears the
echoes. They run at the host's rate, after the voice's decimation (§3), on chunks of at most 256 samples; the delay's
and the reverb's lines are allocated when the instance is made and reallocated in `prepare`, never on the audio
thread. The delay's tempo is the host's, kept when the host stops (120 at first).

Tone and Crusher hear the voice at full Volume; the Crusher counts its 128 steps from 1.0 there. Tone shows -127 to
+127, 0 flat. Delay Time shows milliseconds, or a note value with Sync On.

None adds latency. Defaults: Tone 0 (flat), Crusher, Reverb and Delay 0, Time 128 (201 ms), Sync Off, Effects On.
With everything at 0 the output is the voice to within 1e-7 of its peak; Effects Off skips them all and is the voice
bit for bit as before the effects were added (both checked against the earlier build).

**Switched on again they start from silence (2027-01-02).** While Effects is off nothing runs, so the delay and the reverb held their last sound, and
it came back with the switch, however much later.

## 18. Opening on the first preset (2026-12-21)

A new instance opens on each list's first preset (owner): the plug-in has no factory presets, so the first is slot 1
of the user's own file, when there is one (SynthLib `synthlibPresets.c.md` §5). At load, `slp_opening` writes the
sound's (or kit's) values into the defaults of a copy of the parameter table, which the wrapper is given, so a host's
generic panel and a reset agree with what the instance opens on; at create it loads that pattern into the
sequencer. The slot shown starts at 1 then, else none. A host restoring a saved project replaces it all, as before.
With no presets stored, nothing changes.

## 19. Tails: a change of preset (2026-12-22)

Without it a preset change moves the values under a sounding note: no click, but the note turns into the new sound half
way, by up to its own level or more (measured 2026-12-22 over four changes). The owner had not heard it as a fault and
asked for protection as an option, so **Tails is Off by default** and Off is sample for sample what it was.

On, the voice is a `tLine` - voice, decimator, gain, Tone, Crusher, Delay and Reverb - and there are two. The change (`tail_take()`, through SynthLib's `synthlibTails`)
leaves the playing one as the tail with the values it had and gives the keys the other, at rest. Checks: a released or
held note through a change is identical to the same note with no change, eight pairs of presets.

- **The old note ends when it would have**: at its key's release, the sequencer's or arpeggio's note off, or the next note, as the voice is
  monophonic. A key held through the change goes on sounding the old preset; the next key plays the new one.
- **A voice not yet heard takes its values at once** (`unheard`): the Volume and the echo time
  do not glide from the old preset's.
- The tail is over after 4.1 s under -100 dB, longer than the longest echo.
- A second change while a tail sounds fades it over 5 ms first.
- Only the sound row does this; a pattern changes no sound. The tail costs a second voice while it lasts.

## 20. The front panel's keys and PLAY (2026-12-22)

The drawn panel's keys are pressed on the editor's thread: a `tSynthLibKeyRing` takes them, and the audio thread plays them at the
start of its next block, on the plug-in's own voices. The canvas is 970 wide
so that seven tabs clear the preset rows.

## 21. Asleep while nothing sounds (2026-12-29)

As 303Alike: the gate down, no note in the block and the output under -100 dB for 4.1 s, and the voice is not run: 1.8 % of a core
before, 0.05 % now. The MODULATOR goes on (`sh101v_idle()`, sh101Circuit notes §27). HOLD holds the gate, so a held note never sleeps.
