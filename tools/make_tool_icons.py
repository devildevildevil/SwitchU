"""Builds the icons of our apps: the owner's own logos (tools/logos) on a soft colored tile. Boostchu's logo is drawn here in the same manner.
Icons inside a Switch app are JPEG pictures of 256 x 256 without transparency."""
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = 1024
def tile(a, b):  # light from the upper left, a gentle shine on top
    im = Image.new('RGB', (S, S)); px = im.load(); a = [int(a[i:i+2], 16) for i in (0, 2, 4)]; b = [int(b[i:i+2], 16) for i in (0, 2, 4)]
    small = Image.new('RGB', (64, 64)); p = small.load()
    for y in range(64):
        for x in range(64):
            t = (x + y) / 126; p[x, y] = tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))
    im = small.resize((S, S), Image.BICUBIC); m = Image.new('L', (S, S), 0); ImageDraw.Draw(m).ellipse((-S * .35, -S * .85, S * 1.35, S * .42), fill=34)
    im.paste((255, 255, 255), (0, 0), m.filter(ImageFilter.GaussianBlur(14))); return im
def put(im, logo, size, dy=0, shade=True):
    l = logo.convert('RGBA'); a = l.split()[3].point(lambda v: 0 if v < 90 else v); l = l.crop(a.getbbox()); k = min(size / l.width, size / l.height); l = l.resize((round(l.width * k), round(l.height * k)), Image.LANCZOS); at = ((S - l.width) // 2, (S - l.height) // 2 + dy)
    if shade: d = Image.new('L', (S, S), 0); d.paste(l.split()[3].point(lambda v: v * 70 // 255), (at[0], at[1] + 12)); im.paste((20, 16, 40), (0, 0), d.filter(ImageFilter.GaussianBlur(16)))
    im.paste(l, at, l)
def boost():
    l = Image.new('RGBA', (S, S)); d = ImageDraw.Draw(l); w = (255, 255, 255, 255); import math
    for i in range(41):  # a dial made of dots, like the one in the app
        t = math.pi * (.8 + 1.4 * i / 40); x, y, r = 512 + 330 * math.cos(t), 470 + 330 * math.sin(t), 13 if i < 29 else 8; d.ellipse((x - r, y - r, x + r, y + r), fill=w if i < 29 else (255, 255, 255, 150))
    d.polygon([(560, 235), (395, 500), (495, 500), (455, 690), (635, 420), (530, 420)], fill=w); f = ImageFont.truetype(R + '/romfs/fonts/tile/round.ttf', 176); s = 'boostchu'; b = d.textbbox((0, 0), s, font=f); d.text((512 - (b[0] + b[2]) / 2, 745), s, font=f, fill=w); return l
if __name__ == '__main__':
    L = lambda n: Image.open(f'{R}/tools/logos/{n}.png')
    for n, a, b, size, logo in (('flipnotchu', 'FFB25E', 'F27B4B', 800, L('flipnotchu')), ('updates', '4B4796', '2B2A63', 900, L('updates')), ('tico', '5B6CC9', '34408F', 800, L('tico')), ('cheatchu', '58C99B', '2C9C86', 860, L('cheatchu')), ('logbook', 'A98BE8', '7455C4', 820, L('logbook')), ('boost', 'FF8A6B', 'E2486E', 800, boost())):
        im = tile(a, b); put(im, logo, size); os.makedirs(f'{R}/apps/{n}', exist_ok=True); im.resize((256, 256), Image.LANCZOS).save(f'{R}/apps/{n}/icon.jpg', quality=95, subsampling=0)
    c = L('logbook-cover'); c.crop(c.getbbox()).save(f'{R}/romfs/logbook/cover.png', optimize=True)  # the handwritten label on the closed book
