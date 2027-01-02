# AllAlike

Synthesizers and drum machines inspired by hardware instruments, a sample player and effects, as VST3 and Audio Unit plug-ins
for macOS, Windows and (experimentally) Linux, and as applications for macOS, each built on [SynthLib](https://github.com/chrispurusha/SynthLib). Out of beta since 1.1.1
(2026-12-21).

**The easiest way to install them is with [ChrisPurushaInstaller](https://github.com/chrispurusha/ChrisPurushaInstaller)**, which also keeps them up to date and can remove them.
Or download them from the [releases page](https://github.com/chrispurusha/AllAlike/releases), the versions for the Akai MPC and Force included, and follow the "Read Me First.txt" inside.

They are free and open source. Donations are gratefully received: see [Support](#support).

An independent project, not affiliated with or endorsed by any instrument maker: see [Trademarks](#trademarks).

https://github.com/user-attachments/assets/82beaedd-7a6f-4680-86fb-89b363bad22c

Thirteen of them, and four more simulated as circuits. Not all of them are finished, and there are more on the way.

**This page describes the code in this repository as it stands, which is usually ahead of the latest
release.** What a release contains is in its `Read Me First.txt` ([Docs/release-expectations.txt](Docs/release-expectations.txt)).

## Status

As of V1.9.0 (2027-01-02). More about each is below, and in [Docs/feature-status.md](Docs/feature-status.md).

| Plug-in | Inspired by | Status |
|---|---|---|
| [Pulse2Alike](Pulse2Alike/) | Waldorf Pulse 2 | Out of beta |
| [TiAlike](TiAlike/) | Access Virus TI | Out of beta; some effects still to come |
| [Sn2Alike](Sn2Alike/) | Novation Supernova II | Out of beta; no Performances |
| [Nl3Alike](Nl3Alike/) | Clavia Nord Lead 3 | Out of beta |
| [ProphAlike](ProphAlike/) | Korg Prophecy | Work in progress: everything plays, some programs still differ |
| [Z1Alike](Z1Alike/) | Korg Z1 | Work in progress: everything plays, approximate |
| [VoyAlike](VoyAlike/) | Moog Voyager | Early: some modulation still to be measured |
| [PpgAlike](PpgAlike/) | PPG Wave 2.3 | Early: needs your own ROM, not yet compared with an instrument |
| [WavAlike](WavAlike/) | Clavia Nord Wave | Early, new in V1.9.0: compared with an instrument, some sounds still differ |
| [TempestAlike](TempestAlike/) | Dave Smith Instruments Tempest | Early: needs testing |
| [UltraAlike](UltraAlike/) | E-mu Ultra samplers | Alpha |
| [ModAlike](ModAlike/) | - | Work in progress |
| [OneShot](OneShot/) | - | Work in progress |
| [Restrike](Restrike/) | - | New: not in a release yet, needs testing |
| [303Alike](303Alike/) | Roland TB-303 | Alpha |
| [101Alike](101Alike/) | Roland SH-101 | Alpha |
| [808Alike](808Alike/) | Roland TR-808 | Alpha |
| [909Alike](909Alike/) | Roland TR-909 | Alpha |

All of them have tooltips (the ? key, or Tooltips in the Controls menu) and one shaded look, with or without skirts on the dials; the
Classic look is gone. They are tested mostly on a Mac: the Windows and Linux versions have had very little testing. All but WavAlike,
TempestAlike and Restrike have an MPC and Force version.

## What gets released here

My aim is to only release plug-ins inspired by synthesizers and effects where the hardware is no longer in production or
currently being sold.

## Applications

Every instrument is also a Mac application, to play without a DAW. For the seven modelled on an instrument you may own, it has a
librarian for the sounds in the instrument's memory. See [Docs/applications.md](Docs/applications.md), and
[Docs/hardware-link.md](Docs/hardware-link.md) for using a plug-in as the instrument's editor.

## Plug-ins

### [Pulse2Alike](Pulse2Alike/) - inspired by the Waldorf Pulse 2

**In the code:** three oscillators with every wave and voice mode (Unison, Unison APW, PARA-8 and PARA-4), osc 2's
sync, osc 3's routings and an external side-chain input; the filter's four types; Drive (Tube, Fuzz); two looping
envelopes, two LFOs and the eight-slot mod matrix with its maths sources; glide; the arpeggiator on the host's tempo;
extra voices (1-32, each a whole engine); oversampling 1x-4x. 500 presets and `.syx` sounds, program changes, Link to a
Pulse 2, Store to a Pulse 2 slot, Receive CCs.

**Not yet:** Arp Pattern (on the panel, does nothing), the CV OUT target, restoring presets to the instrument; Tube and
Fuzz drive not yet close.

### [TiAlike](TiAlike/) - inspired by the Access Virus TI

**In the code:** every oscillator model (Classic, HyperSaw, Wavetable, Wave PWM, Grain, Formant and their + forms), Osc 3,
sub, noise, ring, sync and FM, and user wavetables from PPG, Serum-style and Waldorf files; both filters with the analog
ladder modes, every routing and the saturation curves; four envelopes, three LFOs and the matrix; Poly, Mono and Hold,
unison to 16, portamento and Smooth Mode; the arpeggiator; channel, poly and MPE pressure; Filter Bank, Distortion,
Character, Phaser, Chorus, EQ, Delay (Classic, Tape, Pattern) and Reverb; the anti-alias switch; fixed
point for the envelopes and the filter's biquad. Singles and 23 banks of presets, Link, reading banks from a Virus TI
(writing them built, untried), Receive CCs. A side-chain input: audio through the voices, as an FM source, an envelope
follower, the vocoder and the Atomizer.

**Not yet:** most Character types (fixed curves); Arp>Matrix;
Multi mode; fixed point beyond the envelopes and biquad.

### [Sn2Alike](Sn2Alike/) - inspired by the Novation Supernova II

**In the code:** three oscillators (Saw, Square, Double Saw) with width, Soften, sync, skew and formant width, two ring
modulators, noise and FM; all twelve filter types at 12, 18 and 24 dB with overdrive; three envelopes, two LFOs with
tempo sync and the modulation routes; poly and mono, unison 2-8, glide; the arpeggiator with its pattern banks; Chorus,
Phaser, the comb, Delay, Reverb, Distortion, EQ and auto-pan in every effects order; the audio-input oscillators;
the anti-alias switch. Programs as `.syx` and `.mid`, banks A-L and added banks, Read from Hardware, Link, Receive CCs.

**Not yet:** Performances.

### [Nl3Alike](Nl3Alike/) - inspired by the Clavia Nord Lead 3

**In the code:** Saw, Pulse, Triangle, Sine, Noise and Dual Sine with sync; all six Osc Mod types; every filter type and
the six multi modes; the amp, filter and mod envelopes; two LFOs, each to twelve destinations; the four morph groups;
vibrato; unison, mono and legato with note priority, glide, Transpose, Chord Memory; the arpeggiator with Sub, Mask and
Keyboard Sync; the LFOs' Clock, Mono, Smooth and Special waves; fixed point for the oscillators and filter; the
anti-alias switch. Programs read and written byte for byte, eight banks and added banks, Read from Hardware, Link, Receive CCs.

**Not yet:** fixed point for DM, DIST and RM; Chord Memory with the arpeggiator and Unison is unchecked.

### [ProphAlike](ProphAlike/) - inspired by the Korg Prophecy

**In the code:** every oscillator model (Standard, Comb, VPM, MOD, Brass, Reed, Plucked String) and the sub; the mixer
with its wave shapers, noise and feedback; both filters and their routing; the
envelopes, LFOs and pitch section; the performance knobs; the effects; the arpeggiator. The Prophecy's programs load and play.

**Not yet:** some programs still differ from a Prophecy ([ProphAlike/Docs/todo.md](ProphAlike/Docs/todo.md)).

### [Z1Alike](Z1Alike/) - inspired by the Korg Z1

**In the code:** every oscillator type in either slot (Standard, Comb, VPM, Resonance, Ring, Cross, Sync, Organ,
Electric Piano, Brass, Reed, Plucked String, Bowed String) and the sub; the mixer, both filters, envelopes and LFOs;
Unison; every insert and master effect; the arpeggiator. Z1 programs (`.syx`, `.mid`) load and save, and EXB-MOSS
programs load from a Triton or Karma `.PCG`; a hardware link.

**Not yet:** fitted to measurements of a Z1, so approximate; about
seven in ten factory programs are within 3 dB of a Z1 ([Z1Alike/Docs/todo.md](Z1Alike/Docs/todo.md)).

### [VoyAlike](VoyAlike/) - inspired by the Moog Voyager

**In the code:** three oscillators, the filter and its keyboard tracking (following the glide), the envelopes and
glide, fitted to a Voyager; the LFO and modulation busses; the Voyager's 128 presets and added banks from All Presets
Dumps; Link and Receive CCs.

**Not yet:** the busses' depths other than pitch, the LFO's amount and S&H, the filter's other modes, osc 3's triangle
and 3-1 FM - built but still to measure.

### [PpgAlike](PpgAlike/) - inspired by the PPG Wave 2.3

**In the code:** eight voices, thirty wavetables with the sub oscillator, the envelopes, LFO and modulation in the
instrument's own whole numbers; its analogue filter and amplifier as circuit models; Anti-alias and Smooth Scan switches;
preset banks. **It needs your own Wave 2.3 V6 ROM**, and is silent without it.

**Not yet:** compared with an instrument; two of its 32 wavetables; the arpeggiator and sequencer
([PpgAlike/Docs/todo.md](PpgAlike/Docs/todo.md)).

### [WavAlike](WavAlike/) - inspired by the Clavia Nord Wave

**In the code:** two sounds a program, each with two oscillators (Pulse, Saw, Triangle with sync, 62 wavetables, FM, noises,
samples and sampled waves), six filter types, two LFOs, three envelopes, three morph groups, EQ and chorus; tube amp, delay
and reverb; mono, legato, glide, vibrato, Chord Memory. Nord Wave programs, backups and samples load. **Its waves are our
own**; the instrument's can be taken from your own copy of its OS update.

**Not yet:** it has been compared with an instrument, and some sounds still differ; an MPC version ([WavAlike/Docs/todo.md](WavAlike/Docs/todo.md)).

### [TempestAlike](TempestAlike/) - inspired by the Dave Smith Instruments Tempest

**In the code:** one drum or synthesizer sound an instance: two analogue-style oscillators with sync and a sub, two that play samples, the
lowpass and highpass, feedback and Audio Mod, five envelopes, two LFOs, eight modulation slots; a sequencer of sixteen beats with play lists;
note delay, note and beat effects, distortion and a compressor. **It has none of the instrument's samples**: two of its oscillators play
files of your own, or marked stand-ins of ours.

**It needs testing:** it is new, has not been played in a DAW yet, and has never been run on Windows or Linux. **Not yet:** on the MPC; high feedback
is close, not exact
([TempestAlike/Docs/design.md](TempestAlike/Docs/design.md)).

### [UltraAlike](UltraAlike/) - inspired by the E-mu Ultra samplers

**In the code:** EOS `.E4B` and Emulator X `.exb` banks, SFZ instruments, WAV and AIFF; zones by key and velocity with
loops and release samples; the E5000's amp envelope and interpolation, measured; all 21 filter
types (only the lowpasses measured against an E5000); filter and auxiliary envelopes, two LFOs and eighteen cords a
voice; key and velocity crossfades, chorus and glide; the two effects; voice limit, stealing, sustain and bend.

**Not yet:** the Solo modes' differences (all play mono) and the glide's curves; the filter types only Emulator X has; what was
built on 2026-12-22 is not yet compared with an E5000.

### [ModAlike](ModAlike/) - a Phaser, Chorus and Flanger effect

**In the code:** one effect at a time, each keeping its settings; Stereo Linked, Wide (an LFO offset) and Mid/Side;
the Chorus's input in stereo or mono; Mix with the dry path aligned; Output; engine rate 96 kHz or the host's;
floating or fixed point; an output stage and anti-alias.

**Not yet:** Wide for the Chorus; switching effects without a click; presets.

### [Restrike](Restrike/) - percussion that learns from samples

**In the code:** eight pads, each with a Sound A, a Sound B and a Morph between them; 116 sounds in twelve groups and 24 kits,
all made by formula, with no recordings inside. Drop a recording of one hit on a pad and it works out the ringing tones and
the noise that imitate it. Tune, Bend, Spread, Decay, Snap, Tone and more on each pad; choke groups; no two hits quite alike;
one pad can be played up and down the keyboard. Kits and sounds are saved as files.

**Not yet:** several hits in one recording, and long or roomy sounds, do not learn well. No MPC and Force version.

### [OneShot](OneShot/) - a layered sample and drum player

**In the code:** four layers, each a sample (WAV, AIFF), a Body (a synthesised kick body with six drive modes) or a Drum
(an 808-style kick simulated as a circuit), with key ranges; AHR and AHDSR envelopes with curves; One Shot or Gate, Mono
or Poly, Reverse; trim with snap to zero crossings; low and high cuts; saturation; time-stretch with tempo sync; a
Global tab (punch, clip, EQ, saturation, level); `.oneshot` presets and Prev/Next through a folder.

**Browse** shows folders and sounds to hear, load or drag to a layer; files can be dropped on the panel.

**Not yet:** a 909 kick (listed, silent) and the other drum voices; a category browser; OGG; samples kept inside the
project.

## Playing the real instrument

Nl3Alike, ProphAlike, Pulse2Alike, Sn2Alike, TiAlike, VoyAlike and Z1Alike can be the editor of the instrument itself: with
Link on, opening a project sends its sound to the instrument, and Engine chooses whether the plug-in plays too. Each also installs an FX
version, an effect for the audio track the instrument comes in on: its sound goes through unchanged. How to set it up and use it in a project: [Docs/hardware-link.md](Docs/hardware-link.md).

## Inspired by Roland machines, simulated as circuits

Roland instruments simulated from their service notes - the schematics and parts lists run as circuits, part by part,
sample by sample, by SynthLib's circuit solver - each a plug-in with its own panel, sequencer and effects. No factory
sounds or kits yet; your own are saved through each plug-in's preset bar.

### [303Alike](303Alike/) - inspired by the Roland TB-303

**In the code:** the voice (VCO, filter, envelopes, accent and slide) with Condition, VCF Trim and Smooth Cutoff; a
step sequencer with patterns A-H, chaining, a root note and a randomizer with density controls; drive (Drive, Fuzz,
Overdrive, Distortion, Metal, Compressor) and delay effects; a GLOBAL tab.

### [101Alike](101Alike/) - inspired by the Roland SH-101

**In the code:** the voice (modulator, pitch and portamento, VCO, sub-oscillator, noise, mixer, VCF, envelope, VCA),
with the VCF's envelope shared with the VCA as on the original or its own; the arpeggio and its scatter on an ARP tab;
the sequencer shared with 303Alike; Tone, Crusher, Delay and Reverb on EXTRAS; a GLOBAL tab.

### [808Alike](808Alike/) - inspired by the Roland TR-808

**In the code:** every voice (bass drum, snare with Rev 1 / Rev 2, toms and congas, rim shot and claves, hand clap and
maracas, cowbell, cymbal, hats), each with level, pan, Gain (drive) and its own output; Accent; a step sequencer with a
randomizer that can be limited to chosen drums.

### [909Alike](909Alike/) - inspired by the Roland TR-909

**In the code:** bass drum, snare, toms, rim shot and hand clap simulated; the hats', crash's and ride's analogue
stages playing sounds the plug-in generates (the default), or sample memories you supply (none is in the repo); per-voice level, pan, Gain and outputs; Accent; the
same sequencer and randomizer as 808Alike.

What each one is missing, and what needs more work: [Docs/feature-status.md](Docs/feature-status.md).

## Updating from an older version

**Sn2Alike 1.0.9 or earlier:** its parameters have moved, so load the preset again in each project. What to expect from each plug-in is in
[Docs/release-expectations.txt](Docs/release-expectations.txt). On Linux the synths keep their presets and settings in `~/.config/<plug-in>`.

## Building

See [Docs/build.md](Docs/build.md). They are built on a Mac, with [SynthLib](https://github.com/chrispurusha/SynthLib) checked out beside this folder.

## Support

If this is useful to you, you can [buy me a coffee](https://www.buymeacoffee.com/chrispurusha).

## Licence

GPL v3 or later: [LICENSE](LICENSE).

## Trademarks

The makers' and instruments' names used here are trademarks of their owners. They only say which instrument inspired
each plug-in. This project is independent: it is not affiliated with, sponsored by or endorsed by any of them.

## Working with LLMs

Development uses LLM assistance as a tool for research, coding, debugging and experimentation.
