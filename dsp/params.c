/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#include "params.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MZ_INFO(e, id, name, lo, hi, def, kind, ch) { id, name, (float)(lo), (float)(hi), (float)(def), kind, ch },
const mz_param_info mz_params[MZ_NPARAM] = { MZ_PARAMS(MZ_INFO) };
#undef MZ_INFO

const char *const mz_div_names[MZ_NDIVS] = { "1/1", "1/2", "1/4.", "1/4", "1/8.", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
const float mz_div_beats[MZ_NDIVS] = { 4.0f, 2.0f, 1.5f, 1.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

int mz_param_find(const char *id)
{
    for (int i = 0; i < MZ_NPARAM; i++)
        if (strcmp(mz_params[i].id, id) == 0)
            return i;
    return -1;
}

int mz_param_steps(int p)
{
    const mz_param_info *i = &mz_params[p];
    if (i->kind == MZ_CHOICE || i->kind == MZ_BOOL || i->kind == MZ_INT)
        return (int)(i->hi - i->lo) + 1;
    return 0;
}

float mz_lfo_hz(float k) { return 0.07f * powf(1300.0f / 0.07f, k); }
float mz_lfo2_hz(float k) { return 0.07f * powf(520.0f / 0.07f, k); }
float mz_env_seconds(float k) { return 0.002f * powf(5000.0f, k); }
float mz_delay_ms(float k) { return 35.0f * powf(780.0f / 35.0f, k); }
float mz_cutoff_hz(float k) { return 20.0f * powf(1000.0f, k); }
int mz_arp_div(float k)
{
    int i = (int)floorf(k * (float)MZ_NDIVS);
    return i < 0 ? 0 : i >= MZ_NDIVS ? MZ_NDIVS - 1 : i;
}
/* the delay's divisions: 1/32 .. 1/2 (knob left: short) */
int mz_delay_div(float k)
{
    static const int order[8] = { 9, 8, 7, 6, 5, 4, 3, 1 };
    int i = (int)floorf(k * 8.0f);
    i = i < 0 ? 0 : i > 7 ? 7 : i;
    return order[i];
}

static void choice(const char *list, int idx, char *out, int n)
{
    const char *s = list;
    for (int i = 0; i < idx && s; i++) {
        s = strchr(s, '|');
        if (s)
            s++;
    }
    if (!s) {
        snprintf(out, (size_t)n, "%d", idx);
        return;
    }
    const char *e = strchr(s, '|');
    int len = e ? (int)(e - s) : (int)strlen(s);
    if (len > n - 1)
        len = n - 1;
    memcpy(out, s, (size_t)len);
    out[len] = 0;
}

static void hz(float f, char *out, int n)
{
    if (f >= 1000.0f)
        snprintf(out, (size_t)n, "%.2f kHz", f / 1000.0f);
    else if (f >= 10.0f)
        snprintf(out, (size_t)n, "%.0f Hz", f);
    else
        snprintf(out, (size_t)n, "%.2f Hz", f);
}

static void secs(float s, char *out, int n)
{
    if (s < 1.0f)
        snprintf(out, (size_t)n, "%.0f ms", s * 1000.0f);
    else
        snprintf(out, (size_t)n, "%.2f s", s);
}

void mz_param_text(int p, float v, char *out, int n)
{
    const mz_param_info *i = &mz_params[p];
    int iv = (int)lrintf(v);
    switch (p) {
    case P_LFO_RATE: hz(mz_lfo_hz(v), out, n); return;
    case P_LFO2_RATE: hz(mz_lfo2_hz(v), out, n); return;
    case P_CUTOFF: hz(mz_cutoff_hz(v), out, n); return;
    case P_EG1_A: case P_EG1_D: case P_EG1_R: case P_EG2_A: case P_EG2_D: case P_EG2_R:
        secs(mz_env_seconds(v), out, n); return;
    case P_DLY_TIME: snprintf(out, (size_t)n, "%.0f ms", mz_delay_ms(v)); return;
    case P_ARP_RATE: snprintf(out, (size_t)n, "%s", mz_div_names[mz_arp_div(v)]); return;
    case P_OSC2_FREQ: case P_OSC3_FREQ: case P_OSC4_FREQ: snprintf(out, (size_t)n, "%+.2f st", v); return;
    case P_SPLIT_KEY: {
        static const char *nm[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        snprintf(out, (size_t)n, "%s%d", nm[iv % 12], iv / 12 - 2);
        return;
    }
    case P_BEND_RANGE: snprintf(out, (size_t)n, "%d st", iv); return;
    case P_KB_OCTAVE: snprintf(out, (size_t)n, "%+d", iv); return;
    default: break;
    }
    if (i->kind == MZ_CHOICE) {
        choice(i->choices, iv, out, n);
        return;
    }
    if (i->kind == MZ_BOOL) {
        snprintf(out, (size_t)n, "%s", iv ? "ON" : "OFF");
        return;
    }
    if (i->kind == MZ_INT) {
        snprintf(out, (size_t)n, "%d", iv);
        return;
    }
    if (i->kind == MZ_BIP) {
        snprintf(out, (size_t)n, "%+.0f %%", v * 100.0f);
        return;
    }
    snprintf(out, (size_t)n, "%.0f %%", v * 100.0f);
}
