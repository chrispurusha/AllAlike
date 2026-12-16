# z1VpmOsc.c / .h

The VPM oscillator: OSC 1 whenever the OSC Set puts VPM in slot 1 (Sets 8 and 9: VPM+VPM, VPM+MOD), OSC 2 whenever
it puts one in slot 2 (Sets 3, 6 and 8: Std+VPM, Comb+VPM, VPM+VPM). The fixed-point path is the instrument's
arithmetic word for word; the floating-point path is the same algebra in doubles.

## §1 The program

A modulator and a carrier, each a phase accumulator (a cycle is 2^32). A sample:

- The three slow words - carrier level, modulator level and table shape - each move 1/128 of the way to their
  targets (§3).
- The modulator's phase `p` steps; its triangle is `fold(p)` = `2(|p + 1/2| - 1/2)`, wrapped. Its wave is the phase
  (Saw), the triangle (Tri), the triangle's sign (Squ), the sine of the triangle (Sin), or the other oscillator (§6).
- The carrier's phase steps, and the carrier's reading point is that phase plus the modulator's wave times the
  modulator level plus the oscillator's own last output times Feedback, wrapped: phase modulation.
- That point times the table shape times 16, wrapped and not saturated, is the table's input: Table Shape sets how
  many table cycles fit in one carrier cycle, from 1.125 at 0 to 16 at 99.
- The table: the input itself (Saw), its triangle (Tri), the sine of its triangle (Sin), or that sine times 256,
  saturated (Squ).
- The sine is `x + x (a + b x^2 + c x^4)` of the triangle `x`, with a, b, c the instrument's three words - a
  polynomial for sin(pi x / 2).
- The table's output is windowed by `1/2 + 2u(1 - |u|)`, `u` the reading point plus a half: one at the reading
  point's centre and zero at its ends, so the many table cycles end where they begin. Then times the carrier level.

Checked against the instrument's own program on 523 traced samples (Sin into Sin), and the 16 pairs of waves against
an exact interpreter of that program; the C fixed point equals that, sample for sample, over 92,000 samples covering
every pair, the other oscillator, the extremes of every word.

## §2 The words

- Carrier step: the oscillator's own pitch, as the Standard oscillator's.
- Modulator step: the carrier's, moved by Semi Tone, Fine Tune, Keyboard Track and the pitch modulation (all in
  semitones), and held at most 0x46DC06D3 - in pitch, 74.02 semitones above the instrument's note 60.
- Fine Tune is in 128ths of a semitone, `trunc(fine x 128 / 100)`: 1 is 0.78 cents, 50 is 64/128.
- Keyboard Track moves the modulator by `k/99 x (carrierNote - 67)` semitones, held to an octave either way. The
  carrier's note is the key with the oscillator's own transposition; 67 is the pivot whatever Semi Tone is. 99 makes
  the modulator move two semitones a key, -99 holds it still.
- The levels are 15-bit dial words (as the Comb's, 50 exactly a half); Table Shape is `0x09000000 + 60926 t`, `t` its
  15-bit dial value; Feedback is `v/99` of full scale.
- Wave choices: the program picks its waves by address, the host writing the one chosen.

## §3 The glides

Carrier level, modulator level and table shape glide toward their words: `x += (target - x)/128` a sample. The
steps and Feedback are taken as written.

## §4 Modulation

Carrier Level (EG and source), Table Shape (LFO and source) and Modulator Level (EG and source) move their dials'
15-bit values before their laws, as the Comb's feedback does: `t' = t + floor(t(EG Int) e / 32768) + floor(t(Int) s
/ 32768)`, held to 0..32767. The modulator's pitch source gives `128 x t(Int)/32768 x s/32768` semitones: full
velocity at intensity 99 is 128 semitones (to the top, or down to near silence). Checked against the instrument at
five velocities and three intensities for each target.

The selectors hold mod source numbers: an EG selector 1..6 (EG1..EG4, P.EG, A.EG), an LFO selector 7..10
(LFO1..LFO4). Modulator Level's EG Int. KTrk adds to the EG Int by the key: `EG Int + k (key - 67) / 12`, held to
+-99, pivot G4 as for the modulator's pitch tracking (read off the words at five keys and three settings, 2026-12-16). The sources the engine does not have give nothing
(z1CombOsc §9).

## §5 Floating point

Phases and words in doubles, wrapped where the fixed point wraps, saturated where it saturates. Without Feedback it
agrees with the fixed point within -40 dB in every pair of waves. With Feedback the loop through a wrapping phase is
chaotic: the two drift apart sample by sample, and their spectra differ by up to 8 dB in a band - less than the fixed
point differs from itself started one step of phase apart (13 dB).

## §6 The other oscillator, and the rate

Modulator wave OSC is the other oscillator: OSC 1's modulator hears OSC 2's previous sample, OSC 2's hears OSC 1's
sample of the same frame, as the program reads them. Like the Comb, VPM runs at the host's rate in both Anti-alias
modes, with the instrument's aliasing.

## §7 The Z1's modulation is frequency modulation (2026-12-16)
The Z1's VPM, Type 2, uses the same table as §1, but its modulator moves the carrier's frequency, not its phase: the
carrier's step gains the modulator's output times a deviation in hertz, which rises as the square of Mod Level and
is 13,576 Hz at 99. Without the phase term the spectrum stays closer to the Z1's as Mod Level rises; phase modulation
grew too bright. Type 1 is not built.

Where it stands at note 60 (level against a saw, ours against the Z1's): levels within 0.8 dB for the plain carrier
waves, Mod Level 50 and 99, ratios 0.5 and 2 and the wave shaper; Mod Level 25 is 2.8 dB low and Feedback 50 and 99
1.7 and 2.5 dB low. Every case is still 9-25 dB apart in harmonic rms - the unmodulated sine, saw and square too - so
the carrier's own table and shaping differ from the Z1's before modulation comes in.
