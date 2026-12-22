# uaEosFx.c notes

The E5000's two effect units (2026-12-22): 44 reverbs, delays and multitaps in A, 32 choruses, flangers, delays and
distortions in B. The networks and every algorithm's settings are the instrument's; the result has been checked for level,
decay, stability and clicks, not yet heard beside an E5000.

## 1. The path
Each unit takes the layer's output by its send (0-100 %) and adds its own to it; the dry sound is untouched. B can also
feed A. Both are written at 44.1 kHz, and every length is scaled to the host's rate.

## 2. A: the reverb network
The input, left plus right at 0.8, goes into two chains of six allpasses. Their lengths at 44.1 kHz are 402, 614, 941,
1189, 1508 and 1578, and 383, 645, 896, 1249, 1436 and 1657. An algorithm gives each stage a diffusion and a tap in
sixteenths. The first chain's taps are heard on the left, the second's on the right, at the algorithm's own level.

The end of each chain passes a three-tap filter (HF Damp: sixteen sets, from an even spread to a plain delay) and
returns to the inputs by the decay: in most, both chains get the sum of the two, one plus and one minus its own; in the
Pan types the first feeds the second and only the second returns to the first. With no diffusion the chains are plain
delay lines, which is what the delays and multitaps are; with taps early and no decay, a gate.

Decay stops at 90 of 128, which keeps the crossed return below 1. The longest tail, Cavern's, takes 12 s to fall 60 dB.

## 3. B: one delay line
Left plus right goes into a line of 32,000 samples, with the left output returned by the feedback - turned over in most
algorithms, the right way up in Flange 5 to 7. The left reads at the delay plus a triangle LFO, the right at the delay
plus what the left has not swept, so the two move against each other; `lead` brings the right nearer. The Delay dial
(5 ms a step) sets the delays and pans, where the right comes at 1/2, 1/3 or 1/4 of it for Panning, DualTap 1/3 and 1/4;
the choruses, flangers and distortions keep their own.

The distortions take the input's size without its sign before the line, which doubles its frequency; what that leaves
at 0 Hz is blocked at 5 Hz on the way out.

## 4. No clicks, no idle work
A change of algorithm fades out over 10 ms, clears the memory, and fades both what goes in and what comes out. Sends move
in a line over a block of 64, the delay glides to a new time over about 50 ms. A unit that is off, or has been silent for
longer than its memory is long, does nothing. Memory is taken when the host sets the rate, never while it plays.

Measured at 48 kHz on the Mac: 0.02-0.08 % of a core for A, 0.01-0.02 % for B.

## 5. An algorithm's settings
Choosing one on the panel sets Decay and HF Damp, or Feedback, Rate and Delay, to its own. A preset brings its own.
