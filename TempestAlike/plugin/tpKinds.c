/*
 * TempestAlike - which of the instrument's categories a sound belongs to.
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

// notes: Docs/code-notes/tpKinds.md

#include "tpKinds.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int          kind;
    const char * word;
} tWord;

// A space is the edge of a word - notes §1
static const tWord       kDrums[] = {
    {eTpKicks,      "kick"      },
    {eTpKicks,      " kik"      },
    {eTpKicks,      "kick "     },
    {eTpKicks,      "kck"       },
    {eTpKicks,      "kici "     },
    {eTpKicks,      " bd "      },
    {eTpKicks,      "jbd "      },
    {eTpKicks,      "kc k "     },
    {eTpKicks,      "bass drum" },
    {eTpSnares,     "snare"     },
    {eTpSnares,     "snar "     },
    {eTpSnares,     "snr"       },
    {eTpSnares,     " sd "      },
    {eTpSnares,     " sn "      },
    {eTpSnares,     "sna e"     },
    {eTpSnares,     " jsn "     },
    {eTpSnares,     " rim"      },
    {eTpHats,       "hat"       },
    {eTpHats,       "hh"        },
    {eTpHats,       "cihh"      },
    {eTpHats,       "ophh"      },
    {eTpHats,       " oh "      },
    {eTpHats,       " ch "      },
    {eTpHats,       " hcl "     },
    {eTpHats,       "open h t " },
    {eTpHats,       "close h t "},
    {eTpHats,       "hho"       },
    {eTpHats,       "hhc"       },
    {eTpToms,       " tom"      },
    {eTpToms,       "tom "      },
    {eTpToms,       "htm "      },
    {eTpToms,       "mtm "      },
    {eTpToms,       "ltm "      },
    {eTpToms,       " lt "      },
    {eTpToms,       " mt "      },
    {eTpToms,       " ht "      },
    {eTpToms,       "mid to "   },
    {eTpToms,       "low to "   },
    {eTpCymbals,    "crash"     },
    {eTpCymbals,    "krash"     },
    {eTpCymbals,    " ride"     },
    {eTpCymbals,    "splash"    },
    {eTpCymbals,    "sp iash"   },
    {eTpCymbals,    "cymb"      },
    {eTpCymbals,    " cym"      },
    {eTpCymbals,    " mincym"   },
    {eTpCymbals,    " cr "      },
    {eTpCymbals,    " rd trb"   },
    {eTpPercussion, " perc"     },
    {eTpPercussion, "perc "     },
    {eTpPercussion, "bongo"     },
    {eTpPercussion, "conga"     },
    {eTpPercussion, "cng"       },
    {eTpPercussion, " tamb"     },
    {eTpPercussion, "shake"     },
    {eTpPercussion, "shaker"    },
    {eTpPercussion, "shkr"      },
    {eTpPercussion, "cowb"      },
    {eTpPercussion, "cowz"      },
    {eTpPercussion, "cow "      },
    {eTpPercussion, "cwbl"      },
    {eTpPercussion, "cbell"     },
    {eTpPercussion, "clave"     },
    {eTpPercussion, "clv "      },
    {eTpPercussion, "block"     },
    {eTpPercussion, "cuica"     },
    {eTpPercussion, "timbal"    },
    {eTpPercussion, "timpan"    },
    {eTpPercussion, "taiko"     },
    {eTpPercussion, "djem"      },
    {eTpPercussion, "guiro"     },
    {eTpPercussion, "rattle"    },
    {eTpPercussion, "tumba"     },
    {eTpPercussion, "quinto"    },
    {eTpPercussion, "clap"      },
    {eTpPercussion, "ciap"      },
    {eTpPercussion, " clp "     },
    {eTpPercussion, " cp "      },
    {eTpPercussion, "sidest"    },
    {eTpPercussion, "ratchet"   },
    {eTpPercussion, "kettle"    },
    {eTpPercussion, "mrca"      },
    {eTpPercussion, "marac"     },
    {eTpPercussion, "gong"      },
    {eTpPercussion, " stick"    },
    {eTpPercussion, " wood "    },
    {eTpPercussion, "thwip"     },
    {eTpPercussion, "blik"      },
    {eTpBass,       "bass"      },
    {eTpBass,       " bas "     },
    {eTpBass,       " tb "      },
    {eTpLead,       " lead"     },
    {eTpLead,       "lead "     },
};

static const tWord       kOthers[] = { // only where none of those is found
    {eTpNoise, "noise"   },
    {eTpNoise, "noiz"    },
    {eTpNoise, "noiss"   },
    {eTpNoise, " nse "   },
    {eTpNoise, "hiss"    },
    {eTpNoise, "zap"     },
    {eTpNoise, "laser"   },
    {eTpNoise, "lazer"   },
    {eTpNoise, "swish"   },
    {eTpNoise, "sweep"   },
    {eTpNoise, "whip"    },
    {eTpNoise, "wind "   },
    {eTpNoise, "vinyl"   },
    {eTpBass,  " sub"    },
    {eTpBass,  " wob"    },
    {eTpBass,  "wobble"  },
    {eTpBass,  "moog"    },
    {eTpLead,  "synt"    },
    {eTpLead,  " syn "   },
    {eTpLead,  "piano"   },
    {eTpLead,  "organ"   },
    {eTpLead,  "rhodes"  },
    {eTpLead,  "guitar"  },
    {eTpLead,  "flute"   },
    {eTpLead,  "clarinet"},
    {eTpLead,  "brass"   },
    {eTpLead,  "horn"    },
    {eTpLead,  " stab"   },
    {eTpLead,  "pluck"   },
    {eTpLead,  " clav "  },
    {eTpLead,  "acid"    },
    {eTpLead,  "melodica"},
    {eTpLead,  "harp"    },
    {eTpLead,  "koto"    },
    {eTpLead,  " saw "   },
    {eTpLead,  "cello"   },
    {eTpMisc,  " pad "   },
    {eTpMisc,  "strings" },
    {eTpMisc,  " fx "    },
};

static const char *const kNames[TP_KINDS] = {"Kicks", "Snares", "Hi Hats", "Toms", "Cymbals", "Percussion", "Noise", "Bass", "Lead", "Miscellaneous"};

const char * tp_kind_name(int kind) {
    return ((kind >= 0) && (kind < TP_KINDS)) ? kNames[kind] : "";
}

int tp_kind_of_bank(const char * bank) {
    bank += strspn(bank, "0123456789 ");

    for (int k = 0; k < TP_KINDS; k++) {
        if (strcmp(bank, kNames[k]) == 0) {
            return k;
        }
    }

    return -1;
}

static void spread(const char * name, char * out, size_t len) {   // "HatKick_DP1" to " hat kick dp  "
    size_t n        = 0;
    bool   wasLower = false;

    out[n++] = ' ';

    for ( ; (*name != '\0') && (n + 3 < len); name++) {
        unsigned char c = (unsigned char)*name;

        if (wasLower && isupper(c)) {
            out[n++] = ' ';
        }
        wasLower = islower(c) != 0;

        if (isalpha(c)) {
            out[n++] = (char)tolower(c);
        } else if (out[n - 1] != ' ') {
            out[n++] = ' ';
        }
    }

    if (out[n - 1] != ' ') {
        out[n++] = ' ';
    }
    out[n]   = '\0';
}

static int last_word(const char * text, const tWord * words, size_t count) {   // "Bass Kick" is a kick
    const char * last = text;
    int          kind = -1;

    for (size_t i = 0; i < count; i++) {
        for (const char * at = strstr(text, words[i].word); at != NULL; at = strstr(at + 1, words[i].word)) {
            const char * end = at + strlen(words[i].word);

            if (end[-1] == ' ') {
                end--;
            }

            if (end > last) {
                last = end;
                kind = words[i].kind;
            }
        }
    }

    return kind;
}

int tp_kind_of_sound(const char * name) {
    char text[96];

    spread(name, text, sizeof(text));
    int  kind = last_word(text, kDrums, sizeof(kDrums) / sizeof(kDrums[0]));

    if (kind < 0) {
        kind = last_word(text, kOthers, sizeof(kOthers) / sizeof(kOthers[0]));
    }
    return (kind < 0) ? eTpMisc : kind;
}
