# wvControl

## 1. Timing
An interrupt every 7751 cycles of 1.5 MHz (193.5 Hz) counts the envelopes' waits down and every eighth time steps the LFO (24.2 Hz). The main loop gives each
voice a turn: 3.63 ms if it has never played, 4.11 while held, 4.69 once released (measured; seven released and one held predicts 36.9 ms a round, 36.6 measured).
Slow decays depend on it, since a stage only steps at a turn whose wait is over.

## 2. Envelopes
Step = max(1, distance x table >> 8), then a wait. Attack goes by the distance to the top, decay by the distance to the sustain scaled by 255 - sustain, release by the level.
A sustain is only entered on passing it. An attack knob above 96 is attack and release only. Fast attacks start at the top and leave the shape to the control smoothing (the slope number).
The waves have an envelope of their own, linear, following envelope 1's stages.

## 3. What a voice is given
Loudness, cutoff (inverted: 0 is open), emphasis, two wave numbers and two increments, each in eight-bit steps that wrap or saturate where the program's do.
Pitch is in 1/32 semitone.

## 4. LFO
The phase moves by rate + 1. Triangle, ramp, falling ramp, square by the shape knob's quarter. A new note restarts the fade-in; Touch to Mod takes the fade from pressure instead.

## 5. Voices
A new note takes the voice longest released, else the oldest.

## 6. Velocity
The accent (velocity + 160, at most 253) is the program's. The touch that VL and VF use comes from the keyboard's own sensor, which over MIDI stays at 20
whatever the velocity; ours is velocity x 32 / 127, so that the two switches do something.

## 7. Seconds
For the panel only: the steps and waits summed over the whole range, with every voice used.
