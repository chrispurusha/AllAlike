# 101Alike

A monophonic synthesizer inspired by the Roland SH-101, its voice simulated from the SH-101's service notes: the
circuit diagrams, the parts list and the IR3109's data sheet, solved sample by sample.

**Work in progress: no plug-in yet.** The voice is built: the MODULATOR, pitch and portamento, the CEM3340 VCO with
band-limited edges, the sub-oscillator, the noise, the source mixer, the IR3109 VCF and its control, the envelope and
its triggers, and the BA662 VCA (`src/sh101Circuit.c`, notes in `Docs/code-notes/sh101Circuit.md`). Still to come: the
plug-in around it (panel, arpeggiator and sequencer). See `Docs/todo.md`.

GPLv3. See [LICENSE](../LICENSE).
