# tpControl

The voice's control engine: envelopes, LFOs, modulation, glide and pitch, in floating point, a step every quarter of a millisecond. Its
laws are smooth formulas fitted to how the instrument behaves, not copies of its settings one by one.

## 1. A sound's values
Numbered as the instrument's MIDI parameter numbers are, 0 to 123, so a stored sound maps straight across. Three differ: the LFO restarts
sit at 124 and 125, the two sample choices are held by the voice, and glide mode takes 0 to 3.

## 2. The settings' laws
A time is a power of its setting plus an exponential that takes over at the top (`tpc_decay_seconds()`, `tpc_release_seconds()`), or a
straight line that bends into a steeper one (`tpc_delay_seconds()`, `tpc_peak_seconds()`, `highpass_place()`). Decays and releases are
within about 10% from 14 to 100, at worst 20%; delays and peak holds within about 25%, and LFO rates within about 10%. The ends are looser, as the instrument's own
times go in coarse steps there. An attack uses the decay's time, aimed a little past the top so that it arrives.
Velocity is a square with a little more for the lightest blows.

## 3. Cutoff
In steps of the setting, turned into octaves: a straight line, opening faster at the very top. The octaves were set from the pitch of the
filter sounding by itself, and checked on its corner with no resonance. A full modulation moves it TP_CUTOFFS steps. A new note takes its
cutoff at once; a turned knob takes 25 ms, the highpass 4 ms.

## 4. Modulation
Every source adds into one sum a destination, 1 being full, held to -1..1. The sums of a step move what the next one's sources use, so a
slot can move another slot, or an envelope its own time. Some destinations stand for all of their kind (`group()`). LFOs and noise reach pitch
more gently than the rest.

## 5. Pitch
Key, tuning, glide, bend, slop and modulation are summed in semitones. An oscillator too low to play goes up by octaves. Slop is a slow walk of ours: three sines of 2, 5
and 9 turns, so it closes, after SLOP_TURN_S. A glide lasts `glide_seconds()` for 32 semitones, or for any distance in the two modes of fixed time. A sample's
fine tuning and modulation together move it two octaves at most, and a drum sample never plays more than two octaves over its own pitch.
Waves may.

The samples' modulation, of level and of pitch, is only asked for every 12.5 ms (ASKED_EVERY_S), so a fast LFO reaches a sample in
steps, and not always on time: measured, the instrument's delay wanders from 1 to 16 ms. Level 0 does not switch a sample off;
modulation can still raise it.

## 6. Envelopes
Waiting, rising, holding, falling, let go: each approaches its target exponentially. AD plays through, held at the top for its Peak; ADSR
stays at the sustain until the key is let go. A new blow starts from wherever the level is. A stolen voice goes to silence in a straight line.

## 7. A step
Sources first, then everything they move (`hand_over()`). The oscillators go back to their start one step before the envelopes open, so
that jump is not heard.

## 8. What comes with a note
Four note effects, each -64 to 63, a destination and an amount, added like a slot's; and Reverse, which swaps attack and decay and turns
the samples round. They stay until the voice's next note.
