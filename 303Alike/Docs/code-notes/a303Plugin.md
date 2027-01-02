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
- Keys struck at the same sample (a chord) are one new note, the last of them: there is nothing sounding to slide from (`fresh`; until
  2026-12-25 the second slid from a gate the circuit had never seen rise, and nothing sounded).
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
moves through a one-pole of about 20 ms so it does not click. With the effects off both channels carry the same
mono signal; DELAY's stereo types make them differ (§15).

## 5. The panel

SynthLib's panel (`synthlibPanelUi`) on a 900 x 532 canvas, with the preset rows, the meters and four tabs:

- 303: the TB-303's own knobs in its order: VCO (Wave, Tuning), VCF (Cutoff, Resonance, Env Mod, Decay, Accent),
  VCA (Volume). The second row: CONDITION (Condition, VCF Trim, Soft Attack, §12, §14), DRIVE and DELAY (§15).
- SEQ: SEQUENCER and RANDOMIZE, then RANDOMIZES, SCALE and SCALE NOTES, over the pattern editor (§6, SynthLib
  monoSeqTab.c.md).
- CIRCUIT: VOICE (BOARD) and the parts (§9).
- GLOBAL: PLUG-IN (Headroom, Smooth, Effects), PLAY (Bend Range, Ctrl Keys), TUNING (Master) (§11).

Two-option controls are toggles. Ctrl Keys is on GLOBAL so the SEQUENCER row has room for RANDOMIZE beside it.

## 6. The sequencer

monoSeq.c (SynthLib monoSeq.c.md) runs inside process(): its parameters are a block from `kSeqFirst` (SynthLib monoSeq.c.md §9), the
randomizer's from `kRandFirst` (SynthLib monoRand.c.md §1). Each block, before the voice is run:

- the host's notes are offered to the sequencer (`mseqp_key`): control keys and transposing keys stop there
  (SynthLib monoSeq.c.md §6); the rest go to the voice as in §2;
- the sequencer's events and the keys' are merged, each on its own sample.

A step's note-on is `play_note` with the step's accent as the voice's `accentOn` and the step's slide as its
`slide`, so a sequenced accent and slide are the voice's own, not velocity and overlap. A step's gate-off drops the
gate. The SEQ tab's grid edits the editor's copy; the audio thread picks it up at its next block.

The host's Stop (2027-01-01) also lets go of every key the plug-in holds (SynthLib synthlibPlugin.h §32).

## 7. Presets

SynthLib's preset store (`synthlibPresets`) with two lists, shown as two rows at the top:

- Sounds (`Presets.txt`): the 303 tab's parameters and the circuit's parts.
- Patterns (`Pattern Presets.txt`): Step, Swing, Mode, Transpose, Root, Low Key, High Key and the scale, with the
  pattern itself as the preset's extra (SynthLib monoSeq.c.md §7).

There is no factory content: both lists open empty and fill as the user stores. A host's program change sets the
hidden Program parameter; a change (not the host re-sending the same value) asks the audio thread to recall that
sound slot, which it does when the store's lock is free; an empty slot changes nothing. The slot loaded is kept for
the rows to show; loading a saved state looks for the preset that is exactly what it brought (SynthLib `synthlibPresets.c.md` §6).

## 8. The saved state

The parameters are saved by the wrapper. The plug-in's own blob is the pattern (SynthLib monoSeq.c.md §6) under the magic
`A3S2`; a project saved before the sequencer (`A3S1`) opens with a cleared pattern. Since 2026-12-21 the blob starts
with the unit (§14): `A3U1` and its seed, eight bytes little-endian, then the pattern's blob as before. A blob without
`A3U1` is the pattern alone, and the instance keeps the unit it was created as.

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

## 11. GLOBAL

The settings that are the plug-in's rather than the instrument's: Headroom (§4); Smooth (§13); Effects (§15); Bend
Range, the pitch bend's reach, 0 to 12 semitones, 2 at first; Ctrl Keys, the sequencer's control keys (SynthLib
monoSeq.c.md §6); and Master, the pitch of A, 420 to 460 Hz in 0.1 Hz steps, 440 at first, given to the voice as
`master = log2(Master / 440)` octaves.

## 12. VCF Trim

TM3 is the trimmer in the cutoff converter's input, in series with R73 (tb303Circuit.md §11). VCF Trim sets its
resistance, 0 to 100 kohm, 63 kohm as trimmed. The converter's calibration (tb303Circuit.md §6) is taken with TM3
at its trim, so the default plays exactly as before; less resistance passes more current and raises the cutoff,
more lowers it.

## 13. Smooth Cutoff

Off: the Cutoff the voice is given is the dial's, rounded to its hundred steps, at once. On (the default): the
dial moves in a thousand steps and the voice follows it through a one-pole of 30 ms, updated once a block, so a
swept Cutoff glides instead of stepping. A rate change, a preset and a state load set it at once.

## 14. Condition

Each instance is a unit of its own: a 64-bit seed drawn when it is created (from its address, the time and the
clock) and saved in the state (§8). From the seed, through splitmix64 and a Gaussian of sigma 1 halved and clamped
to -1..1, comes one deviation per part and four more: the pitch's offset, the cutoff's, the resonance's and the
square's width.

Condition, 0 to 100 %, scales them all; 0 (shown "New") is the board exactly. At a Condition c, each part is

    value = dial value x (1 + c x tolerance x deviation)

with tolerances of 20 % for the pots, 5 % for resistors, 10 % for capacitors and 20 % for electrolytics (1 uF and
up), and the voice is given:

- a pitch offset of up to 25 cents, and a slow drift of up to 8 cents (an Ornstein-Uhlenbeck walk with an 8 s
  time constant, its own random stream);
- a cutoff offset of up to a quarter octave and a resonance offset of up to 0.06;
- a square wider by up to 8 %;
- a little hiss, 1e-3 at full.

The deviations are fixed, so moving Condition back and forth goes through the same unit's wear; the seed is never
redrawn after creation.

## 15. The effects

SynthLib's `fxDrive` and `fxDelay` (SynthLib fxModules.md) as DRIVE (Type, Tone, Depth) and DELAY (Type, Time,
Level, Sync), every knob 0..255. The order is the voice, the drive (mono), the Volume and Headroom, then the delay
(mono in, stereo out). Both run at the host's rate, after the voice's decimation (§3), on chunks of at most 256
samples; the delay's lines are allocated when the instance is made and reallocated in `prepare`, never on the
audio thread. The delay's tempo is the host's, kept when the host stops (120 at first).

The drive hears the voice at full Volume. Its unit (fxModules.md §R4) is an output whose note-36 saw with the filter
open peaks near 0.49; ours peaks at 0.627 there, so the input scale is the module's default times 0.49/0.627.

The drive's anti-aliasing is on, and it adds `fx_drive_latency()` samples, 15; the plug-in reports them with the
voice's own while Effects is On and calls `latency_changed` when the switch moves. Measured, the drive's delay is
nearer 14.5 samples than 15 (the best alignment lies between 14 and 15; the spectrum is unchanged to 0.01 dB), so
with Effects On and Depth 0 the output is the voice delayed, not bit-identical. Effects Off skips both modules and
is the voice exactly as before the effects were added (checked bit for bit against the earlier build).

Not on the panel: the drive's Anti-alias (on) and the delay's Smooth (on).

Defaults: Overdrive, Tone 128 (flat), Depth 0; Delay, Time 128 (201 ms), Level 0, Sync Off; Effects On. Delay Time
shows milliseconds, a note value with Sync On, or a rate in hertz for the chorus types.

Switched on again, the delay starts from silence, as the drive does (2027-01-02): off, it does not run, and what it held came back with the switch.

## 16. Opening on the first preset (2026-12-21)

A new instance opens on each list's first preset (owner): the plug-in has no factory presets, so the first is slot 1
of the user's own file, when there is one (SynthLib `synthlibPresets.c.md` §5). At load, `slp_opening` writes the
sound's (or kit's) values into the defaults of a copy of the parameter table, which the wrapper is given, so a host's
generic panel and a reset agree with what the instance opens on; at create it loads that pattern into the
sequencer. The slot shown starts at 1 then, else none. A host restoring a saved project replaces it all, as before.
With no presets stored, nothing changes.

## 17. Tails: a change of preset (2026-12-22)

Without it a preset change moves the values under a sounding note: no click, but the note turns into the new sound half
way, by up to its own level or more (measured 2026-12-22 over four changes). The owner had not heard it as a fault and
asked for protection as an option, so **Tails is Off by default** and Off is sample for sample what it was.

On, the voice is a `tLine` - circuit, decimator, gain, DRIVE and DELAY - and there are two. The change (`tail_take()`, through SynthLib's `synthlibTails`)
leaves the playing one as the tail with the values it had and gives the keys the other, at rest. Checks: a released or
held note through a change is identical to the same note with no change, eight pairs of presets.

- **The old note ends when it would have**: at its key's release, the sequencer's note off, or the next note, as the voice is
  monophonic. A key held through the change goes on sounding the old preset; the next key plays the new one.
- **A voice not yet heard takes its values at once** (`unheard`): the Volume, the smoothed cutoff
  and the echo time do not glide from the old preset's.
- The tail is over after 4.1 s under -100 dB, longer than the longest echo.
- A second change while a tail sounds fades it over 5 ms first.
- Only the sound row does this; a pattern changes no sound. The tail costs a second voice while it lasts.

## 18. The front panel's keys and buttons (2026-12-22)

The drawn panel's keys are pressed on the editor's thread: a `tSynthLibKeyRing` takes them, and the audio thread plays them at the
start of its next block, on the plug-in's own voices. RUN and the patterns go the same
way as the SEQ tab's.

## 19. Asleep while nothing sounds (2026-12-29)

With the gate down, no note in the block and the output under -100 dB for 4.1 s (longer than the longest echo), the voice is not run and
the block is zeros: 9.8 % of a core before at 48 kHz, 0.02 % now. The circuit keeps the state it settled in, so the first note plays from it, in
its own block and at its own sample. The sequencer, the panel's keys, a preset change and the knobs' glides are outside this and go on.
