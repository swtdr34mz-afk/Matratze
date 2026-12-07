# HANDOFF – MATRATZE (Stand Mo 7.12.2026, 6:45)

Neuer Chat: zuerst diese Datei lesen, dann `CLAUDE.md`. Tom sagt nur „Weiter mit MATRATZE“.

## Regeln, die gerade gelten
- **NICHTS releasen.** Repo ist privat. Kein Merge, kein `mac`-Label, kein Release, keine Homepage-Karte, kein Discord-Post,
  bis Tom ausdrücklich OK sagt. PR #2 trägt `hold` – drauf lassen.
- Release-Eintrag v1.0.0 existiert noch (ohne Dateien, Repo privat). Beim echten Release: Repo öffentlich, Dateien
  per `build.yml` mit `release_tag` anhängen (oder neue Version), dann Homepage-Karte, Manual, Discord.

## Stand
- `main`: 1.0.0 (PR #1, gemergt). Bauauftrag: `design/DESIGN.md`, abgesegnete Vorschau `design/MATRATZE-Vorschau.jpg`.
- **PR #2, Branch `gui-realism`** (Label `hold`), letzter Commit a9b8305, Build grün (Windows/Linux/Tests).
  Bisher drin:
  - Potis wie auf Toms Matriarch-Foto, 8 Jahre Gebrauch; Kippschalter wie SOLARIUM-23A; feineres Logo; kein dunkler Rahmen;
    Splitter neben dem Logo; Kabel biegen sich in die Buchsen.
  - Platte heller, matter, feiner (`tools/make_panel.py` → `assets/plate.jpg`).
  - Taster (`src/Art.cpp` `button()`) und Räder (`PluginEditor.cpp` `Wheel`) abgenutzt; lange Kabel hängen durch
    (`sag` in `PluginEditor.cpp`).
  - Presets: mehr Körper in 400–1000 Hz, weniger über 2,5 kHz (DEEP MATRON, KOPFKISSEN, TIEFSCHLAF SPLIT, RING DER NACHT);
    BETTKANTE BASS breit (neuer Test in `tests/demo.c`). Gemessen gegen MATR_1/MATR_2 (Bänder <150/150–400/400–1k/1–2.5k/>2.5k:
    Referenz ca. 41–58 / 20–29 / 21–26 / 2–4 / 0,1–0,2 %).
  - CI legt die Panel-Bilder zusätzlich auf den Branch `renders-gui-realism` (Artefakte sind vom Chat aus nicht erreichbar):
    `git fetch --depth 1 origin renders-gui-realism && git archive FETCH_HEAD | tar -x -C /tmp/r`.
- Presets (2. Runde 7.12.): mit `tests/render_preset.c` (spielt wie die Referenzaufnahmen) gegen MATR_1/2 abgestimmt –
  Referenz: Schwerpunkt 246–315 Hz, 90–95 % unter 550 Hz, >2,5 kHz 0,07–0,24 %, L/R 0,54. Alle 10 Presets liegen jetzt
  bei 226–315 Hz, 85–96 %, ≤0,35 %, L/R 0,44–0,55. Die 10 Presets stehen im Menü-Ordner SIGNATURE, INIT außerhalb.
- Kabel: hängen jetzt wie echte (Kette unter Schwerkraft, `cablePath` in `src/Art.cpp`). Demo-Splitter im Render neben dem
  Logo. Jeder Splitter hat einen An/Aus-Knopf (Cyan-LED oben rechts in der Rosette; aus = Kabel tragen nichts, im Projekt gespeichert).
- Gestrichen: Buchsen auf der Rückseite (Tom: brauchen wir nicht).

## Offen / nächster Schritt
1. Bilder vom Branch `renders-gui-realism` holen, selbst prüfen (Platte, Taster, Räder, Kabeldurchhang, Überlappungen),
   Tom zeigen.
2. Toms Feedback nach dem Hören in der DAW einarbeiten (Presets, Klang).
3. Erst nach Toms OK: `hold` weg, `mac`-Label, Merge, Release wie oben.

## Werkzeuge im Chat
- Kein JUCE-Build lokal möglich (Grafik-Bibliotheken fehlen, keine Installs). Klang lässt sich ohne JUCE prüfen:
  `cc -O2 -Idsp tests/demo.c dsp/*.c -lm -o demo && ./demo` (schreibt `out/*.wav`).

## Stand 7.12.2026 (morgens)
- Kabel (Verlet-Kette) und Splitter-Knopf im echten CI-Render geprüft: ok. Logo zurück auf die feine Version (wie 4d33714), Toms Wunsch.
- Schrift (Toms OK 7.12): Buchsen 12 px, Regler 13 px (PRINT 1.3). Jeder Buchsen-/Knopfname bekommt genau den Platz bis zum Nachbarn
  (jackRoom/buttonRoom), Oszillator- und Delay-Buchsen etwas weiter auseinander (design/render.py, dann tools/make_panel.py).
- Neue Splitter: links neben dem Logo (980, 689), dann rechts davon (1496, 689); frei von Rahmen und Schriftzug.
- Achtung: jeder Push bricht den laufenden CI-Build ab – vor dem Zeigen prüfen, dass renders-gui-realism zum letzten Commit gehört.
- Weiter: hold, kein Merge, kein Release.
- 7.12 09:00: Tom hat die Testversion gespielt: darf in den Beta-Bereich. Gefixt: Fenster beim ersten Öffnen (FL Studio zu groß), Splitpunkt C3.
  Beta-Ablauf: PR #3 (beta.yml, nur Workflow) muss nach main (kein Release, auto-release reagiert nur auf VERSION/CHANGES.md),
  Secret DISCORD_WEBHOOK_BETA im Repo, dann auf PR #2 die Labels `beta` + `mac` setzen. `hold` bleibt.
- REGEL: keine Personennamen in PR-Titeln, Release-Notizen, Commits oder Posts (der Beta-Post nahm den PR-Titel). beta.yml postet den PR-Titel nicht mehr.
