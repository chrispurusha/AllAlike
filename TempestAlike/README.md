# TempestAlike

A drum and synthesizer voice inspired by the Dave Smith Instruments Tempest, as VST3 and Audio Unit plug-ins and an application
for macOS 12 or later (`aumu TpAl CPur`): two analogue-style oscillators with a sub, two that play samples, a lowpass of two or four
poles, a highpass, feedback, five envelopes, two LFOs and eight modulation slots. One sound an instance, up to sixteen voices. A
sequencer of sixteen beats with time signatures and four play lists, note delay, note and beat effects, distortion and a compressor.

**It contains none of the instrument's samples or sounds**: see [The samples](#the-samples). Eight sounds of our own come with it, and none of
them needs a sample.

SOUND runs in the signal's order with the envelopes under it, MODULATION holds the LFOs, the slots and what is played by hand, SEQ the
beats, the note effects, the delay, the output and the click, BEAT what moves the whole beat, the sliders and the play lists, PANEL the
instrument's front panel, GLOBAL the plug-in's own settings. Help > The Panel describes them.

## The samples

Oscillators 3 and 4 play samples. The Tempest's own are recordings that belong to its maker, so **they are not here and will not be**.

**That is where this public version compromises.** In their place it has sounds of our own, which it generates itself. They are near the originals, some nearer
than others, and a sound that leans on a sample will not be quite the Tempest's. Everything else works without the samples, and you can load
your own in place of any or all of them.

What you see:

| In the list, and on the button | What plays |
|---|---|
| `Kick 12 (stand-in)`, in blue | A sound of **our own**, made by the plug-in. The same kind of sound as the original of that number, with a similar level, attack, pitch, length and brightness, but **not the original**, and it does not sound just like it. No recording is in it |
| A name or number, amber on the button and pale in the list | Nothing: there is neither a stand-in nor a file. Only the last number, 464, is like this |
| A name or number in the usual colour | Your own file |

**Your own files** take a stand-in's place, one at a time or all together.

- **One**: choose the sample, click its button again, and pick *Use My Own File Here...*. The plug-in puts a copy in its samples folder under that
  number, and it plays wherever that sample is used, in every sound and every project on this computer. *Take My File Out* goes back to the
  stand-in. Files taken out or replaced are kept in a folder named `Replaced`.
- **Many**: put them in the folder yourself, named as below.
- **A folder you have already**: *Samples > Use a Folder I Have...* plays its files, named as below, from where they are, and never changes them.
  The setting is remembered. A file in the plug-in's own folder comes first.

The folder is `/Users/Shared/ChrisPurusha/TempestAlike/Samples` (`C:\Users\Public\ChrisPurusha\TempestAlike\Samples` on Windows, `.config/TempestAlike/Samples` in your own folder on Linux), read when the plug-in loads and at Samples > Look Again.

- One WAV or AIFF a sample, its name starting with its number, 1 to 464: `012 Name.wav`, or `400 Name loop.wav` if it repeats.
- A sample shows the name in its file's name. For files named by number alone, `names.txt` beside them can give the names, a line each: `12 Name`.
- 1 to 10 are noises, of which 1, 2, 3, 5, 7, 9 and 10 play at one speed whatever the note.

### Recording them from your own Tempest

For your own use; please do not pass such recordings on.

1. Start from a sound with everything off but Osc 3: its Level full, Key Follow off, Freq and Fine in the middle, no modulation, delay,
   distortion or compressor.
2. Send it round the filters (Post), or open the lowpass, with no resonance, and put the highpass at 0.
3. Set the envelopes to AD with no attack and a long Peak and Decay, so that the sample ends by itself.
4. Record one voice output at 44.1 kHz or more, below clipping, one hit of each sample. Several hits lined up and averaged have less hiss.
5. Cut each just before it starts and where it ends. Leave their levels as they were beside each other. Save as WAV under its number.
6. Waves and noises repeat. Cut a wave to whole cycles that meet smoothly, a noise to a few seconds, and end the name with ` loop`. A wave must
   come out at middle C when middle C is played.

The same is in the plug-in, under Samples > About the Samples.

### Looped waves tick on the Tempest itself: mending your recordings

The Tempest's waves (367 to 463) and noises (1 to 10) go round and round. On the instrument they do not join up properly: a fine tick or buzz
lies under a held note, once every cycle on a wave and once every turn on a noise. The drums and percussion play once, and are not affected.

**It is a fault in the Tempest, not in your recording.** The waves in its memory are good, as far as can be told from its output. The fault is
in the firmware of its sample player, the chip the Tempest calls SAM. To play at any pitch it draws a line from each point of the wave to the next.
At the last point it should draw that line back to the first. Instead it carries on past the end of the loop, so the sound holds still for one
point and then jumps. It was found by measuring one Tempest with SAM 1.1; another should do the same, but none has been checked. It
cannot be turned off on the instrument, and only its maker can put the firmware right.

**This plug-in joins its loops properly**, so it does not tick of itself. But the tick is in anything you record, and a file with the tick in it
will tick here too. To mend it:

A wave (one cycle is 128 points):

1. Record it two octaves below middle C, at 44.1 kHz, for some seconds. One point then lasts about five samples, enough to see.
2. Cut out exactly one cycle, about 674 samples, starting just after the jump. The flat step of about five samples is then at its end.
3. Replace that step with a straight line from the point before it to the first sample of the cycle. Averaging many cycles first
   takes the hiss off.
4. Change the file's sample rate to 176.4 kHz **without converting it**, so that it plays two octaves higher. That is middle C. Name it
   `400 Name loop.wav`.

Some waves have a jump of their own, such as a pulse's edge. Leave it, and mend only the flat step. If a cycle still does not meet, move
both ends half way towards each other and fade that out over the next few points of the wave.

A noise: record two turns or more, cut one whole turn, and crossfade a millisecond or so where it joins. Or cut a few seconds between two
ticks and crossfade the ends. Keep the end of the name ` loop`.

Preset banks go in the folder `Banks` beside `Samples`, a `.txt` each, at most 23.

## Building

With [SynthLib](https://github.com/chrispurusha/SynthLib) beside AllAlike (`../../SynthLib`):

```
./do-plugin              # VST3, Audio Unit and application, and installs them
./do-plugin au           # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify
tools/do-render          # an offline renderer, for comparisons
tools/do-test            # checks, under the address and thread sanitizers too
```

See [`Docs/design.md`](Docs/design.md). GPLv3. Not connected with, or endorsed by, the makers of the instrument. It is also an
application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).
