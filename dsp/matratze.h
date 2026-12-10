/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* MATRATZE's engine: a semi-modular para / poly synth in the spirit of a four-oscillator American desktop synth.
 * Per voice: four VCOs (hard sync 1>2>3>4, linear FM, PWM), a mixer that saturates past noon, two 24 dB ladder
 * filters (series HP>LP, stereo LP/LP, parallel HP+LP), two ADSRs, two VCAs (left / right). Global: the LFO with
 * S/H and noise, LFO 2, the attenuators and mults (per voice, so a patch works in every voice), the ARP / SEQ, the
 * stereo BBD-style delay. Voice modes: 1 / 2 / 4 paraphonic (one filter pair for all), POLY 4 / 8 (each voice all
 * four VCOs and its own filters and envelopes), plus the LOW SPLIT bass voice under a split key.
 * Plain C, no allocation after mz_new, no locks: the plugin and the tests use the same code. */
#pragma once
#include "params.h"
#include "jacks.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct mz mz_t;

#define MZ_NPOLY 8           /* poly voices; one more is the LOW SPLIT voice */
#define MZ_SEQ_STEPS 64
#define MZ_SEQ_BANKS 3
#define MZ_SEQ_NUM 4

typedef struct {
    signed char note[MZ_SEQ_STEPS];   /* -1: a rest */
    unsigned char vel[MZ_SEQ_STEPS];
    unsigned char tie[MZ_SEQ_STEPS];  /* held over into the next step */
    unsigned char ratchet[MZ_SEQ_STEPS];   /* 1..4 notes in the step */
    int len;
} mz_seq;

mz_t *mz_new(float sampleRate);
void mz_free(mz_t *m);
void mz_set_rate(mz_t *m, float sampleRate);
void mz_reset(mz_t *m);                         /* silence: voices, delay, notes */
void mz_set_param(mz_t *m, int p, float v);     /* the real value (see params.h) */
float mz_get_param(const mz_t *m, int p);
void mz_set_patch(mz_t *m, const mz_patch *p);  /* (copied; call between blocks) */

void mz_note_on(mz_t *m, int note, int vel);
void mz_note_off(mz_t *m, int note);
void mz_all_notes_off(mz_t *m);
void mz_pitch_bend(mz_t *m, float v);           /* -1..1 */
void mz_mod_wheel(mz_t *m, float v);            /* 0..1 (also the MOD WHEEL parameter) */
void mz_cc74(mz_t *m, float v);                 /* 0..1, 0.5 = the knob as it is */
void mz_set_tempo(mz_t *m, double bpm, int hostPlaying);   /* bpm <= 0: none from the host */
void mz_tap(mz_t *m);                           /* TAP: the tempo from two taps */
void mz_seq_rest(mz_t *m);                      /* REC: a rest, a tie, the last step's ratchet (1..4) */
void mz_seq_tie(mz_t *m);
void mz_seq_ratchet(mz_t *m);

void mz_render(mz_t *m, float *left, float *right, int n);
void mz_vcm(mz_t *m, float amount);   /* VCM 0..1: each voice its own fixed character (0: all alike) */

/* the sequences (saved with the project and the presets) */
mz_seq *mz_sequence(mz_t *m, int bank, int num);

/* for the panel */
typedef struct {
    float lfo, lfo2, arp, delay;        /* the LEDs: -1..1 / 0..1 */
    float voiceLevel[MZ_NPOLY], voicePan[MZ_NPOLY];
    int poly;                            /* voices in POLY (0: para) */
    float tempo;
    int recStep;                         /* REC: steps recorded */
} mz_ui;
void mz_get_ui(const mz_t *m, mz_ui *ui);

/* the presets: "id=value ..." and "cable=from>to" (jack ids; a splitter's jack: h<hub>.<0..6>) */
typedef struct { const char *name, *text; } mz_preset;
extern const mz_preset mz_presets[];
const char *mz_preset_folder(int i);   /* the preset menu's folder ("SIGNATURE", or "" for none) */
extern const int mz_npresets;                 /* INIT PATCH + three SIGNATURE sounds */
extern const mz_preset mz_legacy[];            /* the old bank (Presets/Legacy, tests) */
extern const int mz_nlegacy;
/* params (MZ_NPARAM) start as the defaults; returns the number of cables */
int mz_preset_parse(const char *text, float *params, mz_cable *cables, int maxCables);
int mz_node_find(const char *name);   /* a jack's id or h<hub>.<k>: its node (-1: none) */

#ifdef __cplusplus
}
#endif
