#!/usr/bin/env python3
"""MATRATZE's panel from the approved preview (design/render.py, variant C, the splitter version):
  - assets/plate.jpg  the case, the textured anthracite plate with the room's lamp, dust and smudges between the parts
                      (at 1.5x; everything else - lines, words, knobs, jacks, switches - the plugin draws itself, sharp
                      at any size)
  - src/Layout.h      every part's place, size, label and what it is wired to (a parameter or a jack)
Run from the repository:  python3 tools/make_panel.py"""
import math, os, random, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, 'design'))
import render as R   # the approved layout (MODS), unchanged

# variant C's canvas (1725 x 1240, frame origin 62, 78) cropped to the plate, the header row above it and a thin rim
# of the case: no wide dark border round the panel
OX, OY = 62 - 109, 78 - 53         # the photo frame's origin on the canvas
W, H = 1581, 1183                  # the canvas (the editor's own size)
ROW2 = (-1530, 548)                # the modules from x0 >= 1605 go to the second row
PX0, PY0 = OX + 75 - 18, OY + R.PT - 22
PX1, PY1 = OX + 1600 + 18, OY + R.PB + 548 + 22
PERF = (OX + 970, OY + R.PT + 548, OX + 1600, OY + R.PB + 548)

def off(m):
    return (0, 0) if m['x0'] < 1605 else ROW2

# ------------------------------------------------------------------------------------------- what is wired where ---
def wiring():
    """(module index, element index) -> id"""
    ids = {}
    util = 0
    for mi, m in enumerate(R.MODS):
        name = m['name']
        els = m['els']
        if name == 'UTILITIES':
            util += 1
            jl = [i for i, e in enumerate(els) if e[0] in (R.J, R.JO)]
            if util == 1:
                names = ['mult1a', 'mult1b', 'mult1c', 'mult1d', 'att1In', 'att1Out', 'att1Cv', 'att2In', 'att2Out', 'att2Cv']
                kn = ['att1', 'att2']
            else:
                names = ['mult2a', 'mult2b', 'mult2c', 'mult2d', 'att3In', 'att3Out', 'att3Cv', 'lfo2RateIn', 'lfo2TriOut', 'lfo2SqOut']
                kn = ['att3', 'lfo2Rate']
            for k, i in enumerate(jl):
                ids[(mi, i)] = names[k]
            ki = [i for i, e in enumerate(els) if e[0] in (R.K, R.KB)]
            for k, i in enumerate(ki):
                ids[(mi, i)] = kn[k]
            for i, e in enumerate(els):
                if e[0] == R.LED:
                    ids[(mi, i)] = 'led:lfo2'
            continue
        if name == 'OSCILLATORS':
            osc = -1
            for i, e in enumerate(els):
                lab = e[3]
                if lab == 'PITCH IN':
                    osc += 1
                n = osc + 1
                ids[(mi, i)] = {'PITCH IN': f'osc{n}Pitch', 'WAVE OUT': f'osc{n}Out', 'PWM IN': f'osc{n}Pwm', 'LIN FM IN': f'osc{n}Fm',
                                'OCTAVE': f'osc{n}Oct', 'WAVEFORM': f'osc{n}Wave', 'SYNC ENABLE': 'syncEnable',
                                'FREQUENCY': f'osc{n}Freq'}.get(lab, f'led:sync{n}' if e[0] == R.LED else '')
            continue
        if name == 'ENVELOPE GENERATORS':
            eg = 0
            seen = set()
            for i, e in enumerate(els):
                lab = e[3]
                if lab in seen:
                    eg = 1
                    seen = set()
                seen.add(lab)
                n = eg + 1
                ids[(mi, i)] = {'TRIGGER IN': f'eg{n}TrigIn', 'ENV OUT': f'eg{n}Out', 'ENV END OUT': f'eg{n}End', 'ATTACK': f'eg{n}Attack',
                                'DECAY': f'eg{n}Decay', 'RELEASE': f'eg{n}Release', 'SUSTAIN': f'eg{n}Sustain'}[lab]
            continue
        table = {
            'ARP/SEQ': {'RATE / DIV IN': 'arpRateIn', 'CV OUT': 'kbCvOut', 'VEL OUT': 'velOut', 'GATE OUT': 'gateOut', 'RATE / DIV': 'arpRate',
                        '': 'led:arp', 'MODE': 'arpMode', 'DIRECTION': 'arpDir', 'OCT / BANK': 'arpOct', 'SEQUENCE': 'seqNum',
                        'REST': 'act:rest', 'TIE': 'act:tie', 'RATCHET': 'act:ratchet'},
            'MODULATION': {'RATE IN': 'lfoRateIn', 'NOISE OUT': 'noiseOut', 'SYNC IN': 'lfoSyncIn', 'S / H OUT': 'shOut', 'WAVE OUT': 'lfoOut',
                           'RATE': 'lfoRate', '': 'led:lfo', 'WAVEFORM': 'lfoWave', 'PITCH AMT': 'pitchAmt', 'PITCH MOD ASSIGN': 'pitchAssign',
                           'CUTOFF AMT': 'cutoffAmt', 'PULSE WIDTH AMT': 'pwAmt'},
            'MIXER': {'NOISE IN': 'mixNoiseIn', 'OSC 1 IN': 'mixOsc1In', 'OSC 2 IN': 'mixOsc2In', 'OUTPUT': 'mixOut', 'OSC 3 IN': 'mixOsc3In',
                      'OSC 4 IN': 'mixOsc4In', 'NOISE': 'mixNoise', 'OSCILLATOR 1': 'mix1', 'OSCILLATOR 2': 'mix2', 'OSCILLATOR 3': 'mix3',
                      'OSCILLATOR 4': 'mix4'},
            'FILTERS': {'VCF 1 IN': 'vcf1In', 'VCF 2 IN': 'vcf2In', 'VCF 1 OUT': 'vcf1Out', 'VCF 2 OUT': 'vcf2Out', 'CUTOFF 1 IN': 'cutoff1In',
                        'CUTOFF 2 IN': 'cutoff2In', 'ENV AMT IN': 'envAmtIn', 'CUTOFF': 'cutoff', 'RESONANCE 1': 'res1', 'RESONANCE 2': 'res2',
                        'FILTER MODE': 'filterMode', 'SPACING': 'spacing', 'ENVELOPE AMT': 'envAmt', 'KB TRACKING': 'kbTrack'},
            'STEREO DELAY': {'FB CV IN': 'dlyFbIn', 'DELAY 1 IN': 'dly1In', 'DELAY 2 IN': 'dly2In', 'MIX IN': 'dlyMixIn', 'TIME 1 IN': 'dlyTime1In',
                             'TIME 2 IN': 'dlyTime2In', 'TIME': 'dlyTime', '': 'led:delay', 'SPACING': 'dlySpacing', 'FEEDBACK': 'dlyFeedback',
                             'MIX': 'dlyMix', 'SYNC / TAP': 'dlySync', 'PING PONG': 'dlyPingPong'},
            'OUTPUT': {'VCA 1 IN': 'vca1In', 'VCA 2 IN': 'vca2In', 'VCA 1 CV IN': 'vca1Cv', 'VCA 2 CV IN': 'vca2Cv', 'MAIN VOLUME': 'volume',
                       'VCA MODE': 'vcaMode', 'PARAPHONY': 'voiceMode', 'MULTI TRIG': 'multiTrig'},
        }[name]
        for i, e in enumerate(els):
            ids[(mi, i)] = table[e[3]]
    return ids

KIND = {R.J: 'JACK_IN', R.JO: 'JACK_OUT', R.K: 'KNOB', R.KB: 'KNOB_BIP', R.KC: 'KNOB_CUT', R.SEL: 'SELECTOR', R.TG: 'TOGGLE',
        R.TGH: 'TOGGLE_H', R.BT: 'BUTTON', R.LED: 'LED', R.SL: 'SLIDER', R.BOX: 'PARA_BOX'}

def elements():
    """every part: (kind, x, y, size, label, id, options, flags, module)"""
    ids = wiring()
    out = []
    for mi, m in enumerate(R.MODS):
        dx, dy = off(m)
        for i, e in enumerate(m['els']):
            kind, lab = e[0], e[3]
            x, y = OX + e[1] + dx, OY + e[2] + dy
            opts, flags, size = '', 0, 0.0
            if kind in (R.K, R.KB):
                size = 25
            elif kind == R.KC:
                size = 38
            elif kind == R.SEL:
                size = 19; opts = '|'.join(e[4])
            elif kind in (R.TG, R.TGH):
                opts = '|'.join(e[4]); flags = 1 if (kind == R.TG and len(e) >= 6) else 0   # 1: options in a row under it
            elif kind == R.BT:
                big = len(e) > 4 and e[4] == 'big'
                size = 38 if big else 32
            elif kind == R.LED:
                size = 3.6
            elif kind in (R.J, R.JO):
                size = 9.2
            elif kind == R.SL:
                size = 115
            elif kind == R.BOX:
                size = 82; opts = '1|2|4'
            out.append((KIND[kind], x, y, size, lab, ids.get((mi, i), ''), opts, flags, mi))
    # the PERFORMANCE module (as the preview draws it)
    x0, y0, x1, y1 = PERF
    P = len(R.MODS)
    gy = y0 + 195; gx = x0 + 70
    out.append(('KNOB', gx, gy, 23, 'GLIDE', 'glide', '', 0, P))
    for i, (t, cap, pid) in enumerate([('PLAY', '[ < KB ]', 'play'), ('HOLD', '[ SHIFT ]', 'hold'), ('TAP', '[ KB > ]', 'act:tap')]):
        out.append(('BUTTON_PERF', x0 + 180 + i * 62, gy, 34, t, pid, cap, 0, P))
    vx, vy = x0 + 95, y0 + 318
    out.append(('SELECTOR_VOICES', vx, vy, 20, 'MODE', 'voiceMode', '1|2|4|P4|P8', 0, P))
    out.append(('KNOB', x0 + 225, vy, 22, 'WIDE VOICES', 'wide', '', 0, P))
    out.append(('SPREAD', x0 + 342, vy - 8, 12, 'SPREAD', 'spread', '', 0, P))
    ly = y0 + 440
    out.append(('BUTTON', x0 + 65, ly, 32, 'SPLIT', 'split', '', 0, P))
    out.append(('KEY_DISPLAY', x0 + 150, ly - 2, 32, 'SPLIT KEY', 'splitKey', '', 0, P))
    out.append(('TOGGLE_OCT', x0 + 250, ly - 2, 0, 'OCTAVE', 'splitOct', '-2|-1|0', 0, P))
    out.append(('KNOB', x0 + 352, ly - 4, 19, 'LEVEL', 'splitLevel', '', 0, P))
    for i, (t, pid) in enumerate([('PITCH', 'pitchWheel'), ('MOD', 'modWheel')]):
        out.append(('WHEEL', x0 + 455 + i * 85, (y0 + 160 + y0 + 470) / 2, 155, t, pid, '', 0, P))
    return out

def sections():
    s = []
    for mi, m in enumerate(R.MODS):
        dx, dy = off(m)
        s.append((m['name'], OX + m['x0'] + dx, OY + R.PT + dy, OX + m['x1'] + dx, OY + R.PB + dy,
                  [OX + d + dx for d in m['divs']]))
    x0, y0, x1, y1 = PERF
    s.append(('PERFORMANCE', x0, y0, x1, y1, []))
    return s

# --------------------------------------------------------------------------------------------- where parts sit ---
def mask_for(scale):
    """the parts' areas (dust and smudges stay off them), in the plate image's pixels"""
    mw, mh = int(W * scale), int(H * scale)
    mask = Image.new('L', (mw, mh), 0)
    md = ImageDraw.Draw(mask)
    s = scale
    for kind, x, y, size, lab, pid, opts, flags, mi in elements():
        X, Y = x * s, y * s
        if kind.startswith('JACK'):
            r = size * s; md.ellipse([X - r * 1.5, Y - r * 1.5, X + r * 1.5, Y + r * 2.6], fill=255)
        elif kind.startswith('KNOB'):
            r = size * s; md.ellipse([X - r * 1.45, Y - r * 1.45, X + r * 1.6, Y + r * 1.7], fill=255)
        elif kind.startswith('SELECTOR'):
            r = size * s; md.ellipse([X - r * 1.6, Y - r * 2.2, X + r * 1.6, Y + r * 1.7], fill=255)
        elif kind.startswith('TOGGLE'):
            md.rectangle([X - 30 * s, Y - 30 * s, X + 30 * s, Y + 16 * s], fill=255)
        elif kind.startswith('BUTTON'):
            w = size * s; md.rectangle([X - w * 0.8, Y - w * 0.8, X + w * 0.9, Y + w], fill=255)
        elif kind == 'LED':
            md.ellipse([X - 9 * s, Y - 9 * s, X + 9 * s, Y + 9 * s], fill=255)
        elif kind == 'SLIDER':
            md.rectangle([X - 34 * s, Y - 125 * s, X + 34 * s, Y + 137 * s], fill=255)
        elif kind == 'PARA_BOX':
            md.rectangle([X - 45 * s, Y - 45 * s, X + 45 * s, Y + 45 * s], fill=255)
        elif kind == 'WHEEL':
            md.rectangle([X - 26 * s, Y - size * s - 6 * s, X + 26 * s, Y + size * s + 26 * s], fill=255)
        elif kind in ('SPREAD', 'KEY_DISPLAY'):
            md.rectangle([X - 55 * s, Y - 20 * s, X + 55 * s, Y + 46 * s], fill=255)
    x0, y0, x1, y1 = PERF
    md.rectangle([(x0 + 20) * s, (y0 + 25) * s, (x1 - 20) * s, (y0 + 100) * s], fill=255)
    md.rectangle([(x0 + 18) * s, (y1 - 40) * s, (x0 + 180) * s, (y1 - 10) * s], fill=255)
    return np.array(mask)

def plate(scale, path):
    s = scale
    Wp, Hp = int(W * s), int(H * s)
    case = R.panel_texture(Wp, Hp, (17, 17, 18), 3)
    L = R.lamp(Wp, Hp, Wp * 0.28, -Hp * 0.1, Wp * 0.5, 0.45)
    img = Image.fromarray(np.clip(case * L[..., None], 0, 255).astype(np.uint8)).convert('RGBA')
    px0, py0, px1, py1 = PX0 * s, PY0 * s, PX1 * s, PY1 * s
    pw, ph = int(px1 - px0), int(py1 - py0)
    # Tom, 7.12.: the plate lighter, matter and finer - a fine powder-coat grain, no blotches, the lamp only a soft glow
    rng = np.random.default_rng(11)
    n = rng.normal(0, 1, (ph, pw)).astype(np.float32)
    soft = np.array(Image.fromarray(((n * 20) + 128).clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8 * s)), np.float32) - 128
    tex = np.array((64, 65, 68), np.float32)[None, None, :] + (n * 1.6 + soft * 0.18)[..., None]
    LL = R.lamp(pw, ph, pw * 0.3, ph * 0.05, pw * 0.42, 0.09)
    pl = np.clip(tex * LL[..., None], 0, 255)
    yy, xx = np.mgrid[0:ph, 0:pw]
    e = np.minimum.reduce([xx, yy, pw - 1 - xx, ph - 1 - yy]).astype(np.float32)
    pl *= (0.75 + 0.25 * np.clip(e / (3 * s), 0, 1))[..., None]
    pl[(yy < 2 * s)] += 25
    pl[(xx < 2 * s)] += 15
    img.paste(Image.fromarray(np.clip(pl, 0, 255).astype(np.uint8)), (int(px0), int(py0)))
    # dust, lint and smudges: only on the free plate, between the parts
    mk = mask_for(s)
    dust = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 0)); ddr = ImageDraw.Draw(dust)
    rnd = random.Random(42)
    for _ in range(int(pw * ph / (s * s) / 2600)):
        x = rnd.uniform(px0 + 8 * s, px1 - 8 * s); y = rnd.uniform(py0 + 8 * s, py1 - 8 * s)
        if mk[int(y), int(x)]: continue
        rr = rnd.choice([0.5, 0.6, 0.7, 0.9, 1.1, 1.4]) * s * (1.6 if rnd.random() < 0.05 else 1)
        v = rnd.randint(140, 200); a = rnd.randint(35, 105)
        ddr.ellipse([x - rr, y - rr * rnd.uniform(.6, 1), x + rr, y + rr], fill=(v, v, v - 5, a))
        if rnd.random() < 0.06:
            ang = rnd.uniform(0, 6.28); ln = rnd.uniform(4, 11) * s
            pts = [(x + math.cos(ang) * t * ln + math.sin(t * 5) * s, y + math.sin(ang) * t * ln) for t in np.linspace(0, 1, 6)]
            ddr.line(pts, fill=(190, 190, 185, 90), width=max(1, int(0.5 * s)))
    sm = Image.new('L', (Wp, Hp), 0); sdr = ImageDraw.Draw(sm)
    for _ in range(7):
        x = rnd.uniform(px0, px1); y = rnd.uniform(py0, py1); rr = rnd.uniform(14, 30) * s
        for k in range(14):
            q = rr * (1 - k / 14)
            sdr.ellipse([x - q * 1.2, y - q * 0.8, x + q * 1.2, y + q * 0.8], outline=rnd.randint(10, 22), width=max(1, int(1.2 * s)))
    sm = sm.filter(ImageFilter.GaussianBlur(1.6 * s))
    sma = np.array(sm, np.float32) * (1 - mk / 255.0)
    smud = np.zeros((Hp, Wp, 4), np.float32); smud[..., :3] = 160; smud[..., 3] = sma * 1.3
    img.alpha_composite(Image.fromarray(np.clip(smud, 0, 255).astype(np.uint8), 'RGBA'))
    img.alpha_composite(dust)
    # a scratch at the plate's lower edge, a chipped corner
    ImageDraw.Draw(img).line([(px0 + pw * 0.62, py1 - 8 * s), (px0 + pw * 0.62 + 26 * s, py1 - 11 * s)], fill=(120, 120, 118, 140), width=max(1, int(0.8 * s)))
    ImageDraw.Draw(img).polygon([(px1 - 1, py1 - 7 * s), (px1 - 1, py1 - 1), (px1 - 9 * s, py1 - 1)], fill=(30, 30, 32, 255))
    img.convert('RGB').save(path, quality=88, optimize=True)
    print('wrote', path, img.size, os.path.getsize(path) // 1024, 'kB')

def layout_h(path):
    def F(v):
        t = ('%.2f' % float(v)).rstrip('0')
        return (t + '0' if t.endswith('.') else t) + 'f'
    def q(t):
        return '"' + t.replace('\\', '\\\\').replace('"', '\\"') + '"'
    L = ['/* SPDX-License-Identifier: MPL-2.0', ' * Copyright (C) 2026 swtdr34mz (MATRATZE) */',
         '/* The panel\'s parts: made by tools/make_panel.py from the approved preview (design/render.py) - do not edit. */',
         '#pragma once', '', 'namespace mz_layout {', '',
         f'constexpr float W = {F(W)}, H = {F(H)};',
         f'constexpr float PLATE_X0 = {F(PX0)}, PLATE_Y0 = {F(PY0)}, PLATE_X1 = {F(PX1)}, PLATE_Y1 = {F(PY1)};',
         f'constexpr float HEADER_Y = {F(OY + R.PT - 22 - 38)};', '',
         'enum Kind { JACK_IN, JACK_OUT, KNOB, KNOB_BIP, KNOB_CUT, SELECTOR, TOGGLE, TOGGLE_H, BUTTON, LED, SLIDER, PARA_BOX,',
         '            BUTTON_PERF, SELECTOR_VOICES, SPREAD, KEY_DISPLAY, TOGGLE_OCT, WHEEL };', '',
         '/* x, y: the centre; size: a knob\'s or jack\'s radius, a button\'s width, a slider\'s half travel, a wheel\'s half',
         '   height; id: a parameter\'s id, a jack\'s id (jacks.h), or led:/act: for the LEDs and the momentary buttons;',
         '   options: a switch\'s positions ("A|B|C"); flags: 1 = a toggle\'s options in a row under it */',
         'struct Element { Kind kind; float x, y, size; const char *label, *id, *options; int flags, section; };', '',
         'static const Element elements[] = {']
    for kind, x, y, size, lab, pid, opts, flags, mi in elements():
        L.append(f'    {{ {kind}, {F(x)}, {F(y)}, {F(size)}, {q(lab)}, {q(pid)}, {q(opts)}, {flags}, {mi} }},')
    L += ['};', '', 'struct Section { const char *name; float x0, y0, x1, y1; float divs[3]; int ndivs; };',
          'static const Section sections[] = {']
    for name, x0, y0, x1, y1, divs in sections():
        d = (divs + [0, 0, 0])[:3]
        L.append(f'    {{ {q(name)}, {F(x0)}, {F(y0)}, {F(x1)}, {F(y1)}, {{ {F(d[0])}, {F(d[1])}, {F(d[2])} }}, {len(divs)} }},')
    L += ['};', '', '} // namespace mz_layout', '']
    open(path, 'w').write('\n'.join(L))
    print('wrote', path, len(elements()), 'parts')

if __name__ == '__main__':
    layout_h(os.path.join(ROOT, 'src', 'Layout.h'))
    plate(1.5, os.path.join(ROOT, 'assets', 'plate.jpg'))
