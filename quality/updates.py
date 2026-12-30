"""A card with old homebrew on it, and a stand-in GitHub with newer versions. Used by check.py."""
import hashlib, io, json, os, struct, zipfile
def nro(version, body=b'x' * 100):
    n = b'\0' * 16 + b'NRO0' + b'\0' * 4 + struct.pack('<I', 0x80) + b'\0' * 4; n = n.ljust(0x80, b'\0'); nacp = bytearray(0x4000); nacp[0x3060:0x3060 + len(version)] = version.encode()
    return n + b'ASET\0\0\0\0' + struct.pack('<6Q', 0x38, 0, 0x38, 0x4000, 0, 0) + bytes(nacp) + body
def pack(files):
    b = io.BytesIO(); z = zipfile.ZipFile(b, 'w', zipfile.ZIP_DEFLATED)
    for n, d in files.items(): z.writestr(n, d if isinstance(d, bytes) else d.encode())
    z.close(); return b.getvalue()
def put(root, files):
    for n, d in files.items(): os.makedirs(os.path.dirname(root + n), exist_ok=True); open(root + n, 'wb').write(d if isinstance(d, bytes) else d.encode())
MC = '/atmosphere/contents/010000000000bd00/'; SC = '/atmosphere/contents/690000000000000D/'
def card(sd):
    put(sd, {MC + 'exefs.nsp': 'old module', MC + 'flags/boot2.flag': '', MC + 'toolbox.json': '{"name":"MissionControl","version":"0.15.0"}', '/config/MissionControl/missioncontrol.ini': 'my settings', SC + 'exefs.nsp': 'old usb', SC + 'toolbox.json': '{"version":"2.1.0"}', '/switch/sys-con.nro': nro('2.1.0'), '/switch/JKSV/JKSV.nro': nro('11.20.2025'),
        '/switch/Moonlight-Switch/Moonlight-Switch.nro': nro('1.5.0'), '/switch/sphaira/sphaira.nro': nro('1.1.6'), '/hbmenu.nro': nro('1.1.6'), '/atmosphere/package3': 'fusee', '/switch/cnx-updater/cnx-updater.nro': nro('1.0'), '/switch/breeze/Breeze.nro': nro('beta100')})
def github(d, base):
    os.makedirs(d + '/gh', exist_ok=True)
    def rel(repo, tag, name, data, owner=None, date='2027-01-05', sha=None):
        own, r = repo.split('/'); own = owner or own; open(f'{d}/gh/{name}', 'wb').write(data); json.dump({'tag_name': tag, 'published_at': date + 'T10:00:00Z', 'html_url': f'https://github.com/{own}/{r}/releases/tag/{tag}', 'assets': [{'name': 'source-notes.txt', 'size': 1, 'browser_download_url': 'x'}, {'name': name, 'size': len(data), 'digest': 'sha256:' + (sha or hashlib.sha256(data).hexdigest()), 'browser_download_url': f'{base}/gh/file/{name}'}]}, open(f'{d}/gh/{r}.json', 'w'))
    rel('ndeadly/MissionControl', 'v0.16.2', 'MissionControl-0.16.2.zip', pack({MC[1:] + 'exefs.nsp': 'new module', MC[1:] + 'flags/boot2.flag': '', MC[1:] + 'toolbox.json': '{"version":"0.16.2"}', 'config/MissionControl/missioncontrol.ini': 'default settings', 'atmosphere/config/system_settings.ini': 'bad', 'atmosphere/package3': 'bad', '../escape.txt': 'bad', 'README.md': 'x'}))
    rel('o0Zz/sys-con', '2.2.0', 'sys-con-2.2.0.zip', pack({'Root-1/' + SC[1:] + 'exefs.nsp': 'new usb', 'Root-1/' + SC[1:] + 'flags/boot2.flag': '', 'Root-1/' + SC[1:] + 'toolbox.json': '{"version":"2.2.0"}', 'Root-1/switch/sys-con.nro': nro('2.2.0')}))
    rel('J-D-K/JKSV', '12/02/2026', 'JKSV.nro', nro('12.02.2026'), sha='0' * 64); rel('XITRIX/Moonlight-Switch', 'v1.5.0', 'Moonlight-Switch.nro', nro('1.5.0'))
    rel('ITotalJustice/sphaira', '1.1.7', 'sphaira.zip', pack({'switch/sphaira/sphaira.nro': nro('1.1.7'), 'nx2/switch/sphaira/sphaira.nro': 'wrong console'}), owner='SomeoneNew')
    rel('tomvita/Breeze-Beta', 'beta108', 'Breeze.zip', pack({'switch/breeze/Breeze.nro': nro('beta108'), 'atmosphere/contents/420000000000000F/exefs.nsp': 'an extra module'})); rel('Atmosphere-NX/Atmosphere', '1.12.3', 'atmosphere-1.12.3.zip', b'x')
