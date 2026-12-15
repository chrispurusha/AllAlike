/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osCircuit.md - "// notes §k" refers there.

// Notes: Docs/code-notes/osCircuit.md - "// notes §k" refers there.

#include "osCircuit.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PARTS         (64)
#define THERMAL           (0.025852) // kT/q at 27 C
#define SAT_CURRENT       (1e-14)    // notes §2: small-signal silicon
#define BETA_FORWARD      (200.0)
#define BETA_REVERSE      (2.0)
#define GMIN              (1e-12)  // across every junction, so a node held only by one cannot float
#define MAX_ITERATIONS    (60)
#define TOLERANCE         (1e-7)
#define OPAMP_SWING       (13.5)   // and how far either way of ground its output can go, from 15 V rails

typedef enum {
    eResistor,
    eCapacitor,
    eSource,
    eDiode,
    eBjt,
    eOpamp,
    eKnee
} tKind;

typedef struct {
    tKind  kind;
    int    a, b, c;        // nodes: a-b two-terminal; bjt collector, base, emitter; opamp plus, minus, out
    double value;          // ohms, farads, volts; bjt polarity +1 npn, -1 pnp
    int    row;            // source or opamp: its current's row
    double v1, v2;         // junction voltages last tried (pn limiting)
    double is, bf, br;     // bjt: saturation current, forward and reverse beta
    double gc, ic;         // capacitor: companion conductance and the current it carried last step
    double vlast;
} tPart;

struct tOsCircuit {
    int      nodes, size;
    int      count;
    tPart    part[MAX_PARTS];
    double   step;
    int      unsettled; // steps whose Newton did not settle
    double * m, * rhs, * x, * xPrev;
};

tOsCircuit * os_circuit_new(int nodes) {
    tOsCircuit * c = (tOsCircuit *)calloc(1, sizeof(tOsCircuit));

    if (c != NULL) {
        c->nodes = nodes;
    }
    return c;
}

void os_circuit_free(tOsCircuit * c) {
    if (c != NULL) {
        free(c->m);
        free(c->rhs);
        free(c->x);
        free(c->xPrev);
        free(c);
    }
}

static tPart * add(tOsCircuit * c, tKind kind, int a, int b, int d, double value) {
    if (c->count >= MAX_PARTS) {
        return NULL;
    }
    tPart * p = &c->part[c->count++];

    *p = (tPart){
        .kind = kind, .a = a, .b = b, .c = d, .value = value, .row = -1
    };
    return p;
}

void os_circuit_knee(tOsCircuit * c, int from, int to, int control, double slope, double width, double knee, double sign) {
    tPart * p = add(c, eKnee, from, to, control, slope);

    if (p != NULL) {
        p->is = width;
        p->bf = knee;
        p->br = sign;
    }
}

void os_circuit_resistor(tOsCircuit * c, int a, int b, double ohms) {
    (void)add(c, eResistor, a, b, 0, ohms);
}

int os_circuit_variable_resistor(tOsCircuit * c, int a, int b, double ohms) {
    tPart * p = add(c, eResistor, a, b, 0, ohms);

    return (p != NULL) ? (int)(p - c->part) : -1;
}

void os_circuit_set_resistance(tOsCircuit * c, int resistor, double ohms) {
    if ((resistor >= 0) && (resistor < c->count) && (c->part[resistor].kind == eResistor)) {
        c->part[resistor].value = ohms;
    }
}

void os_circuit_capacitor(tOsCircuit * c, int a, int b, double farads) {
    (void)add(c, eCapacitor, a, b, 0, farads);
}

int os_circuit_source(tOsCircuit * c, int plus, int minus, double volts) {
    (void)add(c, eSource, plus, minus, 0, volts);
    return c->count - 1;
}

void os_circuit_set_source(tOsCircuit * c, int source, double volts) {
    c->part[source].value = volts;
}

void os_circuit_diode(tOsCircuit * c, int anode, int cathode) {
    (void)add(c, eDiode, anode, cathode, 0, 1.0);
}

void os_circuit_transistor(tOsCircuit * c, int collector, int base, int emitter, bool pnp, double is, double bf, double br) {
    tPart * p = add(c, eBjt, collector, base, emitter, pnp ? -1.0 : 1.0);

    if (p != NULL) {
        p->is = is;
        p->bf = bf;
        p->br = br;
    }
}

void os_circuit_npn(tOsCircuit * c, int collector, int base, int emitter) {
    os_circuit_transistor(c, collector, base, emitter, false, SAT_CURRENT, BETA_FORWARD, BETA_REVERSE);
}

void os_circuit_pnp(tOsCircuit * c, int collector, int base, int emitter) {
    os_circuit_transistor(c, collector, base, emitter, true, SAT_CURRENT, BETA_FORWARD, BETA_REVERSE);
}

void os_circuit_opamp(tOsCircuit * c, int plus, int minus, int out) {
    (void)add(c, eOpamp, plus, minus, out, 0.0);
}

int os_circuit_unsettled(const tOsCircuit * c) {
    return c->unsettled;
}

double os_circuit_voltage(const tOsCircuit * c, int node) {
    return (node > 0) ? c->x[node - 1] : 0.0;
}

// --- stamping: row/column n-1 for node n; ground drops out

#define M(r, k)    c->m[((r) * c->size) + (k)]

static void conduct(tOsCircuit * c, int a, int b, double g) {
    if (a > 0) {
        M(a - 1, a - 1) += g;
    }

    if (b > 0) {
        M(b - 1, b - 1) += g;
    }

    if ((a > 0) && (b > 0)) {
        M(a - 1, b - 1) -= g;
        M(b - 1, a - 1) -= g;
    }
}

static void inject(tOsCircuit * c, int a, int b, double i) {   // i flows from a, through the part, into b
    if (a > 0) {
        c->rhs[a - 1] -= i;
    }

    if (b > 0) {
        c->rhs[b - 1] += i;
    }
}

// a current into node `at` that depends on voltage of node `on`: dI/dV = g
static void transconduct(tOsCircuit * c, int at, int on, double g) {
    if ((at > 0) && (on > 0)) {
        M(at - 1, on - 1) += g;
    }
}

// notes §2: a junction's exponential, its step limited as SPICE does so Newton cannot leap off it
static double limit(double v, double old, double is) {
    double critical = THERMAL * log(THERMAL / (M_SQRT2 * is));

    if ((v > critical) && (fabs(v - old) > (2.0 * THERMAL))) {
        if (old > 0.0) {
            double arg = 1.0 + ((v - old) / THERMAL);

            v = (arg > 0.0) ? old + (THERMAL * log(arg)) : critical;
        } else {
            v = THERMAL * log(v / THERMAL);
        }
    }
    return v;
}

static double junction(double v, double is, double * g) {
    double e = exp(fmin(v / THERMAL, 80.0));

    *g = (is * e / THERMAL) + GMIN;
    return (is * (e - 1.0)) + (GMIN * v);
}

static double node(const double * x, int n) {
    return (n > 0) ? x[n - 1] : 0.0;
}

static void stamp(tOsCircuit * c, const double * x, bool resting) {
    memset(c->m, 0, sizeof(double) * c->size * c->size);
    memset(c->rhs, 0, sizeof(double) * c->size);

    for (int i = 0; i < c->count; i++) {
        tPart * p = &c->part[i];

        switch (p->kind) {
            case eResistor:
                conduct(c, p->a, p->b, 1.0 / p->value);
                break;

            case eCapacitor:   // notes §4: open at rest, then trapezoidal: i = gc v - (gc vlast + ilast)

                if (!resting) {
                    conduct(c, p->a, p->b, p->gc);
                    inject(c, p->a, p->b, -((p->gc * p->vlast) + p->ic));
                }
                break;

            case eSource:

                if (p->a > 0) {
                    M(p->a - 1, p->row) += 1.0;
                    M(p->row, p->a - 1) += 1.0;
                }

                if (p->b > 0) {
                    M(p->b - 1, p->row) -= 1.0;
                    M(p->row, p->b - 1) -= 1.0;
                }
                c->rhs[p->row] = p->value;
                break;

            case eOpamp:   // notes §3: ideal - plus and minus held equal - or, while saturated, its output held at the rail

                if (p->c > 0) {
                    M(p->c - 1, p->row) += 1.0;
                }

                if (p->v1 != 0.0) {
                    if (p->c > 0) {
                        M(p->row, p->c - 1) += 1.0;
                    }
                    c->rhs[p->row] = p->v1 * OPAMP_SWING;
                } else {
                    if (p->a > 0) {
                        M(p->row, p->a - 1) += 1.0;
                    }

                    if (p->b > 0) {
                        M(p->row, p->b - 1) -= 1.0;
                    }
                }
                break;

            case eDiode:
            {
                double v = limit(node(x, p->a) - node(x, p->b), p->v1, SAT_CURRENT), g;
                double i0 = junction(v, SAT_CURRENT, &g);

                p->v1 = v;
                conduct(c, p->a, p->b, g);
                inject(c, p->a, p->b, i0 - (g * v));
                break;
            }

            case eKnee:    // notes §5: slope/width ln(1 + e^(width (sign v - knee))), from a to b, v the control node's
            {
                double v  = node(x, p->c);
                double u  = p->is * ((p->br * v) - p->bf);
                double i0 = (u > 30.0) ? (p->value * u / p->is) : (p->value * log1p(exp(u)) / p->is);
                double g  = p->value * p->br / (1.0 + exp(-fmax(-60.0, fmin(60.0, u))));

                transconduct(c, p->a, p->c, g);
                transconduct(c, p->b, p->c, -g);
                inject(c, p->a, p->b, i0 - (g * v));
                break;
            }

            case eBjt:     // notes §2: Ebers-Moll, transport form
            {
                double pol     = p->value;
                int    col = p->a, base = p->b, emit = p->c;
                double vbe     = limit(pol * (node(x, base) - node(x, emit)), p->v1, p->is);
                double vbc     = limit(pol * (node(x, base) - node(x, col)), p->v2, p->is);
                double gf, gr;
                double fwd = junction(vbe, p->is, &gf), rev = junction(vbc, p->is, &gr);

                p->v1 = vbe;
                p->v2 = vbc;
                // currents into the device at each terminal, in npn sense
                double ic      = (fwd - rev) - (rev / p->br);
                double ib      = (fwd / p->bf) + (rev / p->br);
                // their derivatives by vbe and vbc
                double cBe = gf, cBc = -gr * (1.0 + (1.0 / p->br));
                double bBe = gf / p->bf, bBc = gr / p->br;
                double eBe = -(cBe + bBe), eBc = -(cBc + bBc);
                int    term[3] = {col, base, emit};
                double cur[3]  = {ic, ib, -(ic + ib)};
                double dBe[3] = {cBe, bBe, eBe}, dBc[3] = {cBc, bBc, eBc};

                for (int k = 0; k < 3; k++) {
                    int    at     = term[k];

                    if (at <= 0) {
                        continue;
                    }
                    // current leaving the node into the device: pol * (cur + dBe dvbe + dBc dvbc)
                    double linear = cur[k] - (dBe[k] * vbe) - (dBc[k] * vbc);

                    transconduct(c, at, base, (dBe[k] + dBc[k]));
                    transconduct(c, at, emit, -dBe[k]);
                    transconduct(c, at, col, -dBc[k]);
                    c->rhs[at - 1] -= pol * linear;
                }

                break;
            }
        }
    }
}

// Gaussian elimination with partial pivoting; false if singular
static bool solve(tOsCircuit * c, double * out) {
    int      n = c->size;
    double * m = c->m, * r = c->rhs;

    for (int k = 0; k < n; k++) {
        int    pivot = k;
        double best  = fabs(m[(k * n) + k]);

        for (int i = k + 1; i < n; i++) {
            if (fabs(m[(i * n) + k]) > best) {
                best  = fabs(m[(i * n) + k]);
                pivot = i;
            }
        }

        if (best < 1e-300) {
            return false;
        }

        if (pivot != k) {
            for (int j = 0; j < n; j++) {
                double t = m[(k * n) + j];

                m[(k * n) + j]     = m[(pivot * n) + j];
                m[(pivot * n) + j] = t;
            }

            double t = r[k];

            r[k]     = r[pivot];
            r[pivot] = t;
        }

        for (int i = k + 1; i < n; i++) {
            double f = m[(i * n) + k] / m[(k * n) + k];

            if (f != 0.0) {
                for (int j = k; j < n; j++) {
                    m[(i * n) + j] -= f * m[(k * n) + j];
                }

                r[i] -= f * r[k];
            }
        }
    }

    for (int k = n - 1; k >= 0; k--) {
        double s = r[k];

        for (int j = k + 1; j < n; j++) {
            s -= m[(k * n) + j] * out[j];
        }

        out[k] = s / m[(k * n) + k];
    }

    return true;
}

static bool newton(tOsCircuit * c, bool resting) {
    double * next = c->xPrev;

    for (int it = 0; it < MAX_ITERATIONS; it++) {
        stamp(c, c->x, resting);

        if (!solve(c, next)) {
            return false;
        }
        double change = 0.0;

        for (int i = 0; i < c->size; i++) {
            change  = fmax(change, fabs(next[i] - c->x[i]));
            c->x[i] = next[i];
        }

        if (change < TOLERANCE) {
            return true;
        }
    }

    c->unsettled++;
    return true;   // the last iterate: a step that did not settle is kept rather than lost
}

static void capacitors_settle(tOsCircuit * c, bool first) {
    for (int i = 0; i < c->count; i++) {
        tPart * p = &c->part[i];

        if (p->kind == eCapacitor) {
            double v = node(c->x, p->a) - node(c->x, p->b);

            p->ic    = first ? 0.0 : (p->gc * (v - p->vlast)) - p->ic;
            p->vlast = v;
        }
    }
}

bool os_circuit_start(tOsCircuit * c, double step) {
    int rows = c->nodes - 1;

    for (int i = 0; i < c->count; i++) {
        if ((c->part[i].kind == eSource) || (c->part[i].kind == eOpamp)) {
            c->part[i].row = rows++;
        }

        if (c->part[i].kind == eCapacitor) {
            c->part[i].gc = 2.0 * c->part[i].value / step;
        }
    }

    c->size  = rows;
    c->step  = step;
    c->m     = (double *)calloc((size_t)rows * rows, sizeof(double));
    c->rhs   = (double *)calloc(rows, sizeof(double));
    c->x     = (double *)calloc(rows, sizeof(double));
    c->xPrev = (double *)calloc(rows, sizeof(double));

    if ((c->m == NULL) || (c->rhs == NULL) || (c->x == NULL) || (c->xPrev == NULL)) {
        return false;
    }
    bool ok = newton(c, true);   // notes §4: the operating point, capacitors open

    capacitors_settle(c, true);
    return ok;
}

// notes §3: an op-amp past its swing saturates; one saturated lets go once its inputs pull it back
static bool saturation_settled(tOsCircuit * c) {
    bool settled = true;

    for (int i = 0; i < c->count; i++) {
        tPart * p = &c->part[i];

        if (p->kind != eOpamp) {
            continue;
        }
        double  out = node(c->x, p->c), vd = node(c->x, p->a) - node(c->x, p->b);

        if ((p->v1 == 0.0) && (fabs(out) > OPAMP_SWING)) {
            p->v1   = (out > 0.0) ? 1.0 : -1.0;
            settled = false;
        } else if ((p->v1 != 0.0) && ((vd * p->v1) < 0.0)) {
            p->v1   = 0.0;
            settled = false;
        }
    }

    return settled;
}

bool os_circuit_step(tOsCircuit * c) {
    bool ok = newton(c, false);

    for (int tries = 0; (tries < 4) && ok && !saturation_settled(c); tries++) {
        ok = newton(c, false);
    }

    capacitors_settle(c, false);
    return ok;
}
