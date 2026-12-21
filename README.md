# AllAlike

Reproductions of synthesizers and their effects, and a sample player, as VST3 and Audio Unit plug-ins, each built on
[SynthLib](https://github.com/chrispurusha/SynthLib); and Roland synthesizers and drum machines simulated as circuits,
not yet plug-ins.

| Plug-in | What it is | State |
|---|---|---|
| [Pulse2Alike](Pulse2Alike/) | A reproduction inspired by the Waldorf Pulse 2 | Beta |
| [TiAlike](TiAlike/) | A reproduction inspired by the Access Virus TI | Beta |
| [Sn2Alike](Sn2Alike/) | A reproduction inspired by the Novation Supernova II | Beta |
| [Nl3Alike](Nl3Alike/) | A reproduction inspired by the Clavia Nord Lead 3 | Released (out of beta 2026-12-10): every oscillator waveform and Osc Mod type, every filter type and multi mode, the envelopes, LFOs, morphs, Unison, vibrato, glide, Chord Memory and the arpeggiator. A few controls do nothing yet |
| [UltraAlike](UltraAlike/) | A reproduction inspired by the E-mu Ultra samplers | Alpha: plays EOS `.E4B` and Emulator X `.exb` banks, SFZ instruments, and loose WAV and AIFF, with the E5000's envelope and interpolation, measured; its lowpass filters, filter and auxiliary envelopes, LFOs and most of the modulation cords. The other Z-plane filter types to come |
| [ModAlike](ModAlike/) | A Phaser, Chorus and Flanger as an effect, with stereo modes and Mix | Beta (feature suggestions welcome) |
| [ProphAlike](ProphAlike/) | An instrument inspired by the Korg Prophecy | Work in progress: the whole voice is built - every oscillator model, the mixer, both filters (Filter 1 exact in fixed point), envelopes, LFOs, pitch, effects and the arpeggiator - and its programs play, many still differing from a Prophecy |
| [Z1Alike](Z1Alike/) | An instrument inspired by the Korg Z1 | Work in progress, incomplete and approximate (may never be exact): loads and saves Z1 programs, and EXB-MOSS programs from a `.PCG`; every oscillator type, the effects, Unison and the arpeggiator, most of them fitted to the Z1 |
| [VoyAlike](VoyAlike/) | A reproduction inspired by the Moog Voyager | Early: oscillators, filter, envelopes and glide fitted to a Voyager; loads the Voyager's presets and All Presets Dumps; the busses, LFO and the rest still to measure |
| [OneShot](OneShot/) | A layered sample player (WAV and AIFF): four samples an instance, each with its key range, envelope, filter, saturation and time-stretch | Beta (feature suggestions welcome) |

Simulated as circuits from the instruments' service notes, sample by sample (SynthLib's circuit solver); none is a
plug-in yet:

| Folder | What it is | State |
|---|---|---|
| [101Alike](101Alike/) | A monophonic synthesizer inspired by the Roland SH-101 | The voice is built: modulator, VCO, sub-oscillator, noise, mixer, VCF, envelope and VCA. The plug-in around it to come |
| [303Alike](303Alike/) | A bass line synthesizer inspired by the Roland TB-303 | The voice is built: VCO, filter, envelopes, accent and slide. The plug-in (panel, sequencer) to come |
| [808Alike](808Alike/) | A drum machine inspired by the Roland TR-808 | Every voice is built. The plug-in (mixer, panel, sequencer) to come |
| [909Alike](909Alike/) | A drum machine inspired by the Roland TR-909 | The analogue voices are built: bass drum, snare, toms, rim shot, hand clap, and the hats' and cymbals' analogue stages. The plug-in to come |

What each one is missing, and what needs more work: [Docs/feature-status.md](Docs/feature-status.md).

## Building

SynthLib sits beside this repo:

```
git clone --recurse-submodules https://github.com/chrispurusha/SynthLib.git
git clone https://github.com/chrispurusha/AllAlike.git
cd AllAlike/Pulse2Alike && ./do-plugin
```

Each plug-in builds and releases on its own, from its own folder. See
[SynthLib's build notes](https://github.com/chrispurusha/SynthLib/blob/main/Docs/build.md) for what it needs.

## Releases

Every plug-in carries AllAlike's own version, from the `VERSION` file here: a build (`./do-plugin`, `./do-plugins`,
the Windows scripts) reads it unless a version is given. Change it there, once, for a new version.

`./do-release` builds every plug-in into one `.dmg`, `AllAlike-<version>.dmg`, then the same for Windows into one `AllAlike-<version>-windows.zip` (an `x64` and an `arm64` folder of VST3s; `./do-release-windows` alone builds just that), tagged `V<version>`, with the same arguments.

**Updating Sn2Alike from 1.0.9 or earlier:** its parameters have moved, so load the preset again in each project. This and what
to expect from each plug-in: [Docs/release-expectations.txt](Docs/release-expectations.txt), which both `Read Me First.txt`s
include - edit it for each release.

GPLv3. See [LICENSE](LICENSE).
