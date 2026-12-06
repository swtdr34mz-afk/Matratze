# MATRATZE – Bauauftrag 1.0 (abgestimmt mit Tom am 6.12.2026)

Release: **Mo 7.12.2026, 18:00**. Semi-modularer Synth "in the spirit of the Moog Matriarch", Desktop-Modul (keine Klaviatur).
Grundlage: Matriarch-Handbuch (Signalfluss, alle 90 Patchpunkte, Normalisierungen, Global Settings), Toms Fotos, Tests (SOS, Amazona, Bonedo, CDM).
Plugin-Standard (Skill `swtdr34mz-plugin-standard`) gilt vollständig.

## GUI (abgesegnet: `MATRATZE-Vorschau.jpg`, Renderer `render.py` Variante C, Splitter mit `SPLIT=1`)
- Zweistöckig, ca. 7:5. Oben: ARP/SEQ, MODULATION, UTILITIES, OSCILLATORS, MIXER, FILTERS. Unten: UTILITIES(2)+LFO, ENVELOPE GENERATORS, STEREO DELAY, OUTPUT, PERFORMANCE-Modul.
- Anthrazit-Strukturlack, hellgraue Linien/Schrift, Ausgänge mit hellem Etikett. **Alle Buttons und LEDs Cyan** (statt Rot/Gelb/Blau/Grün).
- Moog-Style-Knöpfe (schwarzer gerippter Rock + Alu-Kappe), Pointer-Wahlknöpfe, fotorealistische Kippschalter, Fader-Leitern, Patchkabel ein/aus.
- PERFORMANCE-Modul: Schriftzug MATRATZE (Outline) + "SEMI-MODULAR PARA / POLY SYNTHESIZER", GLIDE, PLAY/HOLD/TAP ([<KB] [SHIFT] [KB>]),
  VOICES-Box (MODE 1/2/4 PARA, P4/P8 POLY; WIDE VOICES-Knopf; 8 Spread-LEDs L..R), LOW SPLIT-Box (SPLIT-Taste, SPLIT KEY-Display, OCTAVE -2/-1/0, LEVEL),
  Pitch- und Mod-Rad, SWTDR34MZ.
- Kopfleiste: CABLES-Schalter, STUDIO VIEW, + SPLITTER, Preset-Display mit Dropdown, < >, SAVE, FOLDER, ?.
- **SPLITTER**: beliebig viele frei platzierbare Rosetten (1 Mitte + 6 Buchsen, Chromrand), per "+ SPLITTER" erzeugen, ziehen, Rechtsklick löschen,
  im Preset gespeichert. Verteilt ein Signal; mehrere Ausgänge darauf = passive Summe (wie die Mults).

## Klang
- 4 VCOs (Tri/Saw/Square/Narrow Pulse, 16'-2', Freq ±7 HT, Hard Sync 1→2→3→4 mit SYNC ENABLE, PITCH IN-Kaskade, LIN FM, PWM).
- Mixer (CP3): ab ~12 Uhr musikalische Transistor-Sättigung, lauter Kanal drückt die anderen leicht weg; Pegel insgesamt eher halb so laut; Eingänge DC-gekoppelt (CV mischbar). Noise mit HP-Färbung.
- 2x 24-dB-Ladder (904A), **cremig/weich, nicht beißend**; CUTOFF gemeinsam, SPACING verschiebt VCF1; Res 1/2 (Selbstoszillation ab ~3 Uhr); ENV AMT bipolar, KB TRACKING;
  Modi SERIES HP→LP, STEREO LP/LP (VCF1→L, VCF2→R), PARALLEL HP+LP. CUTOFF1 IN ist auf CUTOFF2 IN normalisiert.
- 2 ADSR (2 ms–10 s, echte Langzeiten testen), ENV END OUT, TRIGGER IN. VCA-Modi AMP ENV / SPLIT (Filter-EG→L, Amp-EG→R) / DRONE.
- Stereo-BBD-Delay: 35–780 ms, SPACING (Delay1 vs Delay2), FEEDBACK (Selbstoszillation >2 Uhr), MIX, SYNC/TAP, PING PONG; dunkel/warm, feedbackabhängiges Rauschen,
  Dark/Bright-Schalter, Sync-Bend-Option. Rückseiten-Patchpunkte (Delay Outs, FB2 CV) mit aufnehmen.
- Modulation: LFO .07 Hz–1.3 kHz, Sine/Saw/Ramp/Square/Staircase/Smooth Random, S/H, Noise Out; PITCH/CUTOFF/PW AMT über Mod-Rad; PITCH MOD ASSIGN 1&3/ALL/2&4.
- Utilities: 2 Mults (passiv mischend), 3 invertierende Attenuatoren (8-V-Normal, Kaskade 1→2, Ringmod über CV IN), LFO2 Tri/Square 0.07–520 Hz.
- ARP/SEQ (ARP/SEQ/REC, ORD/FW-BW/RND, OCT/BANK, 4 Sequenzen x 3 Bänke, REST/TIE/RATCHET), MULTI TRIG, Paraphonic Unison als Option.
- **Neu gegenüber Original**: POLY 4/8 (jede Stimme eigenes Stereo-Filterpaar, EGs, VCAs, alle 4 VCOs pro Stimme; gemeinsames Delay),
  **WIDE VOICES** (Stimmen über das Stereobild gefächert + leicht unterschiedlicher SPACING-Versatz), **LOW SPLIT** (Bassstimme unter Splitpunkt, OCT, LEVEL).
- NICHT in 1.0: Morph, Motion Seq, Ext In, Mod Matrix. Später (Wochenplan 16.12.): Federhall + Blackhole-artiger Hall.

## 10 Presets
Tief, dunkel, breit wie Toms Referenzaufnahmen (Grundton 43–55 Hz, L/R-Korrelation ~0.5–0.65, kaum Energie über 4 kHz, gleichmäßig fließend):
Stereo-Filter mit SPACING, SPLIT-VCA, Delay mit Spacing und wenig Mix. Kein Preset klingt von selbst (DRONE/HOLD aus). Erstes Preset: "DEEP MATRON".
Keine Herstellerpresets/-samples, keine Moog-Fotos ins Repo.
