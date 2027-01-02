// Build: clang -O2 -Isrc -I../Shared -I../../SynthLib/audio tools/osCacheTest.c ../Shared/layerFx.c ../Shared/kaiserHalf.c ../../SynthLib/build/libSynthLib.a -framework AudioToolbox -framework CoreFoundation -o /tmp/osCacheTest
// Checks the resampled copies (samplerCache notes): a note through a copy
// plays what the live interpolator plays, forwards and reversed; Reverse at the file's own rate is the file backwards;
// what 8 voices cost each way; and the audio thread taking and dropping copies while the worker builds and evicts.
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "samplerCache.h"
#include "layerFx.h"
#include "samplerVoice.h"

static tSamplerSample gSample;
static _Atomic(const tSamplerSample *) gCurrent;   // what the cache's thread may read, published whole as the plug-in does

static const tSamplerSample * borrow(void * user, uint32_t serial) {
    const tSamplerSample * s = atomic_load(&gCurrent);

    (void)user;
    return ((s != NULL) && (serial == s->serial)) ? s : NULL;
}

static void give_back(void * user, const tSamplerSample * s) {
    (void)user;
    (void)s;
}

static double now(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + (t.tv_nsec * 1e-9);
}

// The level of a tone in x (48 kHz), by correlation over a Hann window
static double level_at(const float * x, uint32_t n, double f) {
    double re = 0, im = 0;

    for (uint32_t i = 0; i < n; i++) {
        double w = 0.5 - (0.5 * cos(2.0 * M_PI * i / (n - 1)));

        re += x[i] * w * cos(2.0 * M_PI * f * i / 48000.0);
        im += x[i] * w * sin(2.0 * M_PI * f * i / 48000.0);
    }

    return 20.0 * log10((2.0 * sqrt((re * re) + (im * im)) / (n * 0.5)) + 1e-12);
}

static void render(tSamplerVoices * v, const tSamplerPlay * p, float * l, float * r, uint32_t n) {
    memset(l, 0, n * sizeof(float));
    memset(r, 0, n * sizeof(float));

    for (uint32_t at = 0; at < n; at += 512) {
        sampler_voices_render(v, p, l + at, r + at, (n - at < 512) ? (n - at) : 512);
    }
}

static bool wait_for(tSamplerCache * c, tSamplerCacheKey key) {
    for (int i = 0; i < 400; i++) {
        const tSamplerCacheEntry * e = sampler_cache_acquire(c, key);

        if (e != NULL) {
            sampler_cache_release(e);
            return true;
        }

        if ((i % 20) == 19) {
            sampler_cache_request(c, key, false);   // a full queue drops a request; the plug-in asks again at the next note
        }
        usleep(5000);
    }

    return false;
}

int main(void) {
    int      failures = 0;
    uint32_t n        = 44100;
    tSamplerCache cache;

    gSample = (tSamplerSample){
        .serial = 7, .frames = n, .channels = 2, .rate = 44100.0
    };

    for (int ch = 0; ch < 2; ch++) {
        gSample.data[ch] = malloc(n * sizeof(float));

        for (uint32_t i = 0; i < n; i++) {
            gSample.data[ch][i] = (float)(((rand() % 2001) - 1000) / 1000.0) * expf(-(float)i / 8000.0f);
        }
    }

    atomic_store(&gCurrent, &gSample);
    sampler_cache_init(&cache, (tSamplerCacheSource){borrow, give_back}, NULL);

    // 1. through a copy against live, at the pitches a 44.1 kHz file takes in a 48 kHz project
    double   tunes[]  = {0, 7, 12, -5, 24};
    uint32_t m        = 60000;
    float *  l1 = malloc(m * 4), * r1 = malloc(m * 4), * l2 = malloc(m * 4), * r2 = malloc(m * 4);

    for (int rev = 0; rev < 2; rev++) {
        for (int k = 0; k < 5; k++) {
            tSamplerPlay     p       = {.rootKey = 60, .gain = 1, .end = 1, .tune = tunes[k], .reverse = rev, .env = {.hold = -1.0, .sustain = 1.0}};
            tSamplerVoices   live, cached;

            sampler_voices_init(&live, 48000);
            sampler_voices_init(&cached, 48000);
            sampler_voices_set_cache(&cached, &cache);
            tSamplerCacheKey key     = sampler_voices_key(&cached, &gSample, &p, 60);

            sampler_cache_request(&cache, key, true);

            if (!wait_for(&cache, key)) {
                printf("FAIL  copy never built: %+g st%s\n", tunes[k], rev ? " reversed" : "");
                failures++;
                continue;
            }
            sampler_voices_note_on(&live, &gSample, &p, 60, 1.0f);
            sampler_voices_note_on(&cached, &gSample, &p, 60, 1.0f);
            bool        viaCopy = cached.voice[0].copy != NULL;

            render(&live, &p, l1, r1, m);
            render(&cached, &p, l2, r2, m);
            double      worst   = 0;

            for (uint32_t i = 0; i < m; i++) {
                worst = fmax(worst, fmax(fabs(l1[i] - l2[i]), fabs(r1[i] - r2[i])));
            }

            bool        ok      = viaCopy && (worst < 1e-5);

            printf("%s  %+3g st%-9s via copy %s, largest difference from live %.1e\n", ok ? "ok  " : "FAIL", tunes[k],
                   rev ? " reversed" : "", viaCopy ? "yes" : "NO", worst);
            failures += ok ? 0 : 1;
            sampler_voices_stop(&cached);
        }
    }

    // 2. Reverse at the file's own rate: the file backwards, sample for sample
    {
        tSamplerPlay   p     = {.rootKey = 60, .gain = 1, .end = 1, .reverse = true, .env = {.hold = -1.0, .sustain = 1.0}};
        tSamplerVoices v;
        double    worst = 0;

        sampler_voices_init(&v, 44100);
        sampler_voices_note_on(&v, &gSample, &p, 60, 1.0f);
        render(&v, &p, l1, r1, n);

        for (uint32_t i = 0; i < n; i++) {
            worst = fmax(worst, fabs(l1[i] - gSample.data[0][n - 1 - i]));
        }

        printf("%s  reversed at the file's rate: largest difference from the file backwards %.1e\n", (worst < 1e-6) ? "ok  " : "FAIL", worst);
        failures += (worst < 1e-6) ? 0 : 1;
    }

    // 3. what 8 voices cost, live and through a copy (a note every 85 ms, so all eight stay busy)
    for (int useCache = 0; useCache < 2; useCache++) {
        tSamplerPlay   p = {.rootKey = 60, .gain = 1, .end = 1, .env = {.hold = -1.0, .sustain = 1.0}};
        tSamplerVoices v;
        float     L[512], R[512];
        double    seconds = 5.0, t0;

        sampler_voices_init(&v, 48000);
        sampler_voices_set_cache(&v, useCache ? &cache : NULL);
        (void)wait_for(&cache, sampler_voices_key(&v, &gSample, &p, 60));
        t0 = now();

        for (int b = 0; b < (int)(seconds * 48000 / 512); b++) {
            if ((b % 8) == 0) {
                sampler_voices_note_on(&v, &gSample, &p, 60, 1.0f);
            }
            memset(L, 0, sizeof(L));
            memset(R, 0, sizeof(R));
            sampler_voices_render(&v, &p, L, R, 512);
        }

        printf("      8 voices, 44.1 kHz file at 48 kHz, %-13s %.2f%% of a core\n", useCache ? "through copy:" : "live:", (now() - t0) / seconds * 100.0);
        sampler_voices_stop(&v);
    }

    // 4. key-tracked notes asked for and played while the worker builds and evicts (run under -fsanitize=thread)
    {
        tSamplerPlay   p = {.rootKey = 60, .gain = 1, .end = 1, .keyTrack = true, .env = {.hold = -1.0, .sustain = 1.0}};
        tSamplerVoices v;
        float     L[512], R[512];

        cache.budget = 3 * sampler_cache_length(&gSample, 0.5) * 2 * sizeof(float);   // room for a few: eviction runs
        sampler_voices_init(&v, 48000);
        sampler_voices_set_cache(&v, &cache);

        for (int b = 0; b < 4000; b++) {
            if ((b % 3) == 0) {
                sampler_voices_note_on(&v, &gSample, &p, (uint8_t)(48 + (rand() % 25)), 1.0f);
            }
            sampler_voices_render(&v, &p, L, R, 512);

            if ((b % 500) == 0) {
                usleep(2000);
            }
        }

        sampler_voices_stop(&v);
        printf("ok    stress: 1333 key-tracked notes with eviction, no crash\n");
    }

    // 5. stretched copies (samplerCache notes §7): a 440 Hz tone, 1 s, 44.1 kHz, its first 50 ms protected
    {
        static tSamplerSample tone;
        uint32_t         frames  = 44100;

        tone         = (tSamplerSample){
            .serial = 9, .frames = frames, .channels = 1, .rate = 44100.0
        };
        tone.data[0] = tone.data[1] = malloc(frames * sizeof(float));

        for (uint32_t i = 0; i < frames; i++) {
            tone.data[0][i] = 0.5f * sinf(2.0f * (float)M_PI * 440.0f * (float)i / 44100.0f);
        }

        atomic_store(&gCurrent, &tone);
        cache.budget = (size_t)256 * 1024 * 1024;

        struct {
            double stretch, tune;
            bool   reverse;
        }                cases[] = {{2.0, 0, false}, {0.5, 0, false}, {4.0, 0, false}, {2.0, 12, false}, {0.5, -12, false}, {2.0, 0, true}};

        for (int k = 0; k < 6; k++) {
            tSamplerPlay               p      = {
                .rootKey =   60, .gain = 1, .tune = cases[k].tune, .reverse = cases[k].reverse, .stretch = cases[k].stretch,
                .protect = 0.05, .end  = 1, .env  = {.hold = -1.0, .sustain = 1.0}};
            tSamplerVoices             v;

            sampler_voices_init(&v, 48000);
            sampler_voices_set_cache(&v, &cache);
            tSamplerCacheKey           key    = sampler_voices_key(&v, &tone, &p, 60);

            sampler_cache_request(&cache, key, false);

            if (!wait_for(&cache, key)) {
                printf("FAIL  stretched copy never built: x%g %+g st\n", cases[k].stretch, cases[k].tune);
                failures++;
                continue;
            }
            const tSamplerCacheEntry * e      = sampler_cache_acquire(&cache, key);
            double                want   = 1.0 * cases[k].stretch;
            double                got    = e->frames / 48000.0;
            double                pitch  = pow(2.0, cases[k].tune / 12.0);
            uint32_t              from = e->plan.protectOut + 2400, to = e->frames - 2400;
            int                   cross  = 0;

            for (uint32_t i = from + 1; i < to; i++) {
                cross += (e->data[0][i - 1] < 0.0f) && (e->data[0][i] >= 0.0f);
            }

            double                hz     = cross / ((to - from) / 48000.0);
            double                worst  = 0.0;   // the protected part is the resampled original, untouched
            tSamplerCopyPlan           plain  = {.step = key.step};
            float *               ref    = malloc((e->plan.protectOut + 1) * sizeof(float));

            (void)plain;
            sampler_cache_render(&tone, cases[k].reverse, key.step, ref, NULL, e->plan.protectOut);

            for (uint32_t i = 0; i < e->plan.protectOut; i++) {
                worst = fmax(worst, fabs(ref[i] - e->data[0][i]));
            }

            free(ref);

            // the seam: no step from one frame to the next bigger than the tone's own largest, and the level held
            double                seamStep = 0.0, toneStep = 0.0, before = 0.0, after = 0.0;
            uint32_t              at     = e->plan.protectOut;

            for (uint32_t i = at - 400; i < at + 600; i++) {
                seamStep = fmax(seamStep, fabs(e->data[0][i] - e->data[0][i - 1]));
            }

            for (uint32_t i = from + 1; i < to; i++) {
                toneStep = fmax(toneStep, fabs(e->data[0][i] - e->data[0][i - 1]));
            }

            for (uint32_t i = at - 1000; i < at; i++) {
                before = fmax(before, fabs(e->data[0][i]));
            }

            for (uint32_t i = at + 200; i < at + 1200; i++) {
                after = fmax(after, fabs(e->data[0][i]));
            }

            bool                  seamOk = (seamStep < toneStep * 1.05) && (fabs(20.0 * log10(after / before)) < 1.0);

            printf("      seam: largest step %.4f (tone %.4f), level %+.2f dB across it\n", seamStep, toneStep, 20.0 * log10(after / before));

            bool                  ok     = seamOk && (fabs(got - want) < 0.002) && (fabs(hz - (440.0 * pitch)) < (440.0 * pitch * 0.01)) && (worst < 1e-6);

            printf("%s  x%.2f %+3g st%-9s length %.4f s (want %.4f), tone %.1f Hz (want %.1f), protected part %s\n",
                   ok ? "ok  " : "FAIL", cases[k].stretch, cases[k].tune, cases[k].reverse ? " reversed" : "", got, want, hz,
                   440.0 * pitch, (worst < 1e-6) ? "untouched" : "CHANGED");
            failures += ok ? 0 : 1;
            sampler_cache_release(e);
        }
    }

    // 6. End (samplerVoice notes §9): where the note stops, live and through a stretched copy, snapped and not
    {
        const tSamplerSample * tone    = atomic_load(&gCurrent); // the 440 Hz tone of section 5
        struct {
            double stretch;
            bool   snap;
        }                 cases[] = {{1.0, false}, {1.0, true}, {2.0, false}, {2.0, true}};

        for (int k = 0; k < 4; k++) {
            tSamplerPlay   p     = {
                .rootKey =   60, .gain    = 1, .end = 0.5, .snap = cases[k].snap, .stretch = cases[k].stretch, .protect = 0.05,
                .env     = {.hold = -1.0, .sustain = 1.0}};
            tSamplerVoices v;
            uint32_t  m     = 120000;
            float *   l = calloc(m, sizeof(float)), * r = calloc(m, sizeof(float));

            sampler_voices_init(&v, 48000);
            sampler_voices_set_cache(&v, &cache);

            if (cases[k].stretch != 1.0) {
                (void)wait_for(&cache, sampler_voices_key(&v, tone, &p, 60));
            }
            sampler_voices_note_on(&v, tone, &p, 60, 1.0f);
            render(&v, &p, l, r, m);
            uint32_t  last  = 0;

            for (uint32_t i = 0; i < m; i++) {
                last = (fabsf(l[i]) > 1e-6f) ? i : last;
            }

            // half the tone, where the copy puts it (its protected 50 ms is not stretched)
            double    want  = 0.5 * 44100.0 * 48000.0 / 44100.0;
            double    slack = cases[k].snap ? (0.005 * 48000.0) : 3.0;

            if (cases[k].stretch != 1.0) {
                const tSamplerCacheEntry * e = sampler_cache_acquire(&cache, sampler_voices_key(&v, tone, &p, 60));

                want = sampler_cache_position(e, 22050);
                sampler_cache_release(e);
            }
            // Snap Off: the last frames faded; On: the last frame at a crossing (under one frame's swing of the tone)
            double    tail  = 0.0;

            for (uint32_t i = (cases[k].snap ? last : last - 4); i <= last; i++) {
                tail = fmax(tail, fabs(l[i]));
            }

            bool      ok    = (fabs((double)last - want) <= slack) && (tail < 0.06);

            printf("%s  End 50%% x%.0f Snap %-3s: stops at %u (want %.0f +-%.0f), last frames peak %.3f\n", ok ? "ok  " : "FAIL",
                   cases[k].stretch, cases[k].snap ? "On" : "Off", last, want, slack, tail);
            failures += ok ? 0 : 1;
            sampler_voices_stop(&v);
            free(l);
            free(r);
        }
    }

    // 7. Delay (samplerVoice notes §10): the first sound comes exactly that many output frames late
    {
        const tSamplerSample * tone     = atomic_load(&gCurrent);
        double            delays[] = {0.0, 0.0001, 0.010, 0.25};

        for (int k = 0; k < 4; k++) {
            tSamplerPlay   p     = {.rootKey = 60, .gain = 1, .end = 1, .delay = delays[k], .env = {.hold = -1.0, .sustain = 1.0}};
            tSamplerVoices v;
            uint32_t  m = 48000, first = m;
            float *   l = calloc(m, sizeof(float)), * r = calloc(m, sizeof(float)), * l0 = calloc(m, sizeof(float));

            sampler_voices_init(&v, 48000);
            sampler_voices_note_on(&v, tone, &p, 60, 1.0f);
            render(&v, &p, l, r, m);
            p.delay = 0.0;
            sampler_voices_init(&v, 48000);
            sampler_voices_note_on(&v, tone, &p, 60, 1.0f);
            render(&v, &p, l0, r, m);

            uint32_t  wait  = (uint32_t)lround(delays[k] * 48000.0);
            double    worst = 0.0;   // the delayed note is the undelayed one, moved

            for (uint32_t i = 0; i < m; i++) {
                first = ((first == m) && (fabsf(l[i]) > 1e-6f)) ? i : first;
            }

            for (uint32_t i = wait; i < m; i++) {
                worst = fmax(worst, fabs(l[i] - l0[i - wait]));
            }

            for (uint32_t i = 0; i < wait; i++) {
                worst = fmax(worst, fabs(l[i]));
            }

            bool      ok    = (worst < 1e-6);

            printf("%s  Delay %.4f s: silent for %u frames, then the undelayed note moved (largest difference %.1e)\n",
                   ok ? "ok  " : "FAIL", delays[k], first, worst);
            failures += ok ? 0 : 1;
            free(l);
            free(r);
            free(l0);
        }
    }

    // 8. Protect snapped (samplerVoice notes §11): the boundary the copy is keyed and built on is a zero crossing
    {
        const tSamplerSample * tone = atomic_load(&gCurrent);

        for (int snap = 0; snap < 2; snap++) {
            tSamplerPlay     p     = {.rootKey = 60, .gain = 1, .end = 1, .protectSnap = snap, .stretch = 2.0, .protect = 0.051, .env = {.hold = -1.0}};
            tSamplerVoices   v;

            sampler_voices_init(&v, 48000);
            tSamplerCacheKey key   = sampler_voices_key(&v, tone, &p, 60);
            tSamplerCopyPlan plan  = sampler_cache_plan(tone, key);
            uint32_t    f     = plan.protectIn;
            bool        cross = (f > 0) && (f + 1 < tone->frames)
                                && (((tone->data[0][f - 1] <= 0.0f) != (tone->data[0][f + 1] <= 0.0f)) || (tone->data[0][f] == 0.0f));
            bool        ok    = snap ? (cross && (fabsf(tone->data[0][f]) < 0.02f)) : (f == (uint32_t)lround(0.051 * 44100.0));

            printf("%s  Protect 51 ms Snap %-3s: boundary at frame %u (%s), sample there %.4f\n", ok ? "ok  " : "FAIL",
                   snap ? "On" : "Off", f, snap ? "a crossing" : "as set", tone->data[0][f]);
            failures += ok ? 0 : 1;
        }
    }

    // 9. Offline (samplerVoice notes §12): a stretched note with no copy yet gets its own at once, never a stand-in -
    //    while the worker is asked for the same copy at the same moment
    {
        const tSamplerSample * tone  = atomic_load(&gCurrent);
        int               exact = 0;

        for (int k = 0; k < 20; k++) {
            tSamplerPlay     p = {.rootKey = 60, .gain = 1, .end = 1, .stretch = 1.5 + (0.01 * k), .protect = 0.01, .env = {.hold = -1.0, .sustain = 1.0}};
            tSamplerVoices   v;
            tSamplerCacheKey key;

            sampler_voices_init(&v, 48000);
            sampler_voices_set_cache(&v, &cache);
            sampler_voices_set_offline(&v, true);
            key    = sampler_voices_key(&v, tone, &p, 60);
            sampler_cache_request(&cache, key, false);   // the worker races for it
            sampler_voices_note_on(&v, tone, &p, 60, 1.0f);
            exact += (v.voice[0].copy != NULL) && (v.voice[0].copy->key.stretch == key.stretch);
            sampler_voices_stop(&v);
        }

        bool              ok    = (exact == 20);

        printf("%s  offline: %d of 20 stretched notes played their own copy at once\n", ok ? "ok  " : "FAIL", exact);
        failures += ok ? 0 : 1;
    }

    // 10. Stereo kept apart: 440 Hz left, 660 Hz right, through every path - each tone stays on its own side
    {
        static tSamplerSample st;
        uint32_t         frames  = 44100;

        st         = (tSamplerSample){
            .serial = 11, .frames = frames, .channels = 2, .rate = 44100.0
        };
        st.data[0] = malloc(frames * sizeof(float));
        st.data[1] = malloc(frames * sizeof(float));

        for (uint32_t i = 0; i < frames; i++) {
            st.data[0][i] = 0.4f * sinf(2.0f * (float)M_PI * 440.0f * (float)i / 44100.0f);
            st.data[1][i] = 0.4f * sinf(2.0f * (float)M_PI * 660.0f * (float)i / 44100.0f);
        }

        atomic_store(&gCurrent, &st);

        struct {
            const char * name;
            double       stretch;
            bool         reverse, cache, fx;
            double       pan;
        }                cases[] = {
            {"live resampling",        1.0, false, false, false, 0.0}, {"cached copy",      1.0, false, true, false,  0.0},
            {"stretched x2",           2.0, false, true,  false, 0.0}, {"reversed",         1.0, true,  true, false,  0.0},
            {"filter + saturation 2x", 1.0, false, true,  true,  0.0}, {"panned half left", 1.0, false, true, false, -0.5},
        };

        for (int k = 0; k < 6; k++) {
            tSamplerPlay    p  = {
                .rootKey =   60, .gain =    1, .end     = 1, .stretch = cases[k].stretch, .reverse = cases[k].reverse, .pan = cases[k].pan,
                .protect = 0.01, .env  = {.hold = -1.0,.sustain = 1.0}};
            tSamplerVoices  v;
            uint32_t   m  = 30000;
            float *    l = calloc(m, sizeof(float)), * r = calloc(m, sizeof(float));
            tLayerFx      fx = {
                .filter = true, .lowHz =    40, .highHz     = 15000, .slope = eLayerSlope24, .saturate = true, .mode = eLayerSatTape,
                .gainDb =    3, .hfHz  = 18000, .oversample = true
            };
            tLayerFxState fs;

            sampler_voices_init(&v, 48000);

            if (cases[k].cache) {
                sampler_voices_set_cache(&v, &cache);
                (void)wait_for(&cache, sampler_voices_key(&v, &st, &p, 60));
            }
            sampler_voices_note_on(&v, &st, &p, 60, 1.0f);
            render(&v, &p, l, r, m);

            if (cases[k].fx) {
                layer_fx_reset(&fs);
                layer_fx_process(&fs, &fx, 48000.0, l, r, m);
            }
            // on each side, its own tone against the other's
            double     ll = level_at(l + 4000, 16000, 440.0), lr = level_at(l + 4000, 16000, 660.0);
            double     rr = level_at(r + 4000, 16000, 660.0), rl = level_at(r + 4000, 16000, 440.0);
            bool       ok = (ll - lr > 60.0) && (rr - rl > 60.0) && (ll > -20.0) && (rr > -20.0)
                            && ((cases[k].pan == 0.0) ? (fabs(ll - rr) < 1.0) : (ll - rr > 4.0));

            printf("%s  stereo, %-22s left: 440 %.1f dB, 660 %.1f   right: 660 %.1f dB, 440 %.1f\n", ok ? "ok  " : "FAIL", cases[k].name,
                   ll, lr, rr, rl);
            failures += ok ? 0 : 1;
            sampler_voices_stop(&v);
            free(l);
            free(r);
        }
    }

    sampler_cache_destroy(&cache);
    printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
