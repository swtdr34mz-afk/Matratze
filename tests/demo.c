/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The engine's tests: long envelopes really last (release at full: a second after the key the note still sounds),
 * every factory sound is silent by itself, sounds when played, stays clean (no NaN, no clipping) and is deep, dark and
 * wide (its correlation and its energy above 4 kHz printed); the filters self-oscillate; CC 74 leaves the CUTOFF knob
 * free; the cables (a mult, a splitter) sum what is plugged in; LOW SPLIT sends the low notes to the bass voice; the
 * paraphonic modes spread the notes over the VCOs; REC records; the delay runs away at full feedback; POLY 8's CPU.
 * Each sound written as a WAV (tests/out).
 *   cc -O2 -o demo demo.c ../dsp/matratze.c ../dsp/params.c ../dsp/patch.c ../dsp/presets.c -lm */
#include "../dsp/matratze.h"
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 48000
static int fails = 0;
static void check(int ok, const char *what)
{
    printf("  [%s] %s\n", ok ? " ok " : "FAIL", what);
    if (!ok) fails++;
}

static void wav(const char *path, const float *l, const float *r, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    unsigned char h[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0,
                            0x80, 0xbb, 0, 0, 0, 0xee, 2, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    int riff = 36 + bytes;
    memcpy(h + 4, &riff, 4);
    memcpy(h + 40, &bytes, 4);
    fwrite(h, 1, 44, f);
    for (int i = 0; i < n; i++) {
        short s[2] = { (short)lrintf(fmaxf(-1, fminf(1, l[i])) * 32767.0f), (short)lrintf(fmaxf(-1, fminf(1, r[i])) * 32767.0f) };
        fwrite(s, 2, 2, f);
    }
    fclose(f);
}

static mz_t *with_preset(int i)
{
    mz_t *m = mz_new(SR);
    float v[MZ_NPARAM];
    mz_cable c[32];
    int nc = mz_preset_parse(i < 0 ? "" : mz_presets[i].text, v, c, 32);
    for (int p = 0; p < MZ_NPARAM; p++) mz_set_param(m, p, v[p]);
    mz_patch pt;
    mz_patch_build(&pt, c, nc);
    mz_set_patch(m, &pt);
    return m;
}
static mz_t *with_text(const char *t)
{
    mz_t *m = mz_new(SR);
    float v[MZ_NPARAM];
    mz_cable c[32];
    int nc = mz_preset_parse(t, v, c, 32);
    for (int p = 0; p < MZ_NPARAM; p++) mz_set_param(m, p, v[p]);
    mz_patch pt;
    mz_patch_build(&pt, c, nc);
    mz_set_patch(m, &pt);
    return m;
}

static void render(mz_t *m, float *l, float *r, int n)
{
    for (int i = 0; i < n; i += 256) mz_render(m, l + i, r + i, n - i < 256 ? n - i : 256);
}
static float rms(const float *x, int n)
{
    double s = 0;
    for (int i = 0; i < n; i++) s += (double)x[i] * x[i];
    return (float)sqrt(s / (n > 0 ? n : 1));
}
static float peak(const float *x, int n)
{
    float p = 0;
    for (int i = 0; i < n; i++) p = fmaxf(p, fabsf(x[i]));
    return p;
}
static int allFinite(const float *x, int n)
{
    for (int i = 0; i < n; i++)
        if (!isfinite(x[i])) return 0;
    return 1;
}
static float corr(const float *a, const float *b, int n)
{
    double ab = 0, aa = 0, bb = 0;
    for (int i = 0; i < n; i++) ab += (double)a[i] * b[i], aa += (double)a[i] * a[i], bb += (double)b[i] * b[i];
    return (float)(ab / sqrt(aa * bb + 1e-20));
}
/* the share of the energy above 4 kHz (a simple high-pass: two one-poles) */
static float tone(const float *x, int n, float hz)   /* the level of one frequency (Goertzel) */
{
    float w = 2.0f * 3.14159265f * hz / SR, cf = 2.0f * cosf(w), s1 = 0, s2 = 0;
    for (int i = 0; i < n; i++) { float s0 = x[i] + cf * s1 - s2; s2 = s1; s1 = s0; }
    return sqrtf(s1 * s1 + s2 * s2 - cf * s1 * s2) / (float)n;
}
static float hfShare(const float *x, int n)
{
    double all = 0, hi = 0;
    float lp1 = 0, lp2 = 0;
    float a = 1.0f - expf(-6.2831853f * 4000.0f / SR);
    for (int i = 0; i < n; i++) {
        lp1 += (x[i] - lp1) * a;
        lp2 += (lp1 - lp2) * a;
        float h = x[i] - lp2;
        all += (double)x[i] * x[i];
        hi += (double)h * h;
    }
    return (float)(hi / (all + 1e-20));
}

int main(void)
{
    const int N = SR * 6;
    float *l = calloc(N, sizeof(float)), *r = calloc(N, sizeof(float));
    if (system("mkdir -p out") != 0) return 2;

    check(mz_params[P_SPLIT_KEY].def == 60.0f, "the split point starts at C3 (MIDI 60)");
    check(mz_params[P_WIDE].def == 0.0f, "WIDE VOICES starts at 0");
    {   /* a preset reads the same under a language with a comma for decimals (Polish, German ...) */
        const char *t = "cutoff=0.75 cutoffAmt=0.25";
        float a[MZ_NPARAM], b[MZ_NPARAM];
        mz_cable cb[4];
        const char *comma[] = {"pl_PL.UTF-8", "de_DE.UTF-8", "fr_FR.UTF-8"};
        for (int i = 0; i < 3; i++)
            if (setlocale(LC_ALL, comma[i])) {
                setlocale(LC_ALL, "C");
                memset(a, 0, sizeof a); mz_preset_parse(t, a, cb, 4);
                setlocale(LC_ALL, comma[i]);
                memset(b, 0, sizeof b); mz_preset_parse(t, b, cb, 4);
                setlocale(LC_ALL, "C");
                check(memcmp(a, b, sizeof a) == 0, "presets read the same under a comma language");
                break;
            }
    }
    printf("envelopes\n");
    {
        mz_t *m = with_text("eg2Release=1 eg1Release=1 eg2Attack=0 vcaMode=0 voiceMode=0");
        mz_note_on(m, 48, 100);
        render(m, l, r, SR / 2);
        mz_note_off(m, 48);
        render(m, l, r, SR);   /* a second after the key */
        float after = rms(l + SR - SR / 10, SR / 10);
        check(after > 0.01f, "release at full: a second after the key the note still sounds");
        mz_free(m);
        m = with_text("eg2Attack=1 eg1Attack=1 vcaMode=0 voiceMode=0");
        mz_note_on(m, 48, 100);
        render(m, l, r, SR);
        float a1 = rms(l + SR - SR / 20, SR / 20);
        render(m, l, r, SR * 4);
        float a5 = rms(l + SR * 4 - SR / 20, SR / 20);
        check(a5 > a1 * 2.0f && a1 > 0.0001f, "attack at full: after 1 s still rising, after 5 s much louder");
        mz_free(m);
        m = with_text("eg2Decay=0.3 eg2Sustain=0 eg2Attack=0 vcaMode=0 voiceMode=0");
        mz_note_on(m, 48, 100);
        render(m, l, r, SR);
        check(rms(l + SR / 2, SR / 10) < 0.001f, "sustain at zero: a short decay dies away while the key is held");
        mz_free(m);
    }

    {   /* 10.12.: the factory is the INIT PATCH and three SIGNATURE sounds; the old bank stays as mz_legacy */
        int nsig = 0;
        for (int i = 0; i < mz_npresets; i++) nsig += strcmp(mz_preset_folder(i), "SIGNATURE") == 0;
        check(mz_npresets == 4 && nsig == 3 && strcmp(mz_presets[0].name, "INIT PATCH") == 0 && mz_nlegacy == 11,
              "presets: INIT PATCH + 3 SIGNATURE, the old bank kept");
    }
    printf("the factory sounds\n");
    for (int i = 0; i < mz_npresets; i++) {
        mz_t *m = with_preset(i);
        render(m, l, r, SR);
        float idle = fmaxf(rms(l, SR), rms(r, SR));
        /* a low chord (around 43-55 Hz the root), then a line */
        static const int CH[4] = { 31, 43, 50, 55 }, LINE[6] = { 31, 38, 43, 46, 43, 38 };
        int blk = 256;
        for (int t = 0; t < N; t += blk) {
            if (t == 0) for (int k = 0; k < 4; k++) mz_note_on(m, CH[k], 100);
            if (t == SR * 3 - (SR * 3) % blk) for (int k = 0; k < 4; k++) mz_note_off(m, CH[k]);
            for (int k = 0; k < 6; k++) {
                int on = SR * 3 + k * SR / 3, off = on + SR / 4;
                if (t <= on && on < t + blk) mz_note_on(m, LINE[k], 90);
                if (t <= off && off < t + blk) mz_note_off(m, LINE[k]);
            }
            mz_render(m, l + t, r + t, N - t < blk ? N - t : blk);
        }
        char path[128], what[160];
        snprintf(path, sizeof(path), "out/%02d %s.wav", i + 1, mz_presets[i].name);
        wav(path, l, r, N);
        float pk = fmaxf(peak(l, N), peak(r, N)), lv = rms(l, SR * 3);
        float c = corr(l + SR / 2, r + SR / 2, SR * 2), hf = hfShare(l + SR / 2, SR * 2);
        printf("    %-18s level %.3f  peak %.2f  L/R corr %.2f  above 4 kHz %.4f %%\n", mz_presets[i].name, lv, pk, c, hf * 100.0f);
        snprintf(what, sizeof(what), "%s: silent by itself, sounds when played, clean", mz_presets[i].name);
        check(idle < 1e-5f && lv > 0.02f && pk < 0.99f && allFinite(l, N) && allFinite(r, N), what);
        if (strcmp(mz_presets[i].name, "INIT PATCH") != 0) {
            snprintf(what, sizeof(what), "%s: as dark as the reference takes (MATR_1/2: 3.3 %% above 4 kHz by this measure), wide", mz_presets[i].name);
            check(hf < 0.035f && c < 0.95f, what);   /* (WIDE VOICES at 0: the width from the stereo filter and the delay alone) */
        }
        if (strcmp(mz_presets[i].name, "BETTKANTE BASS") == 0)   /* 7.12.: the bass was too narrow */
            check(c < 0.7f, "BETTKANTE BASS: wide, not a mono bass in the middle");
        mz_free(m);
    }

    printf("filters\n");
    {
        mz_t *m = with_text("mix1=0 mix2=0 mix3=0 mix4=0 res1=0.95 res2=0.95 cutoff=0.6 envAmt=0 vcaMode=0 voiceMode=0 eg2Sustain=1");
        mz_note_on(m, 60, 100);
        render(m, l, r, SR);
        check(rms(l + SR / 2, SR / 2) > 0.01f, "resonance near full: the filter sings by itself");
        mz_free(m);
        m = with_text("mix1=0 mix2=0 mix3=0 mix4=0 res1=0.5 res2=0.5 cutoff=0.6 envAmt=0 vcaMode=0 voiceMode=0 eg2Sustain=1");
        mz_note_on(m, 60, 100);
        render(m, l, r, SR);
        check(rms(l + SR / 2, SR / 2) < 0.001f, "resonance at noon: no self-oscillation");
        mz_free(m);
        /* CC 74 moves the cutoff around the knob; the knob still works */
        float a, b;
        m = with_text("cutoff=0.3 res1=0 res2=0 envAmt=0 voiceMode=0 eg2Sustain=1");
        mz_cc74(m, 0.9f);
        mz_note_on(m, 48, 100);
        render(m, l, r, SR);
        a = hfShare(l + SR / 2, SR / 2);
        mz_set_param(m, P_CUTOFF, 0.8f);
        render(m, l, r, SR);
        b = hfShare(l + SR / 2, SR / 2);
        check(b > a * 1.5f, "CC 74 set: the CUTOFF knob still opens the filter");
        mz_free(m);
    }

    printf("cables\n");
    {
        mz_patch p;
        mz_cable c[4] = { { J_LFO_WAVE_OUT, J_MULT1_A }, { J_LFO2_TRI_OUT, J_MULT1_B }, { J_MULT1_C, J_CUTOFF1_IN }, { J_OSC1_OUT, J_MULT2_A } };
        mz_patch_build(&p, c, 4);
        check(p.patched[J_CUTOFF1_IN] && p.nsrc[J_CUTOFF1_IN] == 2, "a mult: two outputs into it reach the input summed");
        check(!p.patched[J_CUTOFF2_IN], "an unpatched input keeps its normal");
        mz_cable h[4] = { { J_OSC1_OUT, (short)mz_hub_node(3, 0) }, { (short)mz_hub_node(3, 2), J_VCF2_IN },
                          { (short)mz_hub_node(3, 5), J_OSC2_FM }, { (short)mz_hub_node(4, 1), J_VCA1_CV } };
        mz_patch_build(&p, h, 4);
        check(p.nsrc[J_VCF2_IN] == 1 && p.src[J_VCF2_IN][0] == J_OSC1_OUT && p.nsrc[J_OSC2_FM] == 1, "a splitter: one output to several inputs");
        check(p.patched[J_VCA1_CV] && p.nsrc[J_VCA1_CV] == 0, "a cable from an empty splitter: the input is patched with nothing");
        /* ring modulation through an attenuator's CV IN */
        mz_t *m = with_preset(7);
        mz_note_on(m, 43, 100);
        render(m, l, r, SR);
        check(rms(l, SR) > 0.01f && allFinite(l, SR), "RING DER NACHT (patched): sounds");
        mz_free(m);
        /* an envelope that loops itself: ENV END OUT into its TRIGGER IN */
        m = with_text("vcaMode=0 voiceMode=0 eg2Attack=0.1 eg2Decay=0.1 eg2Sustain=0 eg2Release=0.2 cable=eg2End>eg2TrigIn");
        mz_note_on(m, 48, 100);
        render(m, l, r, SR / 20);
        mz_note_off(m, 48);
        render(m, l, r, SR * 2);
        check(rms(l + SR, SR) > 0.005f, "ENV END OUT into TRIGGER IN: the envelope loops on after the key");
        mz_free(m);
        /* ENV END OUT is a gate while its envelope rests (as on the original): the filter EG's end holds the amp EG open */
        m = with_text("vcaMode=0 voiceMode=0 eg1Attack=0.01 eg1Decay=0.05 eg1Sustain=0 eg1Release=0.05 eg2Sustain=0.8 eg2Release=0.05 cable=eg1End>eg2TrigIn");
        mz_note_on(m, 48, 100);
        render(m, l, r, SR / 10);
        mz_note_off(m, 48);
        render(m, l, r, SR * 2);
        check(rms(l + SR, SR) > 0.005f, "ENV END OUT is a gate: filter EG's end into the amp EG's TRIGGER IN holds it open");
        mz_free(m);
        /* ATTENUATOR 2's INPUT: +8 V like the others, not attenuator 1's output */
        {
            mz_t *a = with_text("att1=0 att2=1 cable=att2Out>cutoff1In"), *b2 = with_text("att1=0 att2=0 cable=att2Out>cutoff1In");
            mz_note_on(a, 48, 100); mz_note_on(b2, 48, 100);
            render(a, l, r, SR / 4); float ea = rms(l, SR / 4);
            render(b2, l, r, SR / 4); float eb = rms(l, SR / 4);
            check(fabsf(ea - eb) > 1e-4f, "ATTENUATOR 2: its INPUT is +8 V by itself");
            mz_free(a); mz_free(b2);
        }
    }

    printf("voices\n");
    {   /* ROUND ROBIN: OFF - one note after another always on oscillator 1; ON - 1, 2, 3, 4 in turn. Each oscillator an
         * octave apart, so the pitch heard tells which one played */
        int got[2][5];
        for (int mode = 0; mode < 2; mode++) {
            char t[200];
            snprintf(t, sizeof t, "voiceMode=2 roundRobin=%d osc1Oct=0 osc2Oct=1 osc3Oct=2 osc4Oct=3 osc1Wave=0 osc2Wave=0 osc3Wave=0 "
                     "osc4Wave=0 mix1=0.5 mix2=0.5 mix3=0.5 mix4=0.5 cutoff=1 eg2Sustain=1 drift=0 dlyMix=0", mode);
            mz_t *m = with_text(t);
            for (int k = 0; k < 5; k++) {
                mz_note_on(m, 48, 100);
                render(m, l, r, SR / 5);
                float f0 = 440.0f * powf(2.0f, (48 - 69 - 12) / 12.0f), best = 0.0f;
                got[mode][k] = -1;
                for (int o = 0; o < 4; o++) {
                    float lv = tone(l + SR / 10, SR / 10, f0 * (float)(1 << o));
                    if (lv > best) best = lv, got[mode][k] = o;
                }
                mz_note_off(m, 48);
                render(m, l, r, SR / 2);
            }
            mz_free(m);
        }
        printf("    round robin OFF: %d %d %d %d %d, ON: %d %d %d %d %d\n", got[0][0], got[0][1], got[0][2], got[0][3], got[0][4],
               got[1][0], got[1][1], got[1][2], got[1][3], got[1][4]);
        check(got[0][0] == got[0][1] && got[0][1] == got[0][2] && got[0][2] == got[0][3], "ROUND ROBIN OFF: single notes always on the same oscillator");
        check(got[1][0] != got[1][1] && got[1][1] != got[1][2] && got[1][2] != got[1][3] && got[1][0] == got[1][4],
              "ROUND ROBIN ON: single notes go round the four oscillators");
    }
    {   /* PARA 4 like the hardware: hold a bass, play a melody above it - each key its own VCO */
        mz_t *m = with_text("voiceMode=2 osc1Oct=1 osc2Oct=1 osc3Oct=1 osc4Oct=1 osc1Wave=1 osc2Wave=1 osc3Wave=1 osc4Wave=1 "
                            "mix1=0.5 mix2=0.5 mix3=0.5 mix4=0.5 cutoff=1 eg1Sustain=1 eg2Sustain=1 eg2Release=0.6 drift=0 "
                            "osc2Freq=0 osc3Freq=0 osc4Freq=0");
        float hiHz = 440.0f * powf(2.0f, (73 - 69) / 12.0f);
        mz_note_on(m, 36, 100);
        render(m, l, r, SR / 2);
        float bassOnly = rms(l + SR / 4, SR / 4);
        mz_note_on(m, 73, 100);
        render(m, l, r, SR / 2);
        float both = tone(l + SR / 4, SR / 4, hiHz);
        mz_note_off(m, 73);
        render(m, l, r, SR / 2);
        float after = tone(l + SR / 4, SR / 4, hiHz);
        check(both > 0.0f && after < both * 0.05f, "PARA 4: a released melody note stops while the bass is held (no note left ringing)");
        float bassAgain = rms(l + SR / 4, SR / 4);
        check(fabsf(bassAgain - bassOnly) < bassOnly * 0.25f, "PARA 4: the held bass alone sounds the same before and after (free VCOs are silent)");
        mz_note_off(m, 36);
        render(m, l, r, SR / 8);
        check(rms(l, SR / 8) > bassOnly * 0.2f, "PARA 4: after the last key the notes fade with the envelope's release");
        mz_free(m);
        /* the bass alone: one VCO, not four in unison (quiet mixer, no saturation in the way) */
        float lv[2];
        for (int k = 0; k < 2; k++) {
            mz_t *u = with_text(k ? "voiceMode=0 mix1=0.15 mix2=0.15 mix3=0.15 mix4=0.15 cutoff=1 eg2Sustain=1 drift=0"
                                  : "voiceMode=2 mix1=0.15 mix2=0.15 mix3=0.15 mix4=0.15 cutoff=1 eg2Sustain=1 drift=0");
            mz_note_on(u, 36, 100);
            render(u, l, r, SR / 2);
            lv[k] = rms(l + SR / 4, SR / 4);
            mz_free(u);
        }
        float bassOne = lv[0], mono = lv[1];

        check(bassOne < mono * 0.75f, "PARA 4: one key held sounds one VCO (MONO: all four)");
    }
    {
        mz_t *m = with_text("voiceMode=4 split=1 splitKey=48 splitLevel=1 eg2Sustain=1");
        mz_note_on(m, 36, 100);
        render(m, l, r, SR / 2);
        mz_ui ui;
        mz_get_ui(m, &ui);
        float poly = 0;
        for (int k = 0; k < 8; k++) poly += ui.voiceLevel[k];
        check(rms(l, SR / 2) > 0.01f && poly < 0.01f, "LOW SPLIT: a low note plays the bass voice, no poly voice");
        mz_note_on(m, 60, 100);
        render(m, l, r, SR / 2);
        mz_get_ui(m, &ui);
        poly = 0;
        for (int k = 0; k < 8; k++) poly += ui.voiceLevel[k];
        check(poly > 0.05f, "LOW SPLIT: a note above the split plays a poly voice");
        mz_free(m);
        /* POLY 8: eight notes, eight voices; its CPU */
        m = with_preset(0);
        mz_set_param(m, P_VOICE_MODE, 4);   /* (the factory sounds play POLY 4) */
        for (int k = 0; k < 8; k++) mz_note_on(m, 36 + k * 5, 100);
        clock_t t0 = clock();
        int secs = 10;
        for (int s = 0; s < secs; s++) render(m, l, r, SR);
        double cpu = (double)(clock() - t0) / CLOCKS_PER_SEC / secs * 100.0;
        mz_get_ui(m, &ui);
        int lit = 0;
        for (int k = 0; k < 8; k++) lit += ui.voiceLevel[k] > 0.05f;
        printf("    POLY 8, eight notes: %.1f %% of one core\n", cpu);
        check(lit == 8, "POLY 8: eight notes sound in eight voices");
        check(cpu < 60.0, "POLY 8: well inside real time");
        mz_free(m);
        /* PARA 4: four notes spread over the four VCOs */
        m = with_text("voiceMode=2 mix3=0.5 mix4=0.5");
        for (int k = 0; k < 4; k++) mz_note_on(m, 48 + k * 4, 100);
        render(m, l, r, SR / 2);
        check(rms(l, SR / 2) > 0.01f, "PARA 4: a chord through one filter pair");
        mz_free(m);
    }

    printf("arp, seq, delay\n");
    {
        mz_t *m = with_text("voiceMode=4 arpMode=2 eg2Sustain=1");
        mz_note_on(m, 48, 100); mz_note_off(m, 48);
        mz_note_on(m, 55, 100); mz_note_off(m, 55);
        mz_seq_rest(m);
        mz_note_on(m, 60, 100); mz_note_off(m, 60);
        mz_seq_tie(m);
        mz_seq *q = mz_sequence(m, 0, 0);
        check(q->len == 5 && q->note[0] == 48 && q->note[2] == -1 && q->tie[3], "REC: notes, a rest and a tie recorded");
        mz_set_param(m, P_ARP_MODE, 1);
        mz_set_param(m, P_PLAY, 1);
        render(m, l, r, SR * 2);
        check(rms(l, SR * 2) > 0.005f, "SEQ + PLAY: the sequence plays by itself");
        mz_free(m);
        m = with_text("voiceMode=4 play=1 arpRate=0.8 eg2Sustain=1");
        mz_note_on(m, 48, 100);
        mz_note_on(m, 52, 100);
        render(m, l, r, SR);
        check(rms(l, SR) > 0.005f, "ARP + PLAY: held notes arpeggiated");
        mz_free(m);
        m = with_text("voiceMode=0 dlyFeedback=0.95 dlyMix=0.6 eg2Release=0.1");
        mz_note_on(m, 48, 100);
        render(m, l, r, SR / 4);
        mz_note_off(m, 48);
        render(m, l, r, SR * 4);
        check(rms(l + SR * 3, SR) > 0.002f && allFinite(l, SR * 4) && peak(l, SR * 4) < 0.99f, "delay at high feedback: runs away, stays within bounds");
        mz_free(m);
    }

    printf("fuzz\n");
    {
        /* every parameter at random, notes in between, a random patch now and then (as a host's fuzz test does) */
        srand(7);
        mz_t *m = mz_new(SR);
        int ok = 1;
        float loudest = 0.0f;
        for (int round = 0; round < 400; round++) {
            for (int k = 0; k < 6; k++) {
                int p = rand() % MZ_NPARAM;
                mz_set_param(m, p, mz_params[p].lo + (mz_params[p].hi - mz_params[p].lo) * (float)rand() / (float)RAND_MAX);
            }
            if (round % 25 == 0) {
                mz_cable c[8];
                for (int k = 0; k < 8; k++) c[k].a = (short)(rand() % MZ_NNODE), c[k].b = (short)(rand() % MZ_NNODE);
                mz_patch pt;
                mz_patch_build(&pt, c, 8);
                mz_set_patch(m, &pt);
            }
            int n = rand() % 128;
            if (rand() % 2) mz_note_on(m, n, 1 + rand() % 127);
            else mz_note_off(m, n);
            if (rand() % 7 == 0) mz_seq_rest(m), mz_seq_tie(m), mz_seq_ratchet(m), mz_tap(m);
            mz_render(m, l, r, 1 + rand() % 700);
            int len = 64;
            ok &= allFinite(l, len) && allFinite(r, len);
            loudest = fmaxf(loudest, fmaxf(peak(l, len), peak(r, len)));
        }
        check(ok, "fuzz: random parameters, notes and cables - no crash, no NaN");
        printf("    loudest peak in the fuzz: %.3f\n", loudest);
        check(loudest <= 0.71f, "ear guard: no patch gets louder than -3 dBFS");
        mz_free(m);
    }

    {   /* every patch there is with one cable: each output into each input, a note played - nothing breaks, nothing too loud */
        int nOut = 0, nIn = 0, bad = 0;
        float worst = 0.0f;
        for (int a = 0; a < MZ_NJACK; a++) nOut += mz_jacks[a].dir == 'O', nIn += mz_jacks[a].dir != 'O';
        for (int a = 0; a < MZ_NJACK; a++) {
            if (mz_jacks[a].dir != 'O') continue;
            for (int b = 0; b < MZ_NJACK; b++) {
                if (mz_jacks[b].dir == 'O') continue;
                mz_t *m = with_text("res1=0.9 res2=0.9 volume=1 eg2Sustain=1 dlyFeedback=0.9 dlyMix=0.5");
                mz_cable c = { (short)a, (short)b };
                mz_patch pt;
                mz_patch_build(&pt, &c, 1);
                mz_set_patch(m, &pt);
                mz_note_on(m, 48, 127);
                render(m, l, r, SR / 20);
                mz_note_on(m, 96, 127);
                render(m, l + SR / 20, r + SR / 20, SR / 20);
                int n = SR / 10;
                if (!allFinite(l, n) || !allFinite(r, n)) bad++;
                worst = fmaxf(worst, fmaxf(peak(l, n), peak(r, n)));
                mz_free(m);
            }
        }
        printf("    %d outputs x %d inputs: loudest peak %.3f\n", nOut, nIn, worst);
        check(bad == 0 && worst <= 0.71f, "every single-cable patch: finite and under -3 dBFS");
    }
    {   /* the ear guard: a screaming patch - both filters self-oscillating at the top, the oscillators FM-ing each other */
        mz_t *m = with_text("cutoff=1 res1=1 res2=1 envAmt=1 volume=1 mix1=1 mix2=1 mix3=1 mix4=1 osc1Oct=3 osc2Oct=3 osc3Oct=3 osc4Oct=3 "
                            "eg2Sustain=1 dlyFeedback=1 dlyMix=1 cable=osc2Out>osc1Fm cable=osc1Out>osc2Fm cable=osc3Out>cutoff1In");
        mz_note_on(m, 108, 127);
        mz_note_on(m, 101, 127);
        render(m, l, r, SR * 3);
        float hfLevel = rms(l + SR, SR * 2) * sqrtf(hfShare(l + SR, SR * 2));
        printf("    screaming patch: peak %.3f, highs %.3f\n", peak(l, SR * 3), hfLevel);
        check(allFinite(l, SR * 3) && peak(l, SR * 3) <= 0.71f && hfLevel < 0.2f, "ear guard: a screaming patch stays under -3 dBFS, its highs held down");
        mz_free(m);
    }
    {   /* VCM: off = the sound as before; on = the voices differ, and the same voice sounds the same again */
        const int M = SR / 2;
        float *o[3], *rr = calloc((size_t)M, sizeof(float));
        for (int k = 0; k < 3; k++) {
            o[k] = calloc((size_t)M, sizeof(float));
            mz_t *w = mz_new(SR);
            mz_vcm(w, k ? 1.0f : 0.0f);
            mz_note_on(w, 60, 100); mz_note_on(w, 64, 100); mz_note_on(w, 67, 100);
            for (int i = 0; i < M; i += 256) mz_render(w, o[k] + i, rr + i, M - i < 256 ? M - i : 256);
            mz_free(w);
        }
        double d1 = 0, d2 = 0;
        for (int i = 0; i < M; i++) { d1 += fabs((double)o[0][i] - o[1][i]); d2 += fabs((double)o[1][i] - o[2][i]); }
        printf("    VCM: off vs on %.3f, on vs on again %.6f\n", d1, d2);
        check(d1 > 0.5 && d2 == 0.0, "VCM: on changes the voices, the same each time");
        for (int k = 0; k < 3; k++) free(o[k]);
        free(rr);
    }
    printf("\n%s (%d failed)\n", fails ? "FAILED" : "all passed", fails);
    free(l);
    free(r);
    return fails ? 1 : 0;
}
