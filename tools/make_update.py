"""Turns the folder made for the SD card into a release the updater understands: python3 tools/make_update.py <sd folder> <output folder>
Every file becomes one download, and swiisu.json lists path, size and SHA-256.
update.json lists the same downloads under the folders of the old name: SwitchU up to Beta 1.5 reads it, and refuses a list with any folder it doesn't know. The new version then moves everything by itself. Keep both lists in every release."""
import hashlib, json, os, re, shutil, sys, zipfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sd, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
v = open(R + '/source/version.hpp').read(); name = re.search(r'SWU_VERSION "(.+?)"', v)[1]; build = int(re.search(r'SWU_BUILD (\d+)', v)[1])
files = []
for d, _, fs in sorted(os.walk(sd)):
    for f in sorted(fs):
        p = os.path.join(d, f); rel = '/' + os.path.relpath(p, sd).replace(os.sep, '/'); b = open(p, 'rb').read(); asset = f'{len(files) + 1:02}-' + re.sub(r'[^A-Za-z0-9.]', '-', '-'.join(rel.split('/')[-2:])); shutil.copyfile(p, f'{out}/{asset}'); files.append({'path': rel, 'asset': asset, 'size': len(b), 'sha256': hashlib.sha256(b).hexdigest()})
NEW = {'/switch/filesu/filesu.nro': '/switch/swiisu/filesu.nro', '/switch/syncsu/syncsu.nro': '/switch/swiisu/syncsu.nro'} # apps that Beta 1.6 and 1.7 don't know: they refuse a list with other folders, so these travel in the folder of swiiSU, and the new version gives them their own
KNOWN16 = ('/switch/swiisu/', '/switch/cheatsu/', '/switch/flipsu/', '/switch/logbook/', '/switch/tico-nect/', '/switch/boostsu/', '/switch/swiisu-updater/', '/ulaunch/bin/', '/atmosphere/contents/00FF0000B0057C10/') # what they accept
list16 = [dict(f, path=NEW.get(f['path'], f['path'])) for f in files]; strange = [f['path'] for f in list16 if not f['path'].startswith(KNOWN16)]; assert not strange, f'Beta 1.6 and 1.7 would refuse the whole update because of {strange}'
WAS = {'/switch/filesu/filesu.nro': '/switch/switchu/filesu.nro', '/switch/syncsu/syncsu.nro': '/switch/switchu/syncsu.nro', '/switch/swiisu/swiisu.nro': '/switch/switchu/switchu.nro', '/switch/swiisu-updater/swiisu-updater.nro': '/switch/switchu-updates/switchu-updates.nro', '/switch/cheatsu/cheatsu.nro': '/switch/cheatchu/cheatchu.nro', '/switch/flipsu/flipsu.nro': '/switch/flipnotchu/flipnotchu.nro', '/switch/boostsu/boostsu.nro': '/switch/boostchu/boostchu.nro'}
KNOWN = ('/switch/switchu/', '/switch/cheatchu/', '/switch/flipnotchu/', '/switch/logbook/', '/switch/tico-nect/', '/switch/boostchu/', '/switch/switchu-updates/', '/ulaunch/bin/', '/atmosphere/contents/00FF0000B0057C10/') # what Beta 1.5 accepts
old = [dict(f, path=WAS.get(f['path'], f['path'])) for f in files] + [dict(f, path='/ulaunch/bin/uMenu/switchu') for f in files if f['path'] == '/ulaunch/bin/uMenu/swiisu']; strange = [f['path'] for f in old if not f['path'].startswith(KNOWN)]; assert not strange, f'Beta 1.5 would refuse the whole update because of {strange}'
for n, l in (('swiisu.json', list16), ('update.json', old)): json.dump({'format': '1', 'name': name, 'build': build, 'tag': name.lower().replace(' ', '-'), 'date': __import__('datetime').date.today().isoformat(), 'notes': open(R + '/tools/release_note.txt').read().strip(), 'files': l}, open(f'{out}/{n}', 'w'), indent=1)
z = zipfile.ZipFile(f'{out}/swiiSU-{name.replace(" ", "-")}-install.zip', 'w', zipfile.ZIP_DEFLATED)
for f in files: z.write(sd + f['path'], 'SD card' + f['path'])
z.close(); print(name, build, len(files), 'files,', sum(f['size'] for f in files) >> 20, 'MB')
