# Draws the Nightshell HUD icons (original art) at @2x.
# Usage: python3 make_nightshell_icons.py <hud output folder> <body.ttf>
# Needs Pillow.
import sys, math
from PIL import Image, ImageDraw, ImageFont
OUT = sys.argv[1]; FONT = sys.argv[2]
SS = 8  # supersample per logical pixel
STYLES = {
    '':   dict(bg=(16, 22, 26), edge=(38, 70, 72), fg=(45, 212, 191)),
    '_h': dict(bg=(24, 40, 44), edge=(94, 234, 212), fg=(153, 246, 228)),
    '_c': dict(bg=(45, 212, 191), edge=(153, 246, 228), fg=(10, 20, 22)),
}

def tile(size, st):
    S = size * SS
    im = Image.new('RGBA', (S, S), st['bg'] + (255,))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, S - 1, S - 1], outline=st['edge'], width=SS)
    return im, d, S

def P(S, x, y):  # 0..24 design grid -> pixels
    return (x / 24.0 * S, y / 24.0 * S)

def lw(S): return int(round(1.6 * SS * (1.6 if S > 300 else 1.0)))

def poly(d, S, pts, col, close=False):
    pts = [P(S, *p) for p in pts]
    if close: pts = pts + [pts[0]]
    d.line(pts, fill=col, width=lw(S), joint='curve')

def rect(d, S, x0, y0, x1, y1, col, fill=None):
    d.rectangle([P(S, x0, y0), P(S, x1, y1)], outline=col, width=lw(S), fill=fill)

def dot(d, S, x, y, r, col):
    (cx, cy) = P(S, x, y); rr = r / 24.0 * S
    d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], fill=col)

def text(d, S, x, y, s, col, size):
    f = ImageFont.truetype(FONT, int(size / 24.0 * S))
    d.text(P(S, x, y), s, font=f, fill=col, anchor='mm')

def envelope(d, S, c):
    rect(d, S, 5, 7, 19, 17, c)
    poly(d, S, [(5, 7), (12, 13), (19, 7)], c)

def draw(name, d, S, c, bg):
    if name == 'email':
        envelope(d, S, c)
    elif name == 'newmail':
        envelope(d, S, c); dot(d, S, 18.5, 7, 2.6, bg); dot(d, S, 18.5, 7, 2.0, c)
    elif name == 'finance':
        text(d, S, 12, 12, '$', c, 14)
        poly(d, S, [(5, 19), (19, 19)], c)
    elif name == 'hardware':
        rect(d, S, 8, 8, 16, 16, c)
        rect(d, S, 10.5, 10.5, 13.5, 13.5, c)
        for t in (10, 12, 14):
            poly(d, S, [(t, 5), (t, 8)], c); poly(d, S, [(t, 16), (t, 19)], c)
            poly(d, S, [(5, t), (8, t)], c); poly(d, S, [(16, t), (19, t)], c)
    elif name == 'memory':
        rect(d, S, 4, 8, 20, 15, c)
        for x in (7, 10.5, 14, 17.5 - 0.5):
            rect(d, S, x - 0.8, 10, x + 0.8, 13, c)
        for x in range(6, 20, 2):
            poly(d, S, [(x, 15), (x, 17)], c)
    elif name == 'mission':
        rect(d, S, 6, 5, 18, 19, c)
        for y, tick in ((9, True), (12.5, True), (16, False)):
            if tick: poly(d, S, [(8, y), (9, y + 1), (10.5, y - 1)], c)
            else: rect(d, S, 8.2, y - 0.9, 10.2, y + 0.9, c)
            poly(d, S, [(12, y), (16, y)], c)
    elif name == 'analyser':
        pts = [(6, 7), (17, 6), (12, 13), (6, 18), (18, 17)]
        for a, b in ((0, 2), (1, 2), (2, 3), (2, 4), (0, 1)):
            poly(d, S, [pts[a], pts[b]], c)
        for p in pts: dot(d, S, p[0], p[1], 1.8, c)
    elif name == 'status':
        poly(d, S, [(4, 12), (8, 12), (10, 7), (13, 17), (15, 10), (16.5, 12), (20, 12)], c)
    elif name == 'software':
        rect(d, S, 4, 6, 20, 18, c)
        poly(d, S, [(4, 8.6), (20, 8.6)], c)
        for x in (5.8, 7.3, 8.8): dot(d, S, x, 7.3, 0.5, c)
        poly(d, S, [(6.5, 11), (9, 13), (6.5, 15)], c)
        poly(d, S, [(10.5, 15.5), (14.5, 15.5)], c)
    elif name.startswith('speed'):
        n = int(name[-1])
        if n == 0:
            rect(d, S, 7, 6, 10, 18, c, fill=c); rect(d, S, 14, 6, 17, 18, c, fill=c)
        else:
            w = 14.0 / n; x0 = 12 - (w * n) / 2
            for i in range(n):
                xa = x0 + i * w
                d.polygon([P(S, xa + 0.5, 6), P(S, xa + w, 12), P(S, xa + 0.5, 18)], fill=c)

SIZES = dict(email=24, newmail=24, finance=24, hardware=24, memory=24, mission=24,
             analyser=24, status=24, software=53, speed0=15, speed1=15, speed2=15, speed3=15)
for name, size in SIZES.items():
    for suf, st in STYLES.items():
        im, d, S = tile(size, st)
        draw(name, d, S, st['fg'], st['bg'])
        im = im.convert('RGB').resize((size * 2, size * 2), Image.LANCZOS)
        im.save('%s/%s%s@2x.png' % (OUT, name, suf), optimize=True)
