/*
 * Z1Alike - the filter: Cutoff, Resonance and modulation into the shared filter.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/z1Filter.md - "// notes §k" refers there.

#include "../../Shared/pzParts.h"
#include "z1Filter.h"

#define RESONANCES    (11)

// notes §12: at Resonance 0, 10 .. 90, 99: how far it lifts the cutoff, what goes in, and the damping left
typedef struct {
    double scale;         // of the cutoff
    double least, most;   // where modulation stops it; a least of 0 closes the filter
    double floor;         // notes §14: or a floor it bends onto
    double lift[RESONANCES], gain[RESONANCES], damping[RESONANCES];
} tResonanceLaw;

static const tResonanceLaw kFilterLaw = {
    1.893,   0.0, 0.2767,   0.0,
    {1.000,1.110,  1.224, 1.337, 1.447, 1.544,  1.637,  1.709,  1.762,  1.794,   1.804},
    {1.0,    1.0,    1.0,   1.0,   1.0,   1.0,    1.0,    1.0,  0.851,  0.339,  0.0631},
    {0.631,0.510,  0.402, 0.307, 0.224, 0.158, 0.0979, 0.0541, 0.0232, 0.0052, 0.00052}
};
static const tResonanceLaw kNoiseLaw  = {
    1.0, 0.000427, 0.2136,   0.0,
    {1.00,   1.25,   1.50,  1.75,  1.98,  2.20,   2.32,   2.38,   2.41,   2.425,  2.436},
    {0.906, 0.906,  0.906, 0.906, 0.906, 0.906,  0.828,  0.719,  0.531,   0.281, 0.0587},
    {0.470, 0.360,  0.258, 0.172, 0.102, 0.040, 0.0195, 0.0078, 0.0029, 0.00098, 0.0004}
};
static const tResonanceLaw kBandLaw   = {
    2.4155,   0.0, 0.2767, 0.00244,
    {1.0,     1.0,    1.0,     1.0,   1.0,    1.0,    1.0,    1.0,    1.0,     1.0,     1.0},
    {0.963, 0.846,  0.710,   0.559, 0.439,  0.349,  0.257,  0.198,  0.145,   0.108,   0.078},
    {0.572, 0.411,  0.296,   0.177, 0.106, 0.0629, 0.0318, 0.0120, 0.0048, 0.00134, 0.00024}
};

static double at_resonance(const double * points, double resonance, bool byRatio) {
    int    i    = (int)fmin(RESONANCES - 2, floor(resonance / 10.0));
    double part = (resonance - (10.0 * i)) / ((i == RESONANCES - 2) ? 9.0 : 10.0);

    return byRatio ? (points[i] * pow(points[i + 1] / points[i], part)) : (points[i] + (part * (points[i + 1] - points[i])));
}

static void set_by(const tResonanceLaw * law, tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim) {
    double r    = pz_limit(resonance, 0.0, 99.0);
    double base = pz_filter_stepped(fmin(law->most, pz_filter_dial(cutoff + steps)) * exp2(keys / 12.0));   // notes §11

    if (law->floor > 0.0) {
        base = pow(pow(base, 4.0) + pow(law->floor, 4.0), 0.25);
    }
    s->type    = (type < Z1_FILTER_TYPES) ? (tPzFilterType)type : ePzFilterLow;
    s->cutoff  = fmin(1.0, pz_limit(base, law->least, law->most) * law->scale * at_resonance(law->lift, r, false));
    s->gain    = at_resonance(law->gain, r, false) * pz_share_up(trim);
    s->damping = at_resonance(law->damping, r, true);
    pz_filter_aim(f, s);
}

void z1_filter_set(tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim) {
    set_by(&kFilterLaw, f, s, type, cutoff, steps, keys, resonance, trim);
}

void z1_filter_set_band(tPzFilter * f, tPzFilterSet * s, double cutoff, double steps, double keys, double resonance, double trim) {
    set_by(&kBandLaw, f, s, Z1_FILTER_BPF, cutoff, steps, keys, resonance, trim);
}

void z1_filter_set_noise(tPzFilter * f, tPzFilterSet * s, uint32_t type, double cutoff, double steps, double resonance, double trim) {
    set_by(&kNoiseLaw, f, s, type, cutoff, steps, 0.0, resonance, trim);
}
