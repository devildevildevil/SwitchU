"""Puts the install kit together: everything needed on a freshly formatted card, without internet.
Usage: make_kit.py <SwitchU-sd-card.zip> <folder with the Hekate pictures> <package3 with our pictures> <original package3> <source zip> <folder for the kit>
It comes in two files under 25 MB; extracted into one folder they make the whole kit."""
import os, re, subprocess as sp, sys, tempfile, zipfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sd, art, new, old, source, out = sys.argv[1:]; g = tempfile.mkdtemp() + '/GUIDE.html'; sp.check_call([sys.executable, R + '/tools/make_guide.py', g]); A, B, C = '1 - Copy to the SD card/', '2 - Boot pictures (CNX 23.5.0-2 only)/', '3 - Source/'
s = zipfile.ZipFile(sd); files = [n for n in s.namelist() if not n.endswith('/')]; extra = [n for n in files if re.match(r'switch/(?!switchu/)', n)]
with zipfile.ZipFile(out + '/SwitchU-install-kit-1.zip', 'w', zipfile.ZIP_DEFLATED) as z:
    for n in files:
        if n not in extra: z.writestr(A + n, s.read(n))
    for f in sorted(os.listdir(art)): z.write(f'{art}/{f}', A + 'bootloader/res/' + f)
    for n in ('GUIDE.html', A + 'SwitchU-GUIDE.html'): z.write(g, n)
    z.write(R + '/README.md', A + 'SwitchU-README.md'); z.write(new, B + 'package3'); z.write(old, B + 'package3-original')
with zipfile.ZipFile(out + '/SwitchU-install-kit-2.zip', 'w', zipfile.ZIP_DEFLATED) as z:
    for n in extra: z.writestr(A + n, s.read(n))
    z.write(source, C + 'SwitchU-source.zip')
for i in '12': assert os.path.getsize(f'{out}/SwitchU-install-kit-{i}.zip') < 25e6, 'too large'
