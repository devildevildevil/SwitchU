"""Looks at the files made for the console before they go online: python3 tools/check_release.py <sd folder>
A version has to be a complete update for everybody, so a missing or wrong file stops the release."""
import hashlib, os, re, struct, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sd = sys.argv[1]; bad = []
def need(c, w): c or bad.append(w)
def rd(p): return open(sd + p, 'rb').read() if os.path.exists(sd + p) else b''
APPS = {'swiisu': 'swiiSU', 'swiisu-updater': 'swiiSU UPDATER', 'cheatsu': 'cheatSU', 'flipsu': 'flipSU', 'boostsu': 'boostSU', 'logbook': 'Activity Logbook', 'tico-nect': 'tico-nect', 'filesu': 'fileSU', 'syncsu': 'syncSU'}
MORE = ['/ulaunch/bin/uMenu/main', '/ulaunch/bin/uMenu/main.npdm', '/ulaunch/bin/uMenu/romfs.bin', '/ulaunch/bin/uMenu/swiisu', '/ulaunch/bin/uSystem/exefs.nsp', '/ulaunch/bin/uLoader/applet/main', '/ulaunch/bin/uLoader/applet/main.npdm', '/ulaunch/bin/uLoader/application/main', '/ulaunch/bin/uLoader/application/main.npdm', '/atmosphere/contents/00FF0000B0057C10/exefs.nsp', '/atmosphere/contents/00FF0000B0057C10/toolbox.json']
want = {f'/switch/{a}/{a}.nro' for a in APPS} | set(MORE); have = {'/' + os.path.relpath(os.path.join(d, f), sd).replace(os.sep, '/') for d, _, fs in os.walk(sd) for f in fs}
need(not want - have, f'missing: {sorted(want - have)}'); need(not have - want, f'nobody expects: {sorted(have - want)}')
for a, n in APPS.items():
    b = rd(f'/switch/{a}/{a}.nro')
    if b[0x10:0x14] != b'NRO0': bad.append(f'{a}.nro is not an app'); continue
    e = struct.unpack('<I', b[0x18:0x1c])[0]; x = b[e:]; need(x[:4] == b'ASET', f'{a}.nro has no name and icon')
    if x[:4] != b'ASET': continue
    io, il, no, nl, ro, rl = struct.unpack('<6Q', x[8:56]); name = x[no:no + 0x200].split(b'\0')[0].decode(); need(name == n, f'{a}.nro is called "{name}"'); need(x[io:io + 2] == b'\xff\xd8' and il > 2000, f'{a}.nro has no icon'); need(x[ro:ro + 8] == struct.pack('<Q', 0x50) and rl > 1000, f'{a}.nro has no files inside'); print(f'{a:15} {name:17} {x[no + 0x3060:no + 0x3070].split(bytes(1))[0].decode():16} icon {il:6}  files {rl}')
need(rd('/ulaunch/bin/uMenu/main')[:4] == b'NSO0', 'the HOME Menu is not a program'); need(rd('/ulaunch/bin/uMenu/main.npdm')[:4] == b'META', 'main.npdm'); need(rd('/ulaunch/bin/uMenu/romfs.bin')[:8] == struct.pack('<Q', 0x50), 'romfs.bin')
v = re.search(r'^APP_VERSION\s*:?=\s*(\S+)', open(R + '/Makefile').read(), re.M)[1]; need(rd('/ulaunch/bin/uMenu/swiisu').decode().strip() == v, 'the version mark is not ' + v)
p = rd('/ulaunch/bin/uSystem/exefs.nsp'); h = hashlib.sha256(p).hexdigest(); need(p[:4] == b'PFS0' and len(p) > 300000, 'the system part'); need(h != '2088b3affd2d8f2c609d51aad1ded5a63a8c0bf08479f6a5d1cc6248def67d0b', 'the system part is the one of Beta 1.5, which ends itself on firmware 23.6.0'); print('system part', len(p), h)
print('\n'.join('WRONG: ' + b for b in bad) or 'Complete.'); sys.exit(bool(bad))
