# tpVoice

## 1. Oscillators
Corrected at each corner and jump (four samples), so they alias little before oversampling. The saw-triangle's corner is at 0.69 of
the cycle. The sub is a square an octave under oscillator 1, and silent when that is switched off.

A pulse at the very top of Pulse Width goes silent from about 130 Hz up; lower down the width that silences it lies up to 1% further
(WIDTH_LOW). The two oscillators do not share a mix law: `second()` is oscillator 2's, measured.

Both oscillators go into the filter upside down, as in the instrument: a saw falls. Against a sample or the lowpass's thump (§10) it
matters.

## 2. Sample players
Two, each with its own level, tuning and direction. They start 1.4 ms after the envelopes, as
measured on the instrument (SAMPLES_LATE); the oscillators do not wait. A new level is glided to (LEVEL_S), on top of the wait in
tpControl §5.

## 3. Lowpass
Four one-pole stages. Each is solved as a straight line for one sample, by how hard it was driven at the last one. The resonance
path clips with a sharp corner after its gain (RESONANCE_ROOM), so a loud sound loses its level to a little resonance just as a quiet
one does. That clip is what holds the self-oscillation's level; the stages themselves are nearly
clean (DRIVE). Raising resonance gives back about a quarter of the level it takes (RESONANCE_GAIN).
Half of that is taken off the resonance signal before the clip, half added at the input (GIVEN_INSIDE, fitted). Quiet sounds cannot tell,
but with all of it at the input, feedback and resonance together came out up to 12 dB too loud. In two-pole mode the output and
the resonance come from the second stage, and the cutoff lies a little lower (TWO_POLE_LOW).

## 4. Samples
The instrument's sound chip runs at 44.1 kHz. It reads with a straight line between two points and filters nothing, so whatever a wave
holds over 22 kHz folds back as false tones (measured). At Freq 60 (shown as 0 st) a drum sample gives one stored point an output sample, untouched.

The chip has a fault with looped samples: from the last point it should run up to the first again, but it holds the last one and then
jumps, heard as a tick or a beat. Ours does not copy it, in either mode.

- **Anti-alias off**: all of that, then the converter's filter (40 points, flat to 20 kHz, gone at 24) up to our own rate. The chip is
  run 21 of its samples ahead, so that nothing starts late.
- **Anti-alias on**: no 44.1 kHz stage. Waves (loops up to 1,024 points) are read in straight lines at our own rate,
  which keeps their tone. Longer samples are read through the same filter.

## 5. Highpass
Two poles in the same place, 19 Hz with the setting at 0, and a leak 50 dB down. Its control takes the same 0.3 ms to move as the
cutoff's (SLEW_S), which matters when a fast LFO drives it.

Samples that go past the filters miss these two, but not the coupling behind them: one pole near 26 Hz, fitted on samples played at
their own pitch and an octave up. The sample files are free of it, so the bass is right at any pitch.

## 6. Voices at rest
VCA Level holds a voice open after its envelopes end. A voice let go with one fades in DRONE_S.

## 7. Levels
Measured with a saw's peak as 1. One curve serves the volume, mix, sub and feedback: nothing below 4% of the control, near straight
above. Its corner is fitted to steady levels and to a plain saw dying away, which agree within 1 dB down to 90 dB under the top; it
sets how long every sound's tail is heard. Sample levels are a square law instead.

## 8. The filter by itself
At high resonance the four-pole lowpass sounds with no input, and some kicks are only that. In the instrument it never stops, whatever
the amplifier does. Here a voice at rest is not run, so on waking the stages are put where a running oscillation would have them, at a
random point of its cycle. NOISE starts it when resonance rises during a note.

## 9. Audio Mod
Oscillator 1 moves the lowpass cutoff, taken before its own switch and level: the cutoff rises with it, as it sounds (§1).
Switched off, the oscillator rests at the top of that swing (SILENT_REST), so Audio Mod then opens the filter by a fixed amount, an
octave at the top, whatever is playing. Many drum sounds are bright only because of this. The movement gives out softly
(AUDIO_MOD_ROOM).

## 10. The lowpass's thump
A little of the cutoff's control reaches the sound. It goes in at the filter's input, so the filter shapes it: an amount an octave
(THUMP, from THUMP_FROM up) and more at the very top (`kMore`). When an envelope throws the filter open it is a low thump, part of the
body of snares and kicks that keep the highpass at 0. The control itself takes 0.3 ms to get anywhere (SLEW_S), as does the amplifier's.
A voice wakes with everything already at its first tick's place, and the stages and the highpass where a still cutoff would have left
them, so that an open filter alone does not click.

## 11. Feedback
The left output comes back to the filter's input less what is under 3.7 Hz, through a tanh that gives out at 2.5 saws and a little sooner one
way than the other (`FEEDBACK_LEAN`); the filter's input as a whole gives out at 13.6 (`MIX_ROOM`). Past about 70 the loop is a switch: it
holds one end until the wave pulls it over. When it lets go decides the sound, so this is fitted to the waveforms of twelve settings laid
over each other. A fit to harmonic levels alone chose a loop that flipped twice a cycle where the instrument's flips once.

## 12. The amplifier's thump
The amplifier's input does not rest at nothing (VCA_REST), so opening it is a small step, about 52 dB under full level, whatever is
playing. The output is coupled at 6.5 Hz (COUPLING), which lets the step die away.

## 13. Pan
The pan setting is linear in level. Modulation is not: it tips a pair of amplifiers, so one side falls away exponentially while the other
reaches at most twice its level at centre (PAN_PAIR). At a full slot the far side is gone entirely.
