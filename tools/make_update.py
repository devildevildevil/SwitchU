"""Turns the folder made for the SD card into a release the updater understands: python3 tools/make_update.py <sd folder> <output folder>
Every file becomes one download, and update.json lists path, size and SHA-256."""
import hashlib, json, os, re, shutil, sys, zipfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sd, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
v = open(R + '/source/version.hpp').read(); name = re.search(r'SWU_VERSION "(.+?)"', v)[1]; build = int(re.search(r'SWU_BUILD (\d+)', v)[1])
files = []
for d, _, fs in sorted(os.walk(sd)):
    for f in sorted(fs):
        p = os.path.join(d, f); rel = '/' + os.path.relpath(p, sd).replace(os.sep, '/'); b = open(p, 'rb').read(); asset = f'{len(files) + 1:02}-' + re.sub(r'[^A-Za-z0-9.]', '-', '-'.join(rel.split('/')[-2:])); shutil.copyfile(p, f'{out}/{asset}'); files.append({'path': rel, 'asset': asset, 'size': len(b), 'sha256': hashlib.sha256(b).hexdigest()})
json.dump({'format': '1', 'name': name, 'build': build, 'tag': name.lower().replace(' ', '-'), 'date': __import__('datetime').date.today().isoformat(), 'notes': open(R + '/tools/release_note.txt').read().strip(), 'files': files}, open(out + '/update.json', 'w'), indent=1)
z = zipfile.ZipFile(f'{out}/SwitchU-{name.replace(" ", "-")}-install.zip', 'w', zipfile.ZIP_DEFLATED)
for f in files: z.write(sd + f['path'], 'SD card' + f['path'])
z.close(); print(name, build, len(files), 'files,', sum(f['size'] for f in files) >> 20, 'MB')
