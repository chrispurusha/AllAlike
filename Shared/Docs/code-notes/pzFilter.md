# pzFilter.c / .h notes

The voice filter both products play: one state-variable filter giving every type. What Cutoff, Resonance and modulation ask
of it is each product's own (prophFilter and z1Filter notes).

## §1 The core
With F twice `cutoff`, d the damping, g the input gain and x the input:

    notch = g x - 2 d band,  high = notch - low,  band += F high,  low += F band

The low-pass takes the band-pass worked out in the same sample. Each value is held to full scale as it is stored,
so a high Resonance on a loud input flattens out instead of running away; that limit is part of the sound. `cutoff` is half of F: hertz x pi / rate at low
frequencies.

## §2 Glides
A new cutoff is reached in a straight line over 128 samples, from wherever the last had got to. The input gain and the
damping ease towards theirs, over about 5 ms and 2.7 ms. The first setting a filter is given is taken at once.

## §3 The Cutoff dial
A semitone a step, 243.5 Hz at 50, except for the lowest steps, which would be too close together: there a nearly flat line
takes over. 0 is closed. The cutoff is held in 32768ths, rounded down, before the Resonance lifts it: 40 cents a step at the
bottom, and heard as level where a sharp resonance sits beside a partial.
