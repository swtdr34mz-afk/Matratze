import sys, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

SS = 2  # supersampling
import os
SPLIT = os.environ.get('SPLIT') == '1'
FONTP = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto[wdth,wght].ttf'
_fc = {}
def font(px, w=700, wd=75):
    k = (px, w, wd)
    if k not in _fc:
        f = ImageFont.truetype(FONTP, int(px * SS))
        f.set_variation_by_axes([w, wd]); _fc[k] = f
    return _fc[k]

CYAN = (40, 225, 235)
LINE = (196, 198, 200)
TXT = (222, 224, 226)

# ---------------- layout (units = original photo frame, panel top = 45) ----------
J, JO, K, KB, KC, SEL, TG, TGH, BT, LED, SL, BOX = 'j', 'jo', 'k', 'kb', 'kc', 'sel', 'tg', 'tgh', 'bt', 'led', 'sl', 'box'
MODS = []
def mod(name, x0, x1, els, divs=()):
    MODS.append(dict(name=name, x0=x0, x1=x1, els=els, divs=divs))

mod('ARP/SEQ', 75, 270, [
    (J, 105, 92, 'RATE / DIV IN'), (JO, 235, 92, 'CV OUT'), (JO, 147, 142, 'VEL OUT'), (JO, 197, 142, 'GATE OUT'),
    (K, 157, 215, 'RATE / DIV'), (LED, 173, 277, ''),
    (TG, 100, 297, 'MODE', ('ARP', 'SEQ', 'REC')), (TG, 100, 362, 'DIRECTION', ('ORD', 'FW/BW', 'RND')),
    (TG, 100, 425, 'OCT / BANK', ('1', '2', '3')),
    (SEL, 217, 357, 'SEQUENCE', ('1', '2', '3', '4')),
    (BT, 120, 515, 'REST'), (BT, 175, 515, 'TIE'), (BT, 230, 515, 'RATCHET')])
mod('MODULATION', 275, 500, [
    (J, 347, 92, 'RATE IN'), (JO, 427, 92, 'NOISE OUT'), (J, 307, 142, 'SYNC IN'), (JO, 387, 142, 'S / H OUT'), (JO, 467, 142, 'WAVE OUT'),
    (K, 373, 215, 'RATE'), (LED, 388, 277, ''),
    (SEL, 322, 360, 'WAVEFORM', ('#sine', '#saw', '#ramp', '#sq', '#stair', '#rnd')), (K, 432, 360, 'PITCH AMT'),
    (TGH, 383, 425, 'PITCH MOD ASSIGN', ('1 & 3', 'ALL', '2 & 4')),
    (K, 335, 515, 'CUTOFF AMT'), (K, 433, 515, 'PULSE WIDTH AMT')])
def util(x0, lfo=False):
    a = x0 + 32; b = x0 + 83; c = x0 + 57
    e = [(J, a, 92, ''), (J, b, 92, ''), (J, a, 142, ''), (J, b, 142, ''),
         (KB, c, 222, 'ATTENUATOR'), (J, a, 290, 'INPUT'), (JO, b, 290, 'OUTPUT'), (J, c, 335, 'CV IN')]
    if lfo:
        e += [(K, c, 425, 'LFO RATE'), (LED, c + 40, 399, ''), (J, a - 2, 492, 'RATE IN'), (JO, b + 2, 492, 'TRI OUT'), (JO, c, 540, 'SQUARE OUT')]
    else:
        e += [(KB, c, 425, 'ATTENUATOR'), (J, a, 492, 'INPUT'), (JO, b, 492, 'OUTPUT'), (J, c, 540, 'CV IN')]
    return e
mod('UTILITIES', 505, 620, util(505))
oe = []
for i, cx in enumerate([680, 790, 900, 1010]):
    oe += [(J, cx - 26, 92, 'PITCH IN'), (JO, cx + 26, 92, 'WAVE OUT'), (J, cx - 26, 142, 'PWM IN'), (J, cx + 26, 142, 'LIN FM IN'),
           (SEL, cx, 222, 'OCTAVE', ("16'", "8'", "4'", "2'")),
           (SEL, cx, 510, 'WAVEFORM', ('#tri', '#saw', '#sq', '#pul'))]
    if i == 0:
        oe += [(BT, cx, 360, 'SYNC ENABLE', 'big')]
    else:
        oe += [(KB, cx, 360, 'FREQUENCY'), (LED, cx, 425, '%d' % i)]
mod('OSCILLATORS', 625, 1070, oe, divs=[735, 845, 955])
mod('MIXER', 1075, 1290, [
    (J, 1105, 138, 'NOISE IN'), (J, 1157, 92, 'OSC 1 IN'), (J, 1207, 92, 'OSC 2 IN'), (JO, 1257, 118, 'OUTPUT'),
    (J, 1157, 142, 'OSC 3 IN'), (J, 1207, 142, 'OSC 4 IN'),
    (K, 1182, 225, 'NOISE'), (K, 1125, 360, 'OSCILLATOR 1'), (K, 1237, 360, 'OSCILLATOR 2'),
    (K, 1127, 515, 'OSCILLATOR 3'), (K, 1237, 515, 'OSCILLATOR 4')])
mod('FILTERS', 1295, 1600, [
    (J, 1327, 92, 'VCF 1 IN'), (J, 1407, 92, 'VCF 2 IN'), (JO, 1487, 92, 'VCF 1 OUT'), (JO, 1567, 92, 'VCF 2 OUT'),
    (J, 1367, 142, 'CUTOFF 1 IN'), (J, 1447, 142, 'CUTOFF 2 IN'), (J, 1527, 142, 'ENV AMT IN'),
    (KC, 1447, 245, 'CUTOFF'), (K, 1347, 300, 'RESONANCE 1'), (K, 1547, 300, 'RESONANCE 2'),
    (TG, 1447, 368, 'FILTER MODE', ('SERIES', 'STEREO', 'PARALLEL'), 'filter'),
    (KB, 1347, 430, 'SPACING'), (KB, 1547, 430, 'ENVELOPE AMT'), (K, 1447, 515, 'KB TRACKING')])
mod('UTILITIES', 1605, 1715, util(1605, lfo=True))
mod('ENVELOPE GENERATORS', 1720, 2155, [
    (J, 1775, 92, 'TRIGGER IN'), (JO, 1885, 92, 'ENV OUT'), (JO, 1830, 142, 'ENV END OUT'),
    (K, 1777, 222, 'ATTACK'), (K, 1777, 370, 'DECAY'), (K, 1777, 515, 'RELEASE'), (SL, 1885, 350, 'SUSTAIN', 0.35),
    (J, 1990, 92, 'TRIGGER IN'), (JO, 2100, 92, 'ENV OUT'), (JO, 2045, 142, 'ENV END OUT'),
    (K, 1993, 222, 'ATTACK'), (K, 1993, 370, 'DECAY'), (K, 1993, 515, 'RELEASE'), (SL, 2100, 350, 'SUSTAIN', 0.62)],
    divs=[1940])
mod('STEREO DELAY', 2160, 2375, [
    (J, 2195, 113, 'FB CV IN'), (J, 2242, 92, 'DELAY 1 IN'), (J, 2298, 92, 'DELAY 2 IN'), (J, 2345, 113, 'MIX IN'),
    (J, 2242, 142, 'TIME 1 IN'), (J, 2298, 142, 'TIME 2 IN'),
    (K, 2270, 218, 'TIME'), (LED, 2270, 281, ''), (KB, 2212, 320, 'SPACING'), (K, 2324, 320, 'FEEDBACK'),
    (K, 2270, 425, 'MIX'), (BT, 2240, 512, 'SYNC / TAP'), (BT, 2298, 512, 'PING PONG', 'lit')])
mod('OUTPUT', 2380, 2495, [
    (J, 2413, 92, 'VCA 1 IN'), (J, 2465, 92, 'VCA 2 IN'), (J, 2413, 142, 'VCA 1 CV IN'), (J, 2465, 142, 'VCA 2 CV IN'),
    (K, 2439, 222, 'MAIN VOLUME'), (TGH, 2439, 325, 'VCA MODE', ('AMP ENV', 'SPLIT', 'DRONE')),
    (BOX, 2439, 422, 'PARAPHONY'), (BT, 2439, 512, 'MULTI TRIG')])

PT, PB = 45, 578  # panel module area top/bottom (photo frame)

# ---------------- drawing helpers ------------------------------------------------
rng = random.Random(7)

def radial(size, cx, cy):
    y, x = np.mgrid[0:size, 0:size].astype(np.float32)
    return x - cx, y - cy

def paste_rgba(base, arr, x, y):
    im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), 'RGBA')
    base.alpha_composite(im, (int(x), int(y)))

def knob_img(r, kind, ang, light, seed):
    """Moog style knob: ribbed black skirt + aluminium cap. r in px (SS applied)."""
    R = random.Random(seed)
    pad = int(r * 0.5); S = int(2 * r + 2 * pad); c = S / 2
    dx, dy = radial(S, c, c); d = np.hypot(dx, dy); th = np.arctan2(dy, dx)
    out = np.zeros((S, S, 4), np.float32)
    # drop shadow (light from upper-left -> shadow down-right)
    sd = np.hypot(dx - r * 0.18, dy - r * 0.26)
    sh = np.clip(1 - (sd - r * 0.92) / (r * 0.38), 0, 1) ** 2 * 0.75
    out[..., 3] = sh * 255
    lx, ly = light
    body = d <= r
    if kind == 'sel':
        # black pointer knob, flat-ish, white line
        rr = r
        shade = 26 + 22 * np.clip(-(dx * lx + dy * ly) / rr, -1, 1)
        rim = np.clip((d - rr * 0.82) / (rr * 0.18), 0, 1)
        col = shade * (1 - 0.4 * rim)
        rgb = np.stack([col, col, col * 1.03], -1)
        # pointer line
        ux, uy = math.cos(ang), math.sin(ang)
        proj = dx * ux + dy * uy; perp = np.abs(-dx * uy + dy * ux)
        pl = (proj > rr * 0.25) & (proj < rr * 0.95) & (perp < rr * 0.07)
        rgb[pl] = [228, 228, 222]
        cap = d < rr * 0.3
        cv = 150 + 80 * np.clip(-(dx * lx + dy * ly) / (rr * 0.3), -1, 1)
        rgb[cap] = np.stack([cv, cv, cv * 1.02], -1)[cap]
    else:
        skirt = r
        capr = r * (0.62 if kind != 'kc' else 0.58)
        # skirt: flared base with notches
        notch = 0.5 + 0.5 * np.cos(th * (24 if kind != 'kc' else 32))
        base = 22 + 18 * np.clip(-(dx * lx + dy * ly) / skirt, -1, 1)
        rib = np.where(d > capr * 1.05, base * (0.75 + 0.35 * notch ** 4), base)
        # body side highlight ring
        ring = np.exp(-((d - capr * 1.12) / (r * 0.05)) ** 2) * 18 * np.clip(-(dx * lx + dy * ly) / r + 0.3, 0, 1)
        col = rib + ring
        rgb = np.stack([col, col, col * 1.04], -1)
        # aluminium cap: brushed radial + concave highlight
        cap = d < capr
        R2 = random.Random(seed + 1)
        brush = np.sin(th * 180 + R2.random() * 6) * 3 + np.sin(d * 0.9) * 2
        conc = np.clip((dx * lx + dy * ly) / capr, -1, 1)  # concave: lit on far side
        spec = np.exp(-(((dx + lx * capr * 0.35) ** 2 + (dy + ly * capr * 0.35) ** 2) / (capr * 0.5) ** 2)) * (40 + R.random() * 25)
        cv = 165 + 38 * conc + brush + spec * 0.6 + (R.random() - 0.5) * 14
        edge = np.clip((d - capr * 0.9) / (capr * 0.1), 0, 1)
        cv = cv * (1 - 0.35 * edge)
        crgb = np.stack([cv, cv * 1.005, cv * 1.02], -1)
        rgb[cap] = crgb[cap]
        # indicator: white dot on skirt edge
        ux, uy = math.cos(ang), math.sin(ang)
        pdx, pdy = dx - ux * capr * 0.82, dy - uy * capr * 0.82
        dot = np.hypot(pdx, pdy) < r * 0.075
        rgb[dot] = [236, 236, 230]
    a = np.clip((r + 0.7 - d) / 1.4, 0, 1)
    out[..., :3] = rgb * a[..., None]
    out[..., 3] = np.maximum(out[..., 3] * (1 - a), a * 255)
    # unpremultiply-ish: since shadow is black, keep rgb as is where a<1 (shadow black)
    return out, S

def jack_img(r, light, seed):
    R = random.Random(seed)
    pad = int(r * 0.4); S = int(2 * r + 2 * pad); c = S / 2
    dx, dy = radial(S, c, c); d = np.hypot(dx, dy); th = np.arctan2(dy, dx)
    lx, ly = light
    out = np.zeros((S, S, 4), np.float32)
    sd = np.hypot(dx - r * 0.15, dy - r * 0.22)
    out[..., 3] = np.clip(1 - (sd - r * 0.95) / (r * 0.3), 0, 1) ** 2 * 140
    # knurled nut (round, ribbed)
    rib = 0.5 + 0.5 * np.cos(th * 30 + R.random() * 3)
    lit = np.clip(-(dx * lx + dy * ly) / r, -1, 1)
    v = 150 + 55 * lit + 25 * rib * (d > r * 0.72)
    v = np.where(d < r * 0.72, 175 + 45 * np.clip((dx * lx + dy * ly) / r, -1, 1), v)
    v = np.where(d < r * 0.5, 30 + 10 * lit, v)  # hole
    v = np.where(d < r * 0.38, 8, v)
    rgb = np.stack([v, v, v * 1.02], -1)
    a = np.clip((r + 0.7 - d) / 1.4, 0, 1)
    out[..., :3] = rgb * a[..., None]
    out[..., 3] = np.maximum(out[..., 3] * (1 - a), a * 255)
    return out, S

def button_img(w, lit, light, seed):
    pad = int(w * 0.35); S = int(w + 2 * pad); c = S / 2
    dx, dy = radial(S, c, c)
    lx, ly = light
    out = np.zeros((S, S, 4), np.float32)
    hw = w / 2
    # rounded square sdf
    rr = w * 0.16
    qx = np.abs(dx) - (hw - rr); qy = np.abs(dy) - (hw - rr)
    sdf = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - rr
    sqx = np.abs(dx - w * 0.08) - (hw - rr); sqy = np.abs(dy - w * 0.12) - (hw - rr)
    ssdf = np.hypot(np.maximum(sqx, 0), np.maximum(sqy, 0)) + np.minimum(np.maximum(sqx, sqy), 0) - rr
    out[..., 3] = np.clip(1 - ssdf / (w * 0.15), 0, 1) ** 2 * 170
    base = np.array(CYAN, np.float32) * (1.0 if lit else 0.55)
    # rubber dome: slight concave dimple + edge darken
    dd = np.hypot(dx, dy) / hw
    shade = 1 + 0.18 * np.clip(-(dx * lx + dy * ly) / hw, -1, 1) - 0.12 * np.clip(-sdf / (w * 0.08), 0, 1) * 0
    dimple = 1 - 0.12 * np.exp(-((dx - lx * hw * 0.1) ** 2 + (dy - ly * hw * 0.1) ** 2) / (hw * 0.45) ** 2) * (dx * lx + dy * ly < 0)
    edge = np.clip(-sdf / (w * 0.07), 0, 1)
    sh = shade * dimple * (0.72 + 0.28 * edge)
    rgb = base[None, None, :] * sh[..., None]
    if lit:
        rgb = rgb * 0.85 + 255 * 0.15 * np.exp(-(dd / 0.55) ** 2)[..., None]
    a = np.clip(0.5 - sdf, 0, 1)
    out[..., :3] = rgb * a[..., None]
    out[..., 3] = np.maximum(out[..., 3] * (1 - a), a * 255)
    return out, S

def glow(base, x, y, r, strength):
    S = int(r * 6); c = S / 2
    dx, dy = radial(S, c, c); d = np.hypot(dx, dy)
    g = np.exp(-(d / (r * 1.6)) ** 2) * strength
    arr = np.zeros((S, S, 4), np.float32)
    arr[..., :3] = np.array(CYAN, np.float32)
    arr[..., 3] = g * 255
    paste_rgba(base, arr, x - c, y - c)

def led_img(r, on):
    pad = int(r * 0.6); S = int(2 * r + 2 * pad); c = S / 2
    dx, dy = radial(S, c, c); d = np.hypot(dx, dy)
    out = np.zeros((S, S, 4), np.float32)
    bezel = d < r * 1.35
    v = 25 + 20 * np.clip(-(dx + dy) / (r * 1.4), -1, 1)
    out[..., :3] = np.where(bezel[..., None], np.stack([v, v, v], -1), 0)
    cy = np.array(CYAN, np.float32) * (1 if on else 0.25)
    lens = d < r
    hl = np.exp(-(((dx + r * 0.35) ** 2 + (dy + r * 0.4) ** 2) / (r * 0.35) ** 2)) * 200
    col = cy[None, None, :] * (0.7 + 0.3 * (1 - d / r))[..., None] + hl[..., None]
    out[..., :3] = np.where(lens[..., None], col, out[..., :3])
    out[..., 3] = np.clip((r * 1.35 + 0.7 - d) / 1.4, 0, 1) * 255
    return out, S

def toggle(base, dr, x, y, s, pos, horiz=False, seed=0):
    """chrome nut + washer + bat lever with ball tip. pos -1/0/1"""
    R = random.Random(seed)
    nr = 11 * s
    # washer + hex nut
    S = int(nr * 3); c = S / 2
    dx, dy = radial(S, c, c); d = np.hypot(dx, dy); th = np.arctan2(dy, dx)
    out = np.zeros((S, S, 4), np.float32)
    out[..., 3] = np.clip(1 - (np.hypot(dx - nr * .2, dy - nr * .3) - nr) / (nr * .35), 0, 1) ** 2 * 150
    hexd = d * np.cos((th % (math.pi / 3)) - math.pi / 6)
    lit = np.clip(-(dx * 0.6 + dy * 0.8) / nr, -1, 1)
    v = np.where(d < nr, 140 + 50 * lit, 0)
    v = np.where(hexd < nr * 0.78, 175 + 60 * np.sign(np.round(np.cos(th * 3 - .5), 1)) * 0.25 + 40 * lit, v)
    v = np.where(d < nr * 0.45, 200 - 50 * np.clip((dx + dy) / nr, -1, 1), v)
    a = np.clip((nr + .7 - d) / 1.4, 0, 1)
    out[..., :3] = np.stack([v, v, v * 1.02], -1) * a[..., None]
    out[..., 3] = np.maximum(out[..., 3] * (1 - a), a * 255)
    paste_rgba(base, out, x - c, y - c)
    # lever (perspective: points up/down/left/right projected)
    L = 22 * s
    if horiz:
        ex, ey = x + pos * L * 0.85, y - L * 0.25
    else:
        ex, ey = x + L * 0.1, y - pos * L * 0.6 - (L * 0.22 if pos == 0 else 0)
    # shadow
    dr.line([(x + 4 * s, y + 5 * s), (ex + 6 * s, ey + 8 * s)], fill=(0, 0, 0, 90), width=int(6 * s))
    for wdt, colr in [(int(6.5 * s), (120, 120, 122, 255)), (int(4.5 * s), (205, 205, 206, 255)), (int(1.6 * s), (250, 250, 250, 255))]:
        dr.line([(x, y), (ex, ey)], fill=colr, width=wdt)
    br = 5.6 * s
    dr.ellipse([ex - br + 2 * s, ey - br + 3 * s, ex + br + 2 * s, ey + br + 3 * s], fill=(0, 0, 0, 100))
    dr.ellipse([ex - br, ey - br, ex + br, ey + br], fill=(238, 236, 228, 255), outline=(150, 148, 140, 255))
    dr.ellipse([ex - br * .5, ey - br * .6, ex - br * .05, ey - br * .15], fill=(255, 255, 255, 255))

def wave_icon(dr, x, y, t, s):
    w, h = 9 * s, 6 * s
    P = {'tri': [(0, 1), (.5, -1), (1, 1)], 'saw': [(0, 1), (1, -1), (1, 1)], 'sq': [(0, 1), (0, -1), (.5, -1), (.5, 1), (1, 1)],
         'pul': [(0, 1), (0, -1), (.22, -1), (.22, 1), (1, 1)], 'ramp': [(0, -1), (1, 1), (1, -1)],
         'stair': [(0, 1), (0, .3), (.33, .3), (.33, -.3), (.66, -.3), (.66, -1), (1, -1)]}
    if t == 'sine':
        pts = [(x - w / 2 + w * u, y - h / 2 * math.sin(u * 6.283)) for u in np.linspace(0, 1, 16)]
    elif t == 'rnd':
        pts = [(x - w / 2 + w * u, y - h / 2 * (math.sin(u * 9) * .6 + math.sin(u * 23) * .4)) for u in np.linspace(0, 1, 16)]
    else:
        pts = [(x - w / 2 + w * a, y + h / 2 * b) for a, b in P[t]]
    dr.line(pts, fill=LINE + (255,), width=max(1, int(1.3 * s)), joint='curve')

def text_c(dr, x, y, t, f, fill=TXT, anchor='mm'):
    dr.text((x, y), t, font=f, fill=fill, anchor=anchor)

def label_box(dr, x, y, t, f):
    bb = dr.textbbox((x, y), t, font=f, anchor='mm')
    p = 2.4 * SS
    dr.rectangle([bb[0] - p, bb[1] - p, bb[2] + p, bb[3] + p], fill=(210, 212, 214, 255))
    dr.text((x, y), t, font=f, fill=(30, 31, 33), anchor='mm')

def ticks(dr, x, y, r, n=11, bip=False, s=1):
    for i in range(n):
        a = math.radians(135 + 270 * i / (n - 1))
        r0, r1 = r * 1.12, r * (1.3 if i in (0, n - 1, n // 2) else 1.22)
        dr.line([(x + r0 * math.cos(a), y + r0 * math.sin(a)), (x + r1 * math.cos(a), y + r1 * math.sin(a))], fill=LINE + (255,), width=max(1, int(1.3 * s)))

def bip_arc(dr, x, y, r, s):
    rr = r * 1.55
    dr.arc([x - rr, y - rr, x + rr, y + rr], 215, 325, fill=LINE + (255,), width=max(1, int(1.2 * s)))
    f = font(7.5 * s / SS)
    text_c(dr, x, y - rr - 7 * s, '0', f); text_c(dr, x - rr * 0.95, y - rr * 0.55, '-', f); text_c(dr, x + rr * 0.95, y - rr * 0.55, '+', f)

# ----------------------------------------------------------------------------------
def panel_texture(W, H, tone, seed):
    r = np.random.default_rng(seed)
    n = r.normal(0, 1, (H, W)).astype(np.float32)
    fine = n * 3.2
    blur = np.array(Image.fromarray(((n * 20) + 128).clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(3 * SS)), np.float32) - 128
    base = np.array(tone, np.float32)[None, None, :] + (fine + blur * 0.25)[..., None]
    return base

def lamp(W, H, cx, cy, rad, amt):
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    d = np.hypot((x - cx) / rad, (y - cy) / (rad * 0.7))
    return 1 + amt * np.exp(-d ** 2) - 0.10 * (y / H) - 0.05 * (x / W)

def render(variant, outpath):
    s = SS
    if variant == 'A':
        # single row, like the original panel, as desktop module with cheeks
        ox, oy = 70, 95  # offset of photo frame origin inside canvas (units)
        rows = [(m, 0, 0) for m in MODS]
        W, H = 2570 + 40, 760
        strip_y = PB + 8  # wordmark strip below modules
        tone = (54, 55, 57)
    elif variant == 'C':
        ox, oy = 62, 78
        rows = [(m, 0, 0) if m['x0'] < 1605 else (m, -1530, 548) for m in MODS]
        W, H = 1600 + 125, 1240
        strip_y = None
        tone = (52, 53, 56)
    else:
        ox, oy = 70, 95
        rows = []
        for m in MODS:
            if m['x0'] < 1295: rows.append((m, 0, 0))
            else: rows.append((m, -1220, 548))
        W, H = 1290 + 145, 1290
        strip_y = PB + 548 + 8
        tone = (50, 51, 54)
    Wp, Hp = W * s, H * s
    img = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 255))
    # case
    case = panel_texture(Wp, Hp, (17, 17, 18), 3)
    L = lamp(Wp, Hp, Wp * 0.28, -Hp * 0.1, Wp * 0.5, 0.45)
    img = Image.fromarray(np.clip(case * L[..., None], 0, 255).astype(np.uint8)).convert('RGBA')
    # panel plate
    px0, py0 = (ox + 75 - 18) * s, (oy + PT - 22) * s
    px1 = (ox + {'A': 2495, 'B': 1290, 'C': 1600}[variant] + 18) * s
    py1 = (oy + (strip_y + 66 if strip_y else PB + 548 + 22)) * s
    pw, ph = int(px1 - px0), int(py1 - py0)
    tex = panel_texture(pw, ph, tone, 11)
    LL = lamp(pw, ph, pw * 0.3, ph * 0.05, pw * 0.42, 0.22)
    plate = np.clip(tex * LL[..., None], 0, 255)
    # bevel
    yy, xx = np.mgrid[0:ph, 0:pw]
    e = np.minimum.reduce([xx, yy, pw - 1 - xx, ph - 1 - yy]).astype(np.float32)
    plate *= (0.75 + 0.25 * np.clip(e / (3 * s), 0, 1))[..., None]
    plate[(yy < 2 * s)] += 25; plate[(xx < 2 * s)] += 15
    img.paste(Image.fromarray(np.clip(plate, 0, 255).astype(np.uint8)), (int(px0), int(py0)))
    # cheeks (side panels) – black textured with slight bevel
    for cx0 in [10 * s, px1 + 12 * s]:
        cw = int(px0 - 22 * s) if cx0 < px0 else int(Wp - cx0 - 10 * s)
        ch = int(Hp - 20 * s)
        t = panel_texture(cw, ch, (24, 24, 26), 5)
        yy2, xx2 = np.mgrid[0:ch, 0:cw]
        t *= (0.8 + 0.2 * (1 - yy2 / ch))[..., None]
        t[:, :2 * s] += 30
        img.paste(Image.fromarray(np.clip(t, 0, 255).astype(np.uint8)), (int(cx0), int(10 * s)))

    over = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 0))
    dr = ImageDraw.Draw(over)
    mask = Image.new('L', (Wp, Hp), 0)
    mdr = ImageDraw.Draw(mask)

    def P(x, y, m_off):
        return ((ox + x + m_off[0]) * s, (oy + y + m_off[1]) * s)

    fT = font(11.5, 800); fL = font(8.6, 700); fS = font(7.6, 700)
    comps = []
    for m, dxo, dyo in rows:
        x0, y0 = P(m['x0'], PT, (dxo, dyo)); x1, y1 = P(m['x1'], PB, (dxo, dyo))
        dr.rounded_rectangle([x0, y0, x1, y1], radius=3 * s, outline=LINE + (255,), width=int(1.6 * s))
        text_c(dr, (x0 + x1) / 2, y0 + 16 * s, m['name'], fT)
        for dv in m['divs']:
            a = P(dv, 95, (dxo, dyo)); b = P(dv, PB - 8, (dxo, dyo))
            dr.line([a, b], fill=LINE + (200,), width=int(1.2 * s))
        for e in m['els']:
            comps.append((e, P(e[1], e[2], (dxo, dyo))))

    # ---- light dir for shading: lamp up-left
    lightv = (-0.55, -0.83)
    layers = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 0))
    ldr = ImageDraw.Draw(layers)
    seed = 100
    for e, (x, y) in comps:
        kind, lab = e[0], e[3]
        seed += 1
        R = random.Random(seed)
        if kind in (J, JO):
            r = 9.2 * s
            arr, S = jack_img(r, lightv, seed); paste_rgba(layers, arr, x - S / 2, y - S / 2)
            mdr.ellipse([x - r * 1.5, y - r * 1.5, x + r * 1.5, y + r * 2.6], fill=255)
            if lab:
                (label_box if kind == JO else (lambda d_, X, Y, t, f: text_c(d_, X, Y, t, f)))(dr, x, y + 18 * s, lab, fS)
        elif kind in (K, KB, KC):
            r = (25 if kind != KC else 38) * s
            ang = math.radians(135 + 270 * R.uniform(0.15, 0.85)) if kind != KB else math.radians(270 + R.uniform(-60, 60))
            arr, S = knob_img(r, kind, ang, lightv, seed); paste_rgba(layers, arr, x - S / 2, y - S / 2)
            ticks(dr, x, y, r, 11 if kind != KC else 31, s=s)
            if kind == KB: bip_arc(dr, x, y, r, s)
            if kind == KC:
                fsm = font(7.8)
                for t, a in [('20Hz', 150), ('200Hz', 215), ('2kHz', 325), ('20kHz', 30)]:
                    aa = math.radians(a); text_c(dr, x + r * 1.75 * math.cos(aa), y + r * 1.75 * math.sin(aa), t, fsm)
            text_c(dr, x, y + r + 17 * s, lab, fL)
            mdr.ellipse([x - r * 1.45, y - r * 1.45, x + r * 1.6, y + r * 1.7], fill=255)
        elif kind == SEL:
            r = 19 * s
            opts = e[4]; n = len(opts); pos = R.randrange(n)
            span = 100 if n == 4 else 150
            angs = [math.radians(-90 - span / 2 + span * i / (n - 1)) for i in range(n)]
            arr, S = knob_img(r, 'sel', angs[pos], lightv, seed); paste_rgba(layers, arr, x - S / 2, y - S / 2)
            fo = font(8.2)
            for i, t in enumerate(opts):
                a = angs[i]; tx_, ty_ = x + r * 1.85 * math.cos(a), y + r * 1.85 * math.sin(a)
                if t.startswith('#'): wave_icon(dr, tx_, ty_, t[1:], s)
                else: text_c(dr, tx_, ty_, t, fo)
                dr.line([(x + r * 1.15 * math.cos(a), y + r * 1.15 * math.sin(a)), (x + r * 1.4 * math.cos(a), y + r * 1.4 * math.sin(a))], fill=LINE + (255,), width=int(1.2 * s))
            text_c(dr, x, y + r + 18 * s, lab, fL)
            mdr.ellipse([x - r * 1.6, y - r * 2.2, x + r * 1.6, y + r * 1.7], fill=255)
        elif kind in (TG, TGH):
            opts = e[4]; pos = R.choice([1, 0, 1]) if kind == TG else R.choice([-1, 0, 1])
            toggle(layers, ldr, x, y, s, pos, horiz=(kind == TGH), seed=seed)
            fo = font(7.8)
            if kind == TG and (len(e) < 6):
                # options left of switch like original (ARP SEQ REC below)
                for i, t in enumerate(opts):
                    text_c(dr, x - 6 * s + i * 27 * s, y + 27 * s, t, fo)
                text_c(dr, x + 21 * s, y + 40 * s, lab, fL)
            else:
                for i, t in enumerate(opts):
                    text_c(dr, x - 42 * s + i * 42 * s, y + 21 * s, t, fo)
                text_c(dr, x, y + 34 * s, lab, fL)
            mdr.rectangle([x - 30 * s, y - 30 * s, x + 30 * s, y + 16 * s], fill=255)
        elif kind == BT:
            big = len(e) > 4 and e[4] == 'big'
            lit = (len(e) > 4 and e[4] == 'lit') or (big)
            w = (38 if big else 32) * s
            if lit: glow(layers, x, y, w * 0.6, 0.35)
            arr, S = button_img(w, lit, lightv, seed); paste_rgba(layers, arr, x - S / 2, y - S / 2)
            text_c(dr, x, y + w / 2 + 14 * s, lab, fL)
            mdr.rectangle([x - w * 0.8, y - w * 0.8, x + w * 0.9, y + w], fill=255)
        elif kind == LED:
            on = R.random() < 0.6
            if on: glow(layers, x, y, 4 * s, 0.6)
            arr, S = led_img(3.6 * s, on); paste_rgba(layers, arr, x - S / 2, y - S / 2)
            if lab:
                text_c(dr, x - 24 * s, y, lab, font(7.8))
                dr.line([(x - 18 * s, y), (x - 8 * s, y)], fill=LINE + (255,), width=int(1.2 * s))
                dr.polygon([(x - 8 * s, y), (x - 12 * s, y - 3 * s), (x - 12 * s, y + 3 * s)], fill=LINE + (255,))
            mdr.ellipse([x - 9 * s, y - 9 * s, x + 9 * s, y + 9 * s], fill=255)
        elif kind == SL:
            top, bot = y - 115 * s, y + 115 * s
            for i in range(31):
                yy_ = top + (bot - top) * i / 30
                ln = 30 if i % 5 == 0 else 22
                dr.line([(x - ln * s, yy_), (x - 8 * s, yy_)], fill=LINE + (230,), width=int(1.1 * s))
                dr.line([(x + 8 * s, yy_), (x + ln * s, yy_)], fill=LINE + (230,), width=int(1.1 * s))
            ldr.rectangle([x - 4 * s, top - 6 * s, x + 4 * s, bot + 6 * s], fill=(6, 6, 7, 255))
            ldr.line([(x - 4 * s, top - 6 * s), (x - 4 * s, bot + 6 * s)], fill=(40, 40, 42, 255), width=s)
            fy = bot - (bot - top) * e[4]
            cw, chh = 22 * s, 30 * s
            ldr.rectangle([x - cw + 4 * s, fy - chh / 2 + 6 * s, x + cw + 6 * s, fy + chh / 2 + 8 * s], fill=(0, 0, 0, 110))
            ldr.rectangle([x - cw, fy - chh / 2, x + cw, fy + chh / 2], fill=(22, 22, 24, 255), outline=(60, 60, 64, 255))
            ldr.rectangle([x - cw, fy - chh / 2, x + cw, fy - chh / 2 + 4 * s], fill=(70, 70, 74, 255))
            ldr.line([(x - cw + 3 * s, fy), (x + cw - 3 * s, fy)], fill=(225, 225, 225, 255), width=int(1.5 * s))
            text_c(dr, x, bot + 30 * s, lab, fL)
            mdr.rectangle([x - 34 * s, top - 10 * s, x + 34 * s, bot + 22 * s], fill=255)
        elif kind == BOX:
            bw, bh = 82 * s, 82 * s
            dr.rectangle([x - bw / 2, y - bh / 2, x + bw / 2, y + bh / 2], fill=(206, 208, 210, 255))
            text_c(dr, x, y - bh / 2 + 13 * s, lab, font(9.2, 800), fill=(30, 31, 33))
            fo = font(7.6)
            for i, t in enumerate(['1', '2', '4']):
                text_c(dr, x - 14 * s + i * 14 * s, y + 18 * s, t, fo, fill=(30, 31, 33))
            text_c(dr, x, y + 31 * s, 'VOICE MODE', fL, fill=(30, 31, 33))
            toggle(layers, ldr, x, y + 4 * s, s, 0, horiz=True, seed=seed)
            mdr.rectangle([x - bw / 2 - 4 * s, y - bh / 2 - 4 * s, x + bw / 2 + 4 * s, y + bh / 2 + 4 * s], fill=255)

    if variant == 'C':
        x0, y0 = (ox + 970) * s, (oy + PT + 548) * s; x1, y1 = (ox + 1600) * s, (oy + PB + 548) * s
        dr.rounded_rectangle([x0, y0, x1, y1], radius=3 * s, outline=LINE + (255,), width=int(1.6 * s))
        mdr.rectangle([x0, y0, x1, y1], fill=0)
        fw = font(58, 300, 85)
        cx = (x0 + x1) / 2
        dr.text((cx, y0 + 62 * s), 'MATRATZE', font=fw, fill=tuple(int(c) for c in tone) + (255,), anchor='mm', stroke_width=int(1.5 * s), stroke_fill=LINE + (255,))
        mdr.rectangle([x0 + 20 * s, y0 + 25 * s, x1 - 20 * s, y0 + 100 * s], fill=255)
        f2 = font(13, 800, 100)
        text_c(dr, cx, y0 + 112 * s, 'SEMI-MODULAR PARA / POLY SYNTHESIZER', f2)
        dr.line([(x0 + 20 * s, y0 + 132 * s), (x1 - 20 * s, y0 + 132 * s)], fill=LINE + (200,), width=int(1.2 * s))
        # glide + transport
        gy = y0 + 195 * s; gx = x0 + 70 * s
        arr, S = knob_img(23 * s, 'k', math.radians(200), lightv, 950); paste_rgba(layers, arr, gx - S / 2, gy - S / 2)
        ticks(dr, gx, gy, 23 * s, 11, s=s); text_c(dr, gx, gy + 40 * s, 'GLIDE', fL)
        mdr.ellipse([gx - 38 * s, gy - 38 * s, gx + 38 * s, gy + 50 * s], fill=255)
        for i, t in enumerate(['PLAY', 'HOLD', 'TAP']):
            bx_ = x0 + 180 * s + i * 62 * s
            lit = i == 0
            if lit: glow(layers, bx_, gy, 20 * s, 0.35)
            arr, S = button_img(34 * s, lit, lightv, 900 + i); paste_rgba(layers, arr, bx_ - S / 2, gy - S / 2)
            text_c(dr, bx_, gy + 32 * s, t, fL)
            text_c(dr, bx_, gy - 30 * s, ['[ < KB ]', '[ SHIFT ]', '[ KB > ]'][i], fS)
            mdr.rectangle([bx_ - 30 * s, gy - 40 * s, bx_ + 30 * s, gy + 42 * s], fill=255)
        # sub frames
        def sub(xa, ya, xb, yb, title):
            dr.rounded_rectangle([xa, ya, xb, yb], radius=3 * s, outline=LINE + (200,), width=int(1.2 * s))
            bb = dr.textbbox(((xa + xb) / 2, ya), title, font=fL, anchor='mm')
            dr.rectangle([bb[0] - 5 * s, bb[1] - 2 * s, bb[2] + 5 * s, bb[3] + 2 * s], fill=tuple(int(c) for c in tone) + (255,))
            text_c(dr, (xa + xb) / 2, ya, title, fL)
        sub(x0 + 22 * s, y0 + 262 * s, x0 + 405 * s, y0 + 372 * s, 'VOICES')
        sub(x0 + 22 * s, y0 + 392 * s, x0 + 405 * s, y0 + 488 * s, 'LOW SPLIT')
        # voices selector: 1 2 4 | P4 P8
        vx, vy = x0 + 95 * s, y0 + 318 * s; r = 20 * s
        opts = ['1', '2', '4', 'P4', 'P8']; angs = [math.radians(-90 - 75 + 150 * i / 4) for i in range(5)]
        arr, S = knob_img(r, 'sel', angs[4], lightv, 961); paste_rgba(layers, arr, vx - S / 2, vy - S / 2)
        for i, t in enumerate(opts):
            a_ = angs[i]
            text_c(dr, vx + r * 1.9 * math.cos(a_), vy + r * 1.9 * math.sin(a_), t, font(8.4), fill=(CYAN if t == 'P8' else TXT))
        text_c(dr, vx - 48 * s, vy - 22 * s, 'PARA', fS); text_c(dr, vx + 50 * s, vy - 22 * s, 'POLY', fS, fill=CYAN)
        text_c(dr, vx, vy + 38 * s, 'MODE', fL)
        mdr.rectangle([vx - 60 * s, vy - 50 * s, vx + 60 * s, vy + 46 * s], fill=255)
        # wide voices knob
        wx_, wy_ = x0 + 225 * s, vy
        arr, S = knob_img(22 * s, 'k', math.radians(330), lightv, 962); paste_rgba(layers, arr, wx_ - S / 2, wy_ - S / 2)
        ticks(dr, wx_, wy_, 22 * s, 11, s=s); text_c(dr, wx_, wy_ + 38 * s, 'WIDE VOICES', fL)
        mdr.ellipse([wx_ - 36 * s, wy_ - 36 * s, wx_ + 36 * s, wy_ + 46 * s], fill=255)
        # stereo spread mini LEDs (8 voices fanned L..R)
        for i in range(8):
            lx_ = x0 + 300 * s + i * 12 * s; ly_ = wy_ - 8 * s
            on = True
            glow(layers, lx_, ly_, 2.5 * s, 0.35)
            arr, S = led_img(3 * s, on); paste_rgba(layers, arr, lx_ - S / 2, ly_ - S / 2)
        text_c(dr, x0 + 300 * s, wy_ + 10 * s, 'L', fS); text_c(dr, x0 + 384 * s, wy_ + 10 * s, 'R', fS)
        text_c(dr, x0 + 342 * s, wy_ + 38 * s, 'SPREAD', fL)
        mdr.rectangle([x0 + 290 * s, wy_ - 20 * s, x0 + 396 * s, wy_ + 46 * s], fill=255)
        # low split: button, key display, oct toggle, level
        ly = y0 + 440 * s
        bx_ = x0 + 65 * s
        glow(layers, bx_, ly, 18 * s, 0.35)
        arr, S = button_img(32 * s, True, lightv, 970); paste_rgba(layers, arr, bx_ - S / 2, ly - S / 2)
        text_c(dr, bx_, ly + 30 * s, 'SPLIT', fL)
        dx_ = x0 + 150 * s
        dr.rounded_rectangle([dx_ - 32 * s, ly - 16 * s, dx_ + 32 * s, ly + 12 * s], radius=3 * s, fill=(6, 14, 16, 255), outline=(70, 72, 76, 255), width=s)
        text_c(dr, dx_, ly - 2 * s, 'C2', font(16, 600, 90), fill=CYAN)
        text_c(dr, dx_, ly + 30 * s, 'SPLIT KEY', fL)
        toggle(layers, ldr, x0 + 250 * s, ly - 2 * s, s, -1, horiz=True, seed=971)
        for i, t in enumerate(['-2', '-1', '0']):
            text_c(dr, x0 + 214 * s + i * 36 * s, ly + 18 * s, t, font(8.2))
        text_c(dr, x0 + 250 * s, ly + 32 * s, 'OCTAVE', fL)
        kx_ = x0 + 352 * s
        arr, S = knob_img(19 * s, 'k', math.radians(300), lightv, 972); paste_rgba(layers, arr, kx_ - S / 2, ly - 4 * s - S / 2)
        ticks(dr, kx_, ly - 4 * s, 19 * s, 11, s=s); text_c(dr, kx_, ly + 30 * s, 'LEVEL', fL)
        mdr.rectangle([x0 + 25 * s, y0 + 395 * s, x0 + 402 * s, y0 + 486 * s], fill=255)
        # pitch / mod wheels (vertical, ribbed)
        for i, t in enumerate(['PITCH', 'MOD']):
            wx = x0 + 455 * s + i * 85 * s; wt, wb = y0 + 160 * s, y0 + 470 * s
            ldr.rounded_rectangle([wx - 20 * s, wt, wx + 20 * s, wb], radius=4 * s, fill=(8, 8, 9, 255), outline=(60, 60, 64, 255), width=s)
            ww_ = 14 * s
            for k in range(int((wb - wt - 20 * s) / (5 * s))):
                yy_ = wt + 10 * s + k * 5 * s
                cy_ = (yy_ - (wt + wb) / 2) / ((wb - wt) / 2)
                v = int(235 - 90 * abs(cy_) ** 1.5)
                ldr.rectangle([wx - ww_, yy_, wx + ww_, yy_ + 3 * s], fill=(v, v, v - 4, 255))
                ldr.line([(wx - ww_, yy_ + 3 * s), (wx + ww_, yy_ + 3 * s)], fill=(v - 70, v - 70, v - 72, 255), width=s)
            text_c(dr, wx, wb + 18 * s, t, fL)
            mdr.rectangle([wx - 26 * s, wt - 6 * s, wx + 26 * s, wb + 26 * s], fill=255)
        # maker tag
        dr.text((x0 + 22 * s, y1 - 20 * s), 'SWTDR34MZ', font=font(20, 800, 90), fill=TXT, anchor='lm')
        mdr.rectangle([x0 + 18 * s, y1 - 40 * s, x0 + 180 * s, y1 - 10 * s], fill=255)
        
    else:
        # ---- wordmark strip
        sy = (oy + strip_y) * s
        sx0, sx1 = px0 + 14 * s, px1 - 14 * s
        dr.rounded_rectangle([sx0, sy, sx1, sy + 52 * s], radius=3 * s, outline=LINE + (255,), width=int(1.6 * s))
        fw = font(40, 300, 90)
        dr.text((sx0 + 14 * s, sy + 27 * s), 'MATRATZE', font=fw, fill=tuple(int(c) for c in tone) + (255,), anchor='lm', stroke_width=int(1.4 * s), stroke_fill=LINE + (255,))
        bb = dr.textbbox((sx0 + 14 * s, sy + 27 * s), 'MATRATZE', font=fw, anchor='lm')
        f2 = font(13, 800, 100)
        dr.text((bb[2] + 12 * s, sy + 20 * s), 'SEMI-MODULAR', font=f2, fill=TXT, anchor='lm')
        dr.text((bb[2] + 12 * s, sy + 35 * s), 'PARAPHONIC SYNTHESIZER', font=f2, fill=TXT, anchor='lm')
        # performance strip inside wordmark band: GLIDE + PLAY HOLD TAP
        gx = bb[2] + 330 * s if variant == 'A' else sx1 - 200 * s
        perf = [('glide', gx, sy + 26 * s)]
        # maker tag
        dr.text((sx1 - 12 * s, sy + 27 * s), 'SWTDR34MZ', font=font(17, 800, 90), fill=TXT, anchor='rm')
        mdr.rectangle([sx0, sy, sx1, sy + 52 * s], fill=255)
        # performance controls
        if variant == 'A':
            bx = gx
            for i, t in enumerate(['PLAY', 'HOLD', 'TAP']):
                xx_ = bx + 70 * s + i * 40 * s
                lit = i == 0
                if lit: glow(layers, xx_, sy + 20 * s, 14 * s, 0.3)
                arr, S = button_img(26 * s, lit, lightv, 900 + i); paste_rgba(layers, arr, xx_ - S / 2, sy + 20 * s - S / 2)
                text_c(dr, xx_, sy + 43 * s, t, fS)
            arr, S = knob_img(15 * s, 'k', math.radians(200), lightv, 950); paste_rgba(layers, arr, bx - S / 2, sy + 22 * s - S / 2)
            text_c(dr, bx, sy + 45 * s, 'GLIDE', fS)
        else:
            bx = sx1 - 330 * s
            for i, t in enumerate(['PLAY', 'HOLD', 'TAP']):
                xx_ = bx + 60 * s + i * 40 * s
                lit = i == 0
                if lit: glow(layers, xx_, sy + 20 * s, 14 * s, 0.3)
                arr, S = button_img(26 * s, lit, lightv, 900 + i); paste_rgba(layers, arr, xx_ - S / 2, sy + 20 * s - S / 2)
                text_c(dr, xx_, sy + 43 * s, t, fS)
            arr, S = knob_img(15 * s, 'k', math.radians(200), lightv, 950); paste_rgba(layers, arr, bx - S / 2, sy + 22 * s - S / 2)
            text_c(dr, bx, sy + 45 * s, 'GLIDE', fS)

    # ---- dust, smudges (only on free panel areas)
    dust = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 0)); ddr = ImageDraw.Draw(dust)
    mk = np.array(mask)
    R = random.Random(42)
    n_d = int(pw * ph / (s * s) / 2600)
    for _ in range(n_d):
        x = R.uniform(px0 + 8 * s, px1 - 8 * s); y = R.uniform(py0 + 8 * s, py1 - 8 * s)
        if mk[int(y), int(x)]: continue
        rr = R.choice([0.5, 0.6, 0.7, 0.9, 1.1, 1.4]) * s * (1.6 if R.random() < 0.05 else 1)
        v = R.randint(140, 200); a = R.randint(35, 105)
        ddr.ellipse([x - rr, y - rr * R.uniform(.6, 1), x + rr, y + rr], fill=(v, v, v - 5, a))
        if R.random() < 0.06:  # tiny fibre
            ang = R.uniform(0, 6.28); ln = R.uniform(4, 11) * s
            pts = [(x + math.cos(ang) * t * ln + math.sin(t * 5) * s, y + math.sin(ang) * t * ln) for t in np.linspace(0, 1, 6)]
            ddr.line(pts, fill=(190, 190, 185, 90), width=max(1, int(0.5 * s)))
    # fingerprint-ish smudges
    sm = Image.new('L', (Wp, Hp), 0); sdr = ImageDraw.Draw(sm)
    for _ in range(9 if variant == 'A' else 7):
        x = R.uniform(px0, px1); y = R.uniform(py0, py1); rr = R.uniform(14, 30) * s
        for k in range(14):
            q = rr * (1 - k / 14)
            sdr.ellipse([x - q * 1.2, y - q * 0.8, x + q * 1.2, y + q * 0.8], outline=R.randint(10, 22), width=max(1, int(1.2 * s)))
    sm = sm.filter(ImageFilter.GaussianBlur(1.6 * s))
    sma = np.array(sm, np.float32) * (1 - mk / 255.0)
    smud = np.zeros((Hp, Wp, 4), np.float32); smud[..., :3] = 160; smud[..., 3] = sma * 1.3
    img.alpha_composite(Image.fromarray(np.clip(smud, 0, 255).astype(np.uint8), 'RGBA'))
    img.alpha_composite(dust)
    # one scratch on panel edge
    sx, sy2 = px0 + (pw * 0.62), py1 - 8 * s
    ImageDraw.Draw(img).line([(sx, sy2), (sx + 26 * s, sy2 - 3 * s)], fill=(120, 120, 118, 140), width=max(1, int(0.8 * s)))

    img.alpha_composite(over)
    img.alpha_composite(layers)

    # ---- patch cables (a few, sagging)
    cab = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 0)); cdr = ImageDraw.Draw(cab)
    def jpos(name_mod, lab, idx=0):
        hits = [p for (e, p) in comps if e[3] == lab]
        return hits[idx] if hits else None
    pairs = [(('MODULATION', 'S / H OUT'), ('FILTERS', 'CUTOFF 2 IN'), (30, 30, 32)),
             (('', 'TRI OUT'), ('', 'TIME 1 IN'), (150, 152, 155)),
             (('', 'WAVE OUT', 1), ('', 'LIN FM IN', 2), (215, 215, 212))]
    for a, b, colr in pairs:
        pa = jpos(*a[:1], a[1], a[2] if len(a) > 2 else 0); pb = jpos(*b[:1], b[1], b[2] if len(b) > 2 else 0)
        if not pa or not pb: continue
        mx = (pa[0] + pb[0]) / 2; my = max(pa[1], pb[1]) + abs(pa[0] - pb[0]) * 0.28 + 40 * s
        pts = [((1 - t) ** 2 * pa[0] + 2 * (1 - t) * t * mx + t * t * pb[0], (1 - t) ** 2 * pa[1] + 2 * (1 - t) * t * my + t * t * pb[1]) for t in np.linspace(0, 1, 80)]
        sh = [(x + 7 * s, y + 11 * s) for x, y in pts]
        cdr.line(sh, fill=(0, 0, 0, 80), width=int(7 * s), joint='curve')
        cdr.line(pts, fill=colr + (255,), width=int(5.5 * s), joint='curve')
        hl = tuple(min(255, c + 70) for c in colr)
        cdr.line([(x - 1.3 * s, y - 1.6 * s) for x, y in pts], fill=hl + (160,), width=max(1, int(1.4 * s)), joint='curve')
        for (x, y) in (pa, pb):
            cdr.ellipse([x - 8 * s + 3 * s, y - 8 * s + 4 * s, x + 8 * s + 3 * s, y + 8 * s + 4 * s], fill=(0, 0, 0, 110))
            cdr.ellipse([x - 7.5 * s, y - 7.5 * s, x + 7.5 * s, y + 7.5 * s], fill=colr + (255,), outline=tuple(max(0, c - 30) for c in colr) + (255,), width=s)
            cdr.ellipse([x - 4 * s, y - 5 * s, x - 0.5 * s, y - 1.5 * s], fill=hl + (180,))
    img.alpha_composite(cab)
    if variant == 'C' and SPLIT:
        # floating splitter hub
        hx, hy_ = (ox + 520) * s, (oy + 1010) * s
        R0 = 64 * s
        hub = Image.new('RGBA', (Wp, Hp), (0, 0, 0, 0)); hd = ImageDraw.Draw(hub)
        hd.ellipse([hx - R0 + 8 * s, hy_ - R0 + 12 * s, hx + R0 + 8 * s, hy_ + R0 + 12 * s], fill=(0, 0, 0, 120))
        hub = hub.filter(ImageFilter.GaussianBlur(5 * s)); img.alpha_composite(hub)
        S2 = int(R0 * 2.4); c2 = S2 / 2
        dx, dy = radial(S2, c2, c2); d = np.hypot(dx, dy); th = np.arctan2(dy, dx)
        sdf = d - R0 * 0.52
        for a in np.linspace(0, 2 * math.pi, 7)[:-1] + math.pi / 2:
            cxl, cyl = R0 * .66 * math.cos(a), R0 * .66 * math.sin(a)
            sdf = np.minimum(sdf, np.hypot(dx - cxl, dy - cyl) - R0 * 0.30)
        lit = np.clip(-(dx * lightv[0] + dy * lightv[1]) / R0, -1, 1)
        rim = np.exp(-((sdf + 2.5 * s) / (1.6 * s)) ** 2)
        v = 34 + 18 * lit + 120 * rim * (0.5 + 0.5 * lit)
        arr = np.zeros((S2, S2, 4), np.float32)
        arr[..., 0] = v; arr[..., 1] = v; arr[..., 2] = v * 1.05
        arr[..., 3] = np.clip(-sdf * 2 / s, 0, 1) * 255
        paste_rgba(img, arr, hx - c2, hy_ - c2)
        pts = [(hx, hy_)] + [(hx + R0 * .66 * math.cos(a), hy_ + R0 * .66 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 7)[:-1] + math.pi / 2]
        for i, (jx, jy) in enumerate(pts):
            ja, S3 = jack_img(10.5 * s, lightv, 700 + i); paste_rgba(img, ja, jx - S3 / 2, jy - S3 / 2)
        # cables: mod WAVE OUT -> hub centre, hub -> CUTOFF 1 IN, PWM IN (osc2), FB CV IN, LIN FM IN (osc4)
        cdr2 = ImageDraw.Draw(img)
        def cab_(pa, pb, colr, sag=40):
            mx = (pa[0] + pb[0]) / 2; my = max(pa[1], pb[1]) + abs(pa[0] - pb[0]) * 0.22 + sag * s
            pp = [((1 - t) ** 2 * pa[0] + 2 * (1 - t) * t * mx + t * t * pb[0], (1 - t) ** 2 * pa[1] + 2 * (1 - t) * t * my + t * t * pb[1]) for t in np.linspace(0, 1, 90)]
            cdr2.line([(x + 6 * s, y + 10 * s) for x, y in pp], fill=(0, 0, 0, 80), width=int(7 * s), joint='curve')
            cdr2.line(pp, fill=colr, width=int(5.5 * s), joint='curve')
            hl = tuple(min(255, c + 70) for c in colr)
            cdr2.line([(x - 1.3 * s, y - 1.6 * s) for x, y in pp], fill=hl, width=max(1, int(1.4 * s)), joint='curve')
            for (x, y) in (pa, pb):
                cdr2.ellipse([x - 7.5 * s, y - 7.5 * s, x + 7.5 * s, y + 7.5 * s], fill=colr, outline=tuple(max(0, c - 30) for c in colr), width=s)
                cdr2.ellipse([x - 4 * s, y - 5 * s, x - 0.5 * s, y - 1.5 * s], fill=hl)
        def J_(lab, idx=0):
            return [p_ for (e, p_) in comps if e[3] == lab][idx]
        cyan_c = (40, 200, 210)
        cab_(J_('WAVE OUT', 0), pts[0], cyan_c, -150)
        cab_(pts[4], J_('FB CV IN'), (70, 70, 74), -60)
        cab_(pts[5], J_('MIX IN'), (150, 152, 155), -40)
        cab_(pts[6], J_('VCA 2 CV IN'), (215, 215, 212), -20)
        # header tray button
        hb2 = ImageDraw.Draw(img)
        tx0 = px0 + 240 * s; ty0 = (oy + PT - 22 - 38) * s
        hb2.rounded_rectangle([tx0, ty0, tx0 + 120 * s, ty0 + 28 * s], radius=3 * s, fill=(34, 34, 37), outline=CYAN, width=s)
        mini = 9 * s; mcx, mcy = tx0 + 18 * s, ty0 + 14 * s
        for a in np.linspace(0, 2 * math.pi, 7)[:-1]:
            hb2.ellipse([mcx + mini * .7 * math.cos(a) - 2.4 * s, mcy + mini * .7 * math.sin(a) - 2.4 * s, mcx + mini * .7 * math.cos(a) + 2.4 * s, mcy + mini * .7 * math.sin(a) + 2.4 * s], fill=(200, 200, 200))
        hb2.ellipse([mcx - 2.4 * s, mcy - 2.4 * s, mcx + 2.4 * s, mcy + 2.4 * s], fill=(200, 200, 200))
        hb2.text((tx0 + 70 * s, ty0 + 14 * s), '+ SPLITTER', font=font(10, 700), fill=CYAN, anchor='mm')

    # ---- header bar on case top: preset display + arrows + ? + view toggle
    hb = ImageDraw.Draw(img)
    hy = (oy + PT - 22 - 38) * s
    dx0 = px1 - 560 * s
    hb.rounded_rectangle([dx0, hy, dx0 + 330 * s, hy + 28 * s], radius=3 * s, fill=(6, 14, 16), outline=(70, 72, 76), width=s)
    hb.text((dx0 + 12 * s, hy + 14 * s), '01  DEEP MATRON', font=font(14, 600, 90), fill=CYAN, anchor='lm')
    tx = dx0 + 312 * s; ty = hy + 14 * s
    hb.polygon([(tx - 5 * s, ty - 3 * s), (tx + 5 * s, ty - 3 * s), (tx, ty + 3 * s)], fill=CYAN)
    bxx = dx0 + 340 * s
    for i, t in enumerate(['<', '>', 'SAVE', 'FOLDER']):
        ww = 30 * s if i < 2 else (44 * s if i == 2 else 56 * s)
        hb.rounded_rectangle([bxx, hy, bxx + ww, hy + 28 * s], radius=3 * s, fill=(34, 34, 37), outline=(80, 80, 85), width=s)
        cx_, cy_ = bxx + ww / 2, hy + 14 * s
        if i == 0: hb.polygon([(cx_ - 4 * s, cy_), (cx_ + 4 * s, cy_ - 5 * s), (cx_ + 4 * s, cy_ + 5 * s)], fill=TXT)
        elif i == 1: hb.polygon([(cx_ + 4 * s, cy_), (cx_ - 4 * s, cy_ - 5 * s), (cx_ - 4 * s, cy_ + 5 * s)], fill=TXT)
        else: hb.text((cx_, cy_), t, font=font(10, 700), fill=TXT, anchor='mm')
        bxx += ww + 6 * s
    qx = px1 - 20 * s
    hb.ellipse([qx - 14 * s, hy, qx + 14 * s, hy + 28 * s], fill=(34, 34, 37), outline=CYAN, width=s)
    hb.text((qx, hy + 14 * s), '?', font=font(14, 800), fill=CYAN, anchor='mm')
    hb.text((px0, hy + 14 * s), 'CABLES', font=font(10, 700), fill=TXT, anchor='lm')
    hb.rounded_rectangle([px0 + 58 * s, hy + 6 * s, px0 + 90 * s, hy + 22 * s], radius=8 * s, fill=(10, 60, 64), outline=CYAN, width=s)
    hb.ellipse([px0 + 76 * s, hy + 8 * s, px0 + 88 * s, hy + 20 * s], fill=CYAN)
    hb.text((px0 + 110 * s, hy + 14 * s), 'STUDIO VIEW', font=font(10, 700), fill=(150, 152, 156), anchor='lm')

    out = img.convert('RGB').resize((W, H), Image.LANCZOS)
    out.save(outpath, quality=92)
    print('saved', outpath, out.size)

if __name__ == '__main__':
    render(sys.argv[1], sys.argv[2])
