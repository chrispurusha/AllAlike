# tpSeq

## 1. A beat
One to four bars; a bar of 4/4 is 48 cells, 96 ticks a quarter, a cell 8 ticks: a cell holds one hit. Triplets and sixteenths both fall on cells;
the thirty-seconds between them are `half`, 4 ticks on or back. Time Shift is up to 3 ticks. Swing of 0 to 12 ticks (50 to 75%) puts
back what is in the second half of an eighth. Duration is in 24ths of a quarter.
A time signature is 2 to 64 over 4, 8 or 16, as long as a bar fits the room of four bars of 4/4. A bar added repeats those there; a bar
made longer ends empty.

## 2. The pattern and the host
Following the host, a hit's place is the song's own place, so a jump or a loop lands right; a block that goes round the host's loop is
played in two pieces. Without the host it runs from its start at the last tempo known. Another beat comes in where `beatAt` says: at the end of this one, or the next bar, half, quarter, eighth or sixteenth. A place that
moved less than `CLOSE` is the host's rounding and is ignored; a start reaches back half a sample so its first hit is not lost.
Recording writes at the nearest step of Quantize. If that is still to come, the hit is skipped once, as it has just been heard.

## 3. The lock
The editor changes `song` under a mutex held for moments; the audio thread only tries it, and plays `mine`, its own copy, until
it gets in. What it records meanwhile goes into `mine` and is noted in `late`, and is written into `song` when it does get in, so neither
side waits and neither loses the other's change. Undo is one step, of one beat.

## 4. Saved
Text: `B` a beat with its bars and signature, `H` a hit, `L` a play list with its loop, `S` a step of it, after the plug-in's own state. A state without it is an old project, with no beats. Numbers out
of range are held within it.

## 5. Play lists
Four, of up to 99 steps, each a beat for 1 to 99 bars, ending in a stop or a loop to a step. Following the host, the song's place alone says
which step is playing, so a jump lands right. Recording one writes a step whenever another beat comes in, and always at a bar.

## 6. Beat roll, playback, clicks, choke
Beat Roll goes round the last `beatRollSize` of the beat for as long as it is on; the beat's own place runs on underneath, so it comes out
where it would have been. Playback puts the sliders' note effects on the beat's own hits, and keeps them in it while recording. Clicks are a
quarter's, higher on the bar; a count in is one bar of them, never when the host starts. A choke ends what sounds and forgets the keys held,
but not the ends of hits still to come in the same block.
