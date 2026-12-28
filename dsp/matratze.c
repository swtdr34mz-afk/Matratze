/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#include "matratze.h"
#include "EnvReach.h"
#include "swtd_vcm.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define NV (MZ_NPOLY + 1)        /* the poly voices and the LOW SPLIT voice */
#define SPLITV MZ_NPOLY
#define PI_F 3.14159265f
#define TWO_PI_F 6.28318531f
#define DLY_MAX_S 2.2f

enum { E_IDLE, E_ATTACK, E_DECAY, E_SUSTAIN, E_RELEASE };

typedef struct {
    int stage;
    float lvl;
    int gate;         /* the gate as it was */
    int endTimer;     /* ENV END OUT: samples of its pulse left */
} env_t;

typedef struct {
    double ph;        /* 0..1 */
    float spare;
} osc_t;

typedef struct {
    float s[4];
} ladder_t;

typedef struct {
    int note;          /* the voice's note (poly, split); para: the newest */
    float vel;
    int gate;          /* the keyboard's gate */
    int trig;          /* a new attack asked for */
    float target[4];   /* each VCO's note (para: its own) */
    float oscGate[4];  /* para: each VCO's own gate - on while its key is held (all on in the release after the last key) */
    float oscLev[4];   /* (smoothed, a few ms: no click)*/
    float pitch[4];    /* (glided) */
    osc_t osc[4];
    ladder_t f1, f2;
    env_t eg1, eg2;
    float out[MZ_NJACK];
    float nhp, nlp, nprev;
    float drift[4], driftTarget[4];
    int driftCount;
    float pan;
    float level;       /* (for the panel's spread LEDs) */
    float dcl, dcr, dclx, dcrx;
    float trigInPrev[2];
    int age;
    int used;
    unsigned rnd;
} voice_t;

typedef struct {
    signed char n;     /* -1 none */
    unsigned char v;
} held_t;

struct mz {
    float sr;
    float p[MZ_NPARAM];      /* as set */
    float ps[MZ_NPARAM];     /* smoothed (knobs) */
    mz_patch patch;
    int anyPatch;
    unsigned char isG[MZ_NJACK];
    voice_t v[NV];
    swtd_vcm_card_t vcm[NV];   /* VCM: each voice its own fixed character */
    float vcm_amt;
    float gout[MZ_NJACK];
    int ageCounter;
    int rrNext;              /* ROUND ROBIN: the oscillator the next new note goes to */
    unsigned rnd;

    /* modulation */
    double lfoPh, lfo2Ph;
    float lfoVal, lfo2Val, shVal, rndA, rndB, lfoSyncPrev;
    float noiseWhite;
    float bend, mw, cc74;

    /* keys */
    held_t keys[16];         /* physically held (newest last) */
    int nkeys;
    held_t play[16];         /* the notes the voices play (keys, latch, arp) */
    int nplay;
    held_t arpKeys[16];      /* the arp's / seq's notes (latch kept) */
    int narp;
    held_t splitKeys[8];
    int nsplit;
    int latchedFresh;        /* HOLD: the next key starts a new chord */
    int lastMode;            /* (voice mode as it was) */
    int slotNote[4];         /* para: each VCO slot's note (-1: free) */
    int slotHeld[4];
    int slotAge[4];

    /* tempo, arp, seq */
    double bpm, hostBpm;
    int hostPlaying;
    double sampleClock, lastTap;
    double stepPos, stepLen;
    int arpIndex, arpDirUp, arpNote, arpGateLeft, arpRatchetLeft, arpRatchetLen, arpNoteVel;
    float arpClkPrev;
    int seqStep;
    int recArmed, recCount, lastArpMode, playWas;
    mz_seq seq[MZ_SEQ_BANKS][MZ_SEQ_NUM];
    float arpLed;

    /* delay */
    float *dl, *dr;
    int dlen, dw;
    float dt1, dt2;          /* smoothed delay times (samples) */
    float dlp1[2], dlp2[2], dhp[2], dwow;
    double dwowPh;
    float dlyIn1, dlyIn2;    /* patched delay inputs (summed over the voices) */
    float dlyLed;
    double dlyLedPh;

    float outDcL, outDcR, outDcLx, outDcRx;
    float safeG, hfEnv, hfLpL, hfLpR;
    float lowL, lowR, subL, subR;       /* the output's bass lift (a broad bump round 60-160 Hz) */   /* the ear guard: a peak limiter and a damper for loud, piercing highs */
};

/* ------------------------------------------------------------------------------------------------ helpers --- */
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline unsigned xr(unsigned *s)
{
    unsigned x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *s = x;
}
static inline float rnd1(unsigned *s) { return (float)(xr(s) >> 8) / 8388608.0f - 1.0f; }   /* -1..1 */
static inline float rnd01(unsigned *s) { return (float)(xr(s) >> 8) / 16777216.0f; }
/* a soft saturation (tanh, cheap) */
static inline float sat(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
static inline float polyblep(double t, double dt)
{
    if (dt <= 0.0) return 0.0f;
    if (t < dt) {
        t /= dt;
        return (float)(t + t - t * t - 1.0);
    }
    if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        return (float)(t * t + t + t + 1.0);
    }
    return 0.0f;
}
static inline float pitchHz(float note) { return 440.0f * exp2f((note - 69.0f) / 12.0f); }
static inline float onePoleCoef(float seconds, float sr)
{
    if (seconds <= 0.0f) return 1.0f;
    /* (1 - e^-x) with expf: exact also for the long times (a fast exp2 approximation cut long envelopes short) */
    return 1.0f - expf(-1.0f / (seconds * sr));
}

/* -------------------------------------------------------------------------------------------------- setup --- */
mz_t *mz_new(float sr)
{
    mz_t *m = (mz_t *)calloc(1, sizeof(mz_t));
    if (!m) return NULL;
    m->vcm_amt = -1.0f;
    mz_vcm(m, 0.0f);
    for (int i = 0; i < MZ_NPARAM; i++)
        m->p[i] = m->ps[i] = mz_params[i].def;
    for (int j = 0; j < MZ_NJACK; j++)
        m->isG[j] = mz_jacks[j].scope == 'G';
    m->rnd = 0x9e3779b9u;
    for (int i = 0; i < NV; i++) m->v[i].rnd = 0x1234567u + (unsigned)i * 7919u;
    m->bpm = 120.0;
    m->cc74 = 0.5f;
    m->lastMode = -1;
    for (int b = 0; b < MZ_SEQ_BANKS; b++)
        for (int s = 0; s < MZ_SEQ_NUM; s++) {
            mz_seq *q = &m->seq[b][s];
            /* a little pattern to start with: root, fifth, octave, a rest */
            static const signed char pat[8] = { 0, 0, 7, -100, 12, 0, 10, 7 };
            q->len = 8;
            for (int k = 0; k < MZ_SEQ_STEPS; k++) {
                int pn = pat[k % 8];
                q->note[k] = (signed char)(pn == -100 ? -1 : 48 + pn + s * 2 - b * 12 + 12);
                q->vel[k] = 100;
                q->tie[k] = 0;
                q->ratchet[k] = 1;
            }
        }
    m->arpNote = -1;
    mz_set_rate(m, sr);
    return m;
}

void mz_free(mz_t *m)
{
    if (!m) return;
    free(m->dl);
    free(m->dr);
    free(m);
}

void mz_set_rate(mz_t *m, float sr)
{
    m->sr = sr > 1000.0f ? sr : 48000.0f;
    int len = (int)(DLY_MAX_S * m->sr) + 8;
    if (len != m->dlen) {
        free(m->dl);
        free(m->dr);
        m->dl = (float *)calloc((size_t)len, sizeof(float));
        m->dr = (float *)calloc((size_t)len, sizeof(float));
        m->dlen = len;
        m->dw = 0;
    }
    m->dt1 = m->dt2 = 0.3f * m->sr;
    mz_reset(m);
}

void mz_reset(mz_t *m)
{
    for (int i = 0; i < NV; i++) {
        voice_t *v = &m->v[i];
        unsigned r = v->rnd;
        memset(v, 0, sizeof(*v));
        v->rnd = r ? r : 1u;
        v->note = 48;
        for (int k = 0; k < 4; k++) v->target[k] = v->pitch[k] = 48.0f;
        for (int k = 0; k < 4; k++) v->osc[k].ph = rnd01(&v->rnd);
    }
    if (m->dl) memset(m->dl, 0, sizeof(float) * (size_t)m->dlen);
    if (m->dr) memset(m->dr, 0, sizeof(float) * (size_t)m->dlen);
    memset(m->dlp1, 0, sizeof(m->dlp1));
    memset(m->dlp2, 0, sizeof(m->dlp2));
    memset(m->dhp, 0, sizeof(m->dhp));
    m->nkeys = m->nplay = m->narp = m->nsplit = 0;
    m->rrNext = 0;
    for (int k = 0; k < 4; k++) m->slotNote[k] = -1, m->slotHeld[k] = 0, m->slotAge[k] = 0;
    m->arpNote = -1;
    m->arpGateLeft = 0;
    m->outDcL = m->outDcR = m->outDcLx = m->outDcRx = 0.0f;
    m->safeG = 1.0f;
    m->hfEnv = m->hfLpL = m->hfLpR = 0.0f;
    m->lowL = m->lowR = m->subL = m->subR = 0.0f;
}

void mz_set_param(mz_t *m, int p, float v)
{
    if (p < 0 || p >= MZ_NPARAM) return;
    const mz_param_info *in = &mz_params[p];
    v = clampf(v, in->lo, in->hi);
    if (in->kind != MZ_KNOB && in->kind != MZ_BIP) {
        v = (float)lrintf(v);
        m->ps[p] = v;
    }
    if (p == P_MOD_WHEEL && v != m->p[p]) m->mw = v;
    if (p == P_ARP_MODE && (int)v == 2 && (int)m->p[p] != 2) m->recArmed = 1;
    m->p[p] = v;
}
float mz_get_param(const mz_t *m, int p) { return (p >= 0 && p < MZ_NPARAM) ? m->p[p] : 0.0f; }

void mz_set_patch(mz_t *m, const mz_patch *p)
{
    m->patch = *p;
    m->anyPatch = 0;
    for (int j = 0; j < MZ_NJACK; j++) m->anyPatch |= p->patched[j];
}

void mz_pitch_bend(mz_t *m, float v) { m->bend = clampf(v, -1.0f, 1.0f); }
void mz_mod_wheel(mz_t *m, float v) { m->mw = clampf(v, 0.0f, 1.0f); }
void mz_cc74(mz_t *m, float v) { m->cc74 = clampf(v, 0.0f, 1.0f); }
void mz_set_tempo(mz_t *m, double bpm, int playing)
{
    m->hostBpm = bpm;
    m->hostPlaying = playing;
}
void mz_tap(mz_t *m)
{
    double dt = (m->sampleClock - m->lastTap) / m->sr;
    if (m->lastTap > 0.0 && dt > 0.2 && dt < 2.0) m->bpm = 60.0 / dt;
    m->lastTap = m->sampleClock;
}
mz_seq *mz_sequence(mz_t *m, int bank, int num)
{
    if (bank < 0 || bank >= MZ_SEQ_BANKS || num < 0 || num >= MZ_SEQ_NUM) return NULL;
    return &m->seq[bank][num];
}
static mz_seq *curSeq(mz_t *m) { return &m->seq[(int)m->p[P_ARP_OCT]][(int)m->p[P_SEQ_NUM]]; }

/* --------------------------------------------------------------------------------------------- note lists --- */
static int listFind(const held_t *l, int n, int note)
{
    for (int i = 0; i < n; i++)
        if (l[i].n == note) return i;
    return -1;
}
static void listAdd(held_t *l, int *n, int cap, int note, int vel)
{
    int i = listFind(l, *n, note);
    if (i >= 0) {
        memmove(&l[i], &l[i + 1], sizeof(held_t) * (size_t)(*n - i - 1));
        (*n)--;
    }
    if (*n >= cap) {
        memmove(&l[0], &l[1], sizeof(held_t) * (size_t)(cap - 1));
        (*n)--;
    }
    l[*n].n = (signed char)note;
    l[*n].v = (unsigned char)vel;
    (*n)++;
}
static int listRemove(held_t *l, int *n, int note)
{
    int i = listFind(l, *n, note);
    if (i < 0) return 0;
    memmove(&l[i], &l[i + 1], sizeof(held_t) * (size_t)(*n - i - 1));
    (*n)--;
    return 1;
}

static int voiceMode(const mz_t *m) { return (int)m->p[P_VOICE_MODE]; }
static int polyCount(const mz_t *m) { int vm = voiceMode(m); return vm == 3 ? 4 : vm == 4 ? 8 : 0; }
static int paraCount(const mz_t *m) { int vm = voiceMode(m); return vm == 0 ? 1 : vm == 1 ? 2 : 4; }

static void voiceStart(mz_t *m, voice_t *v, int note, int vel, int retrig)
{
    v->note = note;
    v->vel = (float)vel / 127.0f;
    v->gate = 1;
    v->used = 1;
    v->age = ++m->ageCounter;
    if (retrig) v->trig = 1;
}

/* paraphonic: the VCO slots (1, 2 or 4 of them) and the notes held */
static void paraAssign(mz_t *m, int newNote, int newVel)
{
    voice_t *v = &m->v[0];
    int slots = paraCount(m);
    int wasGate = v->gate;
    /* which notes sound: the newest 'slots' ones */
    int first = m->nplay > slots ? m->nplay - slots : 0;
    int sounding[4], ns = 0;
    for (int i = first; i < m->nplay; i++) sounding[ns++] = m->play[i].n;
    /* slots keep their note while it is held; a new note takes a free slot (or the oldest) */
    for (int s = 0; s < slots; s++) {
        int held = 0;
        for (int i = 0; i < ns; i++)
            if (sounding[i] == m->slotNote[s] && m->slotHeld[s]) held = 1;
        m->slotHeld[s] = held;
    }
    for (int i = 0; i < ns; i++) {
        int n = sounding[i], has = 0;
        for (int s = 0; s < slots; s++)
            if (m->slotHeld[s] && m->slotNote[s] == n) has = 1;
        if (has) continue;
        int best = -1;
        if (m->p[P_ROUND_ROBIN] > 0.5f) {
            /* ROUND ROBIN (as the Matriarch's global setting): each new note goes to the next oscillator in turn,
             * 1-2-3-4-1..., skipping the ones still held */
            for (int t = 0; t < slots && best < 0; t++) {
                int s = (m->rrNext + t) % slots;
                if (!m->slotHeld[s]) best = s;
            }
            if (best >= 0) m->rrNext = (best + 1) % slots;
        } else {
            /* OFF: a new note takes the lowest free oscillator (1 first) */
            for (int s = 0; s < slots && best < 0; s++)
                if (!m->slotHeld[s]) best = s;
        }
        if (best < 0) {
            best = 0;
            for (int s = 1; s < slots; s++)
                if (m->slotAge[s] < m->slotAge[best]) best = s;
        }
        m->slotNote[best] = n;
        m->slotHeld[best] = 1;
        m->slotAge[best] = ++m->ageCounter;
    }
    /* PARAPHONIC UNISON: free slots double the held notes */
    int unison = m->p[P_PARA_UNISON] > 0.5f && ns > 0;
    int slotPitch[4];
    int k = 0;
    for (int s = 0; s < slots; s++) {
        if (m->slotHeld[s]) slotPitch[s] = m->slotNote[s];
        else if (unison) slotPitch[s] = sounding[(k++) % ns];
        else slotPitch[s] = m->slotNote[s] >= 0 ? m->slotNote[s] : (ns ? sounding[ns - 1] : v->note);
    }
    /* the slots onto the VCOs: 1 slot all four, 2 slots 1+2 / 3+4, 4 slots one each */
    for (int o = 0; o < 4; o++) {
        int s = slots == 1 ? 0 : slots == 2 ? o / 2 : o;
        v->target[o] = (float)slotPitch[s];
    }
    /* each VCO's own gate, as on the hardware: a VCO sounds while its key is held; a released key's VCO goes quiet
     * while others are still held (no left-over notes ringing on); free VCOs are silent (unless PARAPHONIC UNISON).
     * After the last key all keep their notes and fade together with the envelope's release. */
    if (ns > 0)
        for (int o = 0; o < 4; o++) {
            int s = slots == 1 ? 0 : slots == 2 ? o / 2 : o;
            v->oscGate[o] = (m->slotHeld[s] || unison) ? 1.0f : 0.0f;
        }
    if (ns > 0) {
        int newest = sounding[ns - 1];
        int retrig = !wasGate || (newNote >= 0 && m->p[P_MULTI_TRIG] > 0.5f);
        voiceStart(m, v, newest, newNote >= 0 ? newVel : (int)(v->vel * 127.0f), retrig);
    } else {
        v->gate = 0;
    }
}

static void polyOn(mz_t *m, int note, int vel)
{
    int n = polyCount(m);
    int best = -1;
    /* the same note again: its voice */
    for (int i = 0; i < n; i++)
        if (m->v[i].used && m->v[i].note == note) { best = i; break; }
    if (best < 0) {
        /* a free voice (released, the longest ago), else the oldest playing one */
        for (int i = 0; i < n; i++)
            if (!m->v[i].gate && (best < 0 || m->v[i].age < m->v[best].age)) best = i;
    }
    if (best < 0) {
        /* all voices busy: the oldest one goes - but never the lowest held note (a bass held under chords keeps
         * sounding, as a player expects; POLY 4 with a bass and a four-note chord) */
        int low = -1;
        for (int i = 0; i < n; i++)
            if (m->v[i].gate && (low < 0 || m->v[i].note < m->v[low].note)) low = i;
        if (low >= 0 && note < m->v[low].note) low = -1;   /* (a new note below it: it becomes the bass, the old may go) */
        for (int i = 0; i < n; i++)
            if (i != low && (best < 0 || m->v[i].age < m->v[best].age)) best = i;
        if (best < 0) best = 0;
    }
    voice_t *v = &m->v[best];
    for (int o = 0; o < 4; o++) v->target[o] = (float)note;
    if (m->p[P_GLIDE] <= 0.0f || !v->used)
        for (int o = 0; o < 4; o++) v->pitch[o] = (float)note;
    voiceStart(m, v, note, vel, 1);
}
static void polyOff(mz_t *m, int note)
{
    int n = polyCount(m);
    for (int i = 0; i < n; i++)
        if (m->v[i].gate && m->v[i].note == note) m->v[i].gate = 0;
}

/* the voices play a note (from the keys, the latch, the arp or the sequencer) */
static void playOn(mz_t *m, int note, int vel)
{
    listAdd(m->play, &m->nplay, 16, note, vel);
    if (polyCount(m)) polyOn(m, note, vel);
    else paraAssign(m, note, vel);
}
static void playOff(mz_t *m, int note)
{
    if (!listRemove(m->play, &m->nplay, note)) return;
    if (polyCount(m)) polyOff(m, note);
    else paraAssign(m, -1, 0);
}
static void playAllOff(mz_t *m)
{
    while (m->nplay > 0) playOff(m, m->play[m->nplay - 1].n);
}

static void splitUpdate(mz_t *m, int newNote)
{
    voice_t *v = &m->v[SPLITV];
    if (m->nsplit > 0) {
        held_t h = m->splitKeys[m->nsplit - 1];
        int retrig = !v->gate || m->p[P_MULTI_TRIG] > 0.5f;
        int oct = ((int)m->p[P_SPLIT_OCT] - 2) * 12;
        for (int o = 0; o < 4; o++) v->target[o] = (float)(h.n + oct);
        if (m->p[P_GLIDE] <= 0.0f || !v->used)
            for (int o = 0; o < 4; o++) v->pitch[o] = v->target[o];
        voiceStart(m, v, h.n + oct, h.v, newNote >= 0 && retrig);
    } else {
        v->gate = 0;
    }
}

static int arpRunning(const mz_t *m) { return m->p[P_PLAY] > 0.5f && (int)m->p[P_ARP_MODE] != 2; }

void mz_note_on(mz_t *m, int note, int vel)
{
    note += (int)m->p[P_KB_OCTAVE] * 12;
    if (note < 0 || note > 127) return;
    if (vel <= 0) {
        mz_note_off(m, note - (int)m->p[P_KB_OCTAVE] * 12);
        return;
    }
    if (m->p[P_SPLIT] > 0.5f && note < (int)m->p[P_SPLIT_KEY]) {
        listAdd(m->splitKeys, &m->nsplit, 8, note, vel);
        splitUpdate(m, note);
        return;
    }
    int hold = m->p[P_HOLD] > 0.5f;
    if (hold && m->nkeys == 0) m->latchedFresh = 1;
    listAdd(m->keys, &m->nkeys, 16, note, vel);
    if (arpRunning(m)) {
        if (hold && m->latchedFresh) m->narp = 0;
        m->latchedFresh = 0;
        listAdd(m->arpKeys, &m->narp, 16, note, vel);
        return;
    }
    if (hold && m->latchedFresh) playAllOff(m);
    m->latchedFresh = 0;
    playOn(m, note, vel);
    /* REC: the note goes into the sequence too */
    if ((int)m->p[P_ARP_MODE] == 2) {
        mz_seq *q = curSeq(m);
        if (m->recArmed) {
            q->len = 0;
            m->recArmed = 0;
            m->recCount = 0;
        }
        if (q->len < MZ_SEQ_STEPS) {
            q->note[q->len] = (signed char)note;
            q->vel[q->len] = (unsigned char)vel;
            q->tie[q->len] = 0;
            q->ratchet[q->len] = 1;
            q->len++;
            m->recCount = q->len;
        }
    }
}

void mz_note_off(mz_t *m, int note)
{
    note += (int)m->p[P_KB_OCTAVE] * 12;
    if (note < 0 || note > 127) return;
    if (listRemove(m->splitKeys, &m->nsplit, note)) {
        splitUpdate(m, -1);
        return;
    }
    listRemove(m->keys, &m->nkeys, note);
    int hold = m->p[P_HOLD] > 0.5f;
    if (arpRunning(m)) {
        if (!hold) listRemove(m->arpKeys, &m->narp, note);
        return;
    }
    if (!hold) playOff(m, note);
}

void mz_all_notes_off(mz_t *m)
{
    m->nkeys = m->narp = m->nsplit = 0;
    playAllOff(m);
    for (int i = 0; i < NV; i++) m->v[i].gate = 0;
    if (m->arpNote >= 0) m->arpNote = -1;
}

static void recAppend(mz_t *m, int note, int tie)
{
    if ((int)m->p[P_ARP_MODE] != 2) return;
    mz_seq *q = curSeq(m);
    if (m->recArmed) {
        q->len = 0;
        m->recArmed = 0;
    }
    if (tie) {
        if (q->len > 0) q->tie[q->len - 1] = 1;
        if (q->len < MZ_SEQ_STEPS && q->len > 0) {
            q->note[q->len] = q->note[q->len - 1];
            q->vel[q->len] = q->vel[q->len - 1];
            q->tie[q->len] = 0;
            q->ratchet[q->len] = 1;
            q->len++;
        }
    } else if (q->len < MZ_SEQ_STEPS) {
        q->note[q->len] = (signed char)note;
        q->vel[q->len] = 100;
        q->tie[q->len] = 0;
        q->ratchet[q->len] = 1;
        q->len++;
    }
    m->recCount = q->len;
}
void mz_seq_rest(mz_t *m) { recAppend(m, -1, 0); }
void mz_seq_tie(mz_t *m) { recAppend(m, 0, 1); }
void mz_seq_ratchet(mz_t *m)
{
    mz_seq *q = curSeq(m);
    if (q->len > 0) q->ratchet[q->len - 1] = (unsigned char)(q->ratchet[q->len - 1] % 4 + 1);
}

/* ------------------------------------------------------------------------------------------ arp and seq --- */
static void arpNoteOff(mz_t *m)
{
    if (m->arpNote >= 0) playOff(m, m->arpNote);
    m->arpNote = -1;
}
static void arpNoteOn(mz_t *m, int note, int vel)
{
    arpNoteOff(m);
    if (note < 0 || note > 127) return;
    m->arpNote = note;
    playOn(m, note, vel);
}

/* the next step: the arp's next note, or the sequence's */
static void arpStep(mz_t *m)
{
    int mode = (int)m->p[P_ARP_MODE];
    m->arpLed = 1.0f;
    if (mode == 1) {
        mz_seq *q = curSeq(m);
        if (q->len <= 0) { arpNoteOff(m); return; }
        int s = m->seqStep % q->len;
        if (s == 0 && (int)lroundf(m->p[P_ROUND_ROBIN]) == 2) m->rrNext = 0;   /* ON+RESET: each pass of the sequence from oscillator 1 */
        int prevTie = s > 0 ? q->tie[s - 1] : (q->len > 0 ? q->tie[q->len - 1] : 0);
        m->seqStep = (s + 1) % q->len;
        int transpose = m->narp > 0 ? m->arpKeys[m->narp - 1].n - 60 : 0;
        if (q->note[s] < 0) { arpNoteOff(m); m->arpGateLeft = 0; return; }
        int note = q->note[s] + transpose;
        if (!(prevTie && m->arpNote == note)) arpNoteOn(m, note, q->vel[s]);
        m->arpRatchetLen = q->ratchet[s] > 0 ? q->ratchet[s] : 1;
        m->arpRatchetLeft = m->arpRatchetLen - 1;
        m->arpNoteVel = q->vel[s];
        m->arpGateLeft = q->tie[s] ? (int)(m->stepLen * 1.05) : (int)(m->stepLen / m->arpRatchetLen * 0.55);
        return;
    }
    if (m->narp <= 0) { arpNoteOff(m); return; }
    /* the notes, low to high, over the octaves */
    int sorted[16], ns = m->narp;
    for (int i = 0; i < ns; i++) sorted[i] = m->arpKeys[i].n;
    for (int i = 1; i < ns; i++)
        for (int j = i; j > 0 && sorted[j - 1] > sorted[j]; j--) {
            int t = sorted[j]; sorted[j] = sorted[j - 1]; sorted[j - 1] = t;
        }
    int octs = (int)m->p[P_ARP_OCT] + 1;
    int total = ns * octs;
    int dir = (int)m->p[P_ARP_DIR];
    int idx;
    if (dir == 2) {
        idx = (int)(rnd01(&m->rnd) * (float)total) % total;
    } else if (dir == 1 && total > 1) {
        /* forward, then back (the ends once) */
        int period = 2 * total - 2;
        int k = m->arpIndex % period;
        idx = k < total ? k : period - k;
        m->arpIndex = (m->arpIndex + 1) % period;
    } else {
        idx = m->arpIndex % total;
        m->arpIndex = (m->arpIndex + 1) % (total > 0 ? total : 1);
    }
    int note = sorted[idx % ns] + 12 * (idx / ns);
    int vel = m->arpKeys[m->narp - 1].v;
    arpNoteOn(m, note, vel);
    m->arpRatchetLen = 1;
    m->arpRatchetLeft = 0;
    m->arpGateLeft = (int)(m->stepLen * 0.5);
}

static void arpTick(mz_t *m, float clockIn, int clockPatched)
{
    int run = arpRunning(m);
    if (!run) {
        if (m->playWas) {
            arpNoteOff(m);
            /* the arp's latched notes back to the keys */
            m->narp = 0;
        }
        m->playWas = 0;
        return;
    }
    if (!m->playWas) {
        /* PLAY: the keys held go to the arp, it starts at once */
        playAllOff(m);
        m->narp = 0;
        for (int i = 0; i < m->nkeys; i++) listAdd(m->arpKeys, &m->narp, 16, m->keys[i].n, m->keys[i].v);
        m->stepPos = 1e9;
        m->arpIndex = 0;
        m->seqStep = 0;
        m->playWas = 1;
        if ((int)lroundf(m->p[P_ROUND_ROBIN]) == 2) m->rrNext = 0;   /* ON+RESET: every run starts on oscillator 1 */
    }
    double bpm = m->hostBpm > 0.0 ? m->hostBpm : m->bpm;
    m->stepLen = mz_div_beats[mz_arp_div(m->ps[P_ARP_RATE])] * 60.0 / bpm * m->sr;
    int step = 0;
    if (clockPatched) {
        if (clockIn > 1.0f && m->arpClkPrev <= 1.0f) step = 1;
        m->arpClkPrev = clockIn;
    } else {
        m->stepPos += 1.0;
        if (m->stepPos >= m->stepLen) {
            m->stepPos = fmod(m->stepPos, m->stepLen);
            if (m->stepPos > m->stepLen) m->stepPos = 0.0;
            step = 1;
        }
    }
    if (step) {
        arpStep(m);
        return;
    }
    if (m->arpNote >= 0) {
        if (m->arpGateLeft > 0 && --m->arpGateLeft == 0) {
            int note = m->arpNote;
            arpNoteOff(m);
            if (m->arpRatchetLeft > 0) {
                /* RATCHET: the step's next note */
                m->arpRatchetLeft--;
                arpNoteOn(m, note, m->arpNoteVel);
                m->arpGateLeft = (int)(m->stepLen / m->arpRatchetLen * 0.55);
            }
        }
    } else if (m->arpRatchetLeft > 0 && m->arpGateLeft == 0) {
        m->arpRatchetLeft = 0;
    }
}

/* ------------------------------------------------------------------------------------------ the envelopes --- */
typedef struct { float a, d, r, s; } envc_t;
static void envCoefs(const mz_t *m, int which, envc_t *c)
{
    int base = which == 0 ? P_EG1_A : P_EG2_A;
    float ta = mz_env_seconds(m->ps[base]), td = mz_env_seconds(m->ps[base + 1]), tr = mz_env_seconds(m->ps[base + 3]);
    c->a = onePoleCoef(ta / 1.466f, m->sr);   /* toward 1.3: 1.0 is reached after ta */
    c->d = onePoleCoef(td / 4.0f, m->sr);
    c->r = onePoleCoef(tr / 4.0f, m->sr);
    c->s = m->ps[base + 2];
}
/* one sample; gate: held; trig: a new attack */
static float envRun(env_t *e, const envc_t *c, int gate, int trig, float sr)
{
    if (trig || (gate && !e->gate)) e->stage = E_ATTACK;
    e->gate = gate;
    switch (e->stage) {
    case E_ATTACK:
        e->lvl += (1.3f - e->lvl) * c->a;
        if (e->lvl >= 1.0f) {
            e->lvl = 1.0f;
            e->stage = E_DECAY;
        }
        break;
    case E_DECAY:
        if (!gate) { e->stage = E_RELEASE; break; }
        e->lvl += (c->s - e->lvl) * c->d;
        break;
    case E_SUSTAIN: break;
    case E_RELEASE:
        e->lvl += (-0.002f - e->lvl) * c->r;
        if (e->lvl <= 0.0f) {
            e->lvl = 0.0f;
            e->stage = E_IDLE;
            e->endTimer = (int)(0.005f * sr);
        }
        break;
    default: break;
    }
    if (e->stage == E_DECAY && !gate) e->stage = E_RELEASE;
    if (e->endTimer > 0) e->endTimer--;
    return e->lvl;
}

/* ------------------------------------------------------------------------------------------- the ladder --- */
/* a 24 dB ladder, zero-delay feedback, its input soft-clipped after the resonance is taken off (round, never
 * harsh); hp: the 4-pole highpass (mixed from the stages) */
static inline float ladder(ladder_t *f, float x, float hz, float res, int hp, float sr)
{
    float fc = clampf(hz, 8.0f, sr * 0.45f);
    float g = tanf(PI_F * fc / sr);
    float G = g / (1.0f + g);
    float k = 5.4f * powf(res, 1.7f);
    float S1 = (1.0f - G) * f->s[0], S2 = (1.0f - G) * f->s[1], S3 = (1.0f - G) * f->s[2], S4 = (1.0f - G) * f->s[3];
    /* (y4 = G^4 u + G^3 S1' ...: each stage y = G x + (1 - G) s) */
    float G2 = G * G;
    float sigma = G2 * G * S1 + G2 * S2 + G * S3 + S4;
    float comp = 1.0f + 0.55f * k;   /* most of the bass the resonance takes comes back (a Moog ladder thins out) */
    float u = (x * comp - k * sigma) / (1.0f + k * G2 * G2);
    u = sat(u * 0.9f) * 1.11f;
    float y[4], in = u;
    for (int i = 0; i < 4; i++) {
        float v = (in - f->s[i]) * G;
        y[i] = v + f->s[i];
        f->s[i] = y[i] + v;
        /* each transistor pair bends a little when driven: the ladder growls as it gets louder, its resonance
         * rounds off instead of whistling thin (a soft cubic between the stages) */
        float yy = clampf(y[i], -1.5f, 1.5f);
        in = yy - 0.12f * yy * yy * yy;
    }
    if (hp) return u - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3];
    return y[3];
}

/* --------------------------------------------------------------------------------------------- the voice --- */
static inline float jin(const mz_t *m, const voice_t *v, int j, float normal)
{
    if (!m->patch.patched[j]) return normal;
    float s = 0.0f;
    for (int i = 0; i < m->patch.nsrc[j]; i++) {
        int o = m->patch.src[j][i];
        s += m->isG[o] ? m->gout[o] : v->out[o];
    }
    return s;
}

typedef struct {
    envc_t e1, e2;
    envc_t ve1[NV], ve2[NV];   /* (the envelopes as each voice's card has them) */
    float glideC, mixG[5], cutOct, res1, res2, envAmt, kb, spacing, bend, lfoPitch, lfoCut, lfoPw;
    int fmode, vcaMode, assign, oct[4], wave[4], sync[4];
    float freq[4], vel, drift, cc74Oct, wide;
} vctx;

static void voiceRun(mz_t *m, voice_t *v, const vctx *c, float noise, float *outL, float *outR, float level)
{
    const float sr = m->sr;
    float *o = v->out;
    /* the envelopes (TRIGGER IN: a gate of its own, besides the keys) */
    float t1 = jin(m, v, J_EG1_TRIG_IN, 0.0f), t2 = jin(m, v, J_EG2_TRIG_IN, 0.0f);
    int g1 = v->gate || t1 > 1.0f, g2 = v->gate || t2 > 1.0f;
    int tr1 = v->trig || (t1 > 1.0f && v->trigInPrev[0] <= 1.0f), tr2 = v->trig || (t2 > 1.0f && v->trigInPrev[1] <= 1.0f);
    v->trigInPrev[0] = t1;
    v->trigInPrev[1] = t2;
    v->trig = 0;
    const int vi = (int)(v - m->v);
    const swtd_vcm_card_t *vk = &m->vcm[vi];
    float e1 = envRun(&v->eg1, &c->ve1[vi], g1, tr1, sr), e2 = envRun(&v->eg2, &c->ve2[vi], g2, tr2, sr);
    o[J_EG1_OUT] = e1 * 8.0f;
    o[J_EG2_OUT] = e2 * 8.0f;
    /* ENV END OUT: a gate while the envelope rests at the bottom, as on the original (filter EG 5 V, amp EG 8 V) */
    o[J_EG1_END] = v->eg1.stage == E_IDLE ? 5.0f : 0.0f;
    o[J_EG2_END] = v->eg2.stage == E_IDLE ? 8.0f : 0.0f;
    o[J_ARP_CV_OUT] = ((float)v->note - 60.0f) / 12.0f;
    o[J_ARP_VEL_OUT] = v->vel * 5.0f;
    o[J_ARP_GATE_OUT] = v->gate ? 5.0f : 0.0f;

    /* the attenuators (every INPUT normalled to +8 V, as on the original; CV IN: a VCA - ring modulation with audio) */
    float a1 = jin(m, v, J_ATT1_IN, 8.0f) * m->ps[P_ATT1] * (m->patch.patched[J_ATT1_CV] ? clampf(jin(m, v, J_ATT1_CV, 0) / 5.0f, -1.5f, 1.5f) : 1.0f);
    o[J_ATT1_OUT] = a1;
    float a2 = jin(m, v, J_ATT2_IN, 8.0f) * m->ps[P_ATT2] * (m->patch.patched[J_ATT2_CV] ? clampf(jin(m, v, J_ATT2_CV, 0) / 5.0f, -1.5f, 1.5f) : 1.0f);
    o[J_ATT2_OUT] = a2;
    float a3 = jin(m, v, J_ATT3_IN, 8.0f) * m->ps[P_ATT3] * (m->patch.patched[J_ATT3_CV] ? clampf(jin(m, v, J_ATT3_CV, 0) / 5.0f, -1.5f, 1.5f) : 1.0f);
    o[J_ATT3_OUT] = a3;

    /* glide, drift */
    for (int k = 0; k < 4; k++) v->pitch[k] += (v->target[k] - v->pitch[k]) * c->glideC;
    if (--v->driftCount <= 0) {
        v->driftCount = 512;
        for (int k = 0; k < 4; k++)
            if (rnd01(&v->rnd) < 512.0f / (2.75f * sr)) v->driftTarget[k] = rnd1(&v->rnd);   /* (a new aim every ~3 s, as OBERBUERGERMEISTER) */
    }
    for (int k = 0; k < 4; k++) v->drift[k] += (v->driftTarget[k] - v->drift[k]) * (1.0f / (1.2f * sr));   /* (followed over ~1.2 s: never a jitter) */

    /* the oscillators */
    int para = polyCount(m) == 0 && v == &m->v[0];
    float gateC = 1.0f / (0.004f * (float)sr);
    float pin = 0.0f;
    float lfo = m->lfoVal;
    int masterWrapped = 0;
    double masterFrac = 0.0;
    for (int k = 0; k < 4; k++) {
        int pj = J_OSC1_PITCH + k * 4;
        pin = jin(m, v, pj, pin);                         /* (PITCH IN: into the next VCO too, until one is patched) */
        float semis = v->pitch[k] + (float)(c->oct[k] - 1) * 12.0f + c->freq[k] + c->bend + pin * 12.0f + v->drift[k] * c->drift + swtd_vcm_cents(vk, v->pitch[k]) * 0.01f;
        int assigned = c->assign == 1 || (c->assign == 0 && (k == 0 || k == 2)) || (c->assign == 2 && (k == 1 || k == 3));
        if (assigned) semis += lfo * c->lfoPitch;
        float f = pitchHz(semis);
        float fm = jin(m, v, J_OSC1_FM + k * 4, 0.0f);
        if (fm != 0.0f) f += f * fm * 0.2f;               /* linear FM: 5 V moves it by its own frequency */
        double dt = (double)f / sr;
        if (dt > 0.45) dt = 0.45;
        if (dt < -0.45) dt = -0.45;
        osc_t *os = &v->osc[k];
        os->ph += dt;
        int wrapped = 0;
        double frac = 0.0;
        if (os->ph >= 1.0) { os->ph -= 1.0; wrapped = 1; frac = dt > 0 ? os->ph / dt : 0.0; }
        if (os->ph < 0.0) os->ph += 1.0;
        if (c->sync[k] && masterWrapped) {
            os->ph = masterFrac * (dt > 0 ? dt : 0.0);   /* hard sync: started again with the master */
            wrapped = 1;
            frac = masterFrac;
        }
        double t = os->ph, adt = dt < 0 ? -dt : dt;
        float y;
        int w = c->wave[k];
        float pw = (w == 3 ? 0.12f : 0.5f) + lfo * c->lfoPw + jin(m, v, J_OSC1_PWM + k * 4, 0.0f) * 0.09f;
        pw = clampf(pw, 0.03f, 0.97f);
        if (w == 0) {
            y = (float)(4.0 * fabs(t - 0.5) - 1.0);        /* (a triangle's partials fall fast: plain is clean) */
        } else if (w == 1) {
            y = (float)(1.0 - 2.0 * t) + polyblep(t, adt);
        } else {
            y = t < pw ? 1.0f : -1.0f;
            y += polyblep(t, adt) - polyblep(fmod(t + 1.0 - pw, 1.0), adt);
            if (w == 3) y = y * 0.8f + (1.0f - 2.0f * pw) * 0.8f;   /* (the narrow pulse without its DC) */
        }
        if (para) {
            v->oscLev[k] += (v->oscGate[k] - v->oscLev[k]) * gateC;
            y *= v->oscLev[k];
        }
        o[J_OSC1_OUT + k * 4] = y * 5.0f;
        masterWrapped = wrapped;
        masterFrac = frac;
    }

    /* the noise: white, its lows taken off */
    v->nhp = 0.985f * (v->nhp + noise - v->nprev);
    v->nprev = noise;
    v->nlp += (v->nhp - v->nlp) * 0.6f;

    /* the mixer: a transistor ladder of its own - past noon it saturates, a loud channel pushes the others down */
    float sum = c->mixG[0] * jin(m, v, J_MIX_NOISE_IN, v->nlp * 5.0f) * 0.2f;
    sum += c->mixG[1] * jin(m, v, J_MIX_OSC1_IN, o[J_OSC1_OUT]) * 0.2f;
    sum += c->mixG[2] * jin(m, v, J_MIX_OSC2_IN, o[J_OSC2_OUT]) * 0.2f;
    sum += c->mixG[3] * jin(m, v, J_MIX_OSC3_IN, o[J_OSC3_OUT]) * 0.2f;
    sum += c->mixG[4] * jin(m, v, J_MIX_OSC4_IN, o[J_OSC4_OUT]) * 0.2f;
    float mix = sat(sum * 0.8f + 0.04f * sum * sum) * 1.1f;
    o[J_MIX_OUT] = mix * 5.0f;

    /* the filters */
    float c1 = jin(m, v, J_CUTOFF1_IN, 0.0f);
    float c2 = jin(m, v, J_CUTOFF2_IN, c1);               /* (CUTOFF 1 IN is normalled to CUTOFF 2 IN) */
    float amt = clampf(c->envAmt + jin(m, v, J_ENVAMT_IN, 0.0f) / 5.0f, -1.0f, 1.0f);
    float base = c->cutOct + c->kb * (v->pitch[0] - 60.0f) / 12.0f + (amt * 8.0f + swtd_reach_more(&ENV_REACH, c->envAmt)) * e1 + lfo * c->lfoCut + c->cc74Oct;
    float f1 = exp2f(base + c->spacing * 3.0f + c->wide * v->pan * 0.6f + c1 + vk->cutoff);
    float f2 = exp2f(base + c2 + vk->cutoff2);
    float x1 = jin(m, v, J_VCF1_IN, o[J_MIX_OUT]) * 0.2f;
    float y1 = ladder(&v->f1, x1, f1, c->res1 + vk->reso, c->fmode != 1, sr);
    o[J_VCF1_OUT] = y1 * 5.0f;
    float x2 = c->fmode == 0 ? jin(m, v, J_VCF2_IN, o[J_VCF1_OUT]) * 0.2f : jin(m, v, J_VCF2_IN, o[J_MIX_OUT]) * 0.2f;
    float y2 = ladder(&v->f2, x2, f2, c->res2 + vk->reso, 0, sr);
    o[J_VCF2_OUT] = y2 * 5.0f;

    /* the VCAs */
    float n1, n2;
    if (c->fmode == 0) n1 = n2 = o[J_VCF2_OUT];
    else if (c->fmode == 1) n1 = o[J_VCF1_OUT], n2 = o[J_VCF2_OUT];
    else n1 = n2 = (o[J_VCF1_OUT] + o[J_VCF2_OUT]) * 0.7f;
    float in1 = jin(m, v, J_VCA1_IN, n1) * 0.2f, in2 = jin(m, v, J_VCA2_IN, n2) * 0.2f;
    float gA = c->vcaMode == 2 ? 1.0f : c->vcaMode == 1 ? e1 : e2;
    float gB = c->vcaMode == 2 ? 1.0f : e2;
    if (m->patch.patched[J_VCA1_CV]) gA = clampf(jin(m, v, J_VCA1_CV, 0.0f) / 8.0f, 0.0f, 1.25f);
    if (m->patch.patched[J_VCA2_CV]) gB = clampf(jin(m, v, J_VCA2_CV, 0.0f) / 8.0f, 0.0f, 1.25f);
    float velg = 1.0f - c->vel + c->vel * v->vel;
    float L = in1 * gA * velg * level * vk->level, R = in2 * gB * velg * level * vk->level;
    /* WIDE VOICES: each voice its place in the stereo picture */
    if (c->wide > 0.0f && v->pan != 0.0f) {
        float p = v->pan * c->wide;
        float l2 = L * (1.0f - (p > 0 ? p : 0.0f)) + R * (p < 0 ? -p : 0.0f) * 0.6f;
        float r2 = R * (1.0f - (p < 0 ? -p : 0.0f)) + L * (p > 0 ? p : 0.0f) * 0.6f;
        L = l2;
        R = r2;
    }
    *outL = L;
    *outR = R;
    float lv = (gA + gB) * 0.5f;
    v->level += (lv - v->level) * 0.002f;
}

static int voiceAudible(const mz_t *m, const voice_t *v)
{
    if (!v->used) return 0;
    if ((int)m->p[P_VCA_MODE] == 2) return 1;
    if (v->gate || v->eg1.stage != E_IDLE || v->eg2.stage != E_IDLE) return 1;
    if (m->anyPatch && (m->patch.patched[J_VCA1_CV] || m->patch.patched[J_VCA2_CV] || m->patch.patched[J_EG1_TRIG_IN] || m->patch.patched[J_EG2_TRIG_IN])) return 1;
    return 0;
}

/* ---------------------------------------------------------------------------------------------- the delay --- */
static inline float dread(const float *b, int len, int w, float d)
{
    float pos = (float)w - d;
    while (pos < 0.0f) pos += (float)len;
    int i0 = (int)pos;
    float fr = pos - (float)i0;
    if (i0 >= len) i0 -= len;
    int im = i0 - 1 < 0 ? i0 - 1 + len : i0 - 1;
    int i1 = i0 + 1 >= len ? 0 : i0 + 1;
    int i2 = i1 + 1 >= len ? 0 : i1 + 1;
    float y0 = b[im], y1 = b[i0], y2 = b[i1], y3 = b[i2];
    /* (Hermite) */
    float c0 = y1, c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * fr + c2) * fr + c1) * fr + c0;
}

/* ------------------------------------------------------------------------------------------------ render --- */
void mz_render(mz_t *m, float *outL, float *outR, int n)
{
    const float sr = m->sr;
    const float hfC = 1.0f - expf(-2.0f * PI_F * 5000.0f / sr);
    const float lowC = 1.0f - expf(-2.0f * PI_F * 160.0f / sr), subC = 1.0f - expf(-2.0f * PI_F * 55.0f / sr);   /* (the ear guard's split, about 5 kHz) */
    int vm = voiceMode(m);
    if (vm != m->lastMode) {
        /* another voice mode: the notes start over */
        if (m->lastMode >= 0) {
            m->nplay = 0;
            for (int i = 0; i < MZ_NPOLY; i++) m->v[i].gate = 0;
            for (int k = 0; k < 4; k++) m->slotNote[k] = -1, m->slotHeld[k] = 0;
        }
        m->lastMode = vm;
    }
    int npoly = polyCount(m);
    int nvoice = npoly ? npoly : 1;
    float level = npoly ? 0.55f : 1.0f;

    for (int i = 0; i < n; i += 16) {
        int len = n - i < 16 ? n - i : 16;
        /* the knobs, smoothed */
        for (int p = 0; p < MZ_NPARAM; p++)
            if (mz_params[p].kind == MZ_KNOB || mz_params[p].kind == MZ_BIP) m->ps[p] += (m->p[p] - m->ps[p]) * 0.2f;
        vctx c;
        envCoefs(m, 0, &c.e1);
        envCoefs(m, 1, &c.e2);
        for (int k = 0; k < NV; k++) {   /* (VCM: a card's env stretches the times; 0 % leaves them exactly) */
            float x = m->vcm[k].env;
            c.ve1[k] = c.e1; c.ve2[k] = c.e2;
            if (x != 1.0f) {
                envc_t *q[2] = { &c.ve1[k], &c.ve2[k] };
                for (int j = 0; j < 2; j++) {
                    q[j]->a = 1.0f - expf(logf(1.0f - q[j]->a) / x);
                    q[j]->d = 1.0f - expf(logf(1.0f - q[j]->d) / x);
                    q[j]->r = 1.0f - expf(logf(1.0f - q[j]->r) / x);
                }
            }
        }
        float gl = m->ps[P_GLIDE];
        c.glideC = gl <= 0.001f ? 1.0f : onePoleCoef(gl * gl * 2.5f, sr);
        static const int mixP[5] = { P_MIX_NOISE, P_MIX1, P_MIX2, P_MIX3, P_MIX4 };
        for (int k = 0; k < 5; k++) {
            float l = m->ps[mixP[k]];
            c.mixG[k] = 2.2f * l * l;
        }
        c.cutOct = log2f(mz_cutoff_hz(m->ps[P_CUTOFF]));
        c.res1 = m->ps[P_RES1];
        c.res2 = m->ps[P_RES2];
        c.envAmt = m->ps[P_ENV_AMT];
        c.kb = m->ps[P_KB_TRACK];
        c.spacing = m->ps[P_SPACING];
        c.bend = m->bend * m->p[P_BEND_RANGE];
        float mw = m->mw;
        float pa = m->ps[P_PITCH_AMT];
        c.lfoPitch = pa * pa * 12.0f * mw;
        c.lfoCut = m->ps[P_CUTOFF_AMT] * 4.0f * mw;
        c.lfoPw = m->ps[P_PW_AMT] * 0.42f * mw;
        c.fmode = (int)m->p[P_FILTER_MODE];
        c.vcaMode = (int)m->p[P_VCA_MODE];
        c.assign = (int)m->p[P_PITCH_ASSIGN];
        for (int k = 0; k < 4; k++) {
            c.oct[k] = (int)m->p[P_OSC1_OCT + k];
            c.wave[k] = (int)m->p[P_OSC1_WAVE + k];
            c.freq[k] = k == 0 ? 0.0f : m->ps[P_OSC2_FREQ + k - 1];
            c.sync[k] = k > 0 && m->p[P_SYNC_ENABLE] > 0.5f && m->p[P_SYNC2 + k - 1] > 0.5f;
        }
        c.vel = m->ps[P_VELOCITY];
        c.drift = m->ps[P_DRIFT] * 0.3f;   /* (up to a third of a semitone: the slow beating of detuned analog oscillators) */
        c.cc74Oct = (m->cc74 - 0.5f) * 6.0f;
        c.wide = npoly ? m->ps[P_WIDE] : 0.0f;
        float lfoHz = mz_lfo_hz(m->ps[P_LFO_RATE]), lfo2Hz = mz_lfo2_hz(m->ps[P_LFO2_RATE]);
        int lw = (int)m->p[P_LFO_WAVE];
        /* the voices' places (WIDE VOICES): spread evenly, left to right */
        for (int k = 0; k < MZ_NPOLY; k++) m->v[k].pan = npoly > 1 ? -1.0f + 2.0f * (float)(k % npoly) / (float)(npoly - 1) : 0.0f;
        m->v[SPLITV].pan = 0.0f;

        /* the delay's settings */
        double bpm = m->hostBpm > 0.0 ? m->hostBpm : m->bpm;
        float tms = m->p[P_DLY_SYNC] > 0.5f ? (float)(mz_div_beats[mz_delay_div(m->ps[P_DLY_TIME])] * 60000.0 / bpm) : mz_delay_ms(m->ps[P_DLY_TIME]);
        float fbk = m->ps[P_DLY_FB];
        fbk = 1.3f * powf(fbk, 1.3f);
        float dmix = m->ps[P_DLY_MIX];
        int ping = m->p[P_DLY_PINGPONG] > 0.5f;
        float bright = m->p[P_DLY_BRIGHT] > 0.5f ? 6200.0f : 2900.0f;
        float slew = m->p[P_DLY_SYNC] > 0.5f && m->p[P_DLY_BEND] < 0.5f ? 0.02f : 0.0012f;
        float vol = m->ps[P_VOLUME];
        float gain = vol * vol * 1.0f;
        float splitLevel = m->ps[P_SPLIT_LEVEL];

        int lead = 0;
        for (int k = 0; k < nvoice; k++)
            if (m->v[k].gate) { lead = k; break; }

        for (int s = 0; s < len; s++) {
            int idx = i + s;
            m->sampleClock += 1.0;
            /* ---- global: noise, LFO, LFO 2 (their inputs from the lead voice) */
            voice_t *lv = &m->v[lead];
            float white = rnd1(&m->rnd);
            m->gout[J_LFO_NOISE_OUT] = white * 5.0f;
            float rateIn = m->anyPatch ? jin(m, lv, J_LFO_RATE_IN, 0.0f) : 0.0f;
            float syncIn = m->anyPatch ? jin(m, lv, J_LFO_SYNC_IN, 0.0f) : 0.0f;
            m->lfoPh += (double)(lfoHz * exp2f(clampf(rateIn, -8.0f, 8.0f)) / sr);
            int wrap = 0;
            if (syncIn > 1.0f && m->lfoSyncPrev <= 1.0f) m->lfoPh = 0.0, wrap = 1;
            m->lfoSyncPrev = syncIn;
            if (m->lfoPh >= 1.0) m->lfoPh -= floor(m->lfoPh), wrap = 1;
            if (wrap) {
                m->shVal = rnd1(&m->rnd);
                m->rndA = m->rndB;
                m->rndB = rnd1(&m->rnd);
            }
            float ph = (float)m->lfoPh, lfo;
            switch (lw) {
            case 0: lfo = sinf(TWO_PI_F * ph); break;
            case 1: lfo = 1.0f - 2.0f * ph; break;
            case 2: lfo = 2.0f * ph - 1.0f; break;
            case 3: lfo = ph < 0.5f ? 1.0f : -1.0f; break;
            case 4: lfo = floorf(ph * 8.0f) / 3.5f - 1.0f; break;
            default: lfo = m->rndA + (m->rndB - m->rndA) * (0.5f - 0.5f * cosf(PI_F * ph)); break;
            }
            m->lfoVal = lfo;
            m->gout[J_LFO_WAVE_OUT] = lfo * 5.0f;
            m->gout[J_LFO_SH_OUT] = m->shVal * 5.0f;
            float rate2 = m->anyPatch ? jin(m, lv, J_LFO2_RATE_IN, 0.0f) : 0.0f;
            m->lfo2Ph += (double)(lfo2Hz * exp2f(clampf(rate2, -8.0f, 8.0f)) / sr);
            if (m->lfo2Ph >= 1.0) m->lfo2Ph -= floor(m->lfo2Ph);
            float p2 = (float)m->lfo2Ph;
            m->lfo2Val = p2 < 0.5f ? 4.0f * p2 - 1.0f : 3.0f - 4.0f * p2;
            m->gout[J_LFO2_TRI_OUT] = m->lfo2Val * 5.0f;
            m->gout[J_LFO2_SQ_OUT] = p2 < 0.5f ? 5.0f : -5.0f;

            /* ---- the arp / seq */
            arpTick(m, m->anyPatch ? jin(m, lv, J_ARP_RATE_IN, 0.0f) : 0.0f, m->patch.patched[J_ARP_RATE_IN]);

            /* ---- the voices */
            float L = 0.0f, R = 0.0f, d1 = 0.0f, d2 = 0.0f;
            int pd1 = m->patch.patched[J_DLY1_IN], pd2 = m->patch.patched[J_DLY2_IN];
            for (int k = 0; k <= MZ_NPOLY; k++) {
                if (k >= nvoice && k != SPLITV) continue;
                voice_t *v = &m->v[k];
                if (k == SPLITV && m->p[P_SPLIT] < 0.5f && v->eg2.stage == E_IDLE && v->eg1.stage == E_IDLE) continue;
                if (!voiceAudible(m, v)) { v->level *= 0.999f; continue; }
                float vl, vr;
                voiceRun(m, v, &c, white, &vl, &vr, k == SPLITV ? level * splitLevel * 1.2f : level);
                L += vl;
                R += vr;
                if (pd1) d1 += jin(m, v, J_DLY1_IN, 0.0f) * 0.2f;
                if (pd2) d2 += jin(m, v, J_DLY2_IN, 0.0f) * 0.2f;
            }

            /* ---- the delay: two bucket brigades, dark, a little hiss with the feedback */
            float dIn1 = pd1 ? d1 : L, dIn2 = pd2 ? d2 : R;
            float t1in = m->anyPatch ? jin(m, lv, J_DLY_TIME1_IN, 0.0f) : 0.0f;
            float t2in = m->anyPatch ? jin(m, lv, J_DLY_TIME2_IN, 0.0f) : 0.0f;
            float fbin = m->anyPatch ? jin(m, lv, J_DLY_FB_IN, 0.0f) : 0.0f;
            float mxin = m->anyPatch ? jin(m, lv, J_DLY_MIX_IN, 0.0f) : 0.0f;
            m->dwowPh += 0.31 / sr;
            if (m->dwowPh > 1.0) m->dwowPh -= 1.0;
            float wow = 1.0f + 0.0016f * sinf(TWO_PI_F * (float)m->dwowPh);
            float want1 = tms * 0.001f * sr * exp2f(clampf(-t1in / 5.0f, -2.0f, 2.0f));
            float want2 = want1 * exp2f(m->ps[P_DLY_SPACING]) * exp2f(clampf(-t2in / 5.0f, -2.0f, 2.0f)) / exp2f(clampf(-t1in / 5.0f, -2.0f, 2.0f));
            float maxd = (float)(m->dlen - 8);
            want1 = clampf(want1, 8.0f, maxd);
            want2 = clampf(want2, 8.0f, maxd);
            m->dt1 += (want1 - m->dt1) * slew;
            m->dt2 += (want2 - m->dt2) * slew;
            float w1 = dread(m->dl, m->dlen, m->dw, m->dt1 * wow);
            float w2 = dread(m->dr, m->dlen, m->dw, m->dt2 * (2.0f - wow));
            /* the BBD's darkness: the longer, the darker */
            float fc = bright * clampf(powf(9000.0f / m->dt1, 0.25f), 0.55f, 1.4f);
            float a = 1.0f - expf(-TWO_PI_F * fc / sr);
            float wet[2] = { w1, w2 };
            for (int ch = 0; ch < 2; ch++) {
                m->dlp1[ch] += (wet[ch] - m->dlp1[ch]) * a;
                m->dlp2[ch] += (m->dlp1[ch] - m->dlp2[ch]) * a;
                m->dhp[ch] += (m->dlp2[ch] - m->dhp[ch]) * 0.004f;
                wet[ch] = m->dlp2[ch] - m->dhp[ch];
            }
            float fb = clampf(fbk + fbin / 10.0f, 0.0f, 1.35f);
            /* (the hiss rides on the signal, as behind a BBD's compander: silence stays silent) */
            float lvl = fabsf(w1) + fabsf(w2) + fabsf(dIn1) + fabsf(dIn2);
            m->dwow += ((lvl > m->dwow ? 0.01f : 0.0002f)) * (lvl - m->dwow);
            float hiss = rnd1(&m->rnd) * 0.0025f * fb * fb * clampf(m->dwow * 20.0f, 0.0f, 1.0f);
            float inL = ping ? (dIn1 + dIn2) * 0.5f + fb * wet[1] : dIn1 + fb * wet[0];
            float inR = ping ? fb * wet[0] : dIn2 + fb * wet[1];
            m->dl[m->dw] = sat(inL + hiss);
            m->dr[m->dw] = sat(inR - hiss);
            if (++m->dw >= m->dlen) m->dw = 0;
            float mx = clampf(dmix + mxin / 10.0f, 0.0f, 1.0f);
            float dg = cosf(mx * PI_F * 0.5f), wg = sinf(mx * PI_F * 0.5f) * 1.2f;
            float oL = (L * dg + wet[0] * wg) * gain, oR = (R * dg + wet[1] * wg) * gain;
            /* the ear guard - whatever is patched, nothing harmful leaves the plugin:
             * 1. a broken number (a runaway patch) never reaches the host: silence, and the engine starts clean */
            if (!isfinite(oL) || !isfinite(oR) || !isfinite(m->outDcL) || !isfinite(m->outDcR)) {
                float g = m->safeG;
                mz_reset(m);
                m->safeG = g;
                oL = oR = 0.0f;
            }
            /* the bass lifted (+4 dB round 60-160 Hz, the deepest sub left alone): the weight and punch of the
             * hardware's output stage */
            m->lowL += (oL - m->lowL) * lowC;
            m->lowR += (oR - m->lowR) * lowC;
            m->subL += (oL - m->subL) * subC;
            m->subR += (oR - m->subR) * subC;
            oL += 0.6f * (m->lowL - m->subL);
            oR += 0.6f * (m->lowR - m->subR);
            /* 2. no DC, softly saturated */
            m->outDcL = oL - m->outDcLx + 0.9995f * m->outDcL;
            m->outDcLx = oL;
            m->outDcR = oR - m->outDcRx + 0.9995f * m->outDcR;
            m->outDcRx = oR;
            float yL = sat(m->outDcL * 1.2f) / 1.2f, yR = sat(m->outDcR * 1.2f) / 1.2f;
            /* 3. loud piercing highs (a screaming filter, audio-rate FM into the top) are pulled down: above about 5 kHz
             *    the level may not stay over -14 dBFS */
            m->hfLpL += (yL - m->hfLpL) * hfC;
            m->hfLpR += (yR - m->hfLpR) * hfC;
            float hf = fmaxf(fabsf(yL - m->hfLpL), fabsf(yR - m->hfLpR));
            m->hfEnv += (hf > m->hfEnv ? 0.02f : 0.00004f) * (hf - m->hfEnv);
            float hfG = m->hfEnv > 0.2f ? 0.2f / m->hfEnv : 1.0f;
            /* 4. a peak limiter at -3 dBFS (instant down, slow back up) */
            float pk = fmaxf(fabsf(yL), fabsf(yR)) * hfG;
            float want = pk > 0.707f ? 0.707f / pk : 1.0f;
            m->safeG = want < m->safeG ? want : m->safeG + (want - m->safeG) * 0.0002f;
            outL[idx] = yL * hfG * m->safeG;
            outR[idx] = yR * hfG * m->safeG;
            m->dlyLedPh += 1.0 / (double)m->dt1;
            if (m->dlyLedPh >= 1.0) m->dlyLedPh -= 1.0;
        }
        m->arpLed *= 0.85f;
    }
}

void mz_get_ui(const mz_t *m, mz_ui *ui)
{
    ui->lfo = m->lfoVal;
    ui->lfo2 = m->lfo2Val;
    ui->arp = m->arpLed;
    ui->delay = m->dlyLedPh < 0.12 ? 1.0f : 0.0f;
    int np = polyCount(m);
    ui->poly = np;
    for (int k = 0; k < MZ_NPOLY; k++) {
        ui->voiceLevel[k] = np ? (k < np ? m->v[k].level : 0.0f) : (k == 0 ? m->v[0].level : 0.0f);
        ui->voicePan[k] = m->v[k].pan;
    }
    ui->tempo = (float)(m->hostBpm > 0.0 ? m->hostBpm : m->bpm);
    ui->recStep = m->recCount;
}

void mz_vcm(mz_t *m, float amount)
{
    if (amount < 0) amount = 0; else if (amount > 1) amount = 1;
    if (amount == m->vcm_amt) return;
    m->vcm_amt = amount;
    swtd_vcm_make(m->vcm, NV, 1, swtd_vcm_seed("matratze"), amount);
}
