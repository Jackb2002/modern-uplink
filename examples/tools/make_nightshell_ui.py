# Draws the rest of the Nightshell UI art (original work) at @2x:
# shared buttons, main menu icons, software and LAN icons, IRC smileys.
# Usage: python3 make_nightshell_ui.py <theme folder> <body.ttf>
# Needs Pillow.
import sys, os
from PIL import Image, ImageDraw, ImageFont

OUT, FONT = sys.argv[1], sys.argv[2]
SS = 8
BG = (16, 22, 26); EDGE = (38, 70, 72)
TEAL = (45, 212, 191); MINT = (153, 246, 228); DARK = (10, 20, 22)
AMBER = (250, 191, 36); RED = (239, 83, 80); GREEN = (74, 222, 128); GREY = (110, 124, 128)
STYLES = {
    '':   dict(bg=BG, edge=EDGE, fg=TEAL),
    '_h': dict(bg=(24, 40, 44), edge=MINT, fg=MINT),
    '_c': dict(bg=TEAL, edge=MINT, fg=DARK),
}

class Canvas:
    def __init__(self, w, h, bg, edge=None):
        self.w, self.h = w, h
        self.im = Image.new('RGB', (w * SS, h * SS), bg)
        self.d = ImageDraw.Draw(self.im)
        if edge: self.d.rectangle([0, 0, w * SS - 1, h * SS - 1], outline=edge, width=SS)
    # coordinates are logical pixels
    def P(self, x, y): return (x * SS, y * SS)
    def line(self, pts, c, w=1.4): self.d.line([self.P(*p) for p in pts], fill=c, width=int(w * SS), joint='curve')
    def rect(self, x0, y0, x1, y1, c, w=1.4, fill=None):
        self.d.rectangle([self.P(x0, y0), self.P(x1, y1)], outline=c, width=int(w * SS), fill=fill)
    def frect(self, x0, y0, x1, y1, c): self.d.rectangle([self.P(x0, y0), self.P(x1, y1)], fill=c)
    def dot(self, x, y, r, c): self.d.ellipse([self.P(x - r, y - r), self.P(x + r, y + r)], fill=c)
    def ring(self, x, y, r, c, w=1.4): self.d.ellipse([self.P(x - r, y - r), self.P(x + r, y + r)], outline=c, width=int(w * SS))
    def poly(self, pts, c): self.d.polygon([self.P(*p) for p in pts], fill=c)
    def text(self, x, y, s, c, size, anchor='mm'):
        self.d.text(self.P(x, y), s, font=ImageFont.truetype(FONT, int(size * SS)), fill=c, anchor=anchor)
    def save(self, name):
        path = os.path.join(OUT, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        self.im.resize((self.w * 2, self.h * 2), Image.LANCZOS).save(path, optimize=True)

def states(name, w, h, glyph, edge=True):
    for suf, st in STYLES.items():
        c = Canvas(w, h, st['bg'], st['edge'] if edge else None)
        glyph(c, st['fg'], st['bg'])
        c.save('%s%s@2x.png' % (name, suf))

# ---- shared small buttons (13x13 / 15x15)
def plus(c, f, b): m = c.w / 2; c.line([(3, m), (c.w - 3, m)], f); c.line([(m, 3), (m, c.h - 3)], f)
def cross(c, f, b): c.line([(3.5, 3.5), (c.w - 3.5, c.h - 3.5)], f); c.line([(c.w - 3.5, 3.5), (3.5, c.h - 3.5)], f)
def back(c, f, b): c.line([(8.5, 3), (4.5, 6.5), (8.5, 10)], f)
def down(c, f, b): c.poly([(3.5, 5), (c.w - 3.5, 5), (c.w / 2, c.h - 4.5)], f)
def up(c, f, b): c.poly([(3.5, c.h - 5), (c.w - 3.5, c.h - 5), (c.w / 2, 4.5)], f)
def link(c, f, b): c.ring(5, 7.5, 2.4, f, 1.2); c.ring(8.5, 5.5, 2.4, f, 1.2)
def option(c, f, b): c.line([(5, 4), (11, 8), (5, 12)], f, 1.6)
states('add', 13, 13, plus); states('close', 13, 13, cross); states('back', 13, 13, back)
states('down', 15, 15, down); states('up', 15, 15, up); states('link', 13, 13, link)
states('menuscreenoption', 16, 16, option)
states('proceed', 80, 15, lambda c, f, b: c.text(40, 7.8, 'proceed >', f, 8.5))

for name, label, col in (('accessgranted', 'ACCESS GRANTED', GREEN), ('accessdenied', 'ACCESS DENIED', RED)):
    c = Canvas(100, 20, BG, col); c.text(50, 10.4, label, col, 9.5); c.save(name + '@2x.png')

# ---- HUD extras (24x24)
def irc(c, f, b):
    c.rect(4, 5, 20, 15, f); c.poly([(7, 15), (7, 19.5), (11.5, 15)], f)
    c.text(12, 10.2, '#', f, 9)
def lanhud(c, f, b):
    c.rect(9, 4, 15, 9, f); c.rect(3.5, 15, 9.5, 20, f); c.rect(14.5, 15, 20.5, 20, f)
    c.line([(12, 9), (12, 12), (6.5, 12), (6.5, 15)], f); c.line([(12, 12), (17.5, 12), (17.5, 15)], f)
states('hud/irc', 24, 24, irc); states('hud/lan', 24, 24, lanhud)

# ---- main menu (32x32 and 16x16)
def g_newgame(c, f, b): c.rect(7, 6, 25, 26, f); c.line([(16, 11), (16, 21)], f, 2); c.line([(11, 16), (21, 16)], f, 2)
def g_loadgame(c, f, b):
    c.rect(6, 9, 26, 25, f); c.line([(6, 9), (6, 7), (13, 7), (15, 9)], f)
    c.line([(16, 12), (16, 21)], f, 2); c.line([(12, 17.5), (16, 21.5), (20, 17.5)], f, 2)
def g_exit(c, f, b):
    c.rect(6, 6, 18, 26, f); c.line([(14, 16), (27, 16)], f, 2); c.line([(23, 12), (27, 16), (23, 20)], f, 2)
def sliders(c, f, b):
    for i, (y, k) in enumerate(((10, 18), (16, 11), (22, 21))):
        c.line([(6, y), (26, y)], f); c.frect(k - 1.8, y - 2.6, k + 1.8, y + 2.6, f)
def g_graphics(c, f, b):
    c.rect(5, 7, 27, 22, f); c.line([(16, 22), (16, 25)], f); c.line([(10, 26), (22, 26)], f)
    c.line([(8, 19), (13, 13), (17, 17), (20, 14), (25, 19)], f)
def g_network(c, f, b):
    for p in ((16, 7), (7, 23), (25, 23)): c.ring(p[0], p[1], 3.2, f)
    c.line([(14.3, 9.8), (8.7, 20.2)], f); c.line([(17.7, 9.8), (23.3, 20.2)], f); c.line([(10.2, 23), (21.8, 23)], f)
def g_sound(c, f, b):
    c.poly([(7, 13), (11, 13), (17, 8), (17, 24), (11, 19), (7, 19)], f)
    c.line([(20.5, 12.5), (22, 16), (20.5, 19.5)], f); c.line([(23.5, 10), (26, 16), (23.5, 22)], f)
def g_theme(c, f, b):
    c.ring(16, 16, 10, f); c.poly([(16, 6), (16, 26), (13, 25), (9, 22), (7, 17), (8, 11), (12, 7)], f)
def g_gameopts(c, f, b):
    c.ring(16, 16, 5.5, f, 2)
    for i in range(8):
        import math
        a = i * math.pi / 4
        c.line([(16 + 7.5 * math.cos(a), 16 + 7.5 * math.sin(a)), (16 + 10.5 * math.cos(a), 16 + 10.5 * math.sin(a))], f, 2.4)
def g_pi(c, f, b): c.text(8, 8.5, 'π', f, 12)
for n, g in (('newgame', g_newgame), ('loadgame', g_loadgame), ('exitgame', g_exit), ('options', sliders),
             ('gameoptions', g_gameopts), ('graphicsoptions', g_graphics), ('networkoptions', g_network),
             ('soundoptions', g_sound), ('theme', g_theme)):
    states('mainmenu/' + n, 32, 32, g)
states('mainmenu/pi', 16, 16, g_pi)
c = Canvas(15, 15, BG, EDGE); c.line([(3.5, 7.5), (6.5, 10.5), (11.5, 4)], TEAL, 1.8); c.save('mainmenu/optionyes@2x.png')
c = Canvas(15, 15, BG, EDGE); c.save('mainmenu/optionno@2x.png')

# ---- software (tool window buttons)
for n, label in (('cpy', 'CPY'), ('dec', 'DEC'), ('del', 'DEL'), ('enc', 'ENC'), ('go', 'GO'), ('lan', 'LAN'), ('log', 'LOG')):
    c = Canvas(20, 15, BG, EDGE); c.text(10, 7.8, label, TEAL, 7.5); c.save('software/%s@2x.png' % n)
def speaker(c, f, b, on):
    c.poly([(3, 5), (6, 5), (9.5, 2.5), (9.5, 10.5), (6, 8), (3, 8)], f)
    if on: c.line([(12, 4), (13.3, 6.5), (12, 9)], f, 1.1); c.line([(14.5, 2.5), (16.5, 6.5), (14.5, 10.5)], f, 1.1)
    else: c.line([(12, 4), (16.5, 9)], f, 1.1); c.line([(16.5, 4), (12, 9)], f, 1.1)
states('software/audioon', 20, 13, lambda c, f, b: speaker(c, f, b, True))
states('software/audiooff', 20, 13, lambda c, f, b: speaker(c, f, b, False))
states('software/pause', 12, 12, lambda c, f, b: (c.frect(3.5, 3, 5.2, 9, f), c.frect(6.8, 3, 8.5, 9, f)))
states('software/play', 15, 15, lambda c, f, b: c.poly([(5, 4), (11, 7.5), (5, 11)], f))
for n, col in (('greenlight', GREEN), ('redlight', RED), ('greylight', GREY)):
    c = Canvas(12, 12, (0, 0, 0)); c.dot(6, 6, 4, col); c.save('software/%s@2x.png' % n)
c = Canvas(12, 12, BG, EDGE); c.text(6, 6.3, 'P', TEAL, 8); c.save('software/proxy@2x.png')
c = Canvas(32, 32, BG, EDGE)
c.rect(6, 8, 26, 24, TEAL); c.line([(16, 8), (16, 24)], TEAL); c.line([(3, 16), (29, 16)], AMBER, 2); c.line([(25, 12), (29, 16), (25, 20)], AMBER, 2)
c.save('software/proxybypass@2x.png')

# ---- LAN nodes (black is see-through on the LAN view, so keep it black)
K = (0, 0, 0)
def monitor(c, x0, y0, x1, y1, f):
    c.rect(x0, y0, x1, y1, f, fill=(8, 20, 22)); c.line([((x0 + x1) / 2, y1), ((x0 + x1) / 2, y1 + 3)], f)
    c.line([(x0 + 4, y1 + 4), (x1 - 4, y1 + 4)], f)
def lan(name, w, h, draw):
    c = Canvas(w, h, K); draw(c); c.save('lan/%s@2x.png' % name)
lan('terminal', 38, 37, lambda c: (monitor(c, 4, 4, 34, 26, TEAL), c.text(12, 15, '>_', TEAL, 9, 'lm')))
lan('authentication', 48, 51, lambda c: (monitor(c, 6, 6, 42, 36, TEAL), c.rect(19, 20, 29, 29, TEAL), c.ring(24, 18, 3.5, TEAL)))
lan('mailserver', 48, 51, lambda c: (monitor(c, 6, 6, 42, 36, TEAL), c.rect(14, 15, 34, 28, TEAL), c.line([(14, 15), (24, 22), (34, 15)], TEAL)))
def central(c):
    for i in range(3): c.rect(6 + i * 21, 8, 24 + i * 21, 44, TEAL, fill=(8, 20, 22))
    for i in range(3):
        for y in (14, 20, 26): c.line([(10 + i * 21, y), (20 + i * 21, y)], TEAL, 1)
        c.dot(15 + i * 21, 38, 1.5, AMBER)
lan('centralsystem', 72, 51, central)
lan('hub', 48, 20, lambda c: (c.rect(3, 5, 45, 15, TEAL, fill=(8, 20, 22)), [c.dot(9 + i * 6, 10, 1.4, TEAL) for i in range(6)]))
lan('router', 48, 32, lambda c: (c.rect(4, 12, 44, 26, TEAL, fill=(8, 20, 22)), c.line([(12, 12), (9, 4)], TEAL), c.line([(36, 12), (39, 4)], TEAL), [c.dot(12 + i * 6, 19, 1.4, AMBER if i == 0 else TEAL) for i in range(5)]))
lan('modem', 32, 32, lambda c: (c.rect(4, 12, 28, 24, TEAL, fill=(8, 20, 22)), c.line([(9, 8), (12, 5), (20, 5), (23, 8)], TEAL), [c.dot(10 + i * 6, 18, 1.3, TEAL) for i in range(3)]))
def diamond(c, glyph):
    c.poly([(16, 2), (30, 16), (16, 30), (2, 16)], (8, 20, 22)); c.line([(16, 2), (30, 16), (16, 30), (2, 16), (16, 2)], TEAL)
    glyph(c)
lan('key', 32, 32, lambda c: diamond(c, lambda c: (c.ring(12, 16, 3, TEAL), c.line([(15, 16), (22, 16), (22, 19)], TEAL), c.line([(19, 16), (19, 18.5)], TEAL))))
lan('lock', 32, 32, lambda c: diamond(c, lambda c: (c.rect(11.5, 15, 20.5, 22, TEAL), c.ring(16, 13.5, 3.2, TEAL))))
lan('isolation', 32, 32, lambda c: (c.line([(16, 4), (16, 28)], TEAL, 3), c.line([(4, 16), (28, 16)], TEAL, 3), c.ring(16, 16, 5, AMBER, 2)))
def radio(c, rec):
    c.rect(9, 14, 23, 28, TEAL, fill=(8, 20, 22)); c.line([(16, 14), (16, 7)], TEAL)
    for r in ((4, 7), (7, 10)) if not rec else ((4, 7),):
        c.d.arc([c.P(16 - r[0], 7 - r[0]), c.P(16 + r[0], 7 + r[0])], 200, 340, fill=TEAL, width=int(1.2 * SS))
    c.dot(13, 21, 1.3, AMBER if rec else TEAL); c.dot(19, 21, 1.3, TEAL)
lan('radiotrans', 32, 32, lambda c: radio(c, False))
lan('radiorec', 32, 32, lambda c: radio(c, True))

# ---- IRC smileys (13x13)
def face(name, mouth):
    c = Canvas(13, 13, (0, 0, 0)); c.ring(6.5, 6.5, 5.3, TEAL, 1.1); c.dot(4.6, 5.2, 0.8, TEAL)
    if name == 'smileywink': c.line([(7.6, 5.2), (9.4, 5.2)], TEAL, 1)
    else: c.dot(8.4, 5.2, 0.8, TEAL)
    mouth(c); c.save('irc/%s@2x.png' % name)
face('smileyhappy', lambda c: c.d.arc([c.P(3.8, 4.5), c.P(9.2, 9.6)], 20, 160, fill=TEAL, width=int(1.1 * SS)))
face('smileysad', lambda c: c.d.arc([c.P(3.8, 8), c.P(9.2, 12)], 200, 340, fill=TEAL, width=int(1.1 * SS)))
face('smileywink', lambda c: c.d.arc([c.P(3.8, 4.5), c.P(9.2, 9.6)], 20, 160, fill=TEAL, width=int(1.1 * SS)))
