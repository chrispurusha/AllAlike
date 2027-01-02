# osParams.c

## 1. Volume
0 is silence; 1-127 run from -57 to +6 dB in 0.5 dB steps, so 0 dB is step 115 and the default, -6 dB (CT 2026-11-09),
step 103 - each a step of its own. It was a square law on dial/100 at first, on which no step reached -6 dB.

## 2. Note names
Middle C (60) is C3, as Ableton names it.

## 3. Envelope defaults
Chosen so a newly loaded sample sounds as it is (but 6 dB down, from Volume): AHR, Attack 0, Hold Inf, Decay 645 ms (dial 64), Sustain 100%, Release 58 ms
(dial 35), curves 0 / +50 / +50. The curve dials have 201 steps so +50 is a step of its own.

## 4. Greyed controls
`os_param_active()`: Decay, its curve and Sustain only in AHDSR; Release and its curve always in AHR (the release follows
the hold) and in AHDSR only in Gate mode, since One Shot ignores the note off that would start it; Root only with Keys
On. A greyed control is drawn grey and ignores clicks; a host can still automate it, and it still does nothing.

## 5. Sample Start
As Attack's law: `1 ms x (2001^v - 1)`, so exponential above 1 ms, up to 2 s. The first 5 ms take about a quarter of the
dial, where a drum's start is found.

## 6. Stretch
Stretch is 2^(k/100) for k from -200 to +200: x0.25 to x4, a hundred steps an octave, x1 in the middle. Base BPM is
40 to 240 in half-BPM steps, default 120. Protect has Start's law (0 to 2 s, exponential above 1 ms) and defaults to
5 ms - step 236, 5.01 ms. Base is greyed with Sync Off, Protect and its Snap when nothing is stretched. Protect's Snap is its own switch, apart
from TRIM's (owner, 2026-11-11), appended after Delay, default On. Appended after Reverse, so
older projects keep their settings and open unstretched.

## 7. End
0 to 100% of the sample's length in tenths of a percent, default 100%. The host sees a percentage - the parameter's text
has no sample to measure - and the panel a time (osDraw §12).

## 8. Delay
Start's law (0 to 2 s, exponential above 1 ms): its first steps are microseconds, for lining up layers. Appended after
End, with End, so older projects open with neither.

## 9. Layers
Every parameter here exists once a layer. Layer n's id is n x 256 + the id in the table (`OS_LAYERS`,
`OS_LAYER_STRIDE`), so layer 1's ids are what a one-layer project saved, and it opens as layer 1 with the rest at
their defaults. The host sees 4 x 30, named "1 Volume" to "4 Volume" and so on; the table is built once, when the
plug-in is first asked for its description. 256 leaves room to append parameters to every layer at once.

## 10. Low and High, Mute
Mute (Off / On) is appended after High; the panel draws it under the tabs, not with the controls (osDraw §15).

Each layer's keys, MIDI 0 to 127 named as Root is (C3 = 60), default the whole keyboard. A note plays the layer when
Low <= note <= High; High below Low takes no notes.

## 11. Filter and saturation
Filter On, Low Cut and High Cut (20 Hz x 1000^v - three decades in 1000 steps, about 0.7% each; defaults 20 Hz and
20 kHz), Slope Soft / 12 dB / 24 dB (default 12 dB; layerFx §5). Saturation On, Mode (Classic, Drums, Tape), Gain 0 to +30 dB and Output -30 to +6 dB in
half-dB steps, Warmth -12 to +12 dB and HF 1 to 20 kHz (Tape only, greyed otherwise). All appended, all per layer.

## 12. Source and the body (2026-12-15)
Source (Sample | Body) is a button on the layer's tab, beside Mute and Clear (osDraw §23), so it is in the same place on every page. A Body layer synthesises its sound from its own controls
(osBody.md) instead of a file. Its page replaces Trim and Stretch with SWEEP (Start 20 Hz-16 kHz, End 10-200 Hz, Sweep
1-200 ms, Curve 0.01-1, Shape Classic/Hard, Chirp, Deep), WAVE (Phase, Low Cut Off/25/30/40 Hz, Drive Mode, Drive),
BODY (Attack, Hold, Decay) and FADE (Cut, Time, Width, Level), in signal order. The layer's Pitch, Envelope, Filter,
Saturation and Output follow as for a sample. Chirp is lit only for Hard, and Fade Time and Width only with a Cut.
Body Level is 0 = silence, then -60 to +6 dB. It is applied to the rendered body, before the layer's stages and the
Global tab's Clip, as a body's level must be for the clip to act on it.

## 13. The Global tab
Ids from `OS_GLOBAL_BASE` (200). That is inside layer 0's stride but beyond kOsParamCount, so no layer id collides,
and a host sees them after the Sample list. They are Punch, Clip, High Shelf, EQ Gain, EQ Freq and Level (osMaster.md),
then Anti-alias (Off/On, default On; osBody §11) and Precision (32-bit/64-bit, default 64-bit; osBody §10). Like
every Alike, Anti-alias Off gives the instrument's aliasing.

## 14. Continuous dials
The body's and Global's dials have 100000 steps, so a value a script or converter writes is kept to within 1e-5,
and their laws read the normalized value unquantised (`os_param_plain()`, `os_param_normalized()` and the Global
pair). Frequencies, Sweep, Decay and Curve are exponential, and the rest are linear.

## 15. Global saturation
On, Mode, Gain, Warmth, HF and Output: the layer's saturation (layerFx §3) with the same ranges, laws and text
(`os_global_layer_id()`), on the sum of every layer. It sits on the Global tab between TONE and OUTPUT, where it acts:
after the shelf and EQ, so they shape what drives it, and before Level. It is off by default, so a preset without it
sounds as before.

## 16. Drive Mode Wave
The sixth Drive Mode mixes in one cycle of the layer's wave file (osBody §12), chosen with Wave... on the WAVE heading.
The list grew from five to six steps, so a Drive Mode saved before this reads one step off from Hum upwards. That was
accepted on 2026-12-15: the body was a day old and nothing had been saved with it outside testing.

## 17. Drum
Source's third choice. Its list is Sample, Drum, Body in step order: Body stays at the top, where every save
made when the list was Sample and Body has it (a normalized 1.0), so those still open as Body; only the new
choice takes the middle.

A Drum layer's controls are appended after the body's, so no saved id moves; the ones added on 2026-12-23 (Gain, the
808's parts, the 909's Tune, Attack and parts) come after Perc's, at the end. osDrum notes §4-§9 say what each does.

There are two pages, by Model (`gOsDrum808Sections`, `gOsDrum909Sections`): PLAY, DRUM (Model, Gain and what the
reproduction adds), ORIGINAL 808 or 909 in orange (the dials the drum had), CIRCUIT (its parts and BOARD), then the shared
Pitch, Envelope, Filter, Saturation and Output - nothing of Trim or Stretch, since the sample is made. Freq is the
Drum Tune parameter, named so beside Pitch's Tune. Accent defaults to 100%, the hardest strike.

Sweep and Sweep Time read as percentages of the circuit's own drop since 2026-12-23; before that they were Hz and ms.
Their ranges were chosen so the old defaults, as saved, are 100% now.

## 18. Readouts
Velocity is how far note velocity reaches the level, shown as a percentage; the body's Drive as a percentage of
its 0-6 range; its Curve as the power of the sweep (1 is a straight line). A readout that rounds to zero drops
its minus sign, so a level of -0.01 dB reads 0.0 dB, not -0.0.

## 19. Perc
Source's fourth choice, a layer made by osPerc (its notes). The list reads Sample, Perc, Drum, Body, and that order is
what keeps old saves right. Source is stored normalized, so with the list one longer a saved Drum (0.5) rounds to step
2 and a saved Body (1.0) is step 3, which is where those two now sit.

The controls are appended after the drum's, so no saved id moves. The page is PLAY, TONE, NOISE, NOISE SHAPE and MIX, then the
shared Pitch, Envelope, Filter, Saturation and Output. Tone controls are greyed at 100% Mix (all noise), noise
controls at 0%, and Stretch, Bright and Damping with a single partial. Level is before the layer's own stages, as the
body's is. Anti-alias and Precision do not change it.

## 20. Velocity to the cutoffs
LC Vel and HC Vel, beside the dial each moves: -8 to +8 octaves, 0 by default. The dial is what a note at velocity 127
gets; one at 0 is moved the whole amount, down for a positive setting (softer is darker, on High Cut) and up for a
negative one. The filter is the layer's and not each voice's, so the newest note sets it for a tail still sounding
too. The saturation needs no such dial: velocity's level comes before it, so a harder note already drives it more.
