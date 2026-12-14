# TODO

One line per item.

## Next
- Kick body generator (owner 2026-12-14, next session): a per-layer Source, Sample or Kick body - a synthesised body with its own dials (start and end pitch, pitch decay, attack/hold/decay, curve, drive), under a sample layer kept to its click (short Decay, Low Cut); a preset can then carry the body as dials, not a recording. Rendered to a sample when a dial changes, not synthesised every hit (owner 2026-12-14): built on a worker thread like the re-pitched copy (osCache), so a hit costs what a sample does and a dial turned while notes play takes effect from the next hit. Fit it against recorded bodies with known settings
- Same Note: Stack / Piano (CT 2026-11-17, for the sustain pedal; as UltraAlike's, same name and help text): with Voices Poly, Piano cuts a note's own last hit when the same note comes again, other notes still overlap; default Stack (today's Poly)
- Wave display: a view-only zoom on its own button - the display scaled to fill the view whatever Normalise is, the sound unchanged (Normalise itself BUILT 11-16 and the display follows it, osSample notes §7)
- Level meter in the space right of Trim and Curve: peak hold as well as the running level
- Pitch automation: a sounding note follows Tune/Fine (live resampler for that note; stretched notes cannot without a rebuild) - osPlugin notes §11
- Category browser: Prev/Next within a category (Snare, Closed HH, Open HH...), search, library filter, favourites - from an index of sample folders built from file and folder names, read by the plug-in (a plain file it does not write)
- OGG Vorbis (159 files in Lilac Glare alone): a decoder, e.g. stb_vorbis (public domain)
- Option to keep the sample inside the project (portable, larger)
- Waveform view: a dB scale, so a short hit's tail shows

## Later
- The file browser lists every file; a filter for audio would need SynthLib's fileBrowser to take one (a SynthLib change - affects every project)
