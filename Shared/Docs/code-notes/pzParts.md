# pzParts.h notes

The small parts ProphAlike's and Z1Alike's oscillators, filters and effects are built from. Every signal and every
fraction is a double running -1..1.

## §1 Phases and wave shapes
A phase runs -1..1, so a cycle is 2 and a frequency f is a step of 2 f / rate. `pz_step()` moves one on and wraps it. The
shapes are taken straight from the phase: the phase itself is a saw, `pz_triangle()` a triangle in step with a sine,
`pz_round_sine()` a sine made of two parabolas, `4 p (1 - |p|)`, whose third harmonic is 29 dB down, and `pz_square()`
any wave driven so hard that it clips.

## §2 Easing
`pz_ease()` leaves 0 at full slope and eases into 1: `1 - (1 - x)^2`. `pz_ease_twice()` is the fourth power of the same. They
round a saw's corner, soften a synced cycle's start and end, and bend a dial.

## §3 Glides
A control does not jump: each sample it goes a share of the way that is left. `PZ_GLIDE`, a 128th, is 2.7 ms at 48 kHz.

## §4 Dials
`pz_share()` turns 0..99 or -99..99 into a share of full, v / 99, but for 50, which is exactly a half, as both
instruments have it.

## §5 Noise
Each sample is five times the last plus one, in 32 bits, which leans it slightly to the lows, the colour both instruments'
oscillator noise has. `pz_noise_start()` sets it as it stands after a number of samples, so voices given neighbouring
numbers play the same noise a few samples apart: give them numbers far from each other.

## §6 The two-pole filter
A state-variable filter with a low-pass, a band-pass and a high-pass, each held to full scale as it is stored; that limit is
heard when a reed or a lip is driven hard. `pz_two_pole_at()` gives the tuning for a pitch.

## §7 Delay lines
A line is written backwards, one place lower each sample, so a sample's age is its distance above the writing point.
`pz_line_read()` reads between two samples along a straight line, which dulls the highs most halfway between them.

## §8 Values that wander
`pz_wander()` keeps half of the last random value and adds a half or nothing. Each value is as likely as any other, but
it stays in the last one's company, where a fresh draw would jump anywhere. The LFOs' random waves and the Random
Pitch draw this way. `pz_wander_signed()` reads the same value as -1..1, wrapped, so its sign is the newest draw's.
