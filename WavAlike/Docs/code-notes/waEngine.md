# waEngine.c

Runs at the host's rate; with Anti-alias on, twice that up to 80 kHz. Control values move every 16 frames and are smoothed.

## 1. The dials' laws

Times, rates and levels are smooth curves of the dial. A morph may take Level past its top, where it rises faster.

## 2. Modulation

Two LFOs (free, one for each voice, or one cycle a note), an attack and decay envelope, velocity, the wheel and the key.

## 3. A voice

Oscillators, mix, filter, loudness, pan. Up to 18, half as many notes when both slots play.

## 4. Oscillator 2 on oscillator 1

FM moves the pitch, PM the phase. Changes of depth are spread over the block.

## 5. Notes

Past the limit the oldest released voice goes first, then the oldest held; it fades for a moment in a voice kept spare.
