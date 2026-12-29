# TempestAlike - design

Inspired by the Dave Smith Instruments Tempest. One sound per plug-in instance: a drum is an instance.

| File | What |
|---|---|
| `src/tpControl.c` | The control engine: envelopes, LFOs, slots, glide, slop, a step at a time, by smooth laws of our own |
| `src/tpVoice.c` | What the control engine tells the analogue side, as audio: oscillators, samples, filters, amplifier |
| `src/tpVoices.c` | Which voice plays, mono, the pedal, oversampling |
| `src/tpBus.c` | The main outputs' distortion and compressor |
| `src/tpSeq.c` | The sequencer: beats, time signatures, play lists, recording, rolls, swing, clicks, the host's place |
| `src/tpWide.c` | What moves the sound for the whole beat |
| `src/tpStandIn.c`, `tpStandInLoops.c` and their tables | Drums, waves and noises of our own where the user has no file |
| `src/tpSamples.c` | The sample files, read once per process on a thread of their own |
| `plugin/tpSynth.c`, `tpEditor.c` | Parameters, presets, state; the editor |
| `plugin/tpSeqPage.c`, `tpListPage.c`, `tpDraw.c` | The SEQ page's steps; the BEAT page's play lists; what both are drawn with |
| `plugin/tpFrontPanel.c` | The instrument's own panel, as a page |
| `tools/tpRender.c` | The voices alone, driven by a list of timed events |
| `tools/tpTest.c`, `do-test` | Checks: the laws, random use under the address sanitizer, every thread at once under the thread one |

## How close

The analogue parts, compared with captures of one voice through an individual output (2026-12-28):

| | |
|---|---|
| Saw, pulse, sub, mix | within about 0.5 dB, harmonic by harmonic |
| Triangle | level within 0.3 dB, harmonics within about 2 dB, the weak even ones too |
| Saw-triangle | level within about 1 dB |
| Lowpass, highpass | within about 0.3 dB for the lowpass's slope; the highpass falls short of the real one's floor deep below its corner |
| Resonance | within 0.3 dB up to setting 80, then up to 2 dB near where it starts to sound by itself; the same for loud sounds |
| Volume and level curves | within about 0.5 dB |
| Audio Mod | oscillator 1 off: within about 1 dB up to 4 kHz; on: up to about 3 dB at the top |
| Feedback | level within 0.5 dB with the filter open and within 1.6 dB with it half shut; waveforms within 7 to 18% up to half way, 28 to 39% from 80 to 127 |
| Compressor's envelope | gain within 0.05 dB at Amount +127 and -64, at 0 to 127 of Compress |
| Compress | steady and moving levels within about 0.3 dB, at 0 to 127; 128 to 255 is carried on from there |
| Distort | levels within about 2 dB at 16 to 32 and 0.6 dB above, at up to 127; the same above |
| Samples | levels within 0.2 dB before and after the filters |
| Modulated pan | within about 0.7 dB of the output's own scale over the whole range |
| Envelope and LFO times | smooth laws, within about 10% over most of the range, looser at both ends: `code-notes/tpControl.md` §2 |

Feedback at high settings is the weakest part. The slop's walk and the start phase of free oscillators are random on both, so
two takes are never the same wave.

## Open

- Of the ten looped noises only 4, 6 and 8 follow tuning (measured).
- **Self-oscillation** is within about 0.6% of the instrument's pitch up to 2.6 kHz and up to about 3% sharp above; its second harmonic is about 4 dB weak.
- **Polarity**: the instrument's output is upside down. Ours is the right way up unless Polarity says Inverted.
- High feedback is close, not exact; with resonance as well, about 1.6 dB rms over a grid of 40 settings, the worst (Resonance 50, Feedback 127) about 6 dB quiet.
- Oscillator 1 is about 3 dB loud with Mix near the far end, where it is very quiet.
- Random LFO shape, glide and slop are modelled but have not been measured in detail.
