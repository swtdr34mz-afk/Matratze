/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The patch points: every jack on the panel. Outputs (O) give a signal, inputs (I) take one (and break their normal
 * when a cable is in them), the mults' jacks (M) are passive: what is plugged into a mult reaches all its jacks.
 * Scope: V a voice's own (each voice its own patch), G global (one for all voices).
 * Signals are in volts: audio and LFOs +-5 V, envelopes 0..8 V, pitch 1 V per octave, gates 0 / 5 V.
 * The order is part of saved patches (cables are saved by the jacks' ids): add new ones at the end only. */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/* X(enum, id, panel label, dir 'O' 'I' 'M', scope 'V' 'G') */
#define MZ_JACKS(X) \
    X(J_ARP_RATE_IN, "arpRateIn", "RATE / DIV IN", 'I', 'G') \
    X(J_ARP_CV_OUT, "kbCvOut", "CV OUT", 'O', 'V') \
    X(J_ARP_VEL_OUT, "velOut", "VEL OUT", 'O', 'V') \
    X(J_ARP_GATE_OUT, "gateOut", "GATE OUT", 'O', 'V') \
    X(J_LFO_RATE_IN, "lfoRateIn", "RATE IN", 'I', 'G') \
    X(J_LFO_NOISE_OUT, "noiseOut", "NOISE OUT", 'O', 'G') \
    X(J_LFO_SYNC_IN, "lfoSyncIn", "SYNC IN", 'I', 'G') \
    X(J_LFO_SH_OUT, "shOut", "S / H OUT", 'O', 'G') \
    X(J_LFO_WAVE_OUT, "lfoOut", "WAVE OUT", 'O', 'G') \
    X(J_MULT1_A, "mult1a", "MULT", 'M', 'V') \
    X(J_MULT1_B, "mult1b", "MULT", 'M', 'V') \
    X(J_MULT1_C, "mult1c", "MULT", 'M', 'V') \
    X(J_MULT1_D, "mult1d", "MULT", 'M', 'V') \
    X(J_ATT1_IN, "att1In", "INPUT", 'I', 'V') \
    X(J_ATT1_OUT, "att1Out", "OUTPUT", 'O', 'V') \
    X(J_ATT1_CV, "att1Cv", "CV IN", 'I', 'V') \
    X(J_ATT2_IN, "att2In", "INPUT", 'I', 'V') \
    X(J_ATT2_OUT, "att2Out", "OUTPUT", 'O', 'V') \
    X(J_ATT2_CV, "att2Cv", "CV IN", 'I', 'V') \
    X(J_OSC1_PITCH, "osc1Pitch", "PITCH IN", 'I', 'V') \
    X(J_OSC1_OUT, "osc1Out", "WAVE OUT", 'O', 'V') \
    X(J_OSC1_PWM, "osc1Pwm", "PWM IN", 'I', 'V') \
    X(J_OSC1_FM, "osc1Fm", "LIN FM IN", 'I', 'V') \
    X(J_OSC2_PITCH, "osc2Pitch", "PITCH IN", 'I', 'V') \
    X(J_OSC2_OUT, "osc2Out", "WAVE OUT", 'O', 'V') \
    X(J_OSC2_PWM, "osc2Pwm", "PWM IN", 'I', 'V') \
    X(J_OSC2_FM, "osc2Fm", "LIN FM IN", 'I', 'V') \
    X(J_OSC3_PITCH, "osc3Pitch", "PITCH IN", 'I', 'V') \
    X(J_OSC3_OUT, "osc3Out", "WAVE OUT", 'O', 'V') \
    X(J_OSC3_PWM, "osc3Pwm", "PWM IN", 'I', 'V') \
    X(J_OSC3_FM, "osc3Fm", "LIN FM IN", 'I', 'V') \
    X(J_OSC4_PITCH, "osc4Pitch", "PITCH IN", 'I', 'V') \
    X(J_OSC4_OUT, "osc4Out", "WAVE OUT", 'O', 'V') \
    X(J_OSC4_PWM, "osc4Pwm", "PWM IN", 'I', 'V') \
    X(J_OSC4_FM, "osc4Fm", "LIN FM IN", 'I', 'V') \
    X(J_MIX_NOISE_IN, "mixNoiseIn", "NOISE IN", 'I', 'V') \
    X(J_MIX_OSC1_IN, "mixOsc1In", "OSC 1 IN", 'I', 'V') \
    X(J_MIX_OSC2_IN, "mixOsc2In", "OSC 2 IN", 'I', 'V') \
    X(J_MIX_OUT, "mixOut", "OUTPUT", 'O', 'V') \
    X(J_MIX_OSC3_IN, "mixOsc3In", "OSC 3 IN", 'I', 'V') \
    X(J_MIX_OSC4_IN, "mixOsc4In", "OSC 4 IN", 'I', 'V') \
    X(J_VCF1_IN, "vcf1In", "VCF 1 IN", 'I', 'V') \
    X(J_VCF2_IN, "vcf2In", "VCF 2 IN", 'I', 'V') \
    X(J_VCF1_OUT, "vcf1Out", "VCF 1 OUT", 'O', 'V') \
    X(J_VCF2_OUT, "vcf2Out", "VCF 2 OUT", 'O', 'V') \
    X(J_CUTOFF1_IN, "cutoff1In", "CUTOFF 1 IN", 'I', 'V') \
    X(J_CUTOFF2_IN, "cutoff2In", "CUTOFF 2 IN", 'I', 'V') \
    X(J_ENVAMT_IN, "envAmtIn", "ENV AMT IN", 'I', 'V') \
    X(J_MULT2_A, "mult2a", "MULT", 'M', 'V') \
    X(J_MULT2_B, "mult2b", "MULT", 'M', 'V') \
    X(J_MULT2_C, "mult2c", "MULT", 'M', 'V') \
    X(J_MULT2_D, "mult2d", "MULT", 'M', 'V') \
    X(J_ATT3_IN, "att3In", "INPUT", 'I', 'V') \
    X(J_ATT3_OUT, "att3Out", "OUTPUT", 'O', 'V') \
    X(J_ATT3_CV, "att3Cv", "CV IN", 'I', 'V') \
    X(J_LFO2_RATE_IN, "lfo2RateIn", "RATE IN", 'I', 'G') \
    X(J_LFO2_TRI_OUT, "lfo2TriOut", "TRI OUT", 'O', 'G') \
    X(J_LFO2_SQ_OUT, "lfo2SqOut", "SQUARE OUT", 'O', 'G') \
    X(J_EG1_TRIG_IN, "eg1TrigIn", "TRIGGER IN", 'I', 'V') \
    X(J_EG1_OUT, "eg1Out", "ENV OUT", 'O', 'V') \
    X(J_EG1_END, "eg1End", "ENV END OUT", 'O', 'V') \
    X(J_EG2_TRIG_IN, "eg2TrigIn", "TRIGGER IN", 'I', 'V') \
    X(J_EG2_OUT, "eg2Out", "ENV OUT", 'O', 'V') \
    X(J_EG2_END, "eg2End", "ENV END OUT", 'O', 'V') \
    X(J_DLY_FB_IN, "dlyFbIn", "FB CV IN", 'I', 'G') \
    X(J_DLY1_IN, "dly1In", "DELAY 1 IN", 'I', 'G') \
    X(J_DLY2_IN, "dly2In", "DELAY 2 IN", 'I', 'G') \
    X(J_DLY_MIX_IN, "dlyMixIn", "MIX IN", 'I', 'G') \
    X(J_DLY_TIME1_IN, "dlyTime1In", "TIME 1 IN", 'I', 'G') \
    X(J_DLY_TIME2_IN, "dlyTime2In", "TIME 2 IN", 'I', 'G') \
    X(J_VCA1_IN, "vca1In", "VCA 1 IN", 'I', 'V') \
    X(J_VCA2_IN, "vca2In", "VCA 2 IN", 'I', 'V') \
    X(J_VCA1_CV, "vca1Cv", "VCA 1 CV IN", 'I', 'V') \
    X(J_VCA2_CV, "vca2Cv", "VCA 2 CV IN", 'I', 'V')

#define MZ_JENUM(e, id, label, dir, scope) e,
enum { MZ_JACKS(MZ_JENUM) MZ_NJACK };
#undef MZ_JENUM

typedef struct {
    const char *id, *label;
    char dir, scope;
} mz_jack_info;
extern const mz_jack_info mz_jacks[MZ_NJACK];
int mz_jack_find(const char *id);

/* the splitters (free rosettes on the panel): 7 jacks each, passive like the mults */
#define MZ_MAXHUB 16
#define MZ_HUBJACKS 7
#define MZ_NNODE (MZ_NJACK + MZ_MAXHUB * MZ_HUBJACKS)   /* jacks and the splitters' jacks: a cable's ends */
static inline int mz_hub_node(int hub, int k) { return MZ_NJACK + hub * MZ_HUBJACKS + k; }

typedef struct { short a, b; } mz_cable;   /* two nodes */

/* what the cables do: for every input, whether something is plugged into it and which outputs reach it (through
 * mults and splitters too; several outputs reaching one input are summed, as a passive mult does) */
#define MZ_MAXSRC 12
typedef struct {
    unsigned char patched[MZ_NJACK];
    unsigned char nsrc[MZ_NJACK];
    short src[MZ_NJACK][MZ_MAXSRC];
} mz_patch;
void mz_patch_build(mz_patch *p, const mz_cable *cables, int ncables);

#ifdef __cplusplus
}
#endif
