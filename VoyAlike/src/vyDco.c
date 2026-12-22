/*
 * VoyAlike - the digitally controlled oscillator.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/vyDco.md - "// notes §k" refers there.

#include <math.h>

#include "vyDco.h"
#include "vyVco.h"

int32_t vy_pitch_from_midi_note(double note) {
    return (int32_t)lround(note * VY_PITCH_PER_SEMITONE) + VY_PITCH_MIDI_ZERO;
}

// notes §2
static uint32_t base_period(int32_t semitoneInOctave) {
    double hz = 440.0 * pow(2.0, ((double)semitoneInOctave - 105.0) / 12.0);

    return (uint32_t)floor((2.0 * VY_DCO_CLOCK_HZ) / hz);
}

// notes §3
uint32_t vy_dco_period_ticks(int32_t pitch) {
    if (pitch < 0) {
        pitch = 0;
    } else if (pitch > VY_PITCH_MAX) {
        pitch = VY_PITCH_MAX;
    }
    int32_t  semitone = pitch / VY_PITCH_PER_SEMITONE;
    int32_t  fraction = pitch % VY_PITCH_PER_SEMITONE;
    int32_t  note     = semitone % 12;
    int32_t  octave   = semitone / 12;
    uint32_t base     = base_period(note);
    uint32_t slope    = base - base_period(note + 1);

    return (base - ((slope * (uint32_t)fraction) >> 8)) >> (octave + 1);
}

// notes §4
// notes §4
double vy_dco_pulse_fraction(int32_t width) {
    if (width <= 0) {
        return 0.0;
    }

    if (width >= VY_WIDTH_SQUARE) {
        return 0.5;
    }

    if (width > VY_WIDTH_MAX) {
        width = VY_WIDTH_MAX;
    }
    return (double)(((uint32_t)(width + 0x200) * (uint32_t)width) >> 15) / 65536.0;
}

#define PULSE_EDGE_HZ        (16000.0) // notes §11

// notes §12: a period over this many ticks is counted out in steps with the pin set explicitly
#define LONG_PERIOD_TICKS    (0x10000u)
#define FLIP_CHANCE          (0.68)

void vy_dco_set(tVyDco * dco, int32_t pitch, int32_t width, tVyShape shape, double sampleRate) {
    uint32_t period = vy_dco_period_ticks(pitch);
    bool     isLong = period > LONG_PERIOD_TICKS;

    // notes §12: leaving the long-period range can lose one of the pulse's toggles; inside it the pin is re-set
    if (dco->longPeriod && !isLong && dco->anomalies) {
        dco->flipSeed = (dco->flipSeed * 1664525u) + 1013904223u;
        dco->flipped  = ((double)(dco->flipSeed >> 8) / 16777216.0) < FLIP_CHANCE;
    }

    if (isLong || !dco->anomalies) {
        dco->flipped = false;
    }
    dco->longPeriod    = isLong;

    // notes §14: the Voyager's oscillators are VCOs - their rate straight from the pitch, below the DCO's lowest too
    dco->increment     = dco->voyager ? (440.0 * pow(2.0, (((double)(pitch - VY_PITCH_MIDI_ZERO) / VY_PITCH_PER_SEMITONE) - 69.0) / 12.0) / sampleRate)
                                      : ((VY_DCO_CLOCK_HZ / (double)period) / sampleRate);
    dco->pulseFraction = vy_dco_pulse_fraction(width);
    dco->shape         = shape;
    dco->edgeCoef      = 1.0 - exp(-2.0 * M_PI * PULSE_EDGE_HZ / sampleRate);
}

// notes §5
static double poly_blep(double t, double dt) {
    if (t < dt) {
        t /= dt;
        return (t + t) - (t * t) - 1.0;
    }

    if (t > (1.0 - dt)) {
        t = (t - 1.0) / dt;
        return (t * t) + (t + t) + 1.0;
    }
    return 0.0;
}

// A step at position `edge` of a two-cycle period, seen from u (both 0..2): poly_blep's correction, or 0 when far
static double edge_blep(double u, double edge, double dt) {
    double d = u - edge;

    d += (d < 0.0) ? 2.0 : 0.0;

    if (d < dt) {
        return poly_blep(d, dt);
    }
    return (d > (2.0 - dt)) ? poly_blep(d - 1.0, dt) : 0.0;
}

// notes §7: over two cycles - a plain square, then high on [1.5 - w, 1.5) and [1.5 + w, 2)
static double apw(double u, double w, double dt) {
    double out = ((u < 0.5) || ((u >= (1.5 - w)) && (u < 1.5)) || (u >= (1.5 + w))) ? 1.0 : -1.0;

    out -= edge_blep(u, 0.5, dt);           // falls
    out -= edge_blep(u, 1.5, dt);
    out += edge_blep(u, 1.5 - w, dt);       // rises
    out += edge_blep(u, 1.5 + w, dt);
    return out;
}

// notes §9: high for the first half of the cycle (or, at half rate, for the whole first of two cycles)
float vy_dco_gate(const tVyDco * dco, bool halfRate) {
    double t  = dco->held ? 0.999999 : dco->phase;
    double dt = dco->held ? 0.0 : dco->increment;

    if (halfRate) {
        double u = t + ((dco->cycle & 1) ? 1.0 : 0.0);

        return (float)(((u < 1.0) ? 1.0 : -1.0) + edge_blep(u, 0.0, dt) - edge_blep(u, 1.0, dt));
    }
    double h  = t + 0.5;

    h -= (h >= 1.0) ? 1.0 : 0.0;
    return (float)(((t < 0.5) ? 1.0 : -1.0) + poly_blep(t, dt) - poly_blep(h, dt));
}

// notes §6
void vy_dco_restart(tVyDco * dco) {
    dco->phase = 0.0;
    dco->held  = false;
}

// notes §16
void vy_dco_sync(tVyDco * dco, double since) {
    dco->syncNext  = true;
    dco->syncSince = fmin(1.0, fmax(0.0, since));
}

// notes §13, §16
static double voyager_sample(tVyDco * dco, double t, double dt) {
    double tail = dco->syncJust ? dco->syncTail : 0.0;
    double out;

    if (dco->syncNext) {
        out = vy_vco_before_sync(&dco->vco, t, dt, dco->syncSince, &dco->syncTail);
    } else if (dco->syncJust) {
        out = vy_vco_after_sync(&dco->vco, t, dt, dco->syncSince);
    } else {
        out = vy_vco_sample(&dco->vco, t, dt);
    }
    return out + tail;
}

// notes §15
void vy_dco_reset(tVyDco * dco, double phase) {
    dco->phase    = phase + dco->increment;   // a sample on: an edge at `phase` already made, not half made
    dco->phase   -= (dco->phase >= 1.0) ? 1.0 : 0.0;
    dco->cycle    = 0;
    dco->held     = false;
    dco->syncHold = false;
    dco->wrapped  = false;
    dco->syncNext = false;
    dco->syncJust = false;
}

float vy_dco_next(tVyDco * dco) {
    // notes §8: a held slave sits at the end of its cycle - for a pulse, just past its edge
    double t  = dco->held ? ((dco->shape == eVyShapePulse) ? 0.0 : 0.999999) : (dco->phase + dco->readOffset);

    t -= (t >= 1.0) ? 1.0 : 0.0;
    double dt = dco->held ? 0.0 : dco->increment;
    double out;

    switch (dco->voyager ? eVyShapeCount : dco->shape) {
        case eVyShapeCount:
            out = voyager_sample(dco, t, dt);
            break;

        case eVyShapeSaw:
            out = ((2.0 * t) - 1.0) - poly_blep(t, dt);
            break;

        case eVyShapeTriangle:
            out = (t < 0.5) ? ((4.0 * t) - 1.0) : (3.0 - (4.0 * t));
            break;

        case eVyShapeApw:
            out = -apw(t + ((dco->cycle & 1) ? 1.0 : 0.0), dco->pulseFraction, dt);   // notes §7: the other way up, as the pulse
            break;

        case eVyShapePulse:
        default:
        {
            double width = dco->pulseFraction;
            double rise  = 1.0 - width;
            double fall  = t - rise;

            if (fall < 0.0) {
                fall += 1.0;
            }
            out  = (t >= rise) ? 1.0 : -1.0;
            out += poly_blep(fall, dt) - poly_blep(t, dt);
            out  = -out;                      // notes §6: high for the width's fraction once the mix has inverted it
            out  = dco->flipped ? -out : out; // notes §12: complemented
            break;
        }
    }

    if (!dco->voyager && ((dco->shape == eVyShapePulse) || (dco->shape == eVyShapeApw))) {
        dco->edgeState += dco->edgeCoef * (out - dco->edgeState);   // notes §11
        out             = dco->edgeState;
    }
    dco->phase   += dt;
    dco->wrapped  = false;

    if (dco->phase >= 1.0) {
        if (dco->syncHold) {
            dco->held  = true;
            dco->phase = 0.999999;
        } else {
            dco->phase  -= 1.0;
            dco->wrapped = true;
        }
        dco->cycle++;
    }
    dco->syncJust = dco->syncNext;

    if (dco->syncNext) {
        dco->phase    = dco->syncSince * dt;
        dco->syncNext = false;
    }
    dco->lastOut  = out;  // a modulation source (vyPlugin notes §79)
    return (float)out;
}
