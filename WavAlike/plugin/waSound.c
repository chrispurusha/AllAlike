/*
 * WavAlike - the panel's values and a program's, one from the other.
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
// Notes: Docs/code-notes/waParams.md §2
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "waParams.h"
#include "waSound.h"

#define SETTINGS      (kVolume)                   // what a program holds
#define CHORD_BITS    (12)

typedef struct {
    int16_t         param;
    const uint8_t * order;                        // the panel's list to the program's, NULL alike
} tPlace;

static const uint8_t kWaves[]          = {0, 5, 4, 1, 2, 3};
static const uint8_t kToLfo1[]         = {5, 6, 0, 1, 3, 4, 2};
static const uint8_t kToLfo2[]         = {5, 6, 0, 1, 2, 4, 3};
static const uint8_t kToEnv[]          = {5, 6, 0, 1, 2, 4, 3};
static const uint8_t kVibratos[]       = {0, 1, 5, 2, 4, 3};

static const tPlace  kPlace[eWaValues] = {
    [eWaOctave]         = {kOctave,      NULL  }, [eWaMono]         = {kMono,       NULL   }, [eWaGlide]       = {kGlide,      NULL   }, [eWaVibrato]       = {kVibrato,      kVibratos},
    [eWaLfo1Wave]       = {kLfo1Wave,    NULL  }, [eWaLfo1Dest]     = {kLfo1Dest,   kToLfo1}, [eWaLfo1Poly]    = {kLfo1Poly,   NULL   }, [eWaLfo1Rate]      = {kLfo1Rate,     NULL     },
    [eWaLfo1Amount]     = {kLfo1Amount,  NULL  }, [eWaLfo2Wave]     = {kLfo2Wave,   NULL   }, [eWaLfo2Dest]    = {kLfo2Dest,   kToLfo2}, [eWaLfo2Single]    = {kLfo2Single,   NULL     },
    [eWaLfo2Rate]       = {kLfo2Rate,    NULL  }, [eWaLfo2Amount]   = {kLfo2Amount, NULL   }, [eWaModAttack]   = {kModAttack,  NULL   }, [eWaModDecay]      = {kModDecay,     NULL     },
    [eWaModAmount]      = {kModAmount,   NULL  }, [eWaModDest]      = {kModDest,    kToEnv }, [eWaModStay]     = {kModAr,      NULL   }, [eWaOsc1Wave]      = {kOsc1Wave,     kWaves   },
    [eWaOsc1Fm]         = {kOsc1Fm,      NULL  }, [eWaOsc1Misc]     = {kOsc1Misc,   NULL   }, [eWaOsc1Table]   = {kOsc1Table,  NULL   }, [eWaOsc1Shape]     = {kOsc1Shape,    NULL     },
    [eWaOsc2Wave]       = {kOsc2Wave,    kWaves}, [eWaOsc2Fm]       = {kOsc2Fm,     NULL   }, [eWaOsc2Swave]   = {kOsc2Swave,  NULL   }, [eWaOsc2Inst]      = {kOsc2Inst,     NULL     },
    [eWaOsc2Skip]       = {kOsc2Skip,    NULL  }, [eWaOsc2Decay]    = {kOsc2Decay,  NULL   }, [eWaOsc2Semi]    = {kOsc2Semi,   NULL   }, [eWaOsc2Fine]      = {kOsc2Fine,     NULL     },
    [eWaOsc2Shape]      = {kOsc2Shape,   NULL  }, [eWaOsc1Sync]     = {kOsc1Sync,   NULL   }, [eWaOscModType]  = {kOscModType, NULL   }, [eWaOscModAmount]  = {kOscModAmount, NULL     },
    [eWaOscMix]         = {kOscMix,      NULL  }, [eWaAmpAttack]    = {kAmpAttack,  NULL   }, [eWaAmpDecay]    = {kAmpDecay,   NULL   }, [eWaAmpSustain]    = {kAmpSustain,   NULL     },
    [eWaAmpRelease]     = {kAmpRelease,  NULL  }, [eWaFilterAttack] = {kFiltAttack, NULL   }, [eWaFilterDecay] = {kFiltDecay,  NULL   }, [eWaFilterSustain] = {kFiltSustain,  NULL     },
    [eWaFilterRelease]  = {kFiltRelease, NULL  }, [eWaFilterType]   = {kFiltType,   NULL   }, [eWaTrack]       = {kFiltTrack,  NULL   }, [eWaSlope]         = {kFiltSlope,    NULL     },
    [eWaFilterVelocity] = {kFiltVel,     NULL  }, [eWaFreq]         = {kFreq,       NULL   }, [eWaRes]         = {kRes,        NULL   }, [eWaEnvAmount]     = {kEnvAmount,    NULL     },
    [eWaLevel]          = {kLevel,       NULL  }, [eWaTreble]       = {kTreble,     NULL   }, [eWaBass]        = {kBass,       NULL   }, [eWaChorus]        = {kChorus,       NULL     },
};

// The panel's morphs are velocity, wheel, keyboard; a program's wheel, velocity, keyboard
static const uint8_t kMorph[WA_MORPHS] = {eWaVelocity, eWaWheel, eWaKeyboard};

static uint32_t morph_id(int slot, int group, int param) {
    return ((uint32_t)slot * kSlotStride) + kMorphFirst + ((uint32_t)group * kMorphed) + (uint32_t)param;
}

void wa_sound_program(const double * values, tWaProgram * p) {
    memset(p, 0, sizeof(*p));

    for (int s = 0; s < WA_SLOTS; s++) {
        tWaSound * to = &p->sound[s];

        for (int i = 0; i < eWaValues; i++) {
            const tPlace * place = &kPlace[i];
            int            step  = wa_step(values, ((uint32_t)s * kSlotStride) + (uint32_t)place->param);

            to->value[i] = (int16_t)((place->order != NULL) ? place->order[step] : step);

            for (int g = 0; (place->param < kMorphed) && (g < WA_MORPHS); g++) {
                to->morph[i][kMorph[g]] = (int8_t)(wa_step(values, morph_id(s, g, place->param)) - 127);
            }
        }

        p->plays[s] = wa_step(values, ((uint32_t)s * kSlotStride) + kSlotOn) != 0;
    }

    for (int i = 0; i < WA_CHORDS; i++) {
        p->chord |= (uint64_t)wa_step(values, kChord1 + (uint32_t)i) << (i * CHORD_BITS);
    }

    p->chordOn     = wa_step(values, kChord) != 0;
    p->vibratoRate = (uint8_t)wa_step(values, kVibratoRate);
    p->fx          = (tWaFxValues){
        .delayTempo    = (uint16_t)wa_step(values, kDelayTempo), .delayOn = (uint8_t)wa_step(values, kDelayOn),
        .delayFeedback = (uint8_t)wa_step(values, kDelayFeedback), .delayStereo = (uint8_t)wa_step(values, kDelayStereo),
        .delayAmount   = (uint8_t)wa_step(values, kDelayAmount), .delayMorph = (int8_t)(wa_step(values, kDelayMorph) - 127),
        .ampOn         = (uint8_t)wa_step(values, kAmpOn), .drive = (uint8_t)wa_step(values, kDrive),
        .reverbOn      = (uint8_t)wa_step(values, kReverbOn), .reverbType = (uint8_t)wa_step(values, kReverbType),
        .reverbMix     = (uint8_t)wa_step(values, kReverbMix),
    };
}

static void put(double * values, uint32_t id, int step) {
    int most = gWaParams[id].stepCount;

    values[id] = (double)((step < 0) ? 0 : ((step > most) ? most : step)) / most;
}

void wa_sound_values(const tWaProgram * p, double * values) {
    for (int s = 0; s < WA_SLOTS; s++) {
        const tWaSound * from  = &p->sound[s];
        uint32_t         first = (uint32_t)s * kSlotStride;

        for (int i = 0; i < eWaValues; i++) {
            const tPlace * place = &kPlace[i];
            int            step  = from->value[i];

            for (int k = 0; (place->order != NULL) && (k <= gWaParams[place->param].stepCount); k++) {
                if (place->order[k] == from->value[i]) {
                    step = k;
                }
            }

            put(values, first + (uint32_t)place->param, step);

            for (int g = 0; (place->param < kMorphed) && (g < WA_MORPHS); g++) {
                put(values, morph_id(s, g, place->param), from->morph[i][kMorph[g]] + 127);
            }
        }

        put(values, first + kSlotOn, p->plays[s] || (!p->plays[1 - s] && (p->focus == s)));
    }

    for (int i = 0; i < WA_CHORDS; i++) {
        put(values, kChord1 + (uint32_t)i, (int)((p->chord >> (i * CHORD_BITS)) & 4095));
    }

    put(values, kChord, p->chordOn);
    put(values, kVibratoRate, p->vibratoRate);
    put(values, kDelayTempo, p->fx.delayTempo);
    put(values, kDelayOn, p->fx.delayOn);
    put(values, kDelayFeedback, p->fx.delayFeedback);
    put(values, kDelayStereo, p->fx.delayStereo);
    put(values, kDelayAmount, p->fx.delayAmount);
    put(values, kDelayMorph, p->fx.delayMorph + 127);
    put(values, kAmpOn, p->fx.ampOn);
    put(values, kDrive, p->fx.drive);
    put(values, kReverbOn, p->fx.reverbOn);
    put(values, kReverbType, p->fx.reverbType);
    put(values, kReverbMix, p->fx.reverbMix);
}

size_t wa_sound_text(const tWaProgram * p, char * out, size_t len) {   // what differs from an untouched panel
    double values[kParamCount];
    size_t at = 0;

    wa_sound_values(p, values);
    out[0] = '\0';

    for (uint32_t id = 0; id < SETTINGS; id++) {
        int step = wa_step(values, id);

        if ((step != (int)lround(gWaParams[id].defaultNormalized * gWaParams[id].stepCount)) && (at + 64 < len)) {
            at += (size_t)snprintf(out + at, len - at, "%s @ %d\n", gWaParams[id].title, step);
        }
    }

    return at;
}
