# Restrike: design

Started 2027-01-02. A percussion synthesizer whose sounds are models of hits, not recordings, and which makes such a model from a
sample. Everything in it is our own: the engine, the learner, and the sounds, which are formulas (`rsSounds.c`).

| File | |
|---|---|
| `src/rsModel` | what one sound is: up to 64 ringing tones, a table of noise by band and moment, a bend and a swell |
| `src/rsVoice` | plays hits of models; no allocation, no locks |
| `src/rsLearn` | makes a model from a recording, on a worker thread |
| `src/rsSounds` | the 116 sounds and 24 kits |
| `plugin/rsParams` | the parameters: 16 a pad, and two for all |
| `plugin/rsPlugin` | pads, notes, the learning queue, state and files |
| `plugin/rsDraw`, `rsMenu`, `rsHelp` | the panel, on SynthLib's `synthlibPanelUi` |

- **Two parts to a sound.** What rings is a list of tones; what does not is noise, by band and time. Drums need both.
- **No aliasing switch.** The tones are sines and the noise is filtered, so nothing folds back (rsVoice §1). The other plug-ins'
  Anti-alias has nothing to do here.
- **One thread of sound.** Sixteen wide voices are about 5 % of one core of an M-series Mac.
- **The distance is the judge.** Each way of learning is scored by the same comparison the panel shows (rsLearn §8).
