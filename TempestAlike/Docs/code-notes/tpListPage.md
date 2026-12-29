# tpListPage

## 1. What it shows
The lower part of the BEAT page: the list playing, or the last one that did, as 99 places of "beat x bars", in reading order. Yellow round the
step chosen, green the one playing, an amber mark on the one the list goes back to. The + is where the next step goes.

## 2. Editing
A beat pressed changes the chosen step, or adds one at the +. Every change keeps the list for Undo, which goes back and forth. REC LIST turns
list 1 (or the last shown) on, and starts it if it stands. `gList`, `gStep` and the kept list are the process's, as in tpSeqPage.
