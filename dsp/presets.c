/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The factory sounds: deep, dark and wide - stereo filters pulled apart with SPACING, the VCAs split, the delay a
 * little behind. None of them plays by itself (no DRONE, no PLAY). Each: the parameters that differ from the
 * defaults (params.h) and the cables ("cable=from>to", the jacks' ids from jacks.h). */
#include "matratze.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Reads a number like "0.75", "-12", "1e-3" with a '.' always - unlike atof, whatever the
   system's language (with a comma locale such as Polish, atof("0.75") gives 0). */
static double swtd_num(const char *s)
{
    double sign = 1.0, v = 0.0, scale = 1.0;
    while (*s == ' ') s++;
    if (*s == '-') { sign = -1.0; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') v = v * 10.0 + (*s++ - '0');
    if (*s == '.' || *s == ',') {
        s++;
        while (*s >= '0' && *s <= '9') { scale *= 0.1; v += (*s++ - '0') * scale; }
    }
    if (*s == 'e' || *s == 'E') {
        int es = 1, e = 0;
        s++;
        if (*s == '-') { es = -1; s++; } else if (*s == '+') s++;
        while (*s >= '0' && *s <= '9') e = e * 10 + (*s++ - '0');
        while (e-- > 0) v = es > 0 ? v * 10.0 : v / 10.0;
    }
    return sign * v;
}


const mz_preset mz_legacy[] = {
    { "DEEP MATRON",
      "voiceMode=3 osc1Oct=0 osc2Oct=1 osc3Oct=2 osc4Oct=1 osc1Wave=1 osc2Wave=1 osc3Wave=2 osc4Wave=2 osc2Freq=0.14 "
      "osc3Freq=-0.06 osc4Freq=0.05 mix1=0.35 mix2=0.56 mix3=0.25 mix4=0.36 cutoff=0.55 res1=0.57 res2=0.45 "
      "filterMode=1 spacing=0.3 envAmt=0.21 kbTrack=0.41 eg1Attack=0.7 eg1Decay=0.62 eg1Sustain=0.45 eg1Release=0.62 "
      "eg2Attack=0.72 eg2Decay=0.60 eg2Sustain=0.85 eg2Release=0.62 vcaMode=1 dlyTime=0.76 dlySpacing=0.49 "
      "dlyFeedback=0.4 dlyMix=0.16 wide=0 lfoRate=0.18 cutoffAmt=0.3 drift=0.45 modWheel=0.35"},
    { "FEDERKERN",
      "volume=0.85 voiceMode=3 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc1Wave=1 osc2Wave=2 osc3Wave=1 osc3Freq=0.12 mix1=0.45 mix2=0.45 "
      "mix3=0.38 mix4=0 cutoff=0.597 res1=0.5 res2=0.42 filterMode=1 spacing=0.32 envAmt=0.42 kbTrack=0.4 "
      "eg1Attack=0.02 eg1Decay=0.46 eg1Sustain=0.12 eg1Release=0.42 eg2Attack=0.02 eg2Decay=0.55 eg2Sustain=0.45 "
      "eg2Release=0.45 vcaMode=1 dlyTime=0.76 dlySpacing=-0.25 dlyFeedback=0.36 dlyMix=0.14 wide=0 lfoRate=0.18 "
      "drift=0.45" },
    { "KOPFKISSEN",
      "voiceMode=3 osc1Oct=1 osc2Oct=1 osc3Oct=2 osc4Oct=2 osc1Wave=1 osc2Wave=1 osc3Wave=1 osc4Wave=0 osc2Freq=0.15 "
      "osc4Freq=-0.04 mix1=0.68 mix2=0.31 mix3=0.05 mix4=0.01 cutoff=0.65 res1=0.44 res2=0.47 filterMode=1 "
      "spacing=-0.01 envAmt=0.06 kbTrack=0.31 eg1Attack=0.74 eg1Decay=0.65 eg1Sustain=0.55 eg1Release=0.68 "
      "eg2Attack=0.75 eg2Decay=0.60 eg2Sustain=0.90 eg2Release=0.70 vcaMode=1 dlyTime=0.76 dlySpacing=0.46 "
      "dlyFeedback=0.42 dlyMix=0.17 wide=0 lfoRate=0.18 cutoffAmt=0.3 modWheel=0.35 drift=0.45"},
    { "BETTKANTE BASS",
      "voiceMode=0 osc1Oct=0 osc2Oct=2 osc3Oct=2 osc4Oct=2 osc1Wave=1 osc2Wave=1 osc3Wave=0 osc4Wave=1 osc2Freq=0.1 "
      "mix1=0.71 mix2=0.52 mix3=0.45 mix4=0.49 cutoff=0.53 res1=0.74 res2=0.39 filterMode=1 spacing=-0.36 envAmt=0.15 "
      "kbTrack=0.55 eg1Attack=0.0 eg1Decay=0.44 eg1Sustain=0.20 eg1Release=0.30 eg2Attack=0.0 eg2Decay=0.50 "
      "eg2Sustain=0.80 eg2Release=0.28 vcaMode=0 glide=0.18 dlyMix=0.12 dlySpacing=0.46 dlyFeedback=0.2 velocity=0.5 "
      "lfoRate=0.18 dlyTime=0.76 drift=0.45 wide=0"},
    { "SCHLAFWANDLER",
      "voiceMode=3 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc4Oct=0 osc1Wave=2 osc2Wave=3 osc3Wave=2 osc4Wave=0 osc3Freq=0.15 "
      "mix1=0.3 mix2=0.51 mix3=0.45 mix4=0.2 cutoff=0.68 res1=0.48 res2=0.42 filterMode=1 spacing=-0.26 envAmt=0.15 "
      "eg1Attack=0.7 eg1Release=0.62 eg2Attack=0.72 eg2Sustain=0.85 eg2Release=0.64 vcaMode=1 lfoRate=0.18 lfoWave=5 "
      "pwAmt=0.55 cutoffAmt=0.35 modWheel=0.45 dlyTime=0.76 dlySpacing=0.28 dlyFeedback=0.45 dlyMix=0.16 wide=0 "
      "drift=0.45 kbTrack=0.49"},
    { "DAUNENDECKE",
      "voiceMode=3 osc1Oct=1 osc2Oct=1 osc3Oct=1 osc4Oct=0 osc1Wave=1 osc2Wave=1 osc3Wave=1 osc4Wave=0 osc2Freq=0.14 "
      "osc3Freq=-0.12 mix1=0.42 mix2=0.42 mix3=0.42 mix4=0.30 cutoff=0.639 res1=0.4 res2=0.42 filterMode=1 "
      "spacing=0.35 envAmt=0.10 eg1Attack=0.75 eg1Sustain=0.70 eg1Release=0.72 eg2Attack=0.75 eg2Sustain=0.95 "
      "eg2Release=0.74 vcaMode=1 dlyTime=0.76 dlySpacing=0.45 dlyFeedback=0.48 dlyMix=0.18 wide=0 lfoRate=0.18 "
      "pitchAmt=0.10 modWheel=0.3 drift=0.45 cutoffAmt=0.25" },
    { "TIEFSCHLAF SPLIT",
      "voiceMode=3 split=1 splitKey=48 splitOct=1 splitLevel=0.85 osc1Oct=0 osc2Oct=1 osc3Oct=2 osc4Oct=1 osc1Wave=1 "
      "osc2Wave=1 osc3Wave=1 osc4Wave=0 osc3Freq=0.13 mix1=0.61 mix2=0.31 mix3=0.56 mix4=0.36 cutoff=0.52 res1=0.59 "
      "res2=0.68 filterMode=1 spacing=-0.37 envAmt=0.29 eg1Attack=0.6 eg1Decay=0.55 eg1Sustain=0.40 eg1Release=0.58 "
      "eg2Attack=0.62 eg2Sustain=0.85 eg2Release=0.58 vcaMode=1 dlyTime=0.76 dlySpacing=0.28 dlyMix=0.15 wide=0 "
      "lfoRate=0.18 drift=0.45 kbTrack=0.52"},
    { "RING DER NACHT",
      "voiceMode=3 osc1Oct=1 osc2Oct=1 osc3Oct=2 osc4Oct=2 osc1Wave=1 osc2Wave=0 osc3Wave=1 osc4Wave=0 osc3Freq=7 "
      "osc4Freq=0.3 mix1=0.36 mix2=0.49 mix3=0.38 mix4=0.03 mixNoise=0.30 att1=0.85 cutoff=0.58 res1=0.46 res2=0.47 "
      "filterMode=1 spacing=0.36 envAmt=0.17 eg1Attack=0.25 eg1Decay=0.55 eg1Sustain=0.35 eg1Release=0.60 eg2Attack=0.6 "
      "eg2Sustain=0.80 eg2Release=0.60 vcaMode=1 dlyTime=0.76 dlySpacing=0.31 dlyFeedback=0.40 dlyMix=0.15 wide=0 "
      "lfoRate=0.18 drift=0.45 kbTrack=0.55 cable=osc3Out>att1In cable=osc4Out>att1Cv cable=att1Out>mixNoiseIn"},
    { "NEBELBANK",
      "voiceMode=3 osc1Oct=0 osc2Oct=1 osc3Oct=0 osc4Oct=2 osc1Wave=1 osc2Wave=1 osc3Wave=0 osc4Wave=0 osc2Freq=0.06 "
      "osc4Freq=0.02 mix1=0.32 mix2=0.49 mix3=0.18 mix4=0.43 cutoff=0.61 res1=0.58 res2=0.41 filterMode=1 spacing=-0.18 "
      "envAmt=0.01 eg1Attack=0.72 eg1Release=0.66 eg2Attack=0.72 eg2Sustain=0.88 eg2Release=0.66 vcaMode=1 "
      "lfo2Rate=0.30 att3=0.35 dlyTime=0.76 dlySpacing=0.38 dlyFeedback=0.46 dlyMix=0.17 wide=0 lfoRate=0.18 "
      "drift=0.45 kbTrack=0.21 cable=osc4Out>osc1Fm cable=lfo2TriOut>att3In cable=att3Out>cutoff1In"},
    { "LATTENROST ARP",
      "volume=0.85 voiceMode=3 arpRate=0.78 arpDir=1 arpOct=1 osc1Oct=0 osc2Oct=1 osc1Wave=2 osc2Wave=1 osc2Freq=0.07 mix1=0.3 "
      "mix2=0.55 mix3=0 mix4=0 cutoff=0.469 res1=0.55 res2=0.5 filterMode=1 spacing=0.25 envAmt=0.50 eg1Attack=0.0 "
      "eg1Decay=0.38 eg1Sustain=0.15 eg1Release=0.36 eg2Attack=0.0 eg2Decay=0.45 eg2Sustain=0.5 eg2Release=0.40 "
      "vcaMode=1 dlySync=1 dlyTime=0.76 dlySpacing=0.0 dlyFeedback=0.42 dlyMix=0.18 wide=0 lfoRate=0.18 drift=0.45" },
    { "INIT",
      "voiceMode=3 osc1Wave=1 osc2Wave=1 mix1=0.5 mix2=0 mix3=0 mix4=0 cutoff=0.6 res1=0 res2=0 filterMode=1 spacing=0 envAmt=0.25 "
      "eg1Sustain=0.5 eg2Sustain=0.8 dlyMix=0 wide=0" },
};
const int mz_nlegacy = (int)(sizeof(mz_legacy) / sizeof(mz_legacy[0]));


int mz_node_find(const char *name)
{
    if (name[0] == 'h' && name[1] >= '0' && name[1] <= '9') {
        int h = atoi(name + 1);
        const char *dot = strchr(name, '.');
        int k = dot ? atoi(dot + 1) : 0;
        if (h >= 0 && h < MZ_MAXHUB && k >= 0 && k < MZ_HUBJACKS) return mz_hub_node(h, k);
        return -1;
    }
    return mz_jack_find(name);
}

int mz_preset_parse(const char *text, float *params, mz_cable *cables, int maxCables)
{
    for (int i = 0; i < MZ_NPARAM; i++) params[i] = mz_params[i].def;
    int nc = 0;
    const char *s = text;
    char tok[96];
    while (*s) {
        while (*s == ' ') s++;
        int n = 0;
        while (*s && *s != ' ' && n < 95) tok[n++] = *s++;
        tok[n] = 0;
        if (!n) break;
        char *eq = strchr(tok, '=');
        if (!eq) continue;
        *eq = 0;
        const char *val = eq + 1;
        if (strcmp(tok, "cable") == 0) {
            char a[48], b[48];
            const char *gt = strchr(val, '>');
            if (!gt || nc >= maxCables) continue;
            snprintf(a, sizeof(a), "%.*s", (int)(gt - val), val);
            snprintf(b, sizeof(b), "%s", gt + 1);
            int na = mz_node_find(a), nb = mz_node_find(b);
            if (na >= 0 && nb >= 0) {
                cables[nc].a = (short)na;
                cables[nc].b = (short)nb;
                nc++;
            }
            continue;
        }
        int p = mz_param_find(tok);
        if (p >= 0) params[p] = (float)swtd_num(val);
    }
    return nc;
}

/* the factory: the INIT PATCH and three SIGNATURE sounds to learn from (KOPFKISSEN pad, FEDERKERN poly, BETTKANTE BASS
 * bass) - the rest is the player's to make. mz_legacy: the old bank, kept as their own presets for players who had it
 * (written once to Presets/Legacy) and for the tests. */
const mz_preset mz_presets[] = {
    { "INIT PATCH",
      "voiceMode=3 osc1Wave=1 osc2Wave=1 mix1=0.5 mix2=0 mix3=0 mix4=0 cutoff=0.6 res1=0 res2=0 filterMode=1 spacing=0 envAmt=0.25 "
      "eg1Sustain=0.5 eg2Sustain=0.8 dlyMix=0 wide=0" },
    { "KOPFKISSEN",
      "voiceMode=3 osc1Oct=1 osc2Oct=1 osc3Oct=2 osc4Oct=2 osc1Wave=1 osc2Wave=1 osc3Wave=1 osc4Wave=0 osc2Freq=0.15 "
      "osc4Freq=-0.04 mix1=0.68 mix2=0.31 mix3=0.05 mix4=0.01 cutoff=0.65 res1=0.44 res2=0.47 filterMode=1 "
      "spacing=-0.01 envAmt=0.06 kbTrack=0.31 eg1Attack=0.74 eg1Decay=0.65 eg1Sustain=0.55 eg1Release=0.68 "
      "eg2Attack=0.75 eg2Decay=0.60 eg2Sustain=0.90 eg2Release=0.70 vcaMode=1 dlyTime=0.76 dlySpacing=0.46 "
      "dlyFeedback=0.42 dlyMix=0.17 wide=0 lfoRate=0.18 cutoffAmt=0.3 modWheel=0.35 drift=0.45"},
    { "FEDERKERN",
      "volume=0.85 voiceMode=3 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc1Wave=1 osc2Wave=2 osc3Wave=1 osc3Freq=0.12 mix1=0.45 mix2=0.45 "
      "mix3=0.38 mix4=0 cutoff=0.597 res1=0.5 res2=0.42 filterMode=1 spacing=0.32 envAmt=0.42 kbTrack=0.4 "
      "eg1Attack=0.02 eg1Decay=0.46 eg1Sustain=0.12 eg1Release=0.42 eg2Attack=0.02 eg2Decay=0.55 eg2Sustain=0.45 "
      "eg2Release=0.45 vcaMode=1 dlyTime=0.76 dlySpacing=-0.25 dlyFeedback=0.36 dlyMix=0.14 wide=0 lfoRate=0.18 "
      "drift=0.45" },
    { "BETTKANTE BASS",
      "voiceMode=0 osc1Oct=0 osc2Oct=2 osc3Oct=2 osc4Oct=2 osc1Wave=1 osc2Wave=1 osc3Wave=0 osc4Wave=1 osc2Freq=0.1 "
      "mix1=0.71 mix2=0.52 mix3=0.45 mix4=0.49 cutoff=0.53 res1=0.74 res2=0.39 filterMode=1 spacing=-0.36 envAmt=0.15 "
      "kbTrack=0.55 eg1Attack=0.0 eg1Decay=0.44 eg1Sustain=0.20 eg1Release=0.30 eg2Attack=0.0 eg2Decay=0.50 "
      "eg2Sustain=0.80 eg2Release=0.28 vcaMode=0 glide=0.18 dlyMix=0.12 dlySpacing=0.46 dlyFeedback=0.2 velocity=0.5 "
      "lfoRate=0.18 dlyTime=0.76 drift=0.45 wide=0"}
};
const int mz_npresets = 4;
const char *mz_preset_folder(int i) { return i > 0 && i < mz_npresets ? "SIGNATURE" : ""; }
