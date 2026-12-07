# MATRATZE

A free semi-modular para / poly synthesizer in the spirit of the Moog Matriarch, as a desktop module - deep, dark and
wide. VST3 / AU / LV2 / Standalone for Windows, macOS and Linux, by swtdr34mz.

![MATRATZE](docs/panel.png)

## What it is

- **Four oscillators in every voice**: 16' to 2', triangle, saw, square, narrow pulse; FREQUENCY +-7 semitones on
  oscillators 2-4; hard sync 1>2>3>4 (SYNC ENABLE, the LEDs pick who follows); PITCH IN (it cascades into the next
  oscillators), PWM IN, LIN FM IN, WAVE OUT.
- **Mixer**: four channels and noise; past noon it saturates like a transistor ladder - loud channels push the others
  down a little.
- **Two 24 dB ladder filters**, creamy rather than biting: CUTOFF for both, SPACING pulls filter 1 away, RESONANCE 1 / 2
  (self-oscillating past 3 o'clock), ENVELOPE AMT (bipolar), KB TRACKING. Modes SERIES (HP into LP), STEREO (LP left,
  LP right), PARALLEL (HP plus LP).
- **Two envelopes**, 2 ms to 10 s (really: tested), with TRIGGER IN and ENV END OUT (patch one into the other: it loops).
  The VCAs as AMP ENV, SPLIT (filter envelope left, amp envelope right) or DRONE.
- **Stereo delay**: two dark bucket brigades, 35-780 ms, SPACING, FEEDBACK that runs away past 2 o'clock, MIX, SYNC to the
  tempo, PING PONG; hiss that rides on the signal; DARK / BRIGHT and SYNC BEND in the studio view.
- **Modulation**: LFO (0.07 Hz - 1.3 kHz, sine, saw, ramp, square, staircase, smooth random, S/H, noise) through the MOD
  wheel to pitch (1&3 / ALL / 2&4), cutoff and pulse width; LFO 2 (triangle, square); three attenuators (the first two
  cascade, CV IN makes them VCAs - ring modulation); two passive mults.
- **74 patch points** with the normals of a semi-modular: it plays without a single cable. Every voice gets its own
  patch. **Splitters**: drop as many seven-jack rosettes on the panel as you like - one signal to six places, or many mixed.
- **Voices**: 1, 2 or 4 paraphonic (one filter pair, PARAPHONIC UNISON optional) or **POLY 4 / POLY 8** (every voice
  its own filters, envelopes and all four oscillators); **WIDE VOICES** spreads them across the stereo field, each a
  little differently filtered; **LOW SPLIT**: a bass voice with the same sound below a split key (OCTAVE, LEVEL).
- **ARP / SEQ**: arpeggiator (ORD, FW/BW, RND over 1-3 octaves), 4 sequences x 3 banks, REC with REST, TIE and RATCHET,
  an external clock through RATE / DIV IN; PLAY, HOLD, TAP.
- **STUDIO VIEW**: every control as a fader, nothing behind a menu. **Section zoom**: click a section's name.
- The window: any size (the first time as large as the screen allows), kept with the project and for new instances.
  Tooltips and the ? button (the manual), right-click any control for the host's MIDI learn, CC 74 moves the cutoff
  around its knob, the mod wheel and pitch bend from your keyboard.
- **10 factory sounds**, deep and dark, starting with DEEP MATRON; your own with SAVE (Documents / MATRATZE / Presets),
  FOLDER opens that folder or imports presets (.mzp, or a .zip of them).

## Download and install

From the [releases](https://github.com/swtdr34mz-afk/Matratze/releases) or [the homepage](https://swtdr34mz-afk.github.io):

- **Windows**: `MATRATZE-<version>-Windows.zip` - put `MATRATZE.vst3` into `C:\Program Files\Common Files\VST3`.
- **Mac**: `MATRATZE-<version>-macOS.pkg` - the installer puts VST3, AU and the app in place (no Terminal needed).
- **Linux**: `MATRATZE-<version>-Linux.tar.gz` - VST3 into `~/.vst3`, LV2 into `~/.lv2`, or run the standalone app.

## Build

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

JUCE 8 comes from GitHub (or `-DMZ_JUCE_DIR=/path/to/JUCE`). The engine's tests:

    cd tests && cc -O2 -o demo demo.c ../dsp/matratze.c ../dsp/params.c ../dsp/patch.c ../dsp/presets.c -lm && ./demo

The panel's layout comes from the approved preview (`design/render.py`): `python3 tools/make_panel.py` writes
`src/Layout.h` and `assets/plate.jpg`. `tools/render` draws the panel and every zoomed section as pictures.

## Credits

Fonts: Roboto (SIL Open Font License, `fonts/OFL-Roboto.txt`). Built with JUCE.

Unofficial and independent - not affiliated with Moog Music. Matriarch is a trademark of its owner, named here only to
describe the inspiration. No sounds, samples or pictures of the original are part of this plugin.

License: MPL-2.0.
