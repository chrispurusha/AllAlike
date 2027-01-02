/*
 * Restrike - the plug-in's parameters: a pad's, eight times over, and the whole's.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/rsParams.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "rsParams.h"

#define OFF_DB    (-40.0)      // a level's bottom: nothing at all

typedef enum {
    eLine = 0,
    eLog,
    eLevel,
    eList
} tLaw;

typedef struct {
    const char *       title;
    const char *       label;
    tSynthLibParamUnit unit;
    tLaw               law;
    double             min, max, standard;  // plain
    int                steps;               // of the dial, or a list's entries less one
    const char *       format;
} tRow;

static const tRow kPad[kRsPadCount]       = {
    [kRsMorph]      = {"Morph",       "Morph",       eSynthLibUnitPercent,      eLine,     0.0,  100.0,   0.0, 200, "%.0f %%"     },
    [kRsTune]       = {"Tune",        "Tune",        eSynthLibUnitSemitones,    eLine,   -24.0,   24.0,   0.0, 480, "%+.1f st"    },
    [kRsBend]       = {"Bend",        "Bend",        eSynthLibUnitSemitones,    eLine,   -24.0,   24.0,   0.0, 480, "%+.1f st"    },
    [kRsBendTime]   = {"Bend Time",   "Time",        eSynthLibUnitMilliseconds, eLog,      2.0,  500.0,  40.0, 200, "%.0f ms"     },
    [kRsSpread]     = {"Spread",      "Spread",      eSynthLibUnitPercent,      eLog,     50.0,  200.0, 100.0, 200, "%.0f %%"     },
    [kRsDecay]      = {"Decay",       "Decay",       eSynthLibUnitPercent,      eLog,     10.0, 1000.0, 100.0, 200, "%.0f %%"     },
    [kRsNoiseDecay] = {"Noise Decay", "Noise Decay", eSynthLibUnitPercent,      eLog,     10.0, 1000.0, 100.0, 200, "%.0f %%"     },
    [kRsBody]       = {"Body",        "Body",        eSynthLibUnitDecibels,     eLevel, OFF_DB,   12.0,   0.0, 104, "%+.1f dB"    },
    [kRsNoise]      = {"Noise",       "Noise",       eSynthLibUnitDecibels,     eLevel, OFF_DB,   12.0,   0.0, 104, "%+.1f dB"    },
    [kRsSnap]       = {"Snap",        "Snap",        eSynthLibUnitDecibels,     eLine,   -18.0,   18.0,   0.0,  72, "%+.1f dB"    },
    [kRsTone]       = {"Tone",        "Tone",        eSynthLibUnitDecibels,     eLine,    -6.0,    6.0,   0.0, 120, "%+.1f dB/oct"},
    [kRsVelocity]   = {"Velocity",    "Velocity",    eSynthLibUnitPercent,      eLine,     0.0,  100.0,  70.0, 100, "%.0f %%"     },
    [kRsHuman]      = {"Human",       "Human",       eSynthLibUnitPercent,      eLine,     0.0,  200.0, 100.0, 200, "%.0f %%"     },
    [kRsPan]        = {"Pan",         "Pan",         eSynthLibUnitGeneric,      eLine,  -100.0,  100.0,   0.0, 200, NULL          },
    [kRsLevel]      = {"Level",       "Level",       eSynthLibUnitDecibels,     eLevel, OFF_DB,   12.0,   0.0, 104, "%+.1f dB"    },
    [kRsChoke]      = {"Choke",       "Choke",       eSynthLibUnitIndexed,      eList,     0.0,    4.0,   0.0,   4, NULL          },
};
static const tRow kGlobal[kRsGlobalCount] = {
    [kRsVolume]  = {"Volume",   "Volume", eSynthLibUnitDecibels, eLevel, OFF_DB, 12.0, -6.0, 104, "%+.1f dB"},
    [kRsKeysPad] = {"Keys Pad", "Keys",   eSynthLibUnitIndexed,  eList,     0.0,  8.0,  0.0,   8, NULL      },
};

static const tRow * row(uint32_t id) {
    return (id >= RS_GLOBAL_BASE) ? &kGlobal[id - RS_GLOBAL_BASE] : &kPad[id % RS_STRIDE];
}

bool rs_param_known(uint32_t id) {
    return (id >= RS_GLOBAL_BASE) ? (id < (RS_GLOBAL_BASE + kRsGlobalCount)) : ((id % RS_STRIDE) < kRsPadCount);
}

double rs_param_plain(uint32_t id, double normalized) {
    const tRow * r = row(id);
    double       n = fmin(fmax(normalized, 0.0), 1.0);

    if (r->law == eLog) {
        return r->min * pow(r->max / r->min, n);
    }
    double       v = r->min + (n * (r->max - r->min));

    return (r->law == eList) ? round(v) : v;
}

double rs_param_normal(uint32_t id, double plain) {
    const tRow * r = row(id);
    double       v = fmin(fmax(plain, r->min), r->max);

    return (r->law == eLog) ? (log(v / r->min) / log(r->max / r->min)) : ((v - r->min) / (r->max - r->min));
}

// notes §1: the first kit's places and chokes are the defaults, so that a new instance is that kit
double rs_param_default(uint32_t id) {
    double plain = row(id)->standard;

    if (id < RS_GLOBAL_BASE) {
        const tRsPadSetup * p = &rs_kit(0)->pad[id / RS_STRIDE];

        plain = ((id % RS_STRIDE) == kRsPan) ? (100.0 * p->pan) : (((id % RS_STRIDE) == kRsChoke) ? p->choke : (((id % RS_STRIDE) == kRsTune) ? p->tune : plain));
    }
    return rs_param_normal(id, plain);
}

int rs_param_steps(uint32_t id) {
    return row(id)->steps;
}

void rs_param_text(uint32_t id, double normalized, char * out, size_t len) {
    const tRow * r = row(id);
    double       v = rs_param_plain(id, normalized);

    if (r->law == eList) {
        if (v < 0.5) {
            snprintf(out, len, "Off");
        } else {
            snprintf(out, len, (id >= RS_GLOBAL_BASE) ? "Pad %.0f" : "%.0f", v);
        }
    } else if (r->format == NULL) {
        if (fabs(v) < 0.5) {
            snprintf(out, len, "Centre");
        } else {
            snprintf(out, len, "%.0f %c", fabs(v), (v < 0.0) ? 'L' : 'R');
        }
    } else if ((r->law == eLevel) && (v <= (r->min + 0.01))) {
        snprintf(out, len, "Off");
    } else {
        snprintf(out, len, r->format, (fabs(v) < 0.005) ? 0.0 : v);
    }
}

static tSynthLibParam gParams[RS_PARAMS];
static char           gTitles[RS_PARAMS][2][32];
static pthread_once_t gOnce = PTHREAD_ONCE_INIT;

static void build(void) {
    for (uint32_t i = 0; i < RS_PARAMS; i++) {
        uint32_t     pad = i / kRsPadCount, id = (pad < RS_PADS) ? ((pad * RS_STRIDE) + (i % kRsPadCount)) : (RS_GLOBAL_BASE + i - (RS_PADS * kRsPadCount));
        const tRow * r = row(id);

        if (id < RS_GLOBAL_BASE) {
            snprintf(gTitles[i][0], sizeof(gTitles[i][0]), "Pad %u %s", pad + 1, r->title);
            snprintf(gTitles[i][1], sizeof(gTitles[i][1]), "P%u %s", pad + 1, r->label);
        } else {
            snprintf(gTitles[i][0], sizeof(gTitles[i][0]), "%s", r->title);
            snprintf(gTitles[i][1], sizeof(gTitles[i][1]), "%s", r->label);
        }
        gParams[i] = (tSynthLibParam){
            .id                = id, .title = gTitles[i][0], .shortTitle = gTitles[i][1], .unit = r->unit, .plainMin = r->min, .plainMax = r->max,
            .defaultNormalized = rs_param_default(id), .stepCount = (r->law == eList) ? r->steps : 0, .midiControl = SYNTHLIB_MIDI_NONE,
            .flags             = (r->law == eList) ? SYNTHLIB_PARAM_LIST : 0
        };
    }
}

const tSynthLibParam * rs_params(void) {
    (void)pthread_once(&gOnce, build);
    return gParams;
}

static float gain(double db) {
    return (db <= (OFF_DB + 0.01)) ? 0.0f : (float)pow(10.0, 0.05 * db);
}

void rs_param_hit(const double values[kRsPadCount], tRsHit * h) {
    double v[kRsPadCount];

    for (uint32_t id = 0; id < kRsPadCount; id++) {
        v[id] = rs_param_plain(id, values[id]);
    }

    h->morph      = (float)(0.01 * v[kRsMorph]);
    h->tune       = (float)v[kRsTune];
    h->bend       = (float)v[kRsBend];
    h->bendMs     = (float)v[kRsBendTime];
    h->spread     = (float)(0.01 * v[kRsSpread]);
    h->decay      = (float)(0.01 * v[kRsDecay]);
    h->noiseDecay = (float)(0.01 * v[kRsNoiseDecay]);
    h->body       = gain(v[kRsBody]);
    h->noise      = gain(v[kRsNoise]);
    h->snap       = (float)v[kRsSnap];
    h->tone       = (float)v[kRsTone];
    h->touch      = (float)(0.01 * v[kRsVelocity]);
    h->human      = (float)(0.01 * v[kRsHuman]);
    h->pan        = (float)(0.01 * v[kRsPan]);
    h->level      = gain(v[kRsLevel]);
    h->choke      = (uint8_t)v[kRsChoke];
}
