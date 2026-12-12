# ProphAlike todo

- Decode the stages after Filter 1 (filter notes §9: FILTER_OUT stands for them); then compare loudness with the reference
- The other mixer inputs (OSC 2, sub, noise, feedback) at the instrument's level words, once their oscillators are modelled
- Read a bank dump (4C) once one is to hand; confirm its header (patch notes §2)

- Amp EG times and segment curves (approximate now: envelope notes §10)
- Filter 2, filter routing and Input Trim (Filter 1 is done: filter notes)
- Cutoff law at fine resolution for modulation (the instrument computes it; the 100-step table is interpolated now)
- Cutoff key tracking, EG, LFO and modulation-source inputs to the filters
- The mixer, the amp stage before it and the output stage
- Fixed-point and anti-aliased floating-point paths for each new stage, as the filter has (Maths, Anti-alias)
- Define a repeatable Prophecy capture set and document its calibration and signal path
- Replace inherited program handling with a Prophecy-appropriate state and patch workflow
- Rebuild the remaining panel pages around the Prophecy signal structure (OSC, FILTER, AMP EG and GLOBAL are up)
- Read the reference's own words before fitting: find the oscillator's clock, phase and stream words in the firmware probe, fold the stream on the master's logged phase, and compare sample by sample with a fixed start phase (the method that brought TiAlike's synced oscillator to sample level, 2026-12-02)
