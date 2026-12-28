# Changes

## Unreleased

## 2.0
- The filter envelope now opens the filter all the way: with CUTOFF closed and the envelope amount at its end it used to stop short of the top. The lower half of the amount knob is as before, the upper half reaches further. Your projects and presets sound as they did. <!-- no-announce -->

## 1.9
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 1.8
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 1.7
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.6
- Fix: PARA and POLY next to the voice MODE are no longer printed twice when lit. <!-- no-announce -->
- The toggle switches are rebuilt as real 3D models: left, middle and right now read at a glance. <!-- no-announce -->

## 1.5
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.4
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.3
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.2
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.1.15
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 1.1.14
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 1.1.13
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 1.1.12
- Fix: MIDI Learn now writes clean automation (no host calls from the audio thread). <!-- no-announce -->

## 1.1.11
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.1.10
- Sound: more analogue - the oscillators drift slowly like real VCOs (a gentle wander every few seconds instead of a fast wobble). <!-- no-announce -->

## 1.1.9
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 1.1.8
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.1.7
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.1.6
- New in the manual (online and inside the plugin): Patching 101, seven first patches step by step - how cables work, LFO wobble, depth with the attenuator, random stereo, a looping envelope, ring-mod bells, one signal to many places
- Patching now works like the original: ENV END OUT is a gate while its envelope rests (filter EG 5 V, amp EG 8 V), so it can hold the other envelope open, and ATTENUATOR 2's input is +8 V by itself like the other two (it was attenuator 1's output)

## 1.1.5
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 1.1.4
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 1.1.3
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 1.1.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 1.1.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 1.1.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - KOPFKISSEN (pad), FEDERKERN (poly) and BETTKANTE BASS (bass). MATRATZE is an instrument to learn, not a preset dispenser
- Already had MATRATZE? Your own presets stay right where they are, and the old factory presets (the other seven SIGNATURE sounds) are kept for you in Presets/Legacy, cables and all
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 1.0.5
- New: VCM (the presets folder menu): every voice gets its own small, fixed character - a few cents off, a filter a little brighter or darker, a touch louder or quieter - like a real instrument built from voice cards. OFF by default, so existing sounds stay as they are
- New: CLAP version in every download (Windows: put the .clap into C:\Program Files\Common Files\CLAP, Linux: ~/.clap; the Mac installer does it for you)
<!-- no-announce -->

## 1.0.4
- Fixed: on systems set to a language that writes decimals with a comma (Polish, German, French ...), the presets loaded with the filter closed and some stayed silent - they now load correctly in every language (Linux especially)

## 1.0.3
- ROUND ROBIN (STUDIO VIEW, SETTINGS) as on the Matriarch: OFF - a new note takes the lowest free oscillator; ON - each new note goes to the next oscillator in turn, so arpeggios walk through four different timbres; ON+RESET - the same, starting from oscillator 1 at every PLAY and every pass of the sequence

## 1.0.2
- ARP/SEQ switches (MODE, DIRECTION, OCT / BANK) and the horizontal switches answer exactly on the names printed under them again; a click on a lever steps to the next position

## 1.0.1
- more punch and weight: a held bass is never stolen by a chord (POLY 4), a broad bass lift at the output, the filter growls as it is driven (each ladder stage bends a little) and keeps more of its bass at high resonance
- every name keeps clear of the section frames and dividers; the ARP/SEQ switches centred over their positions; VCA MODE's words fit inside OUTPUT
- ear guard: whatever is patched, the output stays under -3 dBFS, loud piercing highs are pulled down, and a runaway patch falls silent instead of reaching the speakers (tested with every single-cable patch and a deliberately screaming one)
- WIDE VOICES at 0 everywhere (default and factory sounds); the factory sounds play POLY 4
- PARA modes like the hardware: each key its own oscillator with its own gate - a released key's oscillator goes quiet while others are held (no notes left ringing), free oscillators are silent, all fade together after the last key; PARAPHONIC UNISON off by default (as on the hardware)
- the SWTDR34MZ logo on the PERFORMANCE module; the rate LEDs (arp, LFO 1 and 2, delay) beside their knobs, clear of the names
- STUDIO VIEW: the hints sit in the free space beside the last sections (no longer over the faders), fader names keep a gap to their neighbours
- the window opens at a comfortable size the first time (at most the standard size and 70 % of the screen; it was far too big in FL Studio) and never larger than the screen
- LOW SPLIT: the split point starts at C3
- bigger print everywhere: jack labels ~12 px, knob labels ~13 px in the standard window; jack and button names get exactly the room to their neighbours; the oscillators' and the delay's jacks a little further apart
- the MATRATZE logo in the drawn style: thin outline, red and cyan lines just off register
- every splitter has its own on/off button (lit cyan when on); off, nothing passes through it, its cables stay plugged
- the plate lighter, matter and finer; buttons and wheels worn like the knobs; cables hang like real ones (a soft U, no kinks)
- presets: more body in the low mids, less top (DEEP MATRON, KOPFKISSEN, TIEFSCHLAF SPLIT, RING DER NACHT), BETTKANTE BASS wide
- presets matched once more to the reference takes (warm low mids, little top, wide); the 10 factory sounds in a SIGNATURE folder

## 1.0.0
- MATRATZE 1.0: a semi-modular para / poly synth in the spirit of the Moog Matriarch, as a desktop module
- four VCOs per voice (16' to 2', triangle / saw / square / narrow pulse, hard sync 1>2>3>4, linear FM, PWM, the PITCH IN cascade)
- a mixer that saturates past noon, noise; two 24 dB ladder filters (series HP>LP, stereo LP/LP, parallel HP+LP) with SPACING
- two ADSRs (2 ms to 10 s) with TRIGGER IN and ENV END OUT; the VCAs as AMP ENV, SPLIT (filter envelope left, amp envelope right) or DRONE
- a dark stereo BBD-style delay: spacing, ping pong, tempo sync, feedback that runs away past 2 o'clock
- LFO with S/H and noise, LFO 2, three attenuators, two mults; 74 patch points with their normals, every voice its own patch
- splitters: as many seven-jack rosettes as you like, anywhere on the panel, saved with the sound
- voice modes 1, 2, 4 paraphonic and POLY 4 / POLY 8, WIDE VOICES across the stereo field, a LOW SPLIT bass voice
- ARP / SEQ: arpeggiator (ORD, FW/BW, RND, 1-3 octaves), 4 sequences x 3 banks with REC, REST, TIE and RATCHET
- STUDIO VIEW: a fader for every control; section zoom, any window size, tooltips and the ? button, presets with SAVE / FOLDER / import
- 10 deep, dark, wide factory sounds, starting with DEEP MATRON

