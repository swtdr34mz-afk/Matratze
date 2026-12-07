/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* A preset played like Tom's reference takes (tools for tuning the sound against them):
 *   render_preset <preset index> "<extra id=value ...>" <out.wav> [seconds]
 * A low root (F1) held under slow chords moving in the low mids (A2 .. D4), overlapping, legato. */
#include "../dsp/matratze.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define SR 48000
int main(int argc, char **argv)
{
    if (argc < 4) return 1;
    int pi = atoi(argv[1]);
    int secs = argc > 4 ? atoi(argv[4]) : 24;
    char text[4096];
    snprintf(text, sizeof(text), "%s %s", pi >= 0 && pi < mz_npresets ? mz_presets[pi].text : "", argv[2]);
    mz_t *m = mz_new(SR);
    float v[MZ_NPARAM]; mz_cable c[32];
    int nc = mz_preset_parse(text, v, c, 32);
    for (int p = 0; p < MZ_NPARAM; p++) mz_set_param(m, p, v[p]);
    mz_patch pt; mz_patch_build(&pt, c, nc); mz_set_patch(m, &pt);
    int N = SR * secs;
    float *l = calloc(N, 4), *r = calloc(N, 4);
    static const int chords[4][4] = { { 50, 57, 60, 64 }, { 50, 55, 59, 62 }, { 48, 53, 57, 60 }, { 47, 52, 55, 59 } };
    static const int roots[4] = { 29, 31, 29, 28 };
    int blk = 256, cur = -1;
    for (int t = 0; t < N; t += blk) {
        int bar = (int)((double)t / SR / 4.0);   /* a chord every 4 s, overlapping by a little */
        if (bar != cur && bar * 4 * SR < N - SR * 3) {
            if (cur >= 0) { for (int k = 0; k < 4; k++) mz_note_off(m, chords[cur % 4][k]); mz_note_off(m, roots[cur % 4]); }
            cur = bar;
            mz_note_on(m, roots[cur % 4], 96);
            for (int k = 0; k < 4; k++) mz_note_on(m, chords[cur % 4][k], 80 + k * 4);
        }
        if (t >= N - SR * 3 && cur >= 0) { for (int k = 0; k < 4; k++) mz_note_off(m, chords[cur % 4][k]); mz_note_off(m, roots[cur % 4]); cur = 1000; }
        mz_render(m, l + t, r + t, N - t < blk ? N - t : blk);
    }
    FILE *f = fopen(argv[3], "wb");
    int bytes = N * 4, riff = 36 + bytes;
    unsigned char h[44] = { 'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,0x80,0xbb,0,0,0,0xee,2,0,4,0,16,0,'d','a','t','a',0,0,0,0 };
    memcpy(h + 4, &riff, 4); memcpy(h + 40, &bytes, 4); fwrite(h, 1, 44, f);
    for (int i = 0; i < N; i++) { short s[2] = { (short)lrintf(fmaxf(-1, fminf(1, l[i])) * 32767), (short)lrintf(fmaxf(-1, fminf(1, r[i])) * 32767) }; fwrite(s, 2, 2, f); }
    fclose(f);
    return 0;
}
