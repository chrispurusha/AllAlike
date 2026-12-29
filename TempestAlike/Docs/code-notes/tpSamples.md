# tpSamples

## 1. The files
Read once per process, shared by every instance and never freed while the plug-in is loaded. Mono at full scale 1; a file may go
over it. `TEMPESTALIKE_SAMPLES` names another folder, for tests.

A file plays at its own speed at its own pitch, whatever its sample rate. A loop is played as it is, so it should meet smoothly at its ends: the README says
how to make one that does.

## 2. Which noises follow Freq
Measured at three pitches: 4, 6 and 8 follow it as any sample does. 1, 2, 3, 5, 7, 9 and 10 play at one speed whatever Freq, the note or
the bend say.

## 3. Stand-ins
Sounds of our own for numbers without a file: `ours` in tTpSample, code-notes/tpStandIn.md and tpStandInLoops.md.

## 4. One at a time
`tps_use()` copies a file into the folder under a number: loaded first, to be sure it is a sound, then copied beside, then whatever had the number is moved to
`Replaced`, then it takes the name. Waves and noises get " loop", as they always repeat. `tps_take_out()` moves it to `Replaced` too. Nothing of the
user's is deleted. Both hold `gReading`, so that they and the thread that reads the folder, which also renders stand-ins, are never at work together.
