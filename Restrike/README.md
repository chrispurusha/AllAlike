# Restrike

A percussion synthesizer that learns from samples, as a VST3 and Audio Unit instrument and a Mac application, built on SynthLib.
The name is a working one.

Give it a recording of one hit and it works out the ringing tones and the noise that make it up. From then on the recording is
not played: every hit is made afresh, so it can be tuned, stretched, bent, damped and morphed into another sound, and no two
hits are quite the same. 116 sounds and 24 kits come with it, every one of them made by formula, with no recordings inside.

```
./do-plugin              # both formats and the application, installed
./do-plugin vst3         # one of them
./do-plugin --no-install
tools/do-test            # every check, about half a minute
```

Run `./do-uncrustify` after editing. To play it without a DAW see [The applications](../Docs/applications.md).

## The panel
- **Kit** chooses all eight pads at once, in four groups: Acoustic, Dance, World, Character. **Open Kit...** and **Save Kit...**
  keep your own as `.restrike` files.
- **The pads** are the notes C1 to G1 (36 to 43). A click plays one and shows its controls; so do the keys 1 to 8, and Space
  plays the one shown. Drop a sound file on a pad to learn it, or several for the pads after it.
- **Sound A** and **Sound B**: each from the list, twelve groups, or learned with **Learn Sample...** **Hear Original** plays the
  recording, to compare. File > Save Sound... keeps one as an `.rsound` file.
- **The picture**: a line for each tone, as tall as it is loud and as bright as it is long, with the noise behind.
- SOUND: **Morph** from A to B, **Body** (the tones) and **Noise**. PITCH: **Tune**, **Bend** and its **Time**, **Spread** (the
  higher tones away from the lowest). SHAPE: **Decay**, **Noise Decay**, **Snap** (the first hundredth of a second), **Tone**.
  PLAY: **Velocity**, **Human** (how much hits differ), **Choke**. OUTPUT: **Pan**, **Level**.
- WHOLE: **Keys** plays one pad from C2 up, at its own pitch on C3; **Volume**.

## Learning, and what to expect
One clean hit, up to six seconds, mono or stereo. It takes a second or so, up to about five. The figure beside the name is how
far the imitation is from the recording on average, over pitch and time. Under 3 dB is close; about 5 is a likeness.

Good: toms, congas, blocks, bells, rides, tambourines, shakers. Less so: kicks with a very long fall, and sounds in a
live room. Not at all: several hits in one file, loops, voices.

A learned sound is saved in the project and in a kit, so the recording is needed only for Hear Original.

## Docs
`Docs/design.md` how it is built; `Docs/todo.md`; `Docs/to-test.md`; `Docs/code-notes/` the longer comments, as `// notes §k`.
