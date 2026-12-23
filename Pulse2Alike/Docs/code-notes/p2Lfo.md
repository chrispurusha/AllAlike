## 1. Speed
Exponential, 12 steps an octave, 6.8886 Hz at 64; the bottom is §6's and the synced shapes' §5's. A modulated
speed is taken in half steps.

## 2. The shapes
TRI, SAW and SQR are what they say. SINE is two parabolas, 4p(1 - |p|), not a sine: rounder at the top, its third
harmonic about 29 dB down. S&H draws a new value each time the cycle passes its start or its middle, so twice a
cycle; at Speed 0 it draws one at each note instead and holds it.

## 3. Phase
FREE, RAND, 0, 90, 180, 270 (the instrument's own list; the manual does not describe it, and no CC reaches it). At a
note that restarts it (p2Plugin notes §27) the LFO's start is set and its running count begins again from nothing:
- **0, 90, 180, 270:** that point of the cycle, where 0 is SAW in the middle of its ramp, SINE and TRI at the middle
  going up, SQR high (findings, "LFO starts and pan direction"). **RAND** is anywhere.
- **FREE** starts at the count reached since the note before. What that note had started from is forgotten, so FREE is
  not quite a free run: the LFO jumps at every note after the second.
LFO 2 starts at its bottom whatever the setting, FREE apart (p2Plugin notes §14).

## 4. Which way each shape starts
All five go the same way, synced or not: up through the middle at 0 (SQR high). SAW rises, so a positive amount raises the cutoff. The October
notes had the slow shapes starting at their top and going down; that was where the song's beat happened to be (§5).

## 5. The synced shapes
sSIN, sTRI, sSAW, sSQR and sS&H are locked to the tempo (2026-12-23; they were taken for slow versions of the first
five, and their rates, captured at one tempo, for a law). Speed / 4 picks the cycle's length from 32 bars to a 1/64
triplet: 32, 24, 16, 12, 8, 6, 5, 4, 3, 2, 1 1/2, 1 1/3 bars, 1/1, then 1/2., 1/1T, 1/2, 1/4., 1/2T, 1/4 and so on
down. At 148 BPM they give five of October's six rates to within 4%, and
the slowest, a cycle of over half a minute, to 12%. The panel shows the length in place of a frequency.
- **Where it is in the cycle** is where the song is: the host's position while it plays, counted from the start of the
  song, and the plug-in's own clock when it does not (the instrument counts from MIDI Start).
- **A new Speed** is taken up as the running cycle ends; the lengths over a bar also give way every four beats when a
  shorter one is asked for.
- **Phase** moves it, but by odd amounts for the synced shapes: the setting is added in units where a cycle is
  0x5A000000 and a turn 2^32, so 90 is not a quarter. Kept, as it is what a sound's setting does on the instrument.

## 6. The bottom of the fast shapes' Speed
Below speed 16 the rate is not the 12-steps-an-octave law: measured with LFO 1's TRI on osc 1's pitch (findings
2026-10-24), periods 125 s at speed 0 (~2 minutes), 20.8 s at 4, 7.4 s at 9, 3.1 s at 14 - against 5.9, 4.6, 3.5 and
2.6 s from the law. From 5 to 16 it runs 4 steps an octave from 0.0679 Hz; from 3 to 5 it rises 0.016 Hz a step, and
from 0 to 3 0.008 Hz a step from 0.008 Hz. At 16 it meets the law (0.430 Hz). P051's slow panning sweep (speed 9)
had run twice too fast.
