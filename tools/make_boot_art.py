"""Draws the pictures Hekate shows, in SwitchU's look: menu icons, the menu background and the boot screens.
Usage: make_boot_art.py <output folder>. Needs rsvg-convert and Pillow. All of it is original artwork; no logos of other projects."""
import io, os, struct, subprocess as sp, sys
from PIL import Image, ImageDraw, ImageFont
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); OUT = sys.argv[1] if len(sys.argv) > 1 else R + '/boot-art'; os.makedirs(OUT, exist_ok=True)
def svg(s, w, h): return Image.open(io.BytesIO(sp.run(['rsvg-convert', '-w', str(w), '-h', str(h)], input=s.encode(), capture_output=True, check=True).stdout)).convert('RGBA')
def bmp(im, name):  # what Hekate reads: 32 bits, bottom-up, a plain 54 byte header
    im = im.convert('RGBA'); d = im.tobytes('raw', 'BGRA', 0, -1); open(f'{OUT}/{name}', 'wb').write(b'BM' + struct.pack('<IHHI', 54 + len(d), 0, 0, 54) + struct.pack('<IiiHHIIiiII', 40, im.width, im.height, 1, 32, 0, len(d), 2835, 2835, 0, 0) + d)
def font(size, bold=True): return ImageFont.truetype(f'{R}/romfs/fonts/{"bold" if bold else "medium"}.ttf', size)
# ---- glyphs on a 96 x 96 grid ----
G = {'home': '<rect x="17" y="12" width="29" height="72" rx="13" fill="none"/><rect x="58" y="14" width="24" height="29" rx="9" fill="#fff"/><rect x="58" y="53" width="24" height="29" rx="9" fill="#fff"/>',
     'console': '<rect x="8" y="26" width="80" height="44" rx="14" fill="none"/><path d="M29 26V70M67 26V70" fill="none"/><circle cx="18.500" cy="42" r="3.600" fill="#fff" stroke="none"/><circle cx="77.500" cy="54" r="3.600" fill="#fff" stroke="none"/>',
     'gear': '<circle cx="48" cy="48" r="25" fill="none"/><circle cx="48" cy="48" r="8.500" fill="#fff" stroke="none"/>' + ''.join(f'<path d="M48 23V12" transform="rotate({a} 48 48)" fill="none"/>' for a in range(0, 360, 45)),
     'pad': '<rect x="8" y="27" width="80" height="43" rx="21" fill="none"/><path d="M31 39V58M21.500 48.500H40.500" fill="none"/><circle cx="62" cy="55" r="4.800" fill="#fff" stroke="none"/><circle cx="72" cy="43" r="4.800" fill="#fff" stroke="none"/>',
     'phone': '<rect x="26" y="8" width="44" height="80" rx="12" fill="none"/><path d="M42 76H54" fill="none"/>', 'term': '<rect x="10" y="16" width="76" height="64" rx="14" fill="none"/><path d="M27 38L39 48L27 58M48 60H66" fill="none"/>',
     'disc': '<circle cx="48" cy="48" r="36" fill="none"/><circle cx="48" cy="48" r="9" fill="none"/><path d="M57 26A24 24 0 0 1 70 39" fill="none"/>', 'bolt': '<path d="M54 10L24 54H46L40 86L72 40H50Z" fill="#fff"/>'}
def defs(i, a, b): return f'<linearGradient id="{i}" x1="0" y1="1" x2="1" y2="0"><stop stop-color="{a}"/><stop offset="1" stop-color="{b}"/></linearGradient>'
def icon(name, a, b, g, badge=''):
    s = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 192 192"><defs>{defs("g", a, b)}</defs><rect x="3" y="3" width="186" height="186" rx="46" fill="#fff"/><rect x="11" y="11" width="170" height="170" rx="38" fill="url(#g)"/><path d="M11 49A38 38 0 0 1 49 11H143A38 38 0 0 1 181 49V74C130 62 70 66 11 96Z" fill="#fff" opacity=".10"/><g transform="translate({40 if not badge else 46} {40 if not badge else 24}) scale({1.167 if not badge else 1.04})" stroke="#fff" stroke-width="7.500" stroke-linecap="round" stroke-linejoin="round">{G[g]}</g>'
    if badge: s += '<rect x="34" y="132" width="124" height="34" rx="17" fill="#fff"/>'
    im = svg(s + '</svg>', 768, 768)
    if badge: d = ImageDraw.Draw(im); d.text((96 * 4, 149 * 4), badge, font=font(21 * 4), fill='#3F3848', anchor='mm')
    bmp(im.resize((192, 192), Image.LANCZOS), name)
icon('icon_ams_fusee.bmp', '#55C8F2', '#A97DF0', 'home'); icon('icon_ams_sys.bmp', '#FF7E8A', '#FFB95A', 'home', 'sysMMC'); icon('icon_ams_fusee_oc.bmp', '#2FA98C', '#7FE0B0', 'bolt', 'overclock')
icon('icon_switch_logo.bmp', '#F0506A', '#FF9A7B', 'console'); icon('icon_switch.bmp', '#5F6FD6', '#9C8CF0', 'console'); icon('icon_payload.bmp', '#6C7488', '#A9B2C6', 'gear')
icon('icon_lakka.bmp', '#F08A24', '#FFC95C', 'pad'); icon('Switchroot Android.bmp', '#22B58E', '#8BE08A', 'phone'); icon('Switchroot Linux.bmp', '#3E7BDC', '#5FD6EE', 'term'); icon('icon_sxos.bmp', '#8A5BD6', '#E07CC8', 'disc')
# ---- large pictures ----
def sticker(im, i, x, y, size, turn, al):
    k = Image.open(f'{R}/romfs/icons/f{i}.png').convert('RGBA').resize((size * 2, size * 2), Image.LANCZOS).rotate(turn, Image.BICUBIC).resize((size, size), Image.LANCZOS); k.putalpha(k.getchannel('A').point(lambda v: int(v * al))); im.alpha_composite(k, (x, y)) if x >= 0 and y >= 0 else im.paste(k, (x, y), k)
SPOTS = [(0, 1090, 70, 170, 0), (3, 60, 60, 150, 12), (1, 930, 540, 150, 14), (4, 150, 545, 140, -14), (2, 1130, 400, 150, 10), (5, -40, 300, 150, -28)]
def back(a, b, al, glow, dots):
    im = svg(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1280 720"><defs>{defs("g", a, b)}<radialGradient id="r"><stop stop-color="{glow}" stop-opacity=".55"/><stop offset="1" stop-color="{glow}" stop-opacity="0"/></radialGradient><pattern id="d" width="16" height="16" patternUnits="userSpaceOnUse"><circle cx="8" cy="8" r="1.100" fill="{dots}"/></pattern></defs><rect width="1280" height="720" fill="url(#g)"/><ellipse cx="640" cy="380" rx="620" ry="420" fill="url(#r)"/><rect width="1280" height="720" fill="url(#d)"/></svg>', 1280, 720)
    for i, x, y, s, t in SPOTS: sticker(im, i, x, y, s, t, al)
    return im
bmp(back('#14131D', '#211E30', .13, '#3A3358', '#FFFFFF08'), 'background.bmp')  # dark: Hekate writes in white
def mark(im, a, b, g, cx, cy, size):
    k = size / 192; s = svg(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-40 -40 272 272"><defs>{defs("g", a, b)}<filter id="s" x="-40%" y="-40%" width="180%" height="180%"><feDropShadow dx="0" dy="8" stdDeviation="11" flood-color="#5A4C86" flood-opacity=".28"/></filter></defs><rect width="192" height="192" rx="50" fill="#fff" filter="url(#s)"/><rect x="9" y="9" width="174" height="174" rx="41" fill="url(#g)"/><path d="M9 50A41 41 0 0 1 50 9H142A41 41 0 0 1 183 50V76C130 62 70 66 9 98Z" fill="#fff" opacity=".10"/><g transform="translate(40 40) scale(1.167)" stroke="#fff" stroke-width="7.500" stroke-linecap="round" stroke-linejoin="round">{G[g]}</g></svg>', int(272 * k), int(272 * k)); im.alpha_composite(s, (int(cx - s.width / 2), int(cy - s.height / 2)))
def screen(name, a, b, g, title, line, note='', warn=False, tint=('#ECEDF5', '#F9F7FC'), png=False):
    im = back(tint[0], tint[1], .85, '#FFFFFF', '#5A4C8600' if png else '#5A4C860E').resize((1280, 720)); mark(im, a, b, g, 640, 290, 190); big = im.resize((2560, 1440), Image.LANCZOS); d = ImageDraw.Draw(big); d.text((1280, 890), title, font=font(116), fill='#3F3848', anchor='mm'); d.text((1280, 988), line, font=font(48, False), fill='#6C6478', anchor='mm')
    def pill(cx, cy, t, fill, ink, size=38):
        f = font(size); w = d.textlength(t, font=f) + 76; h = size * 2; d.rounded_rectangle((cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2), h / 2, fill=fill); d.text((cx, cy), t, font=f, fill=ink, anchor='mm'); return w
    if note: pill(1280, 1100, note, '#FFE3B0' if warn else '#FFFFFF', '#7A4A00' if warn else '#5F6FD6')
    if png: big.resize((1280, 720), Image.LANCZOS).convert('RGB').save(f'{OUT}/{name}'); return
    f = font(34); t = 'Hold VOL –  Hekate menu'; w = d.textlength(t, font=f) + 72; d.rounded_rectangle((48, 40, 48 + w, 116), 38, fill='#FFFFFF'); d.text((48 + w / 2, 78), t, font=f, fill='#6C6478', anchor='mm')
    im = big.resize((1280, 720), Image.LANCZOS); im.putalpha(255); bmp(im.rotate(90, expand=True), name)  # the panel stands on its side
if '--package' in sys.argv:  # the two pictures inside Atmosphere's package, for boot_pictures.py
    screen('boot.png', '#55C8F2', '#A97DF0', 'home', 'SwitchU', 'Starting', png=True)
    im = Image.new('RGBA', (308 * 2, 315 * 2), 'black'); mark(im, '#55C8F2', '#A97DF0', 'home', 308, 306, 400); im.convert('RGB').resize((308, 315), Image.LANCZOS).save(f'{OUT}/logo.png'); sys.exit()
I = ('#55C8F2', '#A97DF0', 'home', 'SwitchU'); screen('bootlogo_atmo_sys.bmp', *I, 'Atmosphère on emuMMC, serial number hidden')
screen('bootlogo_no_emu.bmp', *I, 'Atmosphère on sysMMC, serial number hidden', 'This is the original system: be careful', True); screen('bootlogo_fusee_no_emu.bmp', *I, 'Atmosphère on sysMMC, serial number hidden', 'This is the original system: be careful', True)
screen('bootlogo_fusee_off.bmp', '#FF7E8A', '#FFB95A', 'home', 'SwitchU', 'Homebrew on sysMMC', 'Homebrew only, stay offline', True); screen('bootlogo_oc.bmp', '#2FA98C', '#7FE0B0', 'bolt', 'SwitchU', 'Atmosphère with overclock', 'Overclock is on', True)
screen('bootlogo_original.bmp', '#F0506A', '#FF9A7B', 'console', 'Original system', 'Starts without custom firmware', tint=('#FBE6E6', '#FFF8F6')); screen('bootlogo_android.bmp', '#22B58E', '#8BE08A', 'phone', 'Android', 'Starting'); screen('bootlogo_ubuntu.bmp', '#3E7BDC', '#5FD6EE', 'term', 'Linux', 'Starting')
