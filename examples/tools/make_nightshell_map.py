# Draws the Nightshell dot-matrix world maps from the game's world map mask,
# so land lines up with where the game places locations.
# Usage: python3 make_nightshell_map.py <worldmaplarge_mask.tif> <theme folder>
# Get the mask from graphics.dat (graphics/worldmaplarge_mask.tif). Needs Pillow.
import sys
from PIL import Image, ImageDraw

MASK, OUT = sys.argv[1], sys.argv[2]
BG = (10, 13, 15)
DOT = (36, 78, 78)
mask = Image.open(MASK).convert('L')

def draw_map(width, height, spacing, radius, name):
    ss = 4
    im = Image.new('RGB', (width * ss, height * ss), BG)
    d = ImageDraw.Draw(im)
    mw, mh = mask.size
    y = spacing / 2.0
    while y < height:
        x = spacing / 2.0
        while x < width:
            if mask.getpixel((min(mw - 1, int(x / width * mw)), min(mh - 1, int(y / height * mh)))) > 128:
                d.ellipse([(x - radius) * ss, (y - radius) * ss, (x + radius) * ss, (y + radius) * ss], fill=DOT)
            x += spacing
        y += spacing
    im.resize((width, height), Image.LANCZOS).save('%s/%s' % (OUT, name), optimize=True)

# Large map: drawn at 595x316 logical (stretched with the screen). @4x for sharp zoom.
draw_map(2380, 1264, 18, 4.2, 'worldmaplarge@4x.png')
# Small HUD map: 188x100 logical.
draw_map(752, 400, 8, 2.0, 'worldmapsmall@4x.png')
