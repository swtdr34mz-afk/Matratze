/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* MATRATZE's parameters: one table for the engine, the plugin (the host's parameters, saved with the project), the
 * presets and the tests. A parameter's value is its real value (0..1 for most knobs, -1..1 for the bipolar ones,
 * the choice's index for a switch). The order is part of saved projects: add new ones at the end only. */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

enum { MZ_KNOB, MZ_BIP, MZ_CHOICE, MZ_BOOL, MZ_INT };

/* X(enum, id, name, min, max, default, kind, choices) */
#define MZ_PARAMS(X) \
    X(P_ARP_RATE, "arpRate", "RATE / DIV", 0, 1, 0.55f, MZ_KNOB, 0) \
    X(P_ARP_MODE, "arpMode", "ARP MODE", 0, 2, 0, MZ_CHOICE, "ARP|SEQ|REC") \
    X(P_ARP_DIR, "arpDir", "DIRECTION", 0, 2, 0, MZ_CHOICE, "ORD|FW/BW|RND") \
    X(P_ARP_OCT, "arpOct", "OCT / BANK", 0, 2, 0, MZ_CHOICE, "1|2|3") \
    X(P_SEQ_NUM, "seqNum", "SEQUENCE", 0, 3, 0, MZ_CHOICE, "1|2|3|4") \
    X(P_PLAY, "play", "PLAY", 0, 1, 0, MZ_BOOL, 0) \
    X(P_HOLD, "hold", "HOLD", 0, 1, 0, MZ_BOOL, 0) \
    X(P_LFO_RATE, "lfoRate", "LFO RATE", 0, 1, 0.42f, MZ_KNOB, 0) \
    X(P_LFO_WAVE, "lfoWave", "LFO WAVEFORM", 0, 5, 0, MZ_CHOICE, "SINE|SAW|RAMP|SQUARE|STAIRCASE|SMOOTH RANDOM") \
    X(P_PITCH_AMT, "pitchAmt", "PITCH AMT", 0, 1, 0.15f, MZ_KNOB, 0) \
    X(P_CUTOFF_AMT, "cutoffAmt", "CUTOFF AMT", 0, 1, 0, MZ_KNOB, 0) \
    X(P_PW_AMT, "pwAmt", "PULSE WIDTH AMT", 0, 1, 0, MZ_KNOB, 0) \
    X(P_PITCH_ASSIGN, "pitchAssign", "PITCH MOD ASSIGN", 0, 2, 1, MZ_CHOICE, "1 & 3|ALL|2 & 4") \
    X(P_ATT1, "att1", "ATTENUATOR 1", -1, 1, 0, MZ_BIP, 0) \
    X(P_ATT2, "att2", "ATTENUATOR 2", -1, 1, 0, MZ_BIP, 0) \
    X(P_ATT3, "att3", "ATTENUATOR 3", -1, 1, 0, MZ_BIP, 0) \
    X(P_LFO2_RATE, "lfo2Rate", "LFO 2 RATE", 0, 1, 0.4f, MZ_KNOB, 0) \
    X(P_OSC1_OCT, "osc1Oct", "OSC 1 OCTAVE", 0, 3, 1, MZ_CHOICE, "16'|8'|4'|2'") \
    X(P_OSC2_OCT, "osc2Oct", "OSC 2 OCTAVE", 0, 3, 1, MZ_CHOICE, "16'|8'|4'|2'") \
    X(P_OSC3_OCT, "osc3Oct", "OSC 3 OCTAVE", 0, 3, 1, MZ_CHOICE, "16'|8'|4'|2'") \
    X(P_OSC4_OCT, "osc4Oct", "OSC 4 OCTAVE", 0, 3, 1, MZ_CHOICE, "16'|8'|4'|2'") \
    X(P_OSC1_WAVE, "osc1Wave", "OSC 1 WAVEFORM", 0, 3, 1, MZ_CHOICE, "TRIANGLE|SAW|SQUARE|NARROW PULSE") \
    X(P_OSC2_WAVE, "osc2Wave", "OSC 2 WAVEFORM", 0, 3, 1, MZ_CHOICE, "TRIANGLE|SAW|SQUARE|NARROW PULSE") \
    X(P_OSC3_WAVE, "osc3Wave", "OSC 3 WAVEFORM", 0, 3, 1, MZ_CHOICE, "TRIANGLE|SAW|SQUARE|NARROW PULSE") \
    X(P_OSC4_WAVE, "osc4Wave", "OSC 4 WAVEFORM", 0, 3, 1, MZ_CHOICE, "TRIANGLE|SAW|SQUARE|NARROW PULSE") \
    X(P_OSC2_FREQ, "osc2Freq", "OSC 2 FREQUENCY", -7, 7, 0, MZ_BIP, 0) \
    X(P_OSC3_FREQ, "osc3Freq", "OSC 3 FREQUENCY", -7, 7, 0, MZ_BIP, 0) \
    X(P_OSC4_FREQ, "osc4Freq", "OSC 4 FREQUENCY", -7, 7, 0, MZ_BIP, 0) \
    X(P_SYNC_ENABLE, "syncEnable", "SYNC ENABLE", 0, 1, 0, MZ_BOOL, 0) \
    X(P_SYNC2, "sync2", "SYNC 1>2", 0, 1, 1, MZ_BOOL, 0) \
    X(P_SYNC3, "sync3", "SYNC 2>3", 0, 1, 0, MZ_BOOL, 0) \
    X(P_SYNC4, "sync4", "SYNC 3>4", 0, 1, 0, MZ_BOOL, 0) \
    X(P_MIX_NOISE, "mixNoise", "NOISE", 0, 1, 0, MZ_KNOB, 0) \
    X(P_MIX1, "mix1", "OSCILLATOR 1", 0, 1, 0.5f, MZ_KNOB, 0) \
    X(P_MIX2, "mix2", "OSCILLATOR 2", 0, 1, 0.5f, MZ_KNOB, 0) \
    X(P_MIX3, "mix3", "OSCILLATOR 3", 0, 1, 0, MZ_KNOB, 0) \
    X(P_MIX4, "mix4", "OSCILLATOR 4", 0, 1, 0, MZ_KNOB, 0) \
    X(P_CUTOFF, "cutoff", "CUTOFF", 0, 1, 0.55f, MZ_KNOB, 0) \
    X(P_RES1, "res1", "RESONANCE 1", 0, 1, 0.1f, MZ_KNOB, 0) \
    X(P_RES2, "res2", "RESONANCE 2", 0, 1, 0.1f, MZ_KNOB, 0) \
    X(P_FILTER_MODE, "filterMode", "FILTER MODE", 0, 2, 1, MZ_CHOICE, "SERIES|STEREO|PARALLEL") \
    X(P_SPACING, "spacing", "SPACING", -1, 1, 0, MZ_BIP, 0) \
    X(P_ENV_AMT, "envAmt", "ENVELOPE AMT", -1, 1, 0.3f, MZ_BIP, 0) \
    X(P_KB_TRACK, "kbTrack", "KB TRACKING", 0, 1, 0.5f, MZ_KNOB, 0) \
    X(P_EG1_A, "eg1Attack", "FILTER EG ATTACK", 0, 1, 0.05f, MZ_KNOB, 0) \
    X(P_EG1_D, "eg1Decay", "FILTER EG DECAY", 0, 1, 0.5f, MZ_KNOB, 0) \
    X(P_EG1_S, "eg1Sustain", "FILTER EG SUSTAIN", 0, 1, 0.35f, MZ_KNOB, 0) \
    X(P_EG1_R, "eg1Release", "FILTER EG RELEASE", 0, 1, 0.45f, MZ_KNOB, 0) \
    X(P_EG2_A, "eg2Attack", "AMP EG ATTACK", 0, 1, 0.05f, MZ_KNOB, 0) \
    X(P_EG2_D, "eg2Decay", "AMP EG DECAY", 0, 1, 0.5f, MZ_KNOB, 0) \
    X(P_EG2_S, "eg2Sustain", "AMP EG SUSTAIN", 0, 1, 0.62f, MZ_KNOB, 0) \
    X(P_EG2_R, "eg2Release", "AMP EG RELEASE", 0, 1, 0.45f, MZ_KNOB, 0) \
    X(P_DLY_TIME, "dlyTime", "DELAY TIME", 0, 1, 0.55f, MZ_KNOB, 0) \
    X(P_DLY_SPACING, "dlySpacing", "DELAY SPACING", -1, 1, 0, MZ_BIP, 0) \
    X(P_DLY_FB, "dlyFeedback", "FEEDBACK", 0, 1, 0.35f, MZ_KNOB, 0) \
    X(P_DLY_MIX, "dlyMix", "MIX", 0, 1, 0.15f, MZ_KNOB, 0) \
    X(P_DLY_SYNC, "dlySync", "SYNC / TAP", 0, 1, 0, MZ_BOOL, 0) \
    X(P_DLY_PINGPONG, "dlyPingPong", "PING PONG", 0, 1, 1, MZ_BOOL, 0) \
    X(P_VOLUME, "volume", "MAIN VOLUME", 0, 1, 0.7f, MZ_KNOB, 0) \
    X(P_VCA_MODE, "vcaMode", "VCA MODE", 0, 2, 0, MZ_CHOICE, "AMP ENV|SPLIT|DRONE") \
    X(P_MULTI_TRIG, "multiTrig", "MULTI TRIG", 0, 1, 0, MZ_BOOL, 0) \
    X(P_GLIDE, "glide", "GLIDE", 0, 1, 0, MZ_KNOB, 0) \
    X(P_VOICE_MODE, "voiceMode", "VOICE MODE", 0, 4, 4, MZ_CHOICE, "1 PARA|2 PARA|4 PARA|POLY 4|POLY 8") \
    X(P_WIDE, "wide", "WIDE VOICES", 0, 1, 0.0f, MZ_KNOB, 0) \
    X(P_SPLIT, "split", "LOW SPLIT", 0, 1, 0, MZ_BOOL, 0) \
    X(P_SPLIT_KEY, "splitKey", "SPLIT KEY", 24, 84, 60, MZ_INT, 0) \
    X(P_SPLIT_OCT, "splitOct", "SPLIT OCTAVE", 0, 2, 1, MZ_CHOICE, "-2|-1|0") \
    X(P_SPLIT_LEVEL, "splitLevel", "SPLIT LEVEL", 0, 1, 0.8f, MZ_KNOB, 0) \
    X(P_MOD_WHEEL, "modWheel", "MOD WHEEL", 0, 1, 0, MZ_KNOB, 0) \
    X(P_DLY_BRIGHT, "dlyBright", "DELAY BRIGHT", 0, 1, 0, MZ_BOOL, 0) \
    X(P_DLY_BEND, "dlySyncBend", "DELAY SYNC BEND", 0, 1, 1, MZ_BOOL, 0) \
    X(P_PARA_UNISON, "paraUnison", "PARAPHONIC UNISON", 0, 1, 0, MZ_BOOL, 0) \
    X(P_BEND_RANGE, "bendRange", "BEND RANGE", 1, 12, 2, MZ_INT, 0) \
    X(P_KB_OCTAVE, "kbOctave", "KB OCTAVE", -2, 2, 0, MZ_INT, 0) \
    X(P_VELOCITY, "velocity", "VELOCITY", 0, 1, 0.3f, MZ_KNOB, 0) \
    X(P_DRIFT, "drift", "ANALOG DRIFT", 0, 1, 0.35f, MZ_KNOB, 0) \
    X(P_ROUND_ROBIN, "roundRobin", "ROUND ROBIN", 0, 2, 0, MZ_CHOICE, "OFF|ON|ON+RESET")

#define MZ_ENUM(e, id, name, lo, hi, def, kind, ch) e,
enum { MZ_PARAMS(MZ_ENUM) MZ_NPARAM };
#undef MZ_ENUM

typedef struct {
    const char *id, *name;
    float lo, hi, def;
    int kind;
    const char *choices;   /* "A|B|C" or null */
} mz_param_info;

extern const mz_param_info mz_params[MZ_NPARAM];
int mz_param_find(const char *id);                     /* -1: none */
int mz_param_steps(int p);                             /* a switch's number of choices (0: continuous) */
void mz_param_text(int p, float v, char *out, int n);  /* the value as the panel shows it */
float mz_lfo_hz(float knob);                           /* .07 Hz .. 1.3 kHz */
float mz_lfo2_hz(float knob);                          /* .07 Hz .. 520 Hz */
float mz_env_seconds(float knob);                      /* 2 ms .. 10 s */
float mz_delay_ms(float knob);                         /* 35 .. 780 ms */
float mz_cutoff_hz(float knob);                        /* 20 Hz .. 20 kHz */
int mz_arp_div(float knob);                            /* the RATE / DIV knob's division (an index into mz_divs) */
extern const char *const mz_div_names[];
extern const float mz_div_beats[];                     /* a division's length in quarter notes */
int mz_delay_div(float knob);                          /* the delay's sync division */
#define MZ_NDIVS 10

#ifdef __cplusplus
}
#endif
