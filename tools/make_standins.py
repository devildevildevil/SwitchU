"""For the Windows preview: gives the invented card a stand-in of each of our apps, with its real icon and name, and puts them on Home.
Usage: python3 tools/make_standins.py <demo_sd> <swiisu.cfg>"""
import os, struct, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sd, cfg = sys.argv[1:]
APPS = (('flipsu', 'flipsu', 'flipSU', '0.2.0'), ('boost', 'boostsu', 'boostSU', '1.0.0'), ('cheatsu', 'cheatsu', 'cheatSU', '0.2.0'), ('logbook', 'logbook', 'Activity Logbook', '0.9.0'), ('tico', 'tico-nect', 'tico-nect', '1.0.0'), ('filesu', 'filesu', 'fileSU', '1.0.0'), ('syncsu', 'syncsu', 'syncSU', '1.0.0'), ('updates', 'swiisu-updater', 'swiiSU UPDATER', '1.0.0'))
tiles = ''
for i, (folder, path, name, version) in enumerate(APPS):
    img = open(f'{R}/apps/{folder}/icon.jpg', 'rb').read(); head = bytearray(0x80); head[16:20] = b'NRO0'; struct.pack_into('<I', head, 0x18, 0x80); nacp = bytearray(0x4000); nacp[:len(name)] = name.encode(); nacp[0x200:0x207] = b'swiiSU\0'; nacp[0x3060:0x3060 + len(version)] = version.encode()
    asset = b'ASET' + struct.pack('<I', 0) + struct.pack('<6Q', 56, len(img), 56 + len(img), len(nacp), 0, 0); d = f'{sd}/switch/{path}'; os.makedirs(d, exist_ok=True); open(f'{d}/{path}.nro', 'wb').write(bytes(head) + asset + img + bytes(nacp)); tiles += f'tile={21 + i},0,1,1,100,50,-1,0\th:/switch/{path}/{path}.nro\n'
open(cfg, 'a').write('\n' + tiles)
