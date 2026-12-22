/*
 * Pulse2Alike.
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

// The drive after a change of curve must sound as one started on that curve: p2Drive notes §16.

#include <math.h>
#include <stdio.h>

#include "p2Drive.h"

#define RATE            (96000.0)
#define MOMENTS         (400)
#define MAX_ERROR_DB    (0.2)

static double gPhase = 0.0;

// a falling saw through the drive; the level of the second half, without its mean
static double run(tP2Drive * d, tP2DriveCurve curve, double drive, double level, double hz, double seconds) {
    int    count = (int)(RATE * seconds), used = 0;
    double power = 0.0, mean = 0.0;

    for (int i = 0; i < count; i++) {
        gPhase += hz / RATE;
        gPhase -= floor(gPhase);
        double y = p2_drive_process(d, curve, drive, level * (1.0 - (2.0 * gPhase)));

        if (i > (count / 2)) {
            power += y * y;
            mean  += y;
            used++;
        }
    }

    mean /= used;
    return 10.0 * log10((power / used) - (mean * mean) + 1e-20);
}

int main(void) {
    static const double kDrive[] = {0.0, 17.0, 64.0, 127.0};
    tP2Drive            d;
    double              worst    = 0.0;

    for (int m = 0; m < MOMENTS; m++) {
        tP2DriveCurve curve = (m & 1) ? eP2DriveTube : eP2DriveFuzz;
        tP2DriveCurve other = (m & 1) ? eP2DriveFuzz : eP2DriveTube;
        double        drive = kDrive[(m / 2) % 4];
        double        level = ((m / 8) % 2) ? 0.3 : 0.03;

        gPhase = 0.0;
        p2_drive_init(&d, RATE);
        double        fresh = run(&d, curve, drive, level, 130.8, 0.5);

        gPhase = 0.0;
        p2_drive_init(&d, RATE);
        (void)run(&d, other, 64.0, 1.0, 33.0, 0.1 + (0.00037 * m));   // left at a different moment of its cycle each time
        double        after = run(&d, curve, drive, level, 130.8, 0.5);

        worst  = fmax(worst, fabs(after - fresh));
    }

    printf("%s: %d changes of curve, worst %.2f dB from a fresh drive\n", (worst <= MAX_ERROR_DB) ? "ok" : "FAILED", MOMENTS, worst);
    return (worst <= MAX_ERROR_DB) ? 0 : 1;
}
