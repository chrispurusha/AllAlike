## 1. Rate (the Voyager's, 2026-12-16)
Measured with the LFO on pitch through the pedal bus (oscillator 1 at 128 Hz, the Voyager's output, its pitch
tracked): 2.677 Hz at Rate 8192, 1.073 octaves per 2048 steps, from 0.133 Hz at 0 to 52.3 Hz at 16383 (0.02 octave
rms over nine settings). The engine's speed is still on the inherited 0-127 scale, so it is multiplied back to the
14-bit Rate. The Pulse 2's law that stood here, and its slow bottom (§6), are gone.


## 2. A step
The phase moves on by the rate over the time and wraps; S&H draws its next value at the wrap, so it holds one a cycle.

## 3. Phase
FREE, RAND, 0, 90, 180, 270 (the instrument's own list; the manual does not describe it, and no CC reaches it).
FREE never resets the LFO; RAND starts it anywhere at each note; the others at that point of the cycle. Measured
2026-12-08 (findings, "LFO starts and pan direction"), on the cutoff and on PANNING alike: at 0 the fast shapes start
HALF A PERIOD into the cycles of §4 - SAW in the middle of its ramp, SINE and TRI at the middle going up, SQR high
first - and 90/180/270 move the start a further quarter, half and three quarters on (SAW at 180 starts at the
bottom). The October reading, SAW from the bottom at 0, was half a period out. LFO 2 is not restarted here; see
vyPlugin notes §14.

## 4. Which way each shape starts
Where each shape's own cycle begins (a note starts the fast ones half a period on, §3; findings, "LFO phase and
direction", "P011" and "LFO starts and pan direction"). SAW and sSAW rise from the bottom (a positive amount raises
the cutoff). The fast SINE, TRI and SQR begin at the middle going DOWN (SQR low for the first half). The slow sSIN, sTRI and sSQR start at their TOP and go down (sSQR high first). The slow ones were first read
from the self-oscillating filter, where the start of the take is uncertain; P011's pulse width settled it: with
the filter open, its sTRI on the width starts wide and narrows steadily from the first window.

## 5. The slow shapes' rate
Not a fixed fraction of the fast law: measured with sTRI on the self-oscillating filter's cutoff at speeds 4, 16,
32, 48, 64 and 96 (0.0229, 0.0763, 0.214, 0.610, 1.648, 9.98 Hz), which is 0.11 of the fast law at speed 4,
0.20 at 32 and 0.24 at 64. Interpolated between the points on a log scale and extended at the ends. The 0.197
first used held only near speed 32, where it was measured.

## 6. The bottom of the fast shapes' Speed (the Pulse 2's; replaced by §1)
Below speed 16 the rate is not the 12-steps-an-octave law: measured with LFO 1's TRI on osc 1's pitch (findings
2026-10-24), periods 125 s at speed 0 (~2 minutes), 20.8 s at 4, 7.4 s at 9, 3.1 s at 14 - against 5.9, 4.6, 3.5 and
2.6 s from the law. From 5 to 16 it runs 4 steps an octave from 0.0679 Hz; from 3 to 5 it rises 0.016 Hz a step, and
from 0 to 3 0.008 Hz a step from 0.008 Hz. At 16 it meets the law (0.430 Hz). P051's slow panning sweep (speed 9)
had run twice too fast.
