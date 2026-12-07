#!/usr/bin/env python3
"""MATRATZE's logo on the panel, drawn like Tom's reference picture: black ink outlines with the red and cyan passes
a little off register, dense coloured linework inside the letters, blue and red hair rising from their tops, a few
red threads hanging down. Transparent, at 4 pixels a panel unit:  python3 tools/make_logo.py  ->  assets/logo.png"""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
U = 4                                     # pixels a panel unit
WU, HU = 460, 104                         # the logo's place on the panel, in units
W, H = WU * U, HU * U
RED = (240, 74, 62); CY = (64, 172, 208); BLUE = (52, 84, 220); GREEN = (124, 204, 112)
R = random.Random(5)
FONT = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto[wdth,wght].ttf'

def font(px):
    f = ImageFont.truetype(FONT, int(px)); f.set_variation_by_axes([850, 75]); return f

mask = Image.new('L', (W, H), 0); md = ImageDraw.Draw(mask)
size = 76 * U
f = font(size)
bb = md.textbbox((0, 0), 'MATRATZE', font=f, anchor='ls')
size *= (W * 0.9) / (bb[2] - bb[0]); f = font(size)
bb = md.textbbox((0, 0), 'MATRATZE', font=f, anchor='ls')
base = H - 14 * U
md.text(((W - (bb[2] - bb[0])) / 2 - bb[0], base), 'MATRATZE', font=f, fill=255, anchor='ls')
lb = mask.getbbox()

def wobble(m, amp, seed):
    rr = np.random.default_rng(seed); a = np.array(m); h, w = a.shape
    def field():
        return (np.array(Image.fromarray((rr.normal(0, 1, (h // 48 + 2, w // 48 + 2)) * 60 + 128).clip(0, 255).astype(np.uint8)).resize((w, h), Image.BICUBIC), np.float32) - 128) / 60
    dx, dy = (field() * amp).astype(np.int32), (field() * amp).astype(np.int32)
    yy, xx = np.mgrid[0:h, 0:w]
    return Image.fromarray(a[np.clip(yy + dy, 0, h - 1), np.clip(xx + dx, 0, w - 1)])

out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
def paint(m, colour):
    out.paste(Image.new('RGBA', (W, H), colour + (255,)), (0, 0), m)

# inside: the letters dark, filled with fine coloured lines (red and green verticals, cyan cross lines)
paint(mask, (20, 20, 22)); out.putalpha(ImageChops.multiply(out.getchannel('A'), Image.new('L', (W, H), 150)))
hatch = Image.new('RGBA', (W, H), (0, 0, 0, 0)); hd = ImageDraw.Draw(hatch)
x = 0
while x < W:
    c = RED if R.random() < 0.62 else (GREEN if R.random() < 0.6 else CY)
    hd.line([(x, 0), (x + R.uniform(-6, 6) * U, H)], fill=c + (255,), width=1 if R.random() < 0.7 else 2)
    x += R.uniform(2.5, 6.0) * U
y = 0
while y < H:
    if R.random() < 0.55:
        hd.line([(0, y), (W, y + R.uniform(-4, 4) * U)], fill=(CY if R.random() < 0.7 else BLUE) + (255,), width=1)
    y += R.uniform(5, 10) * U
out.paste(hatch, (0, 0), ImageChops.multiply(mask.filter(ImageFilter.MinFilter(5)), hatch.getchannel('A')))

def stroke(m, colour, width, dx, dy, seed, amp):
    w = wobble(m, amp * U, seed)
    band = ImageChops.subtract(w.filter(ImageFilter.MaxFilter(width * 2 + 1)), w)
    paint(ImageChops.offset(band, dx, dy), colour)
stroke(mask, (0, 0, 0), 4, 0, 0, 1, 0.6)
stroke(mask, CY, 2, -U, -U, 2, 0.9)
stroke(mask, RED, 2, U, U, 3, 0.9)
stroke(mask.filter(ImageFilter.MinFilter(11)), RED, 0, 0, 0, 5, 0.5)
d = ImageDraw.Draw(out)

# hair from the letters' tops (kept below the logo's place: the module's top line is close above)
arr = np.array(mask)
for k in range(30):
    x0 = R.uniform(lb[0], lb[2]); ys = np.nonzero(arr[:, int(x0)])[0]
    if len(ys) == 0: continue
    y0 = ys[0]
    for _ in range(R.randint(2, 7)):
        c = BLUE if R.random() < 0.65 else (RED if R.random() < 0.7 else CY)
        pts = [(x0, y0)]; x, y = x0 + R.uniform(-1.5, 1.5) * U, y0
        ang = -math.pi / 2 + R.uniform(-0.8, 0.8)
        for s in range(R.randint(5, 16)):
            ang += R.uniform(-0.25, 0.25)
            x += math.cos(ang) * 1.1 * U; y += math.sin(ang) * 1.1 * U
            if y < 2 * U: break
            pts.append((x, y))
        if len(pts) > 1: d.line(pts, fill=c + (230,), width=1 if R.random() < 0.8 else 2)
# red threads hanging from the letters
for k in range(22):
    x0 = R.uniform(lb[0], lb[2]); y0 = base - R.uniform(0, 12) * U
    pts = []; x, y = x0, y0
    for s in range(20):
        x += R.uniform(-0.4, 0.4) * U; y += R.uniform(0.6, 1.2) * U
        if y > base + 6 * U: break
        pts.append((x, y))
    if len(pts) > 1: d.line(pts, fill=RED + (220,), width=1)
out.save(os.path.join(ROOT, 'assets', 'logo.png'), optimize=True)
print('wrote assets/logo.png', out.size, os.path.getsize(os.path.join(ROOT, 'assets', 'logo.png')) // 1024, 'kB')
