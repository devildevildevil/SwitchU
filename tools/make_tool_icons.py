"""Draws the icons of our apps: one simple sign and the name in the project's own typeface, on a colored tile.
Icons inside a Switch app are JPEG pictures of 256 x 256 without transparency. The menus show the same sign and name without the tile, in the color of the app."""
import os
from PIL import Image, ImageDraw, ImageFont
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); S = 1024; FONT = R + '/romfs/fonts/bold.ttf'
APPS = { # folder: sign from romfs/icons, name, colors of the tile, color on a light screen, color on a dark one
    'flipsu': ('pen', ['flipSU'], 'FFB25E', 'F27B4B', 'D95F2B', 'FFB98A'), 'boost': ('bolt', ['boostSU'], 'FF8A6B', 'E2486E', 'D23A62', 'FF9DB0'), 'cheatsu': ('key', ['cheatSU'], '58C99B', '2C9C86', '1E8570', '8FE3C4'),
    'filesu': ('folder', ['fileSU'], '5BC4D6', '2F7FA8', '24708F', '9ADDEA'), 'syncsu': ('transfer', ['syncSU'], '8BCB5E', '3E9A74', '3B8A4E', 'B7E6A0'),
    'logbook': ('paper', ['Activity', 'Logbook'], 'A98BE8', '7455C4', '6446B8', 'CDB8FF'), 'tico': ('pad', ['tico-nect'], '6F86E8', '3F4FB0', '3D50B5', 'B3C0FF'), 'updates': ('refresh', ['swiiSU', 'UPDATER'], '55B6EE', '5A63D8', '3A6FD0', 'A9CBFF')}
rgb = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def tile(a, b):  # from the upper left to the lower right
    a, b = rgb(a), rgb(b); s = Image.new('RGB', (64, 64)); p = s.load()
    for y in range(64):
        for x in range(64): t = (x + y) / 126; p[x, y] = tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))
    return s.resize((S, S), Image.BICUBIC)
def mark(sign, lines, color):  # the sign above the name, together in the middle
    o = Image.new('RGBA', (S, S)); g = Image.open(f'{R}/romfs/icons/{sign}.png').convert('RGBA').split()[3]; g = g.crop(g.getbbox()); room = 430 if len(lines) == 1 else 350; k = room / max(g.size); g = g.resize((round(g.width * k), round(g.height * k)), Image.LANCZOS)
    size = 230
    while size > 60 and max(ImageFont.truetype(FONT, size).getlength(l) for l in lines) > S * .84: size -= 4
    f = ImageFont.truetype(FONT, size); cap = f.getbbox('H'); high = cap[3] - cap[1]; step = round(high * 1.45); gap = 90; total = g.height + gap + high + step * (len(lines) - 1); y = (S - total) // 2
    o.paste(Image.new('RGBA', g.size, (*color, 255)), ((S - g.width) // 2, y), g); d = ImageDraw.Draw(o); y += g.height + gap
    for i, l in enumerate(lines): d.text(((S - f.getlength(l)) / 2, y + i * step - cap[1]), l, font=f, fill=(*color, 255))
    return o
if __name__ == '__main__':
    for n, (sign, lines, a, b, light, dark) in APPS.items():
        im = tile(a, b); m = mark(sign, lines, (255, 255, 255)); im.paste(m, (0, 0), m); im.resize((256, 256), Image.LANCZOS).save(f'{R}/apps/{n}/icon.jpg', quality=95, subsampling=0)
        for end, c in (('', light), ('-dark', dark)): mark(sign, lines, rgb(c)).resize((288, 288), Image.LANCZOS).save(f'{R}/romfs/icons/apps/{n}{end}.png', optimize=True)
    c = Image.open(R + '/tools/logos/logbook-cover.png'); c.crop(c.getbbox()).save(f'{R}/romfs/logbook/cover.png', optimize=True)  # the handwritten label on the closed book
