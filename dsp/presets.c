/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The factory sounds: deep, dark and wide - stereo filters pulled apart with SPACING, the VCAs split, the delay a
 * little behind. None of them plays by itself (no DRONE, no PLAY). Each: the parameters that differ from the
 * defaults (params.h) and the cables ("cable=from>to", the jacks' ids from jacks.h). */
#include "matratze.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const mz_preset mz_presets[] = {
    { "DEEP MATRON",
      "voiceMode=4 osc1Oct=0 osc2Oct=1 osc3Oct=0 osc4Oct=1 osc1Wave=1 osc2Wave=1 osc3Wave=2 osc4Wave=0 "
      "osc2Freq=0.08 osc3Freq=-0.06 osc4Freq=0.05 mix1=0.55 mix2=0.42 mix3=0.30 mix4=0.25 "
      "cutoff=0.40 res1=0.30 res2=0.22 filterMode=1 spacing=0.32 envAmt=0.20 kbTrack=0.35 "
      "eg1Attack=0.42 eg1Decay=0.62 eg1Sustain=0.45 eg1Release=0.62 eg2Attack=0.30 eg2Decay=0.60 eg2Sustain=0.85 eg2Release=0.62 "
      "vcaMode=1 dlyTime=0.62 dlySpacing=0.32 dlyFeedback=0.38 dlyMix=0.14 wide=0.85 lfoRate=0.28 cutoffAmt=0.25 drift=0.45" },
    { "FEDERKERN",
      "voiceMode=4 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc1Wave=1 osc2Wave=2 osc3Wave=1 osc3Freq=0.10 "
      "mix1=0.60 mix2=0.35 mix3=0.30 mix4=0 cutoff=0.36 res1=0.38 res2=0.30 filterMode=1 spacing=0.32 envAmt=0.42 kbTrack=0.4 "
      "eg1Attack=0.02 eg1Decay=0.46 eg1Sustain=0.12 eg1Release=0.42 eg2Attack=0.02 eg2Decay=0.55 eg2Sustain=0.45 eg2Release=0.45 "
      "vcaMode=1 dlyTime=0.55 dlySpacing=-0.25 dlyFeedback=0.30 dlyMix=0.12 wide=0.85" },
    { "KOPFKISSEN",
      "voiceMode=4 osc1Oct=1 osc2Oct=1 osc3Oct=0 osc4Oct=2 osc1Wave=0 osc2Wave=1 osc3Wave=0 osc4Wave=0 "
      "osc2Freq=0.12 osc4Freq=-0.04 mix1=0.55 mix2=0.38 mix3=0.45 mix4=0.12 cutoff=0.36 res1=0.18 res2=0.25 filterMode=1 "
      "spacing=-0.20 envAmt=0.18 kbTrack=0.3 eg1Attack=0.62 eg1Decay=0.65 eg1Sustain=0.55 eg1Release=0.68 "
      "eg2Attack=0.55 eg2Decay=0.60 eg2Sustain=0.90 eg2Release=0.70 vcaMode=1 dlyTime=0.70 dlySpacing=0.40 dlyFeedback=0.42 "
      "dlyMix=0.16 wide=0.85 lfoRate=0.22 cutoffAmt=0.3 modWheel=0.25 drift=0.5" },
    { "BETTKANTE BASS",
      "voiceMode=0 osc1Oct=0 osc2Oct=0 osc3Oct=1 osc4Oct=0 osc1Wave=1 osc2Wave=1 osc3Wave=2 osc4Wave=2 osc2Freq=0.07 "
      "mix1=0.58 mix2=0.50 mix3=0.22 mix4=0.30 cutoff=0.24 res1=0.26 res2=0.34 filterMode=1 spacing=0.28 envAmt=0.48 kbTrack=0.5 "
      "eg1Attack=0.0 eg1Decay=0.44 eg1Sustain=0.20 eg1Release=0.30 eg2Attack=0.0 eg2Decay=0.50 eg2Sustain=0.80 eg2Release=0.28 "
      "vcaMode=0 glide=0.18 dlyMix=0.08 dlySpacing=0.3 dlyFeedback=0.2 velocity=0.5" },
    { "SCHLAFWANDLER",
      "voiceMode=4 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc4Oct=0 osc1Wave=2 osc2Wave=3 osc3Wave=2 osc4Wave=0 osc3Freq=0.15 "
      "mix1=0.52 mix2=0.30 mix3=0.32 mix4=0.28 cutoff=0.38 res1=0.32 res2=0.26 filterMode=1 spacing=0.30 envAmt=0.15 "
      "eg1Attack=0.50 eg1Release=0.62 eg2Attack=0.48 eg2Sustain=0.85 eg2Release=0.64 vcaMode=1 lfoRate=0.30 lfoWave=5 "
      "pwAmt=0.55 cutoffAmt=0.35 modWheel=0.45 dlyTime=0.66 dlySpacing=0.28 dlyFeedback=0.45 dlyMix=0.15 wide=0.9" },
    { "DAUNENDECKE",
      "voiceMode=4 osc1Oct=1 osc2Oct=1 osc3Oct=1 osc4Oct=0 osc1Wave=1 osc2Wave=1 osc3Wave=1 osc4Wave=0 "
      "osc2Freq=0.10 osc3Freq=-0.09 mix1=0.42 mix2=0.42 mix3=0.42 mix4=0.30 cutoff=0.42 res1=0.12 res2=0.16 filterMode=1 "
      "spacing=0.35 envAmt=0.10 eg1Attack=0.70 eg1Sustain=0.70 eg1Release=0.72 eg2Attack=0.66 eg2Sustain=0.95 eg2Release=0.74 "
      "vcaMode=1 dlyTime=0.74 dlySpacing=0.45 dlyFeedback=0.48 dlyMix=0.18 wide=0.95 lfoRate=0.35 pitchAmt=0.10 modWheel=0.2 drift=0.55" },
    { "TIEFSCHLAF SPLIT",
      "voiceMode=4 split=1 splitKey=48 splitOct=1 splitLevel=0.85 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc4Oct=0 "
      "osc1Wave=1 osc2Wave=0 osc3Wave=1 osc4Wave=2 osc3Freq=0.09 mix1=0.55 mix2=0.40 mix3=0.32 mix4=0.25 cutoff=0.34 "
      "res1=0.28 res2=0.20 filterMode=1 spacing=0.30 envAmt=0.30 eg1Attack=0.30 eg1Decay=0.55 eg1Sustain=0.40 eg1Release=0.58 "
      "eg2Attack=0.20 eg2Sustain=0.85 eg2Release=0.58 vcaMode=1 dlyTime=0.60 dlySpacing=0.25 dlyMix=0.12 wide=0.85" },
    { "RING DER NACHT",
      "voiceMode=4 osc1Oct=0 osc2Oct=1 osc3Oct=1 osc4Oct=2 osc1Wave=1 osc2Wave=0 osc3Wave=0 osc4Wave=0 osc3Freq=7 osc4Freq=0.3 "
      "mix1=0.50 mix2=0.35 mix3=0 mix4=0 mixNoise=0.30 att1=0.85 cutoff=0.33 res1=0.30 res2=0.28 filterMode=1 spacing=0.32 envAmt=0.25 "
      "eg1Attack=0.25 eg1Decay=0.55 eg1Sustain=0.35 eg1Release=0.60 eg2Attack=0.18 eg2Sustain=0.80 eg2Release=0.60 vcaMode=1 "
      "dlyTime=0.68 dlySpacing=0.35 dlyFeedback=0.40 dlyMix=0.14 wide=0.9 "
      "cable=osc3Out>att1In cable=osc4Out>att1Cv cable=att1Out>mixNoiseIn" },
    { "NEBELBANK",
      "voiceMode=4 osc1Oct=0 osc2Oct=1 osc3Oct=0 osc4Oct=1 osc1Wave=1 osc2Wave=1 osc3Wave=0 osc4Wave=0 osc2Freq=0.06 osc4Freq=0.02 "
      "mix1=0.55 mix2=0.40 mix3=0.30 mix4=0 cutoff=0.37 res1=0.35 res2=0.30 filterMode=1 spacing=-0.28 envAmt=0.20 "
      "eg1Attack=0.55 eg1Release=0.66 eg2Attack=0.50 eg2Sustain=0.88 eg2Release=0.66 vcaMode=1 lfo2Rate=0.30 att3=0.35 "
      "dlyTime=0.72 dlySpacing=0.38 dlyFeedback=0.46 dlyMix=0.16 wide=0.85 "
      "cable=osc4Out>osc1Fm cable=lfo2TriOut>att3In cable=att3Out>cutoff1In" },
    { "LATTENROST ARP",
      "voiceMode=4 arpRate=0.78 arpDir=1 arpOct=1 osc1Oct=0 osc2Oct=1 osc1Wave=2 osc2Wave=1 osc2Freq=0.07 mix1=0.55 mix2=0.42 mix3=0 mix4=0 "
      "cutoff=0.36 res1=0.42 res2=0.36 filterMode=1 spacing=0.25 envAmt=0.50 eg1Attack=0.0 eg1Decay=0.38 eg1Sustain=0.05 eg1Release=0.36 "
      "eg2Attack=0.0 eg2Decay=0.45 eg2Sustain=0.30 eg2Release=0.40 vcaMode=1 dlySync=1 dlyTime=0.60 dlySpacing=0.0 dlyFeedback=0.42 "
      "dlyMix=0.18 wide=0.8" },
    { "INIT",
      "voiceMode=4 osc1Wave=1 osc2Wave=1 mix1=0.5 mix2=0 mix3=0 mix4=0 cutoff=0.6 res1=0 res2=0 filterMode=1 spacing=0 envAmt=0.25 "
      "eg1Sustain=0.5 eg2Sustain=0.8 dlyMix=0 wide=0" },
};
const int mz_npresets = (int)(sizeof(mz_presets) / sizeof(mz_presets[0]));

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
        if (p >= 0) params[p] = (float)atof(val);
    }
    return nc;
}
