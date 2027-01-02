# osMaster.c

The Global tab's stage: on the sum of every layer, after each layer's own controls.

## 1. Order
Punch, then Clip, then the high shelf, then the EQ bell, then Level. `os_master_is_neutral()` says when every stage
would leave the sound unchanged, and the plug-in then skips the stage.

## 2. Punch
A gain over the first 18 ms of each note: `g = (1 - 0.3a) + a * m`, where `a = Punch / 0.7` and m starts at 1 and
decays as `m *= 2^(-1.73697 / N)` with N = 18 ms in frames. After 18 ms g is 1. A positive Punch lifts the front of
the kick against its tail, and a negative one softens it. The plug-in starts it on every note-on and audition.

## 3. Clip
A hard clamp of the sum at `±(1 - Clip/8)`. Clip 0 is off. It flattens the body's peaks into a squarer, louder kick.
It comes before the EQ, so the shelf and bell shape what the clip made.

## 4. Shelf and EQ
An RBJ cookbook high shelf at 2 kHz (Q 2, ±12 dB), for the click's brightness. Then an RBJ peaking bell two octaves
wide (±20 dB, 50 Hz to 6 kHz), for the body's weight or the knock. Both are biquads, one state per channel.

At 0 dB a band is not worked out, but its memory follows the sound, so that moving it off 0 does not click (2027-01-02).
