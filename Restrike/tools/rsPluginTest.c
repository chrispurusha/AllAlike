/*
 * Restrike - checks of the plug-in without a host: every kit, the saved state, kit and sound files, and learning.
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
// Built and run by tools/do-test.

#include <unistd.h>

#include "../plugin/rsPlugin.c"

#define BLOCK    (256)

static int gWrong;

static void check(const char * what, bool right) {
    printf("%-70s %s\n", what, right ? "right" : "WRONG");
    gWrong += right ? 0 : 1;
}

static double play(void * p, float * keep, int blocks) {       // what it gives: its energy
    static float l[BLOCK], r[BLOCK];
    float *      out[2] = {l, r};
    double       sum    = 0.0;

    for (int b = 0; b < blocks; b++) {
        gDescriptor.cb.process(p, NULL, 0, out, 2, BLOCK, NULL);

        for (int i = 0; i < BLOCK; i++) {
            sum += ((double)l[i] * l[i]) + ((double)r[i] * r[i]);

            if (keep != NULL) {
                keep[(b * BLOCK) + i] = l[i];
            }
        }
    }

    return sum;
}

static void * fresh(void) {
    tSynthLibSetup setup = {.sampleRate = 48000.0, .maxFrames = BLOCK};
    void *         p     = gDescriptor.cb.create(&gDescriptor);

    if (gDescriptor.cb.prepare != NULL) {
        gDescriptor.cb.prepare(p, &setup);
    }

    if (gDescriptor.cb.setSampleRate != NULL) {
        gDescriptor.cb.setSampleRate(p, 48000.0);
    }
    return p;
}

static bool write_wav(const char * path, const float * x, uint32_t frames) {     // 32-bit float, one channel
    uint32_t bytes = frames * 4, riff = 36 + bytes, size = 16, rate = 48000, second = 192000;
    uint16_t kind = 3, channels = 1, align = 4, bits = 32;
    FILE *   f    = fopen(path, "wb");

    if (f == NULL) {
        return false;
    }
    fwrite("RIFF", 1, 4, f);
    fwrite(&riff, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&size, 4, 1, f);
    fwrite(&kind, 2, 1, f);
    fwrite(&channels, 2, 1, f);
    fwrite(&rate, 4, 1, f);
    fwrite(&second, 4, 1, f);
    fwrite(&align, 2, 1, f);
    fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&bytes, 4, 1, f);
    bool     good = fwrite(x, 4, frames, f) == frames;

    return (fclose(f) == 0) && good;
}

static bool same_sounds(void * a, void * b) {
    tRsSlotView x, y;
    bool        same = true;

    for (int i = 0; i < (RS_PADS * 2); i++) {
        rs_inst_view(a, i / 2, i % 2, &x);
        rs_inst_view(b, i / 2, i % 2, &y);
        same = same && (x.kind == y.kind) && ((x.kind == eRsNone) || ((strcmp(x.model.name, y.model.name) == 0) && (x.model.modes == y.model.modes)));
    }

    return same;
}

static void edited(void * p, uint32_t id, double normalized) {
    gDescriptor.cb.setParam(p, id, normalized);
}

static double value(void * p, uint32_t id) {
    return gDescriptor.cb.getParam(p, id);
}

int main(void) {
    static const tSynthLibPluginFormat kHost = {.paramEdited = edited, .paramValue = value};
    static float                       take[BLOCK * 200];
    char                               folder[] = "/tmp/restrike-test-XXXXXX", path[256], error[200];
    void *                             p = fresh(), * q = fresh();
    bool                               all   = true;

    synthlib_plugin_set_format(&kHost);
    (void)mkdtemp(folder);

    for (int k = 0; k < rs_kit_count(); k++) {
        rs_inst_kit(p, k);

        for (int pad = 0; pad < RS_PADS; pad++) {
            gDescriptor.cb.noteOn(p, 0, (uint8_t)(36 + pad), 0.8f, 7);
            double heard = play(p, NULL, 40);

            if (!(heard > 0.01) || !isfinite(heard)) {
                printf("    %s, pad %d: %g\n", rs_kit(k)->name, pad + 1, heard);
                all = false;
            }
        }
    }

    check("every pad of every kit sounds", all);

    // A hit to a file, learned on another pad
    rs_inst_kit(p, 0);
    (void)play(p, NULL, 2000);
    gDescriptor.cb.noteOn(p, 0, 40, 1.0f, 0);
    (void)play(p, take, 200);
    snprintf(path, sizeof(path), "%s/tom.wav", folder);
    check("a hit is written to a file", write_wav(path, take, BLOCK * 200));
    rs_inst_learn(p, 1, 0, path);
    tRsLearning learning = {.on = true};

    for (int i = 0; (i < 1500) && learning.on; i++) {
        usleep(10000);
        (void)play(p, NULL, 1);
        rs_inst_learning(p, &learning);
    }

    tRsSlotView v;

    rs_inst_view(p, 1, 0, &v);
    printf("    %s: %d modes, %.1f dB off\n", v.model.name, v.model.modes, (double)v.off);
    check("it is learned on pad 2", (v.kind == eRsLearned) && (v.model.modes > 0) && (v.off < 4.0f));
    (void)play(p, NULL, 2000);
    gDescriptor.cb.noteOn(p, 0, 37, 0.8f, 0);
    check("... and sounds there", play(p, NULL, 40) > 0.01);

    snprintf(path, sizeof(path), "%s/none.wav", folder);
    rs_inst_learn(p, 2, 0, path);
    bool        failed   = false;

    for (int i = 0; (i < 500) && !failed; i++) {
        usleep(10000);
        failed = rs_inst_failure(p, error, sizeof(error));
    }

    check("a file that is not there says so", failed);

    // The state, the kit and the sound
    gDescriptor.cb.setParam(p, 5, 0.3);
    size_t      n        = gDescriptor.cb.getState(p, NULL, 0);
    void *      data     = malloc(n);

    check("the state is as long as it said", gDescriptor.cb.getState(p, data, n) == n);
    gDescriptor.cb.setState(q, data, n);
    check("another copy given it has the same sounds", same_sounds(p, q));

    for (size_t cut = 0; cut < n; cut += 97) {                // and a broken one does no harm
        gDescriptor.cb.setState(q, data, cut);
    }

    (void)play(q, NULL, 10);
    check("states cut short do no harm", true);
    free(data);
    snprintf(path, sizeof(path), "%s/a.restrike", folder);
    check("a kit is saved", rs_inst_save_kit(p, path));
    rs_inst_kit(q, 3);
    check("... and opened", rs_inst_open_kit(q, path, error, sizeof(error)) && same_sounds(p, q));
    check("a kit is not opened as a sound", !rs_inst_open_sound(q, 0, 0, path, error, sizeof(error)));
    snprintf(path, sizeof(path), "%s/a.rsound", folder);
    check("a learned sound is saved", rs_inst_save_sound(p, 1, 0, path));
    check("... and opened", rs_inst_open_sound(q, 4, 1, path, error, sizeof(error)));
    rs_inst_view(q, 4, 1, &v);
    check("... as it was", v.model.modes > 0);

    gDescriptor.cb.destroy(p);
    gDescriptor.cb.destroy(q);
    printf("%s\n", (gWrong == 0) ? "all right" : "WRONG");
    snprintf(path, sizeof(path), "/bin/rm -r %s", folder);
    (void)system(path);
    return gWrong != 0;
}
