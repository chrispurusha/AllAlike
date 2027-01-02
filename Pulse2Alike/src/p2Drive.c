/*
 * Pulse2Alike - the drive: VCA saturation, after the filter.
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
// Notes: Docs/code-notes/p2Drive.md - "// notes §k" refers there.

#include <math.h>

#include "p2Drive.h"

// notes §2: the engine's level before the VCA, in the units the curves were measured in (the instrument's output
// at Volume 40, in full scale)
#define HARDWARE_UNITS_PER_ENGINE    (0.888)
#define DRIVE_POINTS                 (6)

typedef struct {
    double positive, negative;         // the clipper's ceilings
    double bias;                       // notes §10: a fixed offset ahead of the clipper
    double deadZone;                   // notes §11: a dead zone ahead of the positive side this wide, 0 for none
    double hardPos, hardNeg;           // notes §6: each side's knee, round (1) to square (large)
    double couplingHz;                 // the coupling ahead of the clipper, charged by its output
    double followPos, followNeg;       // notes §15: how much of each side's output the ceilings move with
    double riseHz, fallHz;             //   and how fast they move, up and down
    double shelfDirect, shelfHz;       // how much passes straight, and the low-pass the rest goes through
    double outHz;                      // the coupling after it all
    double gainDb[DRIVE_POINTS];       // at kDriveAt
    double trimDb[DRIVE_POINTS];       // both ceilings
    double topDb[DRIVE_POINTS];        // notes §13: the positive ceiling against the negative
} tCurveShape;

static const double      kDriveAt[DRIVE_POINTS] = {0.0, 16.0, 32.0, 64.0, 96.0, 127.0};

// notes §15: fitted 2026-12-22 at three pitches and four sines; 96 is halfway between
static const tCurveShape kTube                  = {
    0.01542, 0.08931, -0.00877,   0.0, 0.8560, 8.9913, 9.21, 0.8687, 0.8788, 2451.4, 22.5, 1.0, 100.0, 30.70,
    {-7.79,     0.25,     3.31,  7.33,   9.73, 12.13},
    {0.09,      0.18,     0.20, -0.11,  -0.24, -0.37},
    {-2.93,    -0.25,     1.46,  1.52,   1.17, 0.82}
};
// notes §11, fitted 2026-11-06; its ceilings stand still, notes §15
static const tCurveShape kFuzz                  = {
    0.05421, 0.07687, -0.02002, 0.06256, 0.5656, 0.7650, 894.9, 0.0, 0.0, 0.0, 0.0, 0.7199, 178.2, 5.0,
    {18.59,    30.08,    30.69,   32.98,  37.74, 42.35},
    {0.58,     -0.31,     0.22,    0.55,   0.36,  0.18},
    {0.0,        0.0,      0.0,     0.0,    0.0, 0.0}
};

void p2_drive_init(tP2Drive * d, double rate) {
    *d          = (tP2Drive){
        0
    };
    d->rate     = rate;
    d->setDrive = -1.0;
    d->setCurve = -1;
}

// a per-Drive value, between the measured settings
static double at_drive(const double v[DRIVE_POINTS], double drive) {
    double d = fmin(127.0, fmax(0.0, drive));
    int    i = 0;

    while ((i < (DRIVE_POINTS - 2)) && (d > kDriveAt[i + 1])) {
        i++;
    }
    return v[i] + (((d - kDriveAt[i]) / (kDriveAt[i + 1] - kDriveAt[i])) * (v[i + 1] - v[i]));
}

// notes §6: a knee from round (hardness 1) to square (large)
static double clip(double x, double ceiling, double hardness) {
    return x / pow(1.0 + pow(fabs(x) / ceiling, hardness), 1.0 / hardness);
}

static double one_pole(double hz, double rate) {
    return 1.0 - exp(-2.0 * M_PI * hz / rate);
}

static double from_db(double db) {
    return pow(10.0, db / 20.0);
}

static double clipped(const tP2Drive * d, const tCurveShape * c, double u) {
    if ((d->deadZone > 0.0) && (u > 0.0)) {
        u *= 1.0 - exp(-u / d->deadZone);
    }
    return (u >= 0.0) ? clip(u, d->positive, c->hardPos) : clip(u, d->negative, c->hardNeg);
}

// what only Drive and the curve decide
static void set_drive(tP2Drive * d, const tCurveShape * c, int curve, double drive) {
    double trim = from_db(at_drive(c->trimDb, drive));

    d->gain     = from_db(at_drive(c->gainDb, drive)) * HARDWARE_UNITS_PER_ENGINE;
    d->negative = c->negative * trim;
    d->positive = c->positive * trim * from_db(at_drive(c->topDb, drive));
    d->bias     = c->bias * trim;
    d->deadZone = c->deadZone * trim;
    d->rest     = clipped(d, c, d->bias);   // notes §10
    d->setDrive = drive;

    if (curve != d->setCurve) {
        d->coupled  = d->ceiling = d->lowPass = d->dcBlock = 0.0;   // notes §16: nothing of the other curve's stays
        d->coupling = one_pole(c->couplingHz, d->rate);
        d->rise     = one_pole(c->riseHz, d->rate);
        d->fall     = one_pole(c->fallHz, d->rate);
        d->shelf    = one_pole(c->shelfHz, d->rate);
        d->block    = one_pole(c->outHz, d->rate);
        d->setCurve = curve;
    }
}

double p2_drive_process(tP2Drive * d, tP2DriveCurve curve, double drive, double x) {
    if (curve == eP2DriveNone) {
        d->setCurve = -1;   // the next curve starts from nothing
        return x;
    }

    if (curve == eP2DriveFx) {
        return 0.0;
    }
    const tCurveShape * c      = (curve == eP2DriveTube) ? &kTube : &kFuzz;

    if ((drive != d->setDrive) || ((int)curve != d->setCurve)) {
        set_drive(d, c, (int)curve, drive);
    }
    double              y      = d->ceiling + clipped(d, c, (x * d->gain) + d->bias - d->coupled - d->ceiling);
    double              target = y * ((y >= 0.0) ? c->followPos : c->followNeg);   // notes §15

    d->coupled += d->coupling * (y - d->rest);
    d->ceiling += ((target > d->ceiling) ? d->rise : d->fall) * (target - d->ceiling);
    d->lowPass += d->shelf * (y - d->lowPass);
    y           = (c->shelfDirect * y) + ((1.0 - c->shelfDirect) * d->lowPass);
    y          -= d->dcBlock;
    d->dcBlock += d->block * y;
    return y / HARDWARE_UNITS_PER_ENGINE;
}
