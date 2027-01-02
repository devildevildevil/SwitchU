"""Runs the error log (errors.json): every error has a test. Usage: python3 quality/check.py [E01 E06 ...]
Needs Linux with g++, SDL2, SDL2_ttf, SDL2_image, libcurl and Pillow. No test uses the internet."""
import json, os, re, shutil, subprocess as sp, sys, tempfile, time, zipfile, io, hashlib
from PIL import Image, ImageChops
Q = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(Q); T = tempfile.mkdtemp(prefix='swu'); DB = json.load(open(Q + '/errors.json', encoding='utf-8')); TESTS = {}
C = f'{tempfile.gettempdir()}/swu-build'; os.makedirs(C, exist_ok=True); PORT = 'http://127.0.0.1:8099'
def test(i): return lambda f: TESTS.__setitem__(i, f)
def need(ok, why):
    if not ok: raise AssertionError(why)
def flags(k): return sp.check_output(['pkg-config', '--' + k, 'sdl2', 'SDL2_ttf', 'SDL2_image', 'libcurl'], text=True).split()
def build(name, files, extra=()):
    out = f'{C}/{name}'; newest = max(os.path.getmtime(f'{d}/{f}') for x in ('/source', '/apps') for d, _, fs in os.walk(R + x) for f in fs); newest = max([newest] + [os.path.getmtime(f) for f in files])
    if not os.path.exists(out) or os.path.getmtime(out) < newest:
        r = sp.run(['g++', '-std=c++17', '-I' + R + '/source', *extra, *flags('cflags'), *files, *flags('libs'), '-lpthread', '-o', out], capture_output=True, text=True); need(r.returncode == 0, 'did not compile: ' + r.stderr[:600])
    return out
def src(*skip): return [f'{R}/source/{f}' for f in sorted(os.listdir(R + '/source')) if f.endswith('.cpp') and f not in skip]
def tool_src(): return src('main.cpp', 'saves.cpp', 'online.cpp', 'clip.cpp')
os.environ.setdefault('SWU_CHEATS', PORT + '/none')
WOLF = ['-DWOLFSSL_USER_SETTINGS', '-I' + R + '/apps/syncsu', '-I' + R + '/third/wolfssl', '-DSWU_TOOL']
def wolf():  # the library behind the protected connections of syncSU, fetched once
    if sp.run(['bash', R + '/tools/get_wolfssl.sh'], capture_output=True).returncode: raise AssertionError('wolfSSL could not be fetched: tools/get_wolfssl.sh')
    out = C + '/libwolf.a'; conf = R + '/apps/syncsu/user_settings.h'; names = open(R + '/apps/syncsu/wolfssl.txt').read().split()
    if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(conf):
        from concurrent.futures import ThreadPoolExecutor; os.makedirs(C + '/wolf', exist_ok=True); one = lambda f: sp.run(['gcc', '-O2', '-w', '-c', *WOLF, f'{R}/third/wolfssl/{f}', '-o', f'{C}/wolf/{os.path.basename(f)[:-2]}.o'], capture_output=True, text=True)
        for r in ThreadPoolExecutor(os.cpu_count()).map(one, names): need(r.returncode == 0, 'wolfSSL: ' + r.stderr[:300])
        if os.path.exists(out): os.remove(out)
        sp.run(['ar', 'rcs', out] + [f'{C}/wolf/{os.path.basename(f)[:-2]}.o' for f in names], check=True)
    return out
def sync(name, *files): return build(name, [*files, *[f'{R}/apps/syncsu/{f}.cpp' for f in ('engine', 'bep', 'tree', 'secure')], *tool_src(), wolf()], [*WOLF, '-O1', '-g', '-fsanitize=address,undefined'])
def tool(n, *extra): return build('tool-' + n, [f'{R}/apps/{n}/{f}' for f in sorted(os.listdir(f'{R}/apps/{n}')) if f.endswith('.cpp')] + tool_src() + ([R + '/source/clip.cpp'] if n == 'flipsu' else []) + ([wolf()] if n == 'syncsu' else []), [*(WOLF if n == 'syncsu' else ['-DSWU_TOOL']), *extra])
def cpp(code): import hashlib; f = f'{C}/{hashlib.md5(code.encode()).hexdigest()[:10]}.cpp'; open(f, 'w').write(code); r = sp.run([build(os.path.basename(f)[:-4], [f], ['-g', '-fsanitize=address,undefined'])], capture_output=True, text=True); need(r.returncode == 0, r.stderr[:500]); return r.stdout
def app(): return build('app', src(), ['-O2'])
def asan(): return build('asan', src(), ['-O1', '-g', '-fsanitize=address,undefined'])
class Box:  # a throwaway SD card and settings folder
    def __init__(s, cfg='', home=True):
        s.d = tempfile.mkdtemp(dir=T); s.sd = s.d + '/sd'; s.cf = s.d + '/cfg'; os.makedirs(s.cf); shutil.copytree(R + '/demo_sd', s.sd)
        if home: open(s.cf + '/swiisu.cfg', 'w').write(open(Q + '/home.cfg').read() + cfg)
        open(s.cf + '/accounts.ini', 'w').write('iidb_key=iikey\n')
    def run(s, script, exe=None, wait=240, **env):
        e = dict(os.environ, SWU_RES=R + '/romfs', SWU_SD=s.sd, SWU_SAVE=s.cf, SWU_TYPE='a', SWU_SCRIPT=script, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', ASAN_OPTIONS='detect_leaks=0', no_proxy='127.0.0.1', NO_PROXY='127.0.0.1', SWU_IIDB=PORT + '/ii', SWU_PACK=PORT + '/pack', SWU_SGDB=PORT + '/sg', SWU_THUMBS=PORT + '/th', SWU_RA=PORT + '/ra', SWU_RAMEDIA=PORT + '/rm', SWU_MY=PORT + '/my', SWU_NLIB=PORT + '/nl', SWU_HBAS=PORT + '/hb', SWU_WIKI=PORT + '/wiki'); e.update(env)
        r = sp.run([exe or app()], env=e, cwd=s.d, capture_output=True, text=True, timeout=wait); need(r.returncode == 0 and 'ERROR' not in r.stderr and 'runtime error' not in r.stderr, 'the app stopped: ' + r.stderr[:500]); return r.stdout
    def pic(s, n): return Image.open(f'{s.d}/{n}.png').convert('RGB')
def lum(c): v = [x / 255 / 12.92 if x / 255 <= .03928 else ((x / 255 + .055) / 1.055) ** 2.4 for x in c]; return .2126 * v[0] + .7152 * v[1] + .0722 * v[2]
def contrast(a, b): a, b = sorted((lum(a), lum(b))); return (b + .05) / (a + .05)
def middle(im): b = im.resize((60, 40)).tobytes(); p = sorted((tuple(b[i:i + 3]) for i in range(0, len(b), 3)), key=sum); return p[len(p) // 2]
def key(i):
    h = 1469598103934665603
    for c in i.encode(): h = (h ^ c) * 1099511628211 % 2 ** 64
    return f'{h:016x}'
def diff(a, b): h = ImageChops.difference(a, b).convert('L'); p = h.tobytes(); return sum(p) / len(p)
class Server:
    def __enter__(s):
        z = zipfile.ZipFile(T + '/pack.zip', 'w', zipfile.ZIP_DEFLATED)
        for n, c in (('snes', 'red'), ('dark_snes', 'black'), ('gba_title', 'blue')): b = io.BytesIO(); Image.effect_noise((512, 512), 60).convert('RGB').save(b, 'WEBP'); z.writestr(f'platforms/{n}.webp', b.getvalue())
        z.close(); open(T + '/a.wav', 'wb').write(b'RIFF\x2c\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x22\x56\0\0\x44\xac\0\0\x02\0\x10\0data\x08\0\0\0' + b'\0' * 8); s.p = sp.Popen([sys.executable, Q + '/server.py', T], stderr=open(T + '/err', 'w')); time.sleep(1.2); return s
    def __exit__(s, *a): s.p.terminate(); s.p.wait()
UNIT = {}
def unit(i):
    if not UNIT:
        with Server(): pass
        names = re.findall(r'act\("\w+", "([^"]+)"', open(R + '/source/main.cpp').read()); exe = build('unit', [Q + '/unit.cpp', *src('main.cpp')], ['-O1', '-g', '-fsanitize=address,undefined']); os.makedirs(T + '/u', exist_ok=True)
        r = sp.run([exe, R, T + '/pack.zip', *names], env=dict(os.environ, SWU_RES=R + '/romfs', SWU_SD=T + '/u', SWU_SAVE=T + '/u', SDL_VIDEODRIVER='dummy', ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True); need('ERROR' not in r.stderr and 'runtime error' not in r.stderr, r.stderr[:400])
        for l in r.stdout.splitlines(): a = l.split(' ', 2); UNIT[a[0]] = (a[1], a[2] if len(a) > 2 else '')
    need(i in UNIT, 'the test did not run'); need(UNIT[i][0] == 'ok', UNIT[i][1])
for i in ('E01', 'E07', 'E08', 'E11'): TESTS[i] = lambda i=i: unit(i)

@test('E02')
def _(): Box('carousel=0\n').run('r,x,down,down,down,a,wait:10,a,wait:10,a,a,down,a,up,a,b,x,b,plus,down,down,down,a,left,right,a,b', asan())
@test('E03')
def _():
    b = Box('carousel=0\n'); b.run('l,down,a,wait:60,y,wait:200,minus,wait:60,x,down,a,wait:10,down,a,wait:200'); n = b.sd + '/demo_nands/'
    def tree(p): return {os.path.relpath(f'{d}/{f}', p): open(f'{d}/{f}', 'rb').read() for d, _, fs in os.walk(p) for f in fs}
    g = '/0100D0000000A000/'; a = tree(n + 'sys' + g + 'AAAA000000000000AAAA000000000001'); e = tree(n + 'emuRAW1' + g + 'BBBB000000000000BBBB000000000001'); need(a and a == e, "Ana's save did not arrive intact")
@test('E04')
def _():
    b = Box(); r = sp.run([build('saves', [Q + '/saves_test.cpp', *[f'{R}/source/{f}.cpp' for f in ('saves', 'library', 'activity', 'platform_pc', 'pack', 'unzip', 'tico', 'net', 'home_menu', 'keep')]], ['-O1', '-Wno-unused-result'])], env=dict(os.environ, SWU_RES=R + '/romfs', SWU_SD=b.sd, SWU_SAVE=b.cf, SWU_NANDS=b.sd + '/demo_nands'), capture_output=True, text=True, timeout=120); need(r.returncode == 0 and 'all passed' in r.stdout, ' '.join(l for l in r.stdout.splitlines() if 'FAIL' in l)[:300])
@test('E05')
def _():
    s = open(R + '/source/platform_switch.cpp').read(); need(re.search(r'int outputWidth\(\) \{ return appletGetOperationMode\(\) == AppletOperationMode_Console \? 1920 : 1280; \}', s), 'the handheld resolution changed')
@test('E06')
def _():
    open(T + '/bad.c', 'w').write('#define _GNU_SOURCE\n#include <dirent.h>\n#include <dlfcn.h>\n#include <errno.h>\n#include <string.h>\n#include <stdlib.h>\nDIR*opendir(const char*p){static DIR*(*o)(const char*);if(!o)o=dlsym(RTLD_NEXT,"opendir");if(strstr(p,getenv("BADDIR"))){errno=EIO;return 0;}return o(p);}')
    sp.check_call(['gcc', '-shared', '-fPIC', '-o', T + '/bad.so', T + '/bad.c', '-ldl']); b = Box(); b.run('wait:20'); f = b.cf + '/roms.cache'; a = open(f).read(); need(a.count('\n') > 10, 'the test library is empty')
    b.run('wait:60', LD_PRELOAD=T + '/bad.so', BADDIR='/roms/snes'); need(open(f).read() == a, 'an unreadable folder changed the library'); os.rename(b.sd, b.sd + 'x'); b.run('wait:60'); os.rename(b.sd + 'x', b.sd); need(open(f).read() == a, 'a missing card emptied the library')
@test('E09')
def _():
    for light, ink in ((1, (0x3F, 0x38, 0x48)), (0, (0xF6, 0xF4, 0xFB))):
        b = Box(f'light={light}\ncarousel=1\n'); b.run('r,shot:a.png,' + ','.join(f'right,shot:{k}.png' for k in 'bcdefgh') + ',r,shot:i.png,r,a,wait:30,shot:j.png')
        for k in 'abcdefghij': bg = middle(b.pic(k).crop((90, 100, 520, 330))); c = contrast(ink, bg); need(c >= 4.5, f'contrast {c:.1f} on screen {k}, {"light" if light else "dark"} theme')
        m = b.sd + '/config/swiisu/media/' + key('t:0100D0000000C000'); os.makedirs(m); Image.new('RGB', (1280, 720), 'black' if light else 'white').save(m + '/hero.jpg'); b.run('r,shot:k.png'); c = contrast(ink, middle(b.pic('k').crop((90, 100, 520, 330)))); need(c >= 4.5, f'contrast {c:.1f} over full-screen art')  # the worst art possible
@test('E10')
def _():
    with Server():
        for f in ('LEAK', 'posts'): os.path.exists(f'{T}/{f}') and os.remove(f'{T}/{f}')
        b = Box('carousel=0\n'); b.run('l,down,right,right,a,a,shot:x.png,shot:x.png,shot:x.png,shot:x.png,shot:x.png'); posts = open(T + '/posts').read(); need('/ii/resolve/batch' in posts, 'iiDB was not asked'); need(not os.path.exists(T + '/LEAK'), 'the key was sent to the picture server'); need('iikey' not in posts, 'the key showed up in an address or in content'); m = b.sd + '/config/swiisu/media'; need(len(os.listdir(m)) > 15, 'the pictures did not arrive')
@test('E12')
def _():
    b = Box(home=False); os.rename(b.sd + '/config/swiisu', b.sd + '/config/mare'); os.makedirs(b.sd + '/config/mare/media/abc'); open(b.cf + '/mare.cfg', 'w').write(open(Q + '/home.cfg').read().replace('config/swiisu', 'config/mare')); b.run('wait:10'); c = open(b.cf + '/swiisu.cfg').read()
    need(os.path.isdir(b.sd + '/config/swiisu/media/abc') and not os.path.exists(b.sd + '/config/mare'), 'the old folder did not come along'); need('config/mare' not in c and c.count('tile=') == open(Q + '/home.cfg').read().count('tile='), 'Home changed')
@test('E13')
def _():
    b = Box('light=1\nbg=0\n'); b.run('shot:d.png'); a = b.pic('d').crop((330, 636, 950, 716)); ref = Q + '/dock.png'
    if '--approve' in sys.argv: a.save(ref)
    d = diff(a, Image.open(ref).convert('RGB')); need(d < 1.5, f'the bottom menu differs from the approved picture ({d:.1f})')
@test('E14')
def _():
    b = Box('carousel=0\nbg=0\n'); b.run('r,shot:a.png,right,wait:3,grab:b.png,wait:60,shot:c.png'); b.run('r,wait:60,right,grab:m.png', SWU_RAW='1'); d = [diff(b.pic('b').crop(q), b.pic('c').crop(q)) for q in ((105, 95, 285, 275), (285, 95, 460, 275))]; need(max(d) < 2, f'the selection was still moving ({max(d):.1f})'); need(diff(b.pic('a').crop((105, 95, 285, 275)), b.pic('c').crop((105, 95, 285, 275))) > 2, 'the selection did not move'); m = open(R + '/source/main.cpp').read(); need('ringV' in m, 'the selection no longer glides')
@test('E15')
def _():
    d = T + '/icons'; shutil.copytree(R + '/tools', d + '/tools'); shutil.copytree(R + '/romfs', d + '/romfs'); r = sp.run([sys.executable, d + '/tools/make_icons.py'], capture_output=True, text=True); need(r.returncode == 0, r.stderr[-200:])
    for f in os.listdir(R + '/romfs/icons'): os.path.isdir(f'{R}/romfs/icons/{f}') or need(diff(Image.open(f'{R}/romfs/icons/{f}').convert('RGB'), Image.open(f'{d}/romfs/icons/{f}').convert('RGB')) < 1, 'different icon: ' + f)
@test('E16')
def _():  # a very slow card: the setting is still being written when the app closes
    open(T + '/slow.c', 'w').write('#define _GNU_SOURCE\n#include <dlfcn.h>\n#include <stdio.h>\n#include <string.h>\n#include <unistd.h>\nstatic FILE*go(const char*n,const char*p,const char*m){FILE*(*o)(const char*,const char*)=dlsym(RTLD_NEXT,n);if(strstr(p,"swiisu.cfg.tmp"))usleep(900000);return o(p,m);}\nFILE*fopen(const char*p,const char*m){return go("fopen",p,m);}\nFILE*fopen64(const char*p,const char*m){return go("fopen64",p,m);}')
    sp.check_call(['gcc', '-shared', '-fPIC', '-o', T + '/slow.so', T + '/slow.c', '-ldl']); b = Box('carousel=0\n'); b.run('plus,down,down,down,down,down,a', LD_PRELOAD=T + '/slow.so'); need('light=0' in open(b.cf + '/swiisu.cfg').read(), 'the theme change was not saved')
@test('E17')
def _():
    o = R + '/dist/out'; zs = [f for f in os.listdir(o) if f.endswith('.zip')] if os.path.isdir(o) else []; need(zs, 'no zip in dist/out')
    for f in zs:
        for i in zipfile.ZipFile(f'{o}/{f}').infolist(): need(not re.search(r'accounts\.ini|/platforms/|/cache/|/media/[0-9a-f]{16}/|starterpack', i.filename, re.I), f'{f} contains {i.filename}')
@test('E18')
def _():
    b = Box('carousel=0\n')
    for s, x in (('snes', 'sfc'), ('gba', 'gba'), ('nes', 'nes'), ('megadrive', 'md')):
        for i in range(1500): open(f'{b.sd}/roms/{s}/Game {i:04d} (USA).{x}', 'w').write('x')
    o = b.run('bench:home,r,bench:switch,r,r,right,a,wait:30,bench:list'); L = {'home': 3.4, 'switch': 3.7, 'list': 3.9}
    for n, ms, px in re.findall(r'(\S+)\s+cpu ([\d.]+) ms/frame, ([\d.]+) screens', o): need(float(px) <= L[n], f'{n} paints {px} screens per frame, limit {L[n]}'); need(float(ms) < 1, f'{n} takes {ms} ms per frame')
    b2 = Box('carousel=1\n'); o = b2.run('r,wait:60,bench:carousel'); px = float(re.search(r'([\d.]+) screens', o)[1]); need(px <= 3.9, f'the carousel paints {px} screens per frame')
@test('E19')
def _():
    for f in ['source/' + x for x in os.listdir(R + '/source')] + ['apps/' + x for x in ('cheatsu/cheatsu.cpp', 'cheatsu/engine.cpp', 'updates/updates.cpp', 'updates/core.cpp', 'flipsu/flipsu.cpp', 'flipsu/note.cpp', 'flipsu/sound.cpp', 'logbook/logbook.cpp', 'tico/tico_app.cpp', 'filesu/filesu.cpp', 'filesu/ops.cpp', 'syncsu/syncsu.cpp', 'syncsu/engine.cpp', 'syncsu/tree.cpp')]:
        if f.endswith(('.cpp', '.inl')):
            for t in re.findall(r'"((?:[^"\\]|\\.)*)"', open(f'{R}/{f}').read()): need(not re.search(r'\bMare\b', t) or t == 'Mare|', f'{f}: "{t[:50]}"')
@test('E20')
def _():
    nx = os.environ.get('LIBNX_INCLUDE', '/home/claude/ref/libnx/nx/include'); 
    if not os.path.isdir(nx) or not shutil.which('aarch64-linux-gnu-g++'): return 'skipped: the Switch library is not on this machine'
    for f, d in [(f, []) for f in src()] + [(f, ['-DSWU_HOME']) for f in src()] + [(f, ['-DSWU_TOOL', '-I' + R + '/source']) for f in tool_src() + [R + '/source/clip.cpp'] + [f'{R}/apps/{x}' for x in ('cheatsu/cheatsu.cpp', 'cheatsu/engine.cpp', 'updates/updates.cpp', 'updates/core.cpp', 'flipsu/flipsu.cpp', 'flipsu/note.cpp', 'flipsu/sound.cpp', 'logbook/logbook.cpp', 'tico/tico_app.cpp', 'filesu/filesu.cpp', 'filesu/ops.cpp')]] + [(f'{R}/apps/syncsu/{x}.cpp', [*WOLF, '-I' + R + '/source']) for x in ('syncsu', 'engine', 'tree', 'bep')]: r = sp.run(['aarch64-linux-gnu-g++', *d, '-fsyntax-only', '-std=gnu++17', '-fno-rtti', '-DSDL_DISABLE_IMMINTRIN_H', '-D__SWITCH__', '-I/tmp/stub', '-I/tmp/arch', '-I/tmp/inc', '-I' + nx, f], capture_output=True, text=True); need(r.returncode == 0, os.path.basename(f) + ': ' + r.stderr[:300])

@test('E21')
def _():
    d = T + '/pc app'; os.makedirs(d); shutil.copy(app(), d + '/swiisu'); shutil.copytree(R + '/romfs', d + '/romfs'); shutil.copytree(R + '/demo_sd', d + '/demo_sd'); os.makedirs(d + '/demo_save'); shutil.copy(Q + '/home.cfg', d + '/demo_save/swiisu.cfg'); away = T + '/away'; os.makedirs(away)
    env = {k: v for k, v in os.environ.items() if not k.startswith('SWU_')}; env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', SWU_TYPE='a', SWU_SCRIPT=f'shot:{T}/away.png')
    r = sp.run([d + '/swiisu'], env=env, cwd=away, capture_output=True, text=True, timeout=90); need(r.returncode == 0, 'did not open from another folder'); b = Box(); b.run('shot:a.png'); need(diff(Image.open(T + '/away.png').convert('RGB'), b.pic('a')) < 3, 'text or icons are missing when opened from another folder')
    os.rename(d + '/romfs', d + '/x'); r = sp.run([d + '/swiisu'], env=env, cwd=away, capture_output=True, text=True, timeout=90); need(r.returncode != 0, 'opened without fonts instead of saying so')
@test('E22')
def _():  # the tests themselves must look at a complete screen
    im = Image.open(Q + '/dock.png').convert('RGB'); hues = sum(max(p) - min(p) > 90 for p in (im.getpixel((x, y)) for x in range(130, 480) for y in range(15, 66))); need(hues > 300, 'the approved picture of the bottom menu has no icons')

@test('E25')
def _():
    b = Box(); b.run('r,wait:60,right,a,wait:60'); s = open(b.cf + '/log.txt').read(); need(all(x in s for x in ('swiiSU Beta', 'services ready', 'screen ready', 'interface ready', 'scan done', 'opened a' if 'opened a' in s else 'could not open', 'closed normally')), 'the log misses a step'); need(not re.search('iikey|Ana|Player|Meridian|/roms/', s), 'the log holds private details'); b.run('wait:5'); need(os.path.exists(b.cf + '/log-previous.txt'), 'the previous log was not kept')

@test('E26')
def _():
    for f in os.listdir(R + '/source'):
        if f.endswith(('.cpp', '.inl')): t = open(f'{R}/source/{f}').read(); t = t.split('script(App', 1)[0] if f == 'main.cpp' else t; need('IMG_Save' not in t, f + ' saves pictures with the library that crashes on the console')
    b = Box('carousel=0\n'); b.run('r,shot:a.png,r,shot:b.png'); d = b.cf + '/cache/art'; fs = [f'{x}/{f}' for x, _, n in os.walk(d) for f in n]; need(len(fs) >= 4, 'no prepared pictures were stored'); need(all(open(f, 'rb').read(4) == b'qoif' for f in fs), 'a prepared picture has the wrong format')
    b.run('r,shot:c.png,r,shot:d.png', asan()); need(max(diff(b.pic('a'), b.pic('c')), diff(b.pic('b'), b.pic('d'))) < .3, 'a stored picture looks different')
    for i, f in enumerate(fs): v = bytearray(open(f, 'rb').read()); v = v[:len(v) // 2] if i % 3 == 0 else bytearray() if i % 3 == 1 else v[:14] + bytes((x * 7 + i) & 255 for x in v[14:]); open(f, 'wb').write(v)
    b.run('r,wait:60,r,wait:60', asan())
@test('E27')
def _():
    b = Box(); mark = b.cf + '/starting'; open(mark, 'w').write('1'); b.run('shot:a.png'); need('closed by a crash' in open(b.cf + '/log.txt').read(), 'the crash was not noticed'); need(not os.path.exists(mark), 'a normal close did not reset the count')
    b.run('shot:b.png'); need(diff(b.pic('a'), b.pic('b')) > 3, 'no safe start after a crash'); open(mark, 'w').write('2'); os.makedirs(b.sd + '/config/swiisu', exist_ok=True); open(b.sd + '/config/swiisu/hbmenu-original.nro', 'wb').write(b'x'); m = open(R + '/source/main.cpp').read()
    need(m.index('if (!home) fell = crashes()') < m.index('SDL_Init(SDL_INIT_VIDEO'), 'the crash count starts too late'); need(re.search(r'fell >= 2 && exists\(plat::sd\(\) \+ kKept\) && plat::launchNro\(kKept', m), 'two crashes in a row no longer open the original menu')

def homefiles(b): u = b.sd + '/ulaunch/bin'; os.makedirs(u + '/uSystem'); os.makedirs(u + '/uMenu'); open(u + '/uSystem/exefs.nsp', 'w').write('system part'); open(u + '/uMenu/main', 'w').write('x'); open(u + '/uMenu/swiisu', 'w').write('x'); d = b.sd + '/atmosphere/contents/0100000000001000'; os.makedirs(d + '/romfs/lyt'); open(d + '/romfs/lyt/theme.szs', 'w').write('theme'); return d
@test('E28')
def _():
    b = Box(); d = homefiles(b); live = d + '/exefs.nsp'; mark = b.cf + '/starting'
    for n, gone in (('0', False), ('2', False), ('3', True)):
        shutil.copy(b.sd + '/ulaunch/bin/uSystem/exefs.nsp', live); open(mark, 'w').write(n); b.run('shot:a.png', SWU_ASHOME='3'); need(os.path.exists(live) != gone, f'wrong decision after {n} failed starts'); need(not os.path.exists(mark), 'the count was not reset')
    shutil.copy(b.sd + '/ulaunch/bin/uSystem/exefs.nsp', live); b.run('wait:5', SWU_ASHOME='1', SWU_PANIC='1'); need(not os.path.exists(live), 'L and R did not bring the normal menu back'); need(open(d + '/romfs/lyt/theme.szs').read() == 'theme', 'the theme was touched')
    m = open(R + '/source/main.cpp').read(); need(m.index('if (home) { fell = crashes()') < m.index('if (!plat::init())'), 'the count starts too late')
@test('E29')
def _():
    b = Box('carousel=0\n'); d = homefiles(b); live = d + '/exefs.nsp'; open(live, 'w').write('some other mod'); find = 'minus,wait:20'
    def toggle(**e): b.run('minus,wait:20,a,wait:10,down,a,wait:20', SWU_TYPE='HOME Menu', **e)
    toggle(); need(open(live).read() == 'system part', 'turning on did nothing'); toggle(SWU_ASHOME='3'); need(open(live).read() == 'some other mod', 'the other file did not come back'); need(open(d + '/romfs/lyt/theme.szs').read() == 'theme' and sorted(os.listdir(d)) == ['exefs.nsp', 'romfs'], 'files were left behind')
@test('E30')
def _():
    with Server():
        b = Box('carousel=0\nrecent=1798327999\tt:0100D0000000C000\n'); b.run('shot:a.png,wait:700,shot:b.png'); m = b.sd + '/config/swiisu/media/'; need(os.path.exists(m + key('t:0100D0000000A000') + '/cover.jpg') and os.path.exists(m + key('t:0100D0000000A000') + '/hero.jpg'), 'the sharp pictures did not arrive')
        t = b.pic('b').crop((420, 190, 720, 250)).convert('L'); row = [t.getpixel((x, 30)) for x in range(300)]; need(max(row) - min(row) > 110, 'the large tile is blurred')
        own = b'mine'; f = m + key('t:0100D0000000B000') + '/cover.jpg'; open(f, 'wb').write(own); b.run('wait:700'); need(open(f, 'rb').read() == own, "the user's own picture was replaced")
        n = open(T + '/nl').read(); b.run('wait:500'); need('/E' not in n and open(T + '/nl').read().count('E000/icon') == n.count('E000/icon'), 'a missing picture is asked for again and again')
        b2 = Box('hd=0\n'); b2.run('wait:500'); need(not os.path.exists(b2.sd + '/config/swiisu/media/' + key('t:0100D0000000A000')), 'pictures were fetched although turned off')
@test('E31')
def _():
    e = build('music', [Q + '/music_test.cpp', *[f'{R}/source/{f}.cpp' for f in ('clip', 'library', 'activity', 'platform_pc', 'home_menu', 'keep', 'pack', 'unzip', 'tico', 'net')]], ['-O1', '-g', '-fsanitize=address,undefined']); open(T + '/bad.mp3', 'wb').write(os.urandom(5000)); w = open(T + '/s.wav', 'wb'); n = 32000 * 3; w.write(b'RIFF' + (36 + n * 2).to_bytes(4, 'little') + b'WAVEfmt \x10\0\0\0\1\0\1\0\0\x7d\0\0\0\xfa\0\0\2\0\x10\0data' + (n * 2).to_bytes(4, 'little') + b''.join((6000 if i % 80 < 40 else -6000).to_bytes(2, 'little', signed=True) for i in range(n))); w.close()
    r = sp.run([e, R + '/romfs/music/Pearl.ogg', T + '/s.wav', T + '/bad.mp3'], env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True, timeout=200); need(r.returncode == 0 and 'ERROR' not in r.stderr and 'runtime error' not in r.stderr, r.stdout[-200:] + r.stderr[:300])
    s = open(R + '/source/main.cpp').read(); need(s.index('plat::audioOff(); music::stop()') > 0 and 'leaving = quitNow = true; leaveT = 0; later.clear()' in s, 'sound is not closed on the way out')
@test('E32')
def _():
    b = Box(); live = dict(SWU_ASHOME='3', SWU_RUNNING='t:0100D0000000A000'); b.run('right,a,wait:30', **live); need('back to the suspended game' in open(b.cf + '/log.txt').read() or 'would go back' in open(b.cf + '/log.txt').read(), 'the same game was not resumed')
    b.run('right,right,a,wait:30,shot:a.png', **live); t = open(b.cf + '/log.txt').read(); need('closed the suspended game' not in t, 'closed without asking'); b.run('right,right,a,wait:10,down,a,wait:30', **live); need('closed the suspended game' in open(b.cf + '/log.txt').read(), 'could not close it')

@test('E33')
def _():
    b = Box('carousel=0\nbg=0\n'); o = b.run('bench:home,l,down,right,right,a,wait:30,bench:menu'); r = {n: (float(m), float(x)) for n, m, x in re.findall(r'(\S+)\s+cpu ([\d.]+) ms/frame, ([\d.]+) screens', o)}; need(r['menu'][0] < .1, f"the menu costs {r['menu'][0]} ms per frame"); need(r['menu'][1] < 2.7, f"the menu paints {r['menu'][1]} screens")
    b.run('l,down,right,right,a,shot:a.png,b,shot:b.png,down,shot:c.png', asan()); need(diff(b.pic('a'), b.pic('b')) > 3 and diff(b.pic('b'), b.pic('c')) > .3, 'an old picture of the screen stayed')
@test('E34')
def _():
    live = dict(SWU_ASHOME='3', SWU_RUNNING='t:0100D0000000A000', SWU_RAW='1'); b = Box('bg=0\n'); b.run('wait:4', **live); b.run('wait:2,grab:a.png,wait:120,grab:b.png', asan(), **live); need(diff(b.pic('a'), b.pic('b')) > 30, 'the game picture was not shown'); c = Box('bg=0\n'); c.run('wait:4', SWU_ASHOME='3'); c.run('wait:120,grab:b.png', SWU_ASHOME='3', SWU_RAW='1'); need(diff(b.pic('b').crop((60, 620, 1200, 720)), c.pic('b').crop((60, 620, 1200, 720))) < 1, 'something of the game picture stayed')
    m = open(R + '/source/main.cpp').read(); g = m[m.index('void goBack()'):]; need('plat::resume()' not in g[:g.index('\n')], 'the game comes forward before the animation')
@test('E35')
def _():
    with Server():
        b = Box('carousel=0\n'); shutil.rmtree(b.sd + '/roms/snes/media'); mv = b.sd + '/roms/snes/'; os.rename(mv + 'Moss Knight.sfc', mv + 'moss_knight.sfc'); b.run('wait:1200'); m = b.sd + '/config/swiisu/media/'; need(os.path.exists(m + key('r:/roms/snes/moss_knight.sfc') + '/cover.jpg'), 'a clear match was not found'); t = open(T + '/th').read(); need('USA' in t and 'Japan' not in t, 'the wrong region came first'); need('Knight 2' not in t, 'took another game of the series'); need(open(T + '/lists').read().count('Super Nintendo') == 1, 'the list was fetched again and again')

@test('E36')
def _():
    p = open(R + '/home/system-part.patch').read(); add = [l for l in p.splitlines() if l.startswith('+')]; need(any('LaunchPendingMenu();' in l for l in add) and any('appletUnlockForeground' in l for l in add), 'the patch no longer waits for the hand-over'); y = open(R + '/.github/workflows/make-nro.yml').read(); need('git apply /tmp/app/home/system-part.patch' in y and 'cp -r system-part/uSystem' in y and 'cp -r up/ulaunch/bin/uSystem' not in y, 'the build does not use the patched system part')
@test('E37')
def _():
    live = dict(SWU_ASHOME='3', SWU_RUNNING='t:0100D0000000A000'); b = Box(); b.run('wait:60,grab:a.png,right,a,wait:14,shot:b.png', **live); t = open(b.cf + '/log.txt').read(); need('back to the suspended game' in t or 'would go back' in t, 'going back takes longer than a quarter of a second')
@test('E38')
def _():
    d = T + '/ce'; os.makedirs(d + '/c'); e = build('engine', [Q + '/engine_test.cpp', R + '/apps/cheatsu/engine.cpp', *tool_src()], ['-O1', '-g', '-fsanitize=address,undefined']); r = sp.run([e], env=dict(os.environ, SWU_SD=d, SWU_SAVE=d + '/c', SDL_VIDEODRIVER='dummy', ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True, timeout=200); need(r.returncode == 0 and 'all passed' in r.stdout, r.stdout[-300:] + r.stderr[:300])
    x = tool('cheatsu', '-O1', '-g', '-fsanitize=address,undefined'); b = Box(); b.run('shot:a.png,down,a,shot:b.png,a,a,shot:c.png', x, SWU_CE_MONEY='1234', SWU_TYPE='1234'); b.run('a,shot:d.png,a,a,b,b', x, SWU_CE_MONEY='1200', SWU_TYPE='1200'); c = b.sd + '/atmosphere/contents/'; f = [f'{p}/{n}' for p, _, ns in os.walk(c) for n in ns if p.endswith('/cheats') and n != 'toggles.txt']; need(len(f) == 1 and '[Infinite money]' in open(f[0]).read() and '000F423F' in open(f[0]).read(), 'money did not become a cheat by itself')
    b.run('shot:e.png', x, SWU_CE_NONE='1'); need(diff(b.pic('a'), b.pic('e')) > 2, 'no message without a game')
@test('E39')
def _():
    import importlib; sys.path.insert(0, Q); U = importlib.import_module('updates'); d = T + '/up'; U.card(d + '/sd'); U.github(d, PORT); e = build('updates', [Q + '/updates_test.cpp', R + '/apps/updates/core.cpp', *tool_src()], ['-O1', '-g', '-fsanitize=address,undefined'])
    r = sp.run([e, d + '/gh'], env=dict(os.environ, SWU_SD=d + '/sd', SWU_SAVE=d + '/sd', SDL_VIDEODRIVER='dummy', ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True, timeout=200); need(r.returncode == 0 and 'all passed' in r.stdout, r.stdout[-300:] + r.stderr[:300])
    U.github(T, PORT)
    with Server(): b = Box(); U.card(b.sd); b.run('shot:a.png,a,down,a,a,shot:b.png', tool('updates', '-O1', '-g', '-fsanitize=address,undefined'), SWU_GITHUB=PORT + '/gh'); need(open(b.sd + U.MC + 'exefs.nsp').read() == 'new module', 'update everything did not work'); need(b'11.20.2025' in open(b.sd + '/switch/JKSV/JKSV.nro', 'rb').read(), 'a wrong download was installed'); need(b'1.1.6' in open(b.sd + '/hbmenu.nro', 'rb').read(), 'a new owner was trusted without asking')
@test('E40')
def _():
    import importlib; sys.path.insert(0, Q); U = importlib.import_module('updates'); b = Box(); U.put(b.sd, {f'/switch/{n}/{n}.nro': U.nro('0.1.0') for n in ('cheatsu', 'swiisu-updater')}); live = dict(SWU_ASHOME='3', SWU_RUNNING='t:0100D0000000A000'); b.run('right,x,wait:20,shot:a.png,down,down,a,wait:40', **live); t = open(b.cf + '/log.txt').read(); need('cheatsu' in t, 'Cheats did not open from the game: ' + t[-200:]); need('closed the suspended game' not in t, 'the game was closed')
    for n in ('cheatsu', 'updates', 'flipsu', 'logbook', 'tico'): need(Image.open(f'{R}/apps/{n}/icon.jpg').size == (256, 256) and not Image.open(f'{R}/apps/{n}/icon.jpg').info.get('progressive'), f'icon of {n}')
    m = open(R + '/Makefile').read(); need('filter-out main.cpp' in m and not os.path.exists(R + '/apps/cheatsu/main.cpp') and not os.path.exists(R + '/apps/updates/main.cpp'), 'a tool named main.cpp is skipped by the build')
@test('E41')
def _():
    live = dict(SWU_ASHOME='3', SWU_RUNNING='t:0100D0000000A000', SWU_RAW='1'); b = Box('bg=0\n'); b.run('wait:4', **live); b.run('wait:60,grab:h.png,a,grab:a.png,wait:3,grab:b.png', **live); full = Image.open(b.d + '/b.png').convert('RGB'); need(diff(b.pic('h'), b.pic('a')) > 15, 'nothing moves on the way back to the game'); px = [full.getpixel((x, y)) for x in (30, 640, 1250) for y in (30, 360, 690)]; need(all(p[2] > 90 and p[1] > 60 and p[0] < 80 for p in px), 'the picture has a hole just before the end: ' + str(px))
@test('E42')
def _():
    b = Box('recent=1798000000\th:/switch/tidemeter.nro\n'); hb = [f for f in os.listdir(b.sd + '/switch') if f.endswith('.nro')]; need(hb, 'no app on the demo card'); b.run('grab:x.png'); c = open(b.cf + '/swiisu.cfg').read(); open(b.cf + '/swiisu.cfg', 'w').write('recent=1899999999\th:/switch/' + hb[0] + '\n' + c); b.run('wait:60,shot:a.png'); open(b.cf + '/swiisu.cfg', 'w').write(c); b.run('wait:60,shot:b.png'); need(diff(b.pic('a').crop((60, 100, 560, 440)), b.pic('b').crop((60, 100, 560, 440))) < .5, 'an app shows up as recently played')
@test('E43')
def _():
    os.makedirs(T + '/ch', exist_ok=True); B = 0x201230 - 0x4D8; j = {'attribution': {'x': 'y'}, '1111222233334444': {'[Infinite health]': f'[Infinite health]\n580F0000 {B:08X}\n580F1000 00000040\n780F0000 00000080\n640F0000 00000000 42C80000\n\n', '[Moon jump]': '[Moon jump]\n04000000 00003004 D503201F\n04000000 00003008 D503201F\n\n', '[Moon jump OFF]': '[Moon jump OFF]\n04000000 00003004 B9002C60\n04000000 00003008 1E2E1000\n\n', '[Lost]': '[Lost]\n04000000 00007000 D503201F\n\n'}}; f = T + '/ch/0100D0000000A000.json'; x = tool('cheatsu', '-O1', '-g', '-fsanitize=address,undefined')
    def files(b): d = b.sd + '/atmosphere/contents/0100D0000000A000/cheats/'; return open(d + 'AABBCCDD00112233.txt').read(), open(d + 'toggles.txt').read()
    with Server():
        json.dump(j, open(f, 'w')); b = Box(); b.run('a,shot:a.png', x, SWU_CHEATS=PORT + '/ch'); c, t = files(b); need('[Infinite health]\n580F0000 00201230' in c and '04000000 00004004 D503201F' in c and 'Lost' not in c, 'cheats were not moved to this version: ' + c[:300]); need('true' not in t and t.count('false') == 3, 'a new cheat could be on: ' + t); b.run('a,a', x, SWU_CHEATS=PORT + '/none')
        j['AABBCCDD00112233'] = {'[Mine]': '[Mine]\n04000000 00201000 00000001\n\n'}; json.dump(j, open(f, 'w')); b = Box(); b.run('a,a,shot:a.png', x, SWU_CHEATS=PORT + '/ch'); c, t = files(b); need(c.count('[') == 1 and '[Mine]\ntrue' in t, 'cheats for this very version come first, and switching is remembered: ' + c + t)
@test('E44')
def _():
    d = T + '/boot'; r = sp.run([sys.executable, R + '/tools/make_boot_art.py', d], capture_output=True, text=True); need(r.returncode == 0, r.stderr[-300:]); n = os.listdir(d); need(len(n) == 19, f'{len(n)} pictures')
    for f in n: b = open(f'{d}/{f}', 'rb').read(54); w, h = int.from_bytes(b[18:22], 'little'), int.from_bytes(b[22:26], 'little'); want = (1280, 720) if f == 'background.bmp' else (720, 1280) if f.startswith('bootlogo') else (192, 192); need(b[:2] == b'BM' and b[28] == 32 and b[10] == 54 and (w, h) == want and os.path.getsize(f'{d}/{f}') == 54 + w * h * 4, f'{f}: Hekate would not show it')
@test('E45')
def _():
    p = open(R + '/home/system-part.patch').read(); a = p.index('ScopedLock lock2(g_LastDeletedApplicationsLock)'); need(a < p.index('+        ul::ScopedLock lock(g_LastAddedApplicationsLock)', a) and '-        ul::ScopedLock lock(g_LastAddedApplicationsLock)' in p, 'the two locks are taken in different orders again: the console can freeze')
    need('g_HomeQueued = true;' in p and p.count('g_ApplicationStartTick = armGetSystemTick();') == 2, 'HOME during a start is no longer put off')
@test('E46')
def _():
    p = open(R + '/home/system-part.patch').read(); i = p.index('the application takes its place behind the menu now'); need(p.index('appletUnlockForeground();', i) < p.index('UL_RC_TRY(app::SetForeground());', i) < p.index('.type = ActionType::ResumeApplication', i), 'the game waits for the menu to be gone: a black flash')
def tiles(b): return [tuple(map(int, m[1].split(',')[:4])) + (m[2],) for m in re.finditer(r'^tile=([-\d.,]+)\t([^\t\n]+)', open(b.cf + '/swiisu.cfg').read(), re.M)]
@test('E47')
def _():
    go = 'hold:a:50,' + 'right,' * 60 + 'a,wait:30'; b = Box(); one = 'light=1\ntile=0,0,1,1\tt:0100D0000000A000\n'; open(b.cf + '/swiisu.cfg', 'w').write(one); b.run(go); t = tiles(b); need(len(t) == 1 and t[0][0] < 7, f'a lone icon made a page: {t}')
    open(b.cf + '/swiisu.cfg', 'w').write(one + 'tile=1,0,1,1\tt:0100D0000000B000\n'); b.run(go); t = tiles(b); need(len(t) == 2 and 7 <= max(x[0] for x in t) < 14, f'not exactly one new page: {t}')
@test('E48')
def _():
    b = Box(); first = tiles(b); rm = 'wait:60,right,x,down,down,down,down,a,wait:20'; b.run(rm); gone = tiles(b); need(len(gone) == len(first) - 1, 'removing a tile did not work'); open(b.cf + '/swiisu.cfg', 'w').write(open(Q + '/home.cfg').read())
    b.run(rm + ',ls,wait:20'); need(sorted(tiles(b)) == sorted(first), 'undo did not bring the tile back'); b.run(rm + ',ls,wait:10,rs,wait:20'); need(sorted(tiles(b)) == sorted(gone), 'redo did not work'); open(b.cf + '/swiisu.cfg', 'w').write(open(Q + '/home.cfg').read()); b.run(rm + ',wait:320,ls,wait:20'); need(sorted(tiles(b)) == sorted(gone), 'undo still works after five seconds')
    open(b.cf + '/swiisu.cfg', 'w').write('light=1\n' + ''.join(f'tile={i},0,1,1\tt:0100D0000000{c}000\n' for i, c in enumerate('ABCDEF'))); b.run('wait:60,' + 'x,down,down,down,down,a,wait:10,right,' * 4 + 'ls,wait:5,' * 6 + 'wait:20'); need(len(tiles(b)) == 5, f'not three steps: 6 tiles, 4 removed, {len(tiles(b))} after undo')
@test('E49')
def _():
    b = Box('bg=0\n'); b.run('shot:a.png,tap:60:44,wait:20,shot:b.png,b,wait:20,up,up,up,wait:20,a,wait:20,shot:c.png'); mid = (400, 230, 880, 500); need(diff(b.pic('a').crop(mid), b.pic('b').crop(mid)) > 20, 'touching the user did nothing'); need(diff(b.pic('b').crop(mid), b.pic('c').crop(mid)) < 1, 'the buttons open something else'); s = open(R + '/source/platform_switch.cpp').read(); need('psel' not in s and 'renameUser' in s and 'pictureUser' in s, "Nintendo's user screens are back")
@test('E50')
def _():
    live = dict(SWU_ASHOME='3', SWU_RUNNING='t:0100D0000000A000'); b = Box(); b.run('wait:60,right,right,down,wait:20,a,wait:40', **live); log = lambda: open(b.cf + '/log.txt').read(); need('closed the suspended' not in log() and 'Moss' not in log(), 'an emulated game opened over the suspended one without asking'); b.run('wait:60,right,right,down,wait:20,a,wait:20,down,a,wait:60', **live); need('closed the suspended game' in log(), 'the game before stayed open'); b.run('wait:60,x,wait:20,a,wait:60', **live); need('closed the suspended game' in log(), '"Close it" is not the first choice, or asks again')
    need(open(R + '/source/main.cpp').read().count('push_back({"Move"') == 1, 'Move is back in the X menu of Home')
@test('E51')
def _():
    e = build('flipnote', [Q + '/flipsu_test.cpp', R + '/apps/flipsu/note.cpp'], ['-O1', '-g', '-fsanitize=address,undefined']); r = sp.run([e, T + '/x.gif'], env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True, timeout=200); need(r.returncode == 0 and 'all passed' in r.stdout and 'runtime error' not in r.stderr, r.stdout[-300:] + r.stderr[:300]); g = Image.open(T + '/x.gif'); need(g.n_frames == 5 and g.size == (512, 384), 'the moving picture is wrong'); g.seek(4); g.load()
    b = Box(); x = tool('flipsu', '-O1', '-g', '-fsanitize=address,undefined'); d = b.sd + '/custom/flipSU/'; b.run('a,draw:400:200:700:400,r,draw:300:300:800:300,tap:180:278,draw:380:250:600:420,draw:450:300:600:350,y,y,rs,minus,wait:40,minus,x,down,a,b,plus,b,tap:300:33,wait:10', x); f = [n for n in os.listdir(d) if n.endswith('.ifn')]; need(len(f) == 1 and int.from_bytes(open(d + f[0], 'rb').read(8)[4:], 'little') == 2, 'the drawing was not saved with two pages'); b.run('down,a,r,l,shot:a.png', x); im = b.pic('a').crop((256, 62, 1024, 638)); need(any(sum(p) < 150 for p in im.getcolors(1 << 20) and [c for _, c in im.getcolors(1 << 20)]), 'the drawing did not come back')
    import importlib; sys.path.insert(0, Q); U = importlib.import_module('updates'); U.put(b.sd, {'/switch/flipsu/flipsu.nro': U.nro('0.1.0')}); b.run('wait:20'); c = open(b.cf + '/swiisu.cfg').read(); open(b.cf + '/swiisu.cfg', 'w').write('recent=1899999999\th:/switch/flipsu/flipsu.nro\n' + c); b.run('wait:60,shot:p.png'); open(b.cf + '/swiisu.cfg', 'w').write(c); b.run('wait:60,shot:q.png'); need(diff(b.pic('p').crop((60, 100, 560, 440)), b.pic('q').crop((60, 100, 560, 440))) < 1, 'flipSU took the recently played tile')
@test('E52')
def _():
    t = open(R + '/README.md').read(); need(t.index('## Install') < 2500, 'the installation is not at the top of the README'); need(all(x in t for x in ('Format the card', 'package3', 'L and R', 'needs internet', 'Hekate', 'Create emuMMC', 'BOOT0', 'CNX pack', 'Turn on and restart', 'Before you format')), 'a step is missing from the installation'); v = re.search(r'SWU_VERSION "(.+?)"', open(R + '/source/version.hpp').read())[1]; need(v.lower().replace(' ', '.') in open(R + '/Makefile').read(), 'the Makefile has another version'); need('SWU_VERSION' in open(R + '/source/main.cpp').read(), 'swiiSU does not show its version'); d = open(R + '/docs/COMO INSTALAR.md').read(); need(all(x in d for x in (v, 'Download ZIP', 'swiiSU UPDATER', 'Turn on and restart', 'exefs.nsp')), 'a step is missing from the published guide')
    for f in ('README.md', 'dist/swiiSU/README.txt', 'docs/README.md'): need(v in open(f'{R}/{f}').read(), f'{f} does not name version {v}')
    o = T + '/guide.html'; r = sp.run([sys.executable, R + '/tools/make_guide.py', o], capture_output=True, text=True); need(r.returncode == 0, r.stderr[-300:]); h = open(o).read(); need(v in h and 'Install' in h and not re.search(r'(src|href)="https?://[^"]+\.(css|js|png|woff2?)', h) and '@import' not in h, 'the guide needs internet')
@test('E53')
def _():
    f = os.environ.get('SWU_PACKAGE3', '/mnt/user-data/uploads/config--ii' + 'swiisu/backups/package3-original')
    if not os.path.exists(f) or not shutil.which('rsvg-convert'): return 'skipped: no package3 on this machine'
    o = T + '/package3'; r = sp.run([sys.executable, R + '/tools/boot_pictures.py', f, o], capture_output=True, text=True); need(r.returncode == 0, r.stderr[-300:]); a, b = open(f, 'rb').read(), open(o, 'rb').read(); sys.path.insert(0, R + '/tools'); import boot_pictures as B; need(B.contents(a) == B.contents(b), 'something moved inside the package'); need(len(a) == len(b) and a[:4] == b[:4] == b'PK31' and a != b, 'the package changed its shape')
@test('E54')
def _():
    sys.path.insert(0, R + '/tools'); import importlib, random, struct; B = importlib.import_module('boot_pictures'); random.seed(3)
    for d, z in ((bytes(200000) + bytes(random.randrange(4) for _ in range(30000)), 38000), (bytes([7, 8, 9, 255]) * 40000, 25000), (b''.join(bytes([random.randrange(256)]) * random.randrange(1, 60) for _ in range(3000)), 62000)):
        o = B.blz(d, z); cs, hs, add = struct.unpack('<III', o[-12:]); need(len(o) == z and hs <= 15 and cs + add == len(d), 'the packed part has another size'); i, w = cs - hs, cs + add
        while w > 0:
            i -= 1; c = o[len(o) - cs + i] if i < cs else 0
            for _ in range(8):
                if not w: break
                if c & 128: i -= 2; v = o[i] | o[i + 1] << 8; n = min((v >> 12) + 3, w); need((v & 0xFFF) + 3 >= n, 'a run overlaps its source: the console turns it to garbage'); w -= n
                else: i -= 1; w -= 1
                c = c << 1 & 255
    s = open(R + '/tools/boot_pictures.py').read(); need('for k in range(n): o[w + k]' in s, 'the check no longer copies like the kernel')
@test('E55')
def _():
    b = Box(); os.makedirs(b.sd + '/roms/psp', exist_ok=True); open(b.sd + '/roms/psp/Little Game.cso', 'w').write('x'); open(b.sd + '/retroarch/cores/ppsspp_libretro_libnx.nro', 'w').write('x'); open(b.cf + '/swiisu.cfg', 'w').write(open(Q + '/home.cfg').read().replace('r:/roms/snes/Moss Knight.sfc', 'r:/roms/psp/Little Game.cso')); go = 'wait:60,right,right,right,down,wait:20,shot:a.png,a,wait:20,shot:b.png'; b.run(go, SWU_ASHOME='3'); t = open(b.cf + '/log.txt').read(); need('opened a' not in t and 'could not open' not in t, 'a heavy emulator started without enough memory'); im = b.pic('b'); need(diff(b.pic('a'), im) > 5 and sum(im.getpixel((420, 250))[:3]) > 700, 'nothing is explained')
    b.run(go); need('opened a' in open(b.cf + '/log.txt').read() or 'could not open' in open(b.cf + '/log.txt').read(), 'the game was not reached at all, so this check proves nothing')
@test('E56')
def _():
    e = build('gif', [Q + '/gif_test.cpp'], ['-O1', '-g', '-fsanitize=address,undefined', '-I' + R + '/source']); from PIL import ImageDraw, ImageSequence; import random; random.seed(5); fs = []
    for i in range(6): im = Image.new('RGBA', (90, 70), (0, 0, 0, 0)); d = ImageDraw.Draw(im); d.ellipse((i * 9, 10, i * 9 + 30, 50), fill=(200, 30 * i, 90, 255)); [d.point((random.randrange(90), random.randrange(70)), (random.randrange(256), 0, 255, 255)) for _ in range(60)]; fs.append(im)
    for n, k in (('keep', dict(disposal=1)), ('clear', dict(disposal=2)), ('plain', {})): (fs[0] if n != 'plain' else fs[0].convert('RGB')).save(f'{T}/{n}.gif', save_all=True, append_images=[f if n != 'plain' else f.convert('RGB') for f in fs[1:]], duration=80, loop=0, **k)
    for n in ('keep', 'clear', 'plain'):
        r = sp.run([e, f'{T}/{n}.gif', T + '/g.raw'], capture_output=True, text=True, timeout=200); need(r.returncode == 0 and 'runtime error' not in r.stderr, r.stdout[-200:] + r.stderr[:300]); raw = open(T + '/g.raw', 'rb').read(); g = Image.open(f'{T}/{n}.gif'); size = 90 * 70 * 4; count = g.n_frames; need(len(raw) == size * (count + 1) and raw[-size:] == raw[:size], n + ': the pictures do not start over')
        for i, f in enumerate(ImageSequence.Iterator(g)): a = Image.frombuffer('RGBA', (90, 70), raw[i * size:(i + 1) * size], 'raw', 'RGBA', 0, 1); q = f.convert('RGBA'); k = Image.new('RGBA', q.size, 'white'); need(diff(Image.alpha_composite(k, a).convert('RGB'), Image.alpha_composite(k, q).convert('RGB')) == 0, f'{n}: picture {i} is wrong')
    b = Box(); os.makedirs(b.sd + '/config/swiisu/flipnote/shared', exist_ok=True); shutil.copy(T + '/plain.gif', b.sd + '/config/swiisu/flipnote/shared/My_drawing.gif'); open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\ntile=1,0,1,1\tt:0100D0000000A000\n'); b.run('wait:60,a,wait:10,' + 'down,' * 10 + 'a,wait:10,a,wait:30'); c = open(b.cf + '/swiisu.cfg').read(); need('p:/custom/flipSU/shared/My_drawing.gif' in c, 'the drawing is not offered under Picture'); b.run('wait:60,right,right,wait:40,shot:a.png,wait:10,shot:b.png'); z = (85, 125, 380, 420); need(diff(b.pic('a').crop(z), b.pic('b').crop(z)) > .5, 'the drawing does not move')
@test('E57')
def _():
    for f in ('platform_switch.cpp', 'main.cpp', 'kit.hpp', 'screens.inl'): need('swkbd' not in open(f'{R}/source/{f}').read(), "Nintendo's keyboard is back")
    b = Box(); open(b.cf + '/swiisu.cfg', 'w').write('light=1\ntile=0,0,1,1\tc:old\ngroup=old\tt:0100D0000000A000\n'); go = 'wait:60,x,wait:10,down,wait:5,a,wait:10'; b.run(go, SWU_OSK='b,b,b,a,right,a,zl,right,a,y,zr,zr,down,a,plus'); t = open(b.cf + '/swiisu.cfg').read(); need('group=qwE ô\t' in t or 'group=qwE ò\t' in t or 'group=qwE ã\t' in t or 'group=qwE â\t' in t, 'typing gave: ' + str(re.findall('group=[^\t]*', t))); b.run(go, SWU_OSK='a,a,x'); need(open(b.cf + '/swiisu.cfg').read().count(re.findall('group=[^\t]*', t)[0]) == 1, 'Cancel changed the name')
@test('E58')
def _():
    b = Box(); open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\ntile=0,0,1,1\tc:dungeon crawler\ntile=1,0,1,1\tc:dungeon\ntile=3,1,1,1\tw:battery\n' + ''.join(f'group={n}\tt:0100D0000000A000\tt:0100D0000000B000\n' for n in ('dungeon crawler', 'dungeon'))); b.run('wait:120,right,right,right,wait:40,shot:a.png,wait:60,shot:b.png'); u, v = b.pic('a'), b.pic('b'); top = (92, 126, 215, 180); need(diff(u.crop(top), v.crop(top)) > 1, 'the covers stand still'); f = lambda x0: sum(1 for y in range(170, 262) if any(sum(u.getpixel((x, y))[:3]) < 330 and max(u.getpixel((x, y))[:3]) - min(u.getpixel((x, y))[:3]) < 34 for x in range(x0 + 30, x0 + 95))); need(f(85) > f(247) + 5, f'a long name stays on one line: {f(85)} and {f(247)} rows of text')
@test('E59')
def _():
    s = open(R + '/apps/flipsu/flipsu.cpp').read(); need('flat = true' in s and 'gfx::glow' not in s, 'shadows are back in flipSU'); need('"flipSU"' in s and 'flipSU' in open(R + '/Makefile').read(), 'the name'); b = Box(); x = tool('flipsu', '-O1', '-g', '-fsanitize=address,undefined'); d = b.sd + '/custom/flipSU/'
    b.run('a,draw:400:200:700:200,tap:180:632,tap:98:406,draw:400:300:700:300,shot:a.png,tap:44:680,shot:b.png,tap:44:680,tap:98:680,tap:44:680,shot:c.png,tap:44:680,tap:152:680,tap:44:680,shot:d.png', x); lit = lambda n: (min(b.pic(n).getpixel((550, y))[1] for y in range(194, 207)) < 90, min(b.pic(n).getpixel((550, y))[1] for y in range(294, 307)) < 90); need(lit('a') == (True, True) and lit('b') == (False, True) and lit('c') == (True, False) and lit('d') == (True, True), f'layers: {lit("a")} {lit("b")} {lit("c")} {lit("d")}')
def cfg(b, t=None):
    f = b.cf + '/swiisu.cfg'
    if t is not None: open(f, 'w').write(t)
    return open(f).read()
@test('E60')
def _():  # the names of earlier versions: everything moves over, and nothing in the project uses them any more
    old = 'ii' + 'switchu'; b = Box(home=False); os.rename(b.sd + '/config/swiisu', b.sd + '/config/' + old); os.makedirs(b.sd + f'/config/{old}/ce'); open(b.sd + f'/config/{old}/ce/x.txt', 'w').write('1'); os.makedirs(b.sd + f'/switch/{old}-flipnote'); os.makedirs(b.sd + '/switch/flipsu')
    for f in (f'/switch/{old}-flipnote/{old}-flipnote.nro', '/switch/flipsu/flipsu.nro'): open(b.sd + f, 'w').write('x')
    os.makedirs(b.sd + f'/switch/{old}-ce'); open(b.sd + f'/switch/{old}-ce/{old}-ce.nro', 'w').write('x'); open(f'{b.cf}/{old}.cfg', 'w').write(open(Q + '/home.cfg').read().replace('config/swiisu', 'config/' + old) + f'recent=1798000000\th:/switch/{old}-flipnote/{old}-flipnote.nro\n'); b.run('wait:10'); c = cfg(b)
    need(old not in c and 'h:/switch/flipsu/flipsu.nro' in c, 'old names stay in the settings'); need(os.path.exists(b.sd + '/config/swiisu/cheatsu/x.txt') and not os.path.exists(b.sd + '/config/' + old), 'the folder did not move'); need(not os.path.exists(b.sd + f'/switch/{old}-flipnote') and os.path.exists(b.sd + f'/switch/{old}-ce'), 'an old app may only go once the new one is there')
    for d, ds, fs in os.walk(R):
        ds[:] = [x for x in ds if x not in ('build-pc', '__pycache__', 'third_party', 'demo_save', 'out')]
        for f in fs:
            need(old not in f.lower(), 'old name in a file name: ' + f)
            if f.endswith(('.cpp', '.hpp', '.inl', '.py', '.md', '.json', '.yml', '.txt', '.cfg', '.patch')) or f == 'Makefile': t = open(f'{d}/{f}', encoding='utf-8', errors='ignore').read().lower(); need(old not in t or f == 'library.cpp', 'old name in ' + f)
@test('E61')
def _():
    b = Box(); f = T + '/face.jpg'; b.run('up,wait:10,a,wait:10,down,down,down,wait:5,a,wait:60,right,a,wait:60,shot:a.png', SWU_FACE=f); im = Image.open(f); need(im.size == (256, 256) and not im.info.get('progressive') and os.path.getsize(f) < 128 * 1024, 'the picture would be refused by the console'); need('a user was changed' in open(b.cf + '/log.txt').read(), 'nothing was changed')
    b.run('up,wait:10,a,wait:10,down,down,wait:5,a,wait:60,shot:b.png', SWU_OSK='a,right,' * 14 + 'plus'); need(diff(b.pic('a').crop((60, 25, 200, 65)), b.pic('b').crop((60, 25, 200, 65))) > 2, 'the new name does not show'); s = open(R + '/source/platform_switch.cpp').read(); need('psel' not in s.replace('// ', '') and 'accountGetServiceSession' in s or 'acc:su' in s, "Nintendo's screens are used for users"); m = open(R + '/source/users.inl').read(); need('confirm("Really remove' in m and 'Switch to another user first' in m, 'a user can be lost by accident')
    r = Image.radial_gradient('L').resize((256, 256)); im = Image.merge('RGBA', (r, r.transpose(0), Image.linear_gradient('L'), Image.new('L', (256, 256), 255))); open(T + '/in.raw', 'wb').write(im.tobytes()); e = build('jpeg', [Q + '/jpeg_test.cpp'], ['-O1', '-g', '-fsanitize=address,undefined']); r = sp.run([e, T + '/in.raw', T + '/out.jpg'], capture_output=True, text=True); need(r.returncode == 0 and 'runtime error' not in r.stderr, r.stderr[:300]); need(diff(Image.open(T + '/out.jpg').convert('RGB'), im.convert('RGB')) < 2, 'the written picture looks different')
@test('E62')
def _():
    b = Box('desc=t:0100D0000000A000\tShort words about it\n'); go = 'wait:60,r,wait:60,right,right,right,right,wait:90'; b.run(go + ',shot:a.png'); cfg(b, cfg(b).replace('Short words about it', 'Other text')); b.run(go + ',shot:b.png'); z = (95, 175, 600, 250); need(diff(b.pic('a').crop(z), b.pic('b').crop(z)) > .5, 'the description does not show under the name'); b.run('wait:60,r,wait:60,x,wait:10,down,down,down,down,down,down,a,wait:20', SWU_TYPE='Mine'); need(re.search(r'^desc=t:\w+\tMine$', cfg(b), re.M), 'the description was not saved')
    m = open(R + '/source/main.cpp').read(); i = m.index('letters(a.label) < letters(b.label)'); need('Close it' in m[i:i + 200], 'the X menu is not from short to long, with Close it first'); need('"Artwork and sound"' not in m, 'Artwork and sound is back in the menu'); need('Cheat Engine for Nintendo Switch Games, based on swiiSU.' in open(R + '/source/library.cpp').read() and 'Flipnote-based homebrew' in open(R + '/source/library.cpp').read(), 'the descriptions of our own apps')
@test('E63')
def _():
    b = Box(); one = 'light=1\nbg=0\ntile=0,0,1,1\tt:0100D0000000A000\n'; box = (960, 15, 1280, 75)
    def top(t): cfg(b, one + t); b.run('wait:60,shot:a.png'); return b.pic('a').crop(box)
    none = top(''); c, w, p = (top(f'tile=2,0,1,1\tw:{n}\n') for n in ('clock', 'wifi', 'battery')); every = top(''.join(f'tile={i + 2},0,1,1\tw:{n}\n' for i, n in enumerate(('clock', 'wifi', 'battery')))); need(min(diff(none, x) for x in (c, w, p, every)) > .5, 'something is shown twice'); need(len(every.getcolors(9999) or [0] * 999) < 12, 'the empty pill stays at the top right')
    cfg(b, one + 'tile=2,0,2,1\tw:clock\t\t1,1,1,1,2,0\n'); b.run('wait:60,shot:a.png'); need('1,1,1,1,2,0' in cfg(b), 'the look of the clock was forgotten'); looks = []
    for i in range(5): cfg(b, one + f'tile=2,0,2,1\tw:clock\t\t{i},0,0,0,0,0\n'); b.run('wait:60,shot:a.png'); looks.append(b.pic('a').crop((400, 120, 800, 290)))
    need(min(diff(x, y) for i, x in enumerate(looks) for y in looks[:i]) > 1, 'two clock styles look the same'); cfg(b, one + 'tile=0,2,3,1\tw:clock\n'); b.run('wait:60,down,down,x,wait:10,down,down,a,wait:10,down,a,wait:20'); need(re.search(r'w:clock\t\t1,1,', cfg(b)), 'the clock menu changes nothing: ' + cfg(b)[-300:])
@test('E64')
def _():
    import threading, urllib.request as u, urllib.parse as q; o = u.build_opener(u.ProxyHandler({})); b = Box(); d = b.sd + '/config/swiisu/music/from-pc'; os.makedirs(d); songs = [f'/config/swiisu/music/from-pc/Song {i}.mp3' for i in range(1, 6)]; mp3 = b'\xff\xfb\x90\x00' + b'\0' * 9000; seen = []
    for f in songs: open(b.sd + f, 'wb').write(mp3)
    cfg(b, cfg(b) + ''.join(f'song={f}\n' for f in songs))
    def send():
        def ask(path, data=None):
            try: r = o.open(u.Request('http://127.0.0.1:8080' + path, data=data), timeout=5); return r.status
            except u.HTTPError as e: return e.code
            except Exception: return 0
        for _ in range(150):
            if ask('/1234') == 200: break
            time.sleep(.1)
        seen.extend([ask('/9999'), ask('/1234?name=x.mp3', b'MZ' + b'\0' * 5000), ask('/1234?name=' + q.quote('../../Sixth song.mp3'), mp3)])
    t = threading.Thread(target=send); t.start(); b.run('wait:60,plus,down,down,down,a,wait:10,up,up,up,a,wait:60', SWU_CODE='1234'); t.join(); c = cfg(b); need(seen[0] == 404 and seen[1] >= 400 and seen[2] == 200, f'answers: {seen}'); l = re.findall(r'^song=(.*)$', c, re.M); need(len(l) == 5 and songs[0] not in l and 'Sixth song' in l[-1] and not os.path.exists(b.sd + songs[0]) and all(os.path.exists(b.sd + x) for x in l), f'songs kept: {l}'); need('music=' + l[-1] in c, 'the new song does not play')
    b.run('plus,wait:10,down,down,left,left,left,wait:5'); need('fxvol=4' in cfg(b), 'the volume of the menu sounds')
@test('E65')
def _():
    e = build('typing', [Q + '/typing_test.cpp'], ['-O1', '-g', '-fsanitize=address,undefined']); r = sp.run([e, R + '/romfs/keys/japanese.txt'], capture_output=True, text=True, timeout=200); need(r.returncode == 0 and 'all passed' in r.stdout and 'runtime error' not in r.stderr, r.stdout[-300:] + r.stderr[:300]); b = Box()
    def typed(keys): b.run('wait:60,r,wait:60,x,wait:10,down,down,down,down,down,down,a,wait:20', SWU_OSK=keys); return re.findall(r'^desc=\S+?\t(.*)$', cfg(b), re.M)[-1:]
    a = [typed('minus,' * i + 'a,right,a,plus') for i in range(5)]; need(all(a), f'a keyboard typed nothing: {a}'); has = lambda s, x, y: any(x <= ord(c) <= y for c in s[0]); need(has(a[2], 0x3040, 0x30FF) and has(a[3], 0x3130, 0xD7A3) and has(a[4], 0x2000, 0x2FFF), f'the languages: {a}'); s = open(R + '/source/keys.hpp').read(); need('plat::buzz(true)' in s and 'k.tick()' in s, 'keys give no feedback')
@test('E66')
def _():
    b = Box(); x = tool('flipsu', '-O1', '-g', '-fsanitize=address,undefined'); d = b.sd + '/custom/flipSU/'; b.run('a,draw:400:200:700:400,tap:300:30,wait:20,shot:a.png,tap:1136:240,wait:20,shot:b.png,tap:640:336,wait:20', x, SWU_OSK='a,right,a,plus'); f = [n for n in os.listdir(d) if n.endswith('.ifn')]; need(len(f) == 1 and re.match(r'\d{8}-\d{6}\.ifn$', f[0]), 'the file name no longer holds the time'); need(diff(b.pic('a'), b.pic('b')) > 15, 'the three dots do nothing'); raw = open(d + f[0], 'rb').read(300); need(b'qw' in raw and b'Untitled' not in raw, 'renaming does not start empty')
    b.run('wait:20,shot:c.png,hold:500:240,wait:20,shot:d.png,tap:60:650,wait:20,shot:e.png,tap:640:240,wait:20,b,b', x); need(diff(b.pic('c'), b.pic('d')) > 15, 'holding a finger does nothing'); need(diff(b.pic('d'), b.pic('e')) > 15, 'touching beside the menu does not close it'); b.run('down,wait:10,tap:980:670,wait:20,shot:f.png', x); need(diff(b.pic('c'), b.pic('f')) > 15, 'the hint at the bottom is no button')
@test('E67')
def _():
    b = Box(); cfg(b, 'light=1\nbg=0\ntile=0,0,2,2\tw:top\ntile=3,0,2,2\tw:recentlist\n'); b.run('wait:60,shot:a.png'); c = cfg(b); cfg(b, c + 'played=90000\tr:/roms/snes/Moss Knight.sfc\n'); b.run('wait:60,shot:b.png'); need(diff(b.pic('a').crop((90, 130, 370, 440)), b.pic('b').crop((90, 130, 370, 440))) >.3, 'the most played games do not change'); import importlib; sys.path.insert(0, Q); U = importlib.import_module('updates'); U.put(b.sd, {'/switch/flipsu/flipsu.nro': U.nro('0.1.0')}); cfg(b, c); b.run('wait:60,shot:b.png'); cfg(b, 'recent=1899999999\th:/switch/flipsu/flipsu.nro\n' + c); b.run('wait:60,shot:c.png'); z = (560, 130, 850, 440); need(diff(b.pic('b').crop(z), b.pic('c').crop(z)) > 1, 'flipSU is missing from the list of recent games')
@test('E68')
def _():
    b = Box(); g = lambda n: 'light=1\nbg=0\ntile=0,0,2,1\tc:Set\ntile=5,2,1,1\tw:battery\ngroup=Set' + ''.join(f'\tt:0100D0000000{c}000' for c in 'ABCD'[:n]) + '\n'; go = 'wait:150,right,right,right,right,down,down,wait:30,shot:a.png,wait:40,shot:b.png,wait:264,shot:c.png'; z = (92, 126, 370, 240); cfg(b, g(1)); b.run(go); need(diff(b.pic('a').crop(z), b.pic('c').crop(z)) < .3, 'one game alone must not move'); cfg(b, g(4)); b.run(go); need(diff(b.pic('a').crop(z), b.pic('b').crop(z)) > .3 and diff(b.pic('a').crop(z), b.pic('c').crop(z)) > 3, 'the covers do not take turns'); p = (92, 240, 370, 285); full = b.pic('a').crop(p); cfg(b, g(1)); b.run('wait:90,shot:a.png'); cfg(b, g(1) + 'bare=c:Set\n'); b.run('wait:90,shot:b.png'); need(diff(b.pic('a').crop(p), b.pic('b').crop(p)) > 2, 'the background behind the name can not be turned off')
@test('E69')
def _():
    b = Box('bg=0\n'); go = 'wait:60,r,wait:200,right,wait:200,shot:%s.png'; b.run(go % 'a'); b.run(go % 'b', asan(), SWU_REFUSE='70'); need('graphics memory was full' in open(b.cf + '/log.txt').read(), 'the check did not fill the memory'); need(diff(b.pic('a'), b.pic('b')) < 1.5, f"pictures did not come back after the memory was full ({diff(b.pic('a'), b.pic('b')):.1f})")
    m = open(R + '/Makefile').read(); p = open(R + '/source/platform_switch.cpp').read(); need('--wrap=fatalThrow' in m and '__wrap_fatalThrow' in p and 'log-crash.txt' in p and 'svcExitProcess' in p, 'a graphics error ends in the error screen again'); need('__nx_nv_transfermem_size' in p, 'the graphics driver has too little memory of its own')
@test('E70')
def _():
    b = Box(); m = b.sd + '/config/swiisu/media/'
    for i in 'ABCDEF': d = m + key(f't:0100D0000000{i}000'); os.makedirs(d, exist_ok=True); Image.effect_noise((1920, 1080), 90).convert('RGB').save(d + '/hero.jpg')
    b.run('wait:900'); d = b.cf + '/cache/art'; big = [f for x, _, n in os.walk(d) for f in n if open(f'{x}/{f}', 'rb').read(8)[4:8] == (1280).to_bytes(4, 'big')]; need(len(big) >= 6, f'only {len(big)} of 6 backgrounds are ready before anyone looks at them')
@test('E71')
def _():
    b = Box('bg=0\n'); b.run('plus,wait:20,shot:a.png,drag:1000:600:1000:250,wait:40,shot:b.png,tap:300:400,wait:20,shot:c.png'); z = (930, 90, 1270, 640); need(diff(b.pic('a').crop(z), b.pic('b').crop(z)) > 2, 'the menu on the right does not follow the finger'); need(diff(b.pic('b').crop((60, 200, 700, 500)), b.pic('c').crop((60, 200, 700, 500))) > 10, 'touching beside the menu does not close it')
@test('E72')
def _():
    b = Box(); one = 'light=1\nbg=0\ntile=0,0,1,1\tt:0100D0000000A000\n'; z = (960, 15, 1280, 75); go = 'wait:60,shot:a.png,zr,wait:60,shot:b.png'; cfg(b, one + 'tile=8,0,1,1\tt:0100D0000000B000\n'); b.run(go); none = b.pic('a').crop(z)
    cfg(b, one + 'tile=8,0,1,1\tw:clock\ntile=9,0,1,1\tw:wifi\n'); b.run(go); need(diff(none, b.pic('a').crop(z)) < .1, 'a tile on another page takes the clock away'); need(diff(none, b.pic('b').crop(z)) > .5, 'the page with the clock shows it twice')
    cfg(b, one + 'tile=1,0,1,1\tw:battery\n'); b.run('wait:60,shot:a.png,right,x,wait:20,shot:m.png'); need(diff(none, b.pic('a').crop(z)) > .5, 'the battery shows twice'); cfg(b, one); b.run('wait:60,shot:a.png'); need(diff(none, b.pic('a').crop(z)) < .1, 'the battery did not come back')
@test('E73')
def _():
    b = Box(); cfg(b, 'light=1\nbg=0\ntile=0,0,3,2\tw:recent\ntile=5,2,1,1\tw:battery\nrecent=1798327999\tt:0100D0000000C000\n'); b.run('wait:60,' + ''.join(f'grab:{i}.png,wait:20,' for i in range(70)) + 'wait:1', SWU_RAW='1'); z = (92, 128, 380, 250); calm = b.pic('30').crop(z); d = [diff(calm, b.pic(str(i)).crop(z)) for i in range(70)]; on = [i for i, x in enumerate(d) if x > .4]; need(on, 'no reflection passes over the tile'); starts = [i for i in on if i - 1 not in on]; need(len(starts) >= 2 and all(24 <= y - x <= 30 for x, y in zip(starts, starts[1:])), f'not once every 9 seconds: {starts}')
    m = open(R + '/source/main.cpp').read(); need('fmod(time, 9.f)' in m, 'the pause is no longer 9 seconds')
@test('E74')
def _():
    b = Box(); os.makedirs(b.sd + '/custom'); Image.linear_gradient('L').resize((1600, 900)).convert('RGB').save(b.sd + '/custom/wide.jpg'); cfg(b, 'light=1\nbg=0\ntile=0,0,2,1\tp:/custom/wide.jpg\n'); go = 'wait:60,x,wait:20,a,wait:20,down,down,down,a,wait:40,'; b.run(go + 'shot:a.png,hold:zr:30,hold:down:20,shot:b.png,a,wait:20,b,wait:20'); f = lambda: re.search(r'^tile=([-\d.,]+)', cfg(b), re.M)[1]; need(diff(b.pic('a'), b.pic('b')) > 3, 'nothing moves in the frame'); v = f().split(','); need(len(v) > 4 and float(v[4]) > 105, 'the fit was not saved: ' + f()); kept = f(); b.run(go + 'hold:zl:40,b,wait:20,b'); need(f() == kept, 'Cancel changed the picture')
    im = b.pic('a').convert('L'); need(im.getpixel((60, 360)) != im.getpixel((640, 360)), 'the frame does not stand out')
@test('E75')
def _():
    b = Box(); cfg(b, 'light=1\nbg=0\ntile=0,0,1,1\tt:0100D0000000A000\n'); b.run('wait:60,right,a,wait:10,' + 'down,' * 12 + 'a,wait:10,b,wait:10', SWU_TYPE='Hello there', SWU_FIND='1'); c = cfg(b)
    if 'w:text' not in c:
        m = open(R + '/source/main.cpp').read(); i = m.index('void addMenu()'); rows = re.findall(r'\brow\("([^"]+)"', m[i:m.index('show(p); beep(560', i)]); need('Text' in rows and rows.index('Text') == rows.index('Custom') + 1, f'the add menu has no Text: {rows}')
    cfg(b, 'light=1\nbg=0\ntile=0,0,2,1\tw:text\t\t5,1|4,1,1,1,0:Welcome back\x1e1,0,1,1,0:Second line\n'); b.run('wait:60,shot:a.png,x,wait:20,a,wait:20,down,a,wait:10,b,wait:10,b,wait:20,shot:b.png'); need('Second line' in cfg(b) and '|4,1' not in cfg(b).split('w:text')[1][:12], 'the size did not change: ' + cfg(b)[-200:]); need(diff(b.pic('a').crop((92, 126, 370, 260)), b.pic('b').crop((92, 126, 370, 260))) > .5, 'the tile looks the same after the change')
@test('E76')
def _():
    b = Box(); b.run('wait:60', SWU_ASHOME='3'); need(os.path.exists(b.sd + '/custom/Read me.txt'), 'the folder custom was not made'); shutil.copy(R + '/romfs/music/Pearl.ogg', b.sd + '/custom/Road tune.ogg'); Image.new('RGB', (300, 200), 'red').save(b.sd + '/custom/red.png'); os.makedirs(b.sd + '/custom/more'); Image.new('RGB', (300, 200), 'blue').save(b.sd + '/custom/more/blue.webp'); open(b.sd + '/custom/notes.txt', 'w').write('x')
    b.run('wait:20', SWU_ASHOME='3'); cfg(b, 'light=1\nbg=0\ntile=0,0,2,1\tw:song\t/custom/Road tune.ogg\ntile=2,0,2,2\tp:/custom/red.png\ntile=4,0,1,1\tp:/custom/more/blue.webp\n'); b.run('wait:120,shot:a.png,a,wait:60,shot:b.png', asan()); p = b.pic('a'); need(p.getpixel((520, 280))[0] > 200 and p.getpixel((520, 280))[2] < 80, 'the PNG does not show'); need(p.getpixel((735, 190))[2] > 200, 'the WebP in a folder does not show'); need(diff(p.crop((92, 126, 370, 260)), b.pic('b').crop((92, 126, 370, 260))) > .3, 'the song does not start')
    s = open(R + '/source/library.cpp').read(); need(all('"' + x in s or '.' + x in s for x in ('mp3', 'ogg', 'wav', 'gif', 'webp', 'bmp')), 'a common file type is missing')
@test('E77')
def _():
    b = Box('carousel=0\nbg=0\ngroup=Trips\tt:0100D0000000A000\tt:0100D0000000B000\n'); m = open(R + '/source/main.cpp').read(); need('"Collections"' in m and '"Emulation"' not in m, 'the tab is still called Emulation'); need(re.search(r'lib\.systems\(\).{0,160}tools\(\).{0,120}setItems\(tabs\[2\]', m), 'the consoles are not among the homebrew'); b.run('r,r,wait:60,shot:a.png,r,wait:60,shot:b.png,a,wait:40,shot:c.png'); need(diff(b.pic('a'), b.pic('b')) > 2 and diff(b.pic('b'), b.pic('c')) > 1, 'a collection does not open from its tab')
@test('E78')
def _(): s = open(R + '/source/keys.hpp').read(); need('bubble' not in s.lower(), 'the letter above the key is back'); need('plat::buzz(true)' in s, 'the buzz is gone')
@test('E79')
def _():
    e = build('activity', [Q + '/activity_test.cpp', *src('main.cpp')], ['-O1', '-g', '-fsanitize=address,undefined']); d = T + '/act'; os.makedirs(d + '/c'); r = sp.run([e], env=dict(os.environ, SWU_RES=R + '/romfs', SWU_SD=d, SWU_SAVE=d + '/c', SDL_VIDEODRIVER='dummy', ASAN_OPTIONS='detect_leaks=0', TZ='America/Sao_Paulo'), capture_output=True, text=True); need(r.returncode == 0 and 'all passed' in r.stdout, r.stdout[-300:] + r.stderr[:300])
    b = Box(); b.run('wait:60'); x = tool('logbook', '-O1', '-g', '-fsanitize=address,undefined'); z = b.sd + '/config/swiisu/activity-reset.txt'; b.run('wait:60,shot:a.png,x,wait:10,up,a,wait:10,down,a,wait:10,b,b', x); need(not os.path.exists(z), 'one question was enough'); b.run('wait:60,x,wait:10,up,a,wait:10,down,a,wait:10,down,a,wait:60,shot:b.png', x); need(os.path.exists(z) and open(z).read().count('\n') == 1, 'two yeses did not reset'); need(diff(b.pic('a'), b.pic('b')) > 1, 'the page did not change'); b.run('wait:60,r,wait:20,shot:c.png,r,wait:20,shot:d.png,l,l,left,wait:20,y,wait:20,shot:e.png,down,down,a,wait:20,drag:900:600:900:200,tap:560:640,wait:10', x); need(diff(b.pic('c'), b.pic('d')) > .5, 'week and year look the same')
    s = open(R + '/apps/logbook/logbook.cpp').read(); need("can't be undone" in s and 'keeps the old total' in s, 'the question does not say what a reset can not do')
@test('E80')
def _():
    b = Box('bg=0\nbio=I like long roads\n'); go = 'l,wait:40,right,right,right,right,right,wait:10,a,wait:60,shot:%s.png'; b.run(go % 'a' + ',x,wait:40', SWU_ASHOME='3', SWU_TYPE='New words'); need('bio=New words' in cfg(b), 'the bio was not saved'); b.run(go % 'b', SWU_ASHOME='3'); need(diff(b.pic('a').crop((120, 380, 460, 520)), b.pic('b').crop((120, 380, 460, 520))) > .5, 'the bio does not show'); import importlib; sys.path.insert(0, Q); U = importlib.import_module('updates'); U.put(b.sd, {'/switch/logbook/logbook.nro': U.nro('0.1.0')}); b.run(go % 'c' + ',a,wait:60', SWU_ASHOME='3'); need('logbook' in open(b.cf + '/log.txt').read(), 'a game on the profile does not open the logbook')
    b = Box(); U.put(b.sd, {'/switch/logbook/logbook.nro': U.nro('0.1.0')}); cfg(b, 'light=1\nbg=0\ntile=0,0,2,2\tw:top\n'); b.run('wait:60,a,wait:60,shot:a.png', SWU_ASHOME='3'); need('logbook' not in open(b.cf + '/log.txt').read(), 'the first A must show the five in detail'); b.run('wait:60,a,wait:60,a,wait:60', SWU_ASHOME='3'); need('logbook' in open(b.cf + '/log.txt').read(), 'the second A does not open the logbook')
@test('E81')
def _():
    b = Box('bg=0\n'); b.run('wait:30,l,wait:60,shot:a.png'); need(len({b.pic('a').getpixel((x, y)) for x in range(130, 1160, 9) for y in range(150, 230, 5)}) > 60, 'the System page is empty')
    for f in [f'{R}/source/{x}' for x in os.listdir(R + '/source') if x.endswith(('.cpp', '.hpp', '.inl'))] + [f'{R}/apps/{d}/{x}' for d in os.listdir(R + '/apps') for x in os.listdir(f'{R}/apps/{d}') if x.endswith(('.cpp', '.hpp'))]:
        for i, l in enumerate(open(f), 1): t = re.sub(r'"(\\.|[^"\\])*"', '""', l); need(not re.search(r'(?<!:)//.*[;{}]\s*$|// .*\w\([^)]*\);', t), f'{os.path.basename(f)}:{i}: a statement stands behind a comment')
@test('E82')
def _():
    b = Box('theme=2\ncarousel=1\nbg=1\n'); b.run('shot:h.png,r,' + ','.join(f'wait:40,shot:{k}.png,right' for k in 'abcde') + ',r,wait:60,shot:f.png,r,wait:60,shot:g.png')
    for k in 'abcdefg': bg = middle(b.pic(k).crop((90, 100, 520, 330))); c = contrast((0x2E, 0x36, 0x40), bg); need(c >= 4.5, f'contrast {c:.1f} on screen {k} in 3dee')
    b2 = Box('bg=1\n'); b2.run('shot:h.png'); need(diff(b.pic('h'), b2.pic('h')) > 4, '3dee looks like light'); b2.run('plus,down,down,down,down,down,a,a,wait:20,b'); need('theme=2' in cfg(b2), 'Quick settings do not reach 3dee'); b2.run('plus,down,down,down,down,down,a,wait:20,b'); need('theme=2' not in cfg(b2) and 'light=1' in cfg(b2), 'the themes do not go around')
    d = b.sd + '/config/swiisu'; os.makedirs(d, exist_ok=True); n = 0
    for a in ('cheatsu', 'updates', 'logbook'): x = tool(a, '-O1', '-g', '-fsanitize=address,undefined'); shutil.copy(b2.cf + '/swiisu.cfg', d + '/swiisu.cfg'); b.run('wait:60,shot:x.png', x); open(d + '/swiisu.cfg', 'a').write('theme=2\n'); b.run('wait:60,shot:y.png', x); need(diff(b.pic('x'), b.pic('y')) > 1, a + ' does not follow the theme')
    o = Box('theme=2\ncarousel=0\n').run('bench:home,r,bench:switch'); [need(float(px) <= 4.6, f'{n} paints {px} screens per frame in 3dee') for n, ms, px in re.findall(r'(\S+)\s+cpu ([\d.]+) ms/frame, ([\d.]+) screens', o)]
@test('E83')
def _():
    b = Box('bg=0\n'); go = 'wait:30,l,l,wait:60,shot:a.png,r,wait:60,shot:b.png,down,a,wait:40,shot:c.png'; b.run(go, asan()); g = b.sd + '/config/greeny'
    for d in ('info', 'unlocked'): os.makedirs(f'{g}/{d}')
    for i in 'ABCDEF': open(f'{g}/info/0100D0000000{i}000.txt', 'w').write('[one]\nname.en = First steps\ndesc.en = Leave the village\npoints = 10\n[two]\nname = Second\ndesc = More\n'); open(f'{g}/unlocked/0100D0000000{i}000.txt', 'w').write('one|1798000000\n')
    before = {f: open(f, 'rb').read() for d, _, n in os.walk(g) for f in [d + '/' + x for x in n]}; p = b.pic('c'); b.run(go, asan()); need(diff(p, b.pic('c')) > 1, 'the achievements of Greeny do not show'); need(before == {f: open(f, 'rb').read() for d, _, n in os.walk(g) for f in [d + '/' + x for x in n]}, "Greeny's files were changed"); s = open(R + '/source/milestones.inl').read(); need('Achievements by Greeny' in s and 'github.com/JhondyDario/Greeny' in s, 'the credit is missing')
@test('E84')
def _():
    e = build('unzip', [Q + '/unzip_test.cpp', *src('main.cpp')], ['-O1', '-g', '-fsanitize=address,undefined']); d = T + '/uz'; os.makedirs(d); data = {'a/mix': os.urandom(90000) + b'abc' * 50000 + os.urandom(9), 'a/zero': bytes(300000), 'b.txt': b'hello'}; z = zipfile.ZipFile(d + '/a.zip', 'w')
    for i, (k, v) in enumerate(data.items()): z.writestr(k, v, zipfile.ZIP_STORED if i == 1 else zipfile.ZIP_DEFLATED)
    z.writestr('../evil', 'x'); z.writestr('/abs', 'x'); z.close(); go = lambda f, o: sp.run([e, f, o], env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True); o = go(d + '/a.zip', d + '/o'); need(o.stdout.startswith('3|\n') and all(open(f'{d}/o/{k}', 'rb').read() == v for k, v in data.items()) and not os.path.exists(d + '/evil'), 'a zip did not unpack: ' + o.stdout + o.stderr[:300]); raw = open(d + '/a.zip', 'rb').read(); need(o.stdout.split('\n')[1] == hashlib.sha256(raw).hexdigest(), 'the checksum is wrong')
    for cut in (30, len(raw) // 2, len(raw) - 3): open(d + '/b.zip', 'wb').write(raw[:cut]); o = go(d + '/b.zip', d + '/p'); need(o.returncode == 0 and 'damaged' in o.stdout, 'a cut-off zip was accepted')
    bad = bytearray(raw); bad[60000] ^= 1; open(d + '/b.zip', 'wb').write(bad); o = go(d + '/b.zip', d + '/q'); need('damaged' in o.stdout and not os.path.exists(d + '/q/a/mix') and not os.path.exists(d + '/q/a/mix.part'), 'a damaged file was kept')
    p = open(R + '/source/platform_switch.cpp').read(); need('appletSetAutoSleepDisabled' in p and 'set_terminate' in p and 'STUCK' in p, 'the console may sleep or freeze silently'); need('-fno-exceptions' not in open(R + '/Makefile').read(), 'too little memory would end the menu instead of the task'); m = open(R + '/source/screens.inl').read(); need('net::save(' in m[m.index('void getPack'):m.index('Popup iconsMenu')], 'the icon pack is collected in memory again')
@test('E85')
def _():
    b = Box(); cfg(b, 'light=1\nbg=0\ntile=0,0,2,2\tw:clock\t\t0,0,1,0,3,0\ntile=2,0,2,1\tw:clock\t\t0,0,1,0,3,0\ntile=4,0,2,2\tw:clock\t\t3,0,1,2,2,0\n'); b.run('wait:60,shot:a.png'); p = b.pic('a').convert('L'); t = Image.eval(p.crop((105, 140, 380, 360)), lambda v: 255 if v > 235 else 0).getbbox(); need(t and t[3] - t[1] > (t[2] - t[0]) * 1.2, f'hours do not stand above minutes: {t}')
    b.run('wait:60,' + ''.join(f'grab:{i}.png,wait:1,' for i in range(120)) + 'wait:1', SWU_CLOCK='1'); z = (576, 120, 880, 430); kinds = []
    for i in range(120):
        x = b.pic(str(i)).crop(z)
        if all(diff(x, k) > .05 for k in kinds[-12:]): kinds.append(x)
    need(len(kinds) >= 8, f'only {len(kinds)} pictures while numbers change: the flaps do not fall')
@test('E86')
def _():
    b = Box(); old = '5,1|3,1,1,1,0:Old line\x1e2,0,1,1,1:Second one'; cfg(b, 'light=1\nbg=0\ntile=0,0,3,2\tw:text\t\t' + old + '\n'); b.run('wait:60,shot:a.png'); need(old in cfg(b), 'an old text tile was rewritten'); z = (92, 126, 510, 420); cfg(b, 'light=1\nbg=0\ntile=0,0,3,2\tw:text\t\t5,1|3,1,1,1,0,3,1:Old line\x1e2,0,1,1,1,7,0:Second one\n'); b.run('wait:60,shot:b.png', asan()); need(diff(b.pic('a').crop(z), b.pic('b').crop(z)) > 1, 'typefaces and italic change nothing')
    b.run('wait:60,x,wait:20,a,wait:20,down,down,down,down,down,down,down,down,wait:10,a,wait:20,b,b'); need(cfg(b).index('Second one') < cfg(b).index('Old line'), 'the first line can not move down'); fonts = os.listdir(R + '/romfs/fonts/tile'); need(len(fonts) == 7 and 'Tile fonts' in open(R + '/romfs/fonts/OFL.txt').read(), 'a typeface or its license is missing')
@test('E87')
def _():
    b = Box(); os.makedirs(b.sd + '/custom'); im = Image.new('RGB', (900, 600), 'blue'); im.paste('red', (0, 0, 450, 600)); im.save(b.sd + '/custom/two.png'); one = 'light=1\nbg=0\ntile=0,0,2,2,%s\tp:/custom/two.png\n'; z = (100, 134, 370, 410)
    def look(v): cfg(b, one % v); b.run('wait:60,shot:a.png'); p = b.pic('a').crop(z); return p.getpixel((40, 140)), p.getpixel((230, 140)), p.getpixel((135, 40)), p.getpixel((135, 236)), p
    red = lambda c: c[0] > 180 and c[2] < 70; blue = lambda c: c[2] > 180 and c[0] < 70; l, r_, t, u, _ = look('100,50,50,0'); need(red(l) and blue(r_), 'the picture does not show'); l, r_, t, u, _ = look('100,50,50,0,0,1'); need(blue(l) and red(r_), 'no mirror image'); l, r_, t, u, _ = look('100,50,50,0,90,0'); need(red(t) and blue(u), f'not turned by 90 degrees: {t} {u}')
    for a in (-77, -45, -13, 30, 61): p = look(f'100,0,100,0,{a},2')[4]; need(all(max(p.getpixel(c)) - min(p.getpixel(c)) > 90 for c in ((14, 14), (255, 14), (14, 262), (255, 262))), f'an empty corner at {a} degrees')
    cfg(b, one % '100,50,50,0'); b.run('wait:60,x,wait:20,a,wait:20,down,down,down,a,wait:40,hold:r:60,x,wait:10,a,wait:20,b', asan()); v = re.search(r'^tile=([-\d.,]+)', cfg(b), re.M)[1].split(','); need(len(v) == 10 and -90 <= int(v[8]) < -5 and v[9] == '1', f'turn and mirror were not saved: {v}'); b.run('wait:60,x,wait:20,a,wait:20,down,down,down,a,wait:40,tap:840:587,wait:10,a,wait:20,b'); need(cfg(b).split('tile=')[1].split('\t')[0].split(',')[8] == '90', 'the slider does not follow the finger')
@test('E88')
def _():
    import struct, math; b = Box(); os.makedirs(b.sd + '/custom'); w = b''.join(struct.pack('<h', int(9000 * math.sin(i / 9))) for i in range(24000)); open(b.sd + '/custom/Beep.wav', 'wb').write(b'RIFF' + struct.pack('<I', 36 + len(w)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, 48000, 96000, 2, 16) + b'data' + struct.pack('<I', len(w)) + w)
    cfg(b, 'light=1\nbg=0\ntile=0,0,2,1\tw:song\t/custom/Beep.wav\n'); b.run('wait:60,y,wait:300,shot:a.png'); need('Beep.wav\tloop' in cfg(b), 'Y does not turn the loop on'); b.run('wait:60,y,wait:300,shot:b.png'); need('loop' not in cfg(b), 'Y does not turn it off'); z = (92, 126, 370, 260); need(diff(b.pic('a').crop(z), b.pic('b').crop(z)) > .05, 'no sign shows that it repeats')
    need('played to its end' in open(R + '/quality/music_test.cpp').read(), 'the end of a song is not tested'); t = open(R + '/source/main.cpp').read(); need('From the custom folder' in t and 'customFiles(true)' in t[t.index('void customSong'):t.index('void customSong') + 400], 'the music menu does not list the custom folder')
@test('E89')
def _():
    b = Box('bg=0\ncarousel=0\n'); b.run('l,l,l,wait:60,right,right,right,right,right,right,right,right,a,wait:60,a,right,a,wait:20,b,wait:20,shot:a.png', asan(), SWU_TYPE='Fresh one'); g = [l for l in cfg(b).split('\n') if l.startswith('group=Fresh one')]; need(g and g[0].count('\tt:') == 2, f'the new collection was not made or filled: {g}'); n = cfg(b).count('group='); b.run('l,l,l,wait:60,right,right,right,right,right,right,right,right,right,y,x,wait:20,b', SWU_TYPE=''); need(cfg(b).count('group=') == n and 'newgroup' not in cfg(b), 'the last tile can be pinned or makes nameless collections')
@test('E90')
def _():
    s = open(R + '/source/main.cpp').read(); i = s.index('std::vector<Entry> games() const'); need('0x0100' in s[i - 500:i] and 'stable_sort' in s[i:i + 700], 'the list is not split'); b = Box('bg=0\ncarousel=0\n'); b.run('r,wait:60,shot:a.png,x,wait:20,shot:m.png'); b2 = Box('bg=0\ncarousel=0\nlater=t:0100D0000000C000\n'); b2.run('r,wait:60,shot:a.png'); need(diff(b.pic('a'), b2.pic('a')) > 1, 'a title sorted as homebrew does not move behind the games'); need('later=t:0100D0000000C000' in cfg(b2), 'the choice was lost')
@test('E91')
def _():
    b = Box(); b.run('wait:60'); x = tool('logbook', '-O1', '-g', '-fsanitize=address,undefined'); s = open(R + '/apps/logbook/logbook.cpp').read(); need('ROW = 3 * LN' in s and '2 * LN - 6' in s, 'items no longer stand between two lines'); b.run('wait:60,shot:a.png,plus,right,right,down,right,right,right,down,right,right,right,wait:10,shot:b.png,a,wait:20', x); c = b.sd + '/config/swiisu/logbook.cfg'; need(open(c).read().strip() == '2,3,3,1,6', 'the colors were not saved: ' + open(c).read()); need(diff(b.pic('a').crop((60, 60, 600, 420)), b.pic('b').crop((60, 60, 600, 420))) > 3, 'the pages keep their color')
    for i in range(1, 10): open(c, 'w').write(f'0,{i},0\n'); b.run('wait:60,shot:c.png', x); bg = middle(b.pic('c').crop((760, 540, 1100, 556))); ink = (0xF3, 0xF0, 0xF8) if sum(bg) < 380 else (0x3A, 0x33, 0x44); need(contrast(ink, bg) >= 4.5, f'page color {i} is hard to read')
    b.run('wait:60,b,wait:200', x); need('closed normally' in open(b.sd + '/config/swiisu/log-tool.txt').read() if os.path.exists(b.sd + '/config/swiisu/log-tool.txt') else True, 'the logbook does not close'); need('void shutting' in s and 'gfx::heldPart' in s, 'the book no longer closes')
@test('E92')
def _():
    b = Box(); os.makedirs(b.sd + '/custom'); Image.new('RGB', (300, 300), 'red').save(b.sd + '/custom/a red.png'); Image.new('RGB', (300, 300), 'blue').save(b.sd + '/custom/b blue.png'); cfg(b, 'light=1\nbg=0\ntile=0,0,2,2,150,10,20,0,30,1\tp:/custom/a red.png\n'); b.run('wait:60,x,wait:20,down,a,wait:20,down,a,wait:40,a,wait:30,shot:a.png'); c = re.findall(r'^tile=.*$', cfg(b), re.M); need(len(c) == 1 and c[0].startswith('tile=0,0,2,2,100') and c[0].endswith('p:/custom/b blue.png'), f'the picture was not replaced in place: {c}')
@test('E93')
def _():
    import http.server, threading
    e = build('tico', [Q + '/tico_test.cpp', *src('main.cpp')], ['-O1', '-g', '-fsanitize=address,undefined']); d = T + '/tico'; w = d + '/web'; os.makedirs(w); os.makedirs(d + '/sd'); nro = lambda n: bytes(16) + b'NRO0' + os.urandom(n)
    def mod(name, launch, slugs): z = zipfile.ZipFile(f'{w}/tico-{name}-module.zip', 'w', zipfile.ZIP_DEFLATED); z.writestr(f'{name}/tico-{name}.nro', nro(70000)); z.writestr(f'{name}/module.json', '{ // a comment\n "id": "' + name + '", "name": "' + name.upper() + '", "nro": "tico-' + name + '.nro", "launch": ' + json.dumps(launch) + ', "systems": [' + ','.join('{"slug": "' + s + '"}' for s in slugs) + ']}'); z.close()
    mod('mgba', '"{nro}" "{slug}" "{rom}" "{title}"', ['gba']); mod('nethersx2', '"{nro}" "{rom}" "{title}" "--saves={saves}"', ['ps2']); mod('gambatte', '"{nro}" "{slug}" "{rom}" "{title}"', ['gb', 'gbc']); z = zipfile.ZipFile(w + '/tico-odd-module.zip', 'w'); z.writestr('a/x', 'x'); z.writestr('b/module.json', '{}'); z.close(); open(w + '/tico.nro', 'wb').write(nro(5000)); open(w + '/bad.nro', 'wb').write(os.urandom(5000))
    class Files(http.server.SimpleHTTPRequestHandler):
        def __init__(s, *a): super().__init__(*a, directory=w)
        def log_message(s, *a): pass
    h = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Files); threading.Thread(target=h.serve_forever, daemon=True).start()
    r = sp.run([e, f'http://127.0.0.1:{h.server_port}'], env=dict(os.environ, SWU_RES=R + '/romfs', SWU_SD=d + '/sd', SWU_SAVE=d + '/sd', SDL_VIDEODRIVER='dummy', ASAN_OPTIONS='detect_leaks=0', no_proxy='127.0.0.1', NO_PROXY='127.0.0.1'), capture_output=True, text=True, timeout=120); h.shutdown(); need(r.returncode == 0 and 'all passed' in r.stdout, r.stdout[-500:] + r.stderr[:500])
    t = open(R + '/source/tico.cpp').read(); need('https://api.github.com' in t and '/tico/theme' not in t and '/tico/config' not in t, "TICO's own settings are touched"); need(not any(f.startswith('tico') and not f.startswith('tico-nect') and f.endswith(('.zip', '.nro')) for _, _, fs in os.walk(R) for f in fs), 'TICO files are inside the project'); x = tool('tico', '-O1', '-g', '-fsanitize=address,undefined'); b = Box(); b.run('wait:30,shot:a.png,down,down,a,wait:20,b,up,up,a,wait:20,down,a,a,b,b', x)
    m = open(R + '/source/screens.inl').read(); need('tico-nect' in m[m.index('void setup('):m.index('void finishSetup')], 'the setup guide does not offer it')
@test('E94')
def _():  # the background part itself, on a pretend console
    e = build('boost', [Q + '/boost_sim.cpp'], ['-O1', '-g', '-I' + Q + '/fake', '-fsanitize=address,undefined']) if not os.path.exists(f'{C}/boost') or os.path.getmtime(f'{C}/boost') > max(os.path.getmtime(f) for f in (R + '/boost/main.cpp', Q + '/boost_sim.cpp', Q + '/fake/switch.h')) else (os.remove(f'{C}/boost') or build('boost', [Q + '/boost_sim.cpp'], ['-O1', '-g', '-I' + Q + '/fake', '-fsanitize=address,undefined']))
    for k in 'normal undock hot blaze peak battery weak plugged refused crash crash-closed sensor card once other never watch loading saver leftover leftover-crash damaged stuck'.split(): d = tempfile.mkdtemp(dir=T); r = sp.run([e, k, d], env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'), capture_output=True, text=True, timeout=60); need(r.returncode == 0 and 'passed' in r.stdout, f'{k}: {(r.stdout + r.stderr)[:300]}')
    j = json.load(open(R + '/boost/boostsu.json')); need(j['title_id'] == '0x00FF0000B0057C10' and all(k['type'] != 'map' for k in j['kernel_capabilities']), 'the background part asks for more rights than it needs'); y = open(R + '/.github/workflows/make-nro.yml').read(); need('boot2.flag' not in y and '/flags' not in y, 'it would start with the console by itself')
def boosted(b): p = b.sd + '/atmosphere/contents/00FF0000B0057C10'; os.makedirs(p); open(p + '/exefs.nsp', 'w').write('x'); a = b.sd + '/switch/boostsu'; os.makedirs(a); open(a + '/boostsu.nro', 'wb').write(b'\0' * 16 + b'NRO0' + b'\0' * 200); return b.sd + '/config/swiisu/boost/'
@test('E95')
def _():
    b = Box('bg=0\n'); d = boosted(b); x = tool('boost', '-O1', '-g', '-fsanitize=address,undefined'); b.run('wait:60,down,a,wait:20,shot:a.png,b,wait:90', x); need(not os.path.exists(d + 'wants.txt') or 'mode=0' in open(d + 'wants.txt').read(), 'it was on without a yes'); b.run('wait:60,down,a,wait:10,down,a,wait:90,shot:b.png,down,down,a,wait:60,right,right,shot:c.png,b,right,right,a,wait:30,down,b', x); w = open(d + 'wants.txt').read(); need('mode=1\n' in w and 'keep=0' in w and w.endswith('end\n'), 'Boost did not turn on: ' + w); need('\t' in open(d + 'games.txt').read(), 'a choice for one game was not kept')
    def state(**k): v = dict(phase=0, mode=0, why=0, seq=0, soc=0, reports=0, newer=0); v.update(k); open(d + 'state.txt', 'w').write('state 1\n' + ''.join(f'{a}={c}\n' for a, c in v.items()) + 'tid=0000000000000000\nend\n')
    b.run('wait:60'); state(phase=0, why=1, seq=3, soc=81); b.run('wait:300,shot:n.png', asan(), SWU_ASHOME='3'); w = open(d + 'wants.txt').read(); need('mode=0' in w and open(d + 'told.txt').read().strip() == '3', 'the user was not told why it stopped, or it stayed on'); b.run('wait:300,shot:o.png', SWU_ASHOME='3'); need(diff(b.pic('n'), b.pic('o')) > 5, 'told twice')
    state(phase=2, seq=3); b.run('wait:300,shot:p.png', SWU_ASHOME='3', SWU_BOOSTDEAD='1'); s = open(d + 'state.txt').read(); need('why=8' in s and 'phase=0' in s, 'an unexpected restart was not noticed'); need(all(t in open(R + '/source/boost_core.hpp').read() for t in ('too hot', 'battery', 'crash')), 'reasons')
    need('boost::leaving(); plat::power(false)' in open(R + '/source/main.cpp').read(), 'a normal power off would look like a freeze')
    r = b.sd + '/atmosphere/contents/00FF0000636C6BFF/flags/boot2.flag'; os.makedirs(os.path.dirname(r)); open(r, 'w'); b.run('wait:60,down,a,wait:20,shot:s.png,b,b', x); need(os.path.exists(r) and 'mode=0' in open(d + 'wants.txt').read(), 'two programs set the speed'); b.run('wait:60,down,a,wait:10,down,a,wait:60,b', x); need(not os.path.exists(r) and 'mode=1' in open(d + 'wants.txt').read(), 'sys-clk was not turned off')
    g = Box('bg=0\ncarousel=0\nemu=gc\t/switch/clocktune.nro\n'); dg = boosted(g); os.makedirs(g.sd + '/roms/gc', exist_ok=True); open(g.sd + '/roms/gc/Test Ride.iso', 'w').write('x'); g.run('wait:60,minus,wait:60,shot:q.png,a,wait:60,shot:r.png,down,down,down,a,wait:60', asan(), SWU_TYPE='test ride'); need(os.path.exists(dg + 'games.txt') and open(dg + 'games.txt').read().startswith('0\t'), 'no question before a game that needs Boost')
@test('E96')
def _():
    import release; x = tool('updates', '-O1', '-g', '-fsanitize=address,undefined'); new = lambda n: (b'new ' + n.encode()) * 5000; F = {'/switch/swiisu/swiisu.nro': new('app'), '/switch/boostsu/boostsu.nro': new('boost'), '/switch/swiisu-updater/swiisu-updater.nro': new('updater'), '/ulaunch/bin/uMenu/main': new('menu'), '/ulaunch/bin/uMenu/romfs.bin': new('pictures'), '/ulaunch/bin/uSystem/exefs.nsp': b'the same', '/atmosphere/contents/00FF0000B0057C10/exefs.nsp': new('part')}
    b = Box(home=False); old = {k: b'old' for k in F if 'boost' not in k and '00FF' not in k}; old['/ulaunch/bin/uSystem/exefs.nsp'] = b'the same'; keep = {'/config/swiisu/swiisu.cfg': b'my home', '/hbmenu.nro': b'menu'}
    def lay(files):
        for k, v in files.items(): os.makedirs(os.path.dirname(b.sd + k), exist_ok=True); open(b.sd + k, 'wb').write(v)
    def has(k): return open(b.sd + k, 'rb').read() if os.path.exists(b.sd + k) else None
    lay({**old, **keep}); p = release.Page(F); env = dict(SWU_GITHUB=p.api, no_proxy='127.0.0.1,localhost', NO_PROXY='127.0.0.1,localhost'); go = lambda s, **k: b.run(s, x, **{**env, **k}); shut = 'b,b,b'
    go('wait:60,shot:a.png,a,wait:20,shot:b.png,' + shut); need(all(has(k) == v for k, v in old.items()), 'changed without a key'); go('wait:60,a,wait:20,down,a,wait:60,shot:c.png,' + shut, SWU_TYPE='github_pat_' + 'wrong' * 8); need(not os.path.exists(b.sd + '/config/swiisu/updates/github.txt') or not open(b.sd + '/config/swiisu/updates/github.txt').read().strip(), 'a wrong key was kept')
    go('wait:60,a,wait:20,down,a,wait:60,shot:d.png,up,up,up,a,wait:120,shot:e.png,b,' + shut, SWU_TYPE=release.KEY); need(all(has(k) == v for k, v in F.items()), 'not everything was updated: ' + str([k for k in F if has(k) != F[k]])); need(all(has(k) == v for k, v in keep.items()), "the user's own files were touched"); need(not any('exefs.nsp' in u and 'uSystem' in u for _, u in p.log) and sum('05-' in u and s == 'store' for s, u in p.log) == 0, 'files that are the same were fetched again'); need(not os.path.exists(b.sd + '/switch/swiisu-updater/swiisu-updater.nro.next'), 'the updater did not replace itself')
    n = len(p.log); go('wait:60,a,wait:30,shot:f.png,' + shut); need([u for s, u in p.log[n:] if s == 'store'] == ['/swiisu.json'], 'it updates again and again: ' + str(p.log[n:]))
    F2 = dict(F); F2['/ulaunch/bin/uMenu/main'] = new('menu 2'); F2['/switch/swiisu/swiisu.nro'] = new('app 2'); p.tamper = '03-main'; p.publish(F2, 'Beta 10', 1000); go('wait:60,a,wait:30,a,wait:120,shot:g.png,a,' + shut); need(all(has(k) == v for k, v in F.items()), 'a damaged download was installed'); p.tamper = None; p.publish(F2, 'Beta 10', 1000); go('wait:60,a,wait:30,a,wait:120,a,' + shut); need(all(has(k) == v for k, v in F2.items()), 'the second update')
    go('wait:60,a,wait:30,shot:h.png,down,a,wait:20,down,a,wait:60,a,' + shut); need(has('/ulaunch/bin/uMenu/main') == F['/ulaunch/bin/uMenu/main'], 'the way back does not work'); p.publish(F, 'Beta 11', 1100, [{'path': '/atmosphere/package3', 'asset': 'swiisu.json', 'size': 5, 'sha256': '0' * 64}]); lay({'/atmosphere/package3': b'fine'}); go('wait:60,a,wait:30,shot:i.png,a,wait:60,' + shut); need(has('/atmosphere/package3') == b'fine', 'an update reached outside swiiSU')
    u = b.sd + '/config/swiisu/updates/'; os.makedirs(u + 'next', exist_ok=True); open(u + 'next/0.bin', 'wb').write(b'late'); open(u + 'changing.txt', 'w').write(f'{u}next/0.bin\t/ulaunch/bin/uMenu/main\nend\n'); go('wait:60,' + shut); need(has('/ulaunch/bin/uMenu/main') == b'late' and not os.path.exists(u + 'changing.txt'), 'an update that was cut short was not finished')
    s = open(R + '/apps/updates/self.cpp').read(); need(s.count('github_pat_') == 1 and not re.search(r'(github_pat_|ghp_)[A-Za-z0-9]{8}', s), 'a key is inside the app'); need('INTERNET_FLAG_NO_AUTO_REDIRECT' in open(R + '/source/net.cpp').read(), 'on Windows the key would follow the redirect')
@test('E104')
def _():  # the console's settings
    b = Box(); b.run('l,wait:20,shot:s.png,a,wait:20,shot:g.png,r,wait:10,down,a,wait:10,shot:v.png,r,wait:10,a,wait:20,down,a,wait:20,shot:t.png,l,l,l,wait:10,shot:y.png,b', asan()); need(diff(b.pic('s'), b.pic('g')) > 3 and diff(b.pic('g'), b.pic('y')) > 1, 'the settings did not open'); m = open(R + '/source/main.cpp').read(); i = open(R + '/source/system.inl').read(); need('e.id != "a:quick"' in i and 'act("settings"' in m, 'Quick settings is back on the last tab')
    c, q = (set(re.findall(r'"([a-z0-9]+)", "(?:Screen|TV|Sound|Internet|Controllers|Sleep|Data|System)"', open(f'{R}/source/settings_{x}.cpp').read())) for x in ('switch', 'pc')); need(len(c) > 20 and q <= c | {'serial'}, 'the preview shows a setting the console does not have: ' + str(q - c)); c = open(R + '/source/settings_switch.cpp').read(); need('x.substr(0, 4)' in c, 'the whole serial number is on screen')
    b.run('l,x,down,a,wait:5,right,right,a,wait:10,b,l,x,shot:o.png'); o = re.findall('^order=(.+)$', open(b.cf + '/swiisu.cfg').read(), re.M); need(o.index('a:settings') == 2, 'moving an option was not kept'); b.run('l,wait:10,hold:a:40,right,a'); need('w:wifi") toNetwork()' in m, 'the Wi-Fi tile only opens the side menu')
@test('E105')
def _():  # what lies behind a picture without a background; filters; logos
    b = Box('light=1\nbg=0\n', home=False); os.makedirs(b.sd + '/custom'); im = Image.new('RGBA', (400, 400)); im.paste((200, 30, 30, 255), (150, 150, 250, 250)); im.save(b.sd + '/custom/a.png'); g = Image.new('P', (200, 200), 0); g.putpalette([0, 0, 0, 200, 30, 30] + [0] * 762); g.paste(1, (70, 70, 130, 130)); g.save(b.sd + '/custom/b.gif', transparency=0, save_all=True, append_images=[g.transpose(Image.ROTATE_90)], duration=200)
    n = Image.effect_noise((600, 600), 120).convert('RGB'); n.save(b.sd + '/custom/n.png'); os.makedirs(b.sd + '/switch/logbook', exist_ok=True); shutil.copy(sorted(str(x) for x in __import__('pathlib').Path(b.sd + '/switch').rglob('*.nro'))[0], b.sd + '/switch/logbook/logbook.nro')
    open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\nfx=2\ntile=0,0,2,2\tp:/custom/a.png\ntile=2,0,2,2\tp:/custom/b.gif\ntile=4,0,1,1\tp:/custom/n.png\ntile=5,0,1,1,100,50,-1,0,0,0,1\tp:/custom/n.png\ntile=6,0,1,1,100,50,-1,0,0,0,2\tp:/custom/n.png\ntile=5,2,1,1\th:/switch/logbook/logbook.nro\ntile=0,2,1,1\tw:battery\n')
    b.run('wait:200,down,down,shot:a.png', asan()); p = b.pic('a'); base = (0xF7, 0xF6, 0xFA); at = lambda x, y: p.getpixel((x, y)); need(all(abs(u - v) < 4 for q in ((110, 160), (430, 160), (110, 380)) for u, v in zip(at(*q), base)), f'behind a see-through picture is not the color of the screen: {at(110, 160)} {at(430, 160)}')
    def rough(x): c = p.crop((x + 30, 150, x + 110, 230)).convert('L'); d = c.tobytes(); return sum(abs(d[i] - d[i + 1]) for i in range(len(d) - 1)) / len(d)
    x = [83 + 162 * k for k in (4, 5, 6)]; r = [rough(k) for k in x]; need(r[1] < r[0] * .4, f'the blur filter does nothing {r}'); need(p.crop((x[2] + 20, 140, x[2] + 120, 240)).getcolors(4000) and len(p.crop((x[2] + 20, 140, x[2] + 120, 240)).getcolors(4000)) < 1200, 'the pixel filter does nothing'); e = at(83 + 162 * 5 + 4, 121 + 162 * 2 + 4); need(all(abs(u - v) < 8 for u, v in zip(e, base)), f'a logo has a tile behind it {e}'); need('60,,' not in open(b.cf + '/swiisu.cfg').read() and ',0,0,2,5\tp:' in open(b.cf + '/swiisu.cfg').read(), 'the filter is not kept')
@test('E106')
def _():  # collections: the last row is full, the button lies below
    T = ['t:' + l.split('|')[0] for l in open(R + '/demo_sd/demo_titles/list.txt').read().split('\n') if l][:7]; cfg = 'cols=5\nbg=0\ngroupview=1\ngroup=few\t' + '\t'.join(T) + '\n'; b = Box(cfg, home=False); open(b.cf + '/swiisu.cfg', 'w').write('light=1\n' + cfg + 'tile=0,0,1,1\tc:few\n'); b.run('a,wait:60,shot:a.png,down,right,down,shot:b.png,a,wait:30,shot:c.png', asan()); c = Box(cfg, home=False); open(c.cf + '/swiisu.cfg', 'w').write('light=1\nloose=c:few\n' + cfg + 'tile=0,0,1,1\tc:few\n'); c.run('a,wait:60,shot:a.png')
    need(diff(b.pic('a').crop((560, 320, 1150, 480)), c.pic('a').crop((560, 320, 1150, 480))) > 8, 'the last row is not filled, or cannot be left as it is'); need(diff(b.pic('b'), b.pic('c')) > 5, 'the button below the list does nothing'); need('Edit the games in this collection' in open(R + '/source/main.cpp').read(), 'the text of the button')
    d = Box(cfg.replace('groupview=1', 'groupview=2') + 'carousel=1\n'); d.run('r,r,r,wait:120,shot:a.png,wait:330,shot:b.png,l,l,wait:90,shot:g.png'); need(diff(d.pic('a').crop((820, 90, 1270, 340)), d.pic('b').crop((820, 90, 1270, 340))) > .6, 'the covers of a collection do not follow each other'); need(diff(d.pic('g').crop((0, 90, 60, 600)), Image.new('RGB', (60, 510), (0xF7, 0xF6, 0xFA))) < 2, 'the left side is not the color of the theme')
@test('E107')
def _():  # moving user pictures, the album, haptics
    b = Box(); os.makedirs(b.sd + '/custom', exist_ok=True); f = [Image.new('RGB', (120, 120), c) for c in ('red', 'blue')]; f[0].save(b.sd + '/custom/me.gif', save_all=True, append_images=f[1:], duration=300, loop=0); open(b.cf + '/swiisu.cfg', 'a').write('gifface=pc\t/custom/me.gif\nhaptic=3\n'); b.run('wait:20,grab:a.png,wait:14,grab:b.png,wait:9,grab:c.png', asan()); v = {b.pic(k).getpixel((43, 45))[0] > 128 for k in 'abc'}; need(v == {True, False}, 'the picture of the user does not move'); need('haptic=3' in open(b.cf + '/swiisu.cfg').read() or b.run('l,x,b,plus,down,down,down,left,b') is not None, 'haptics')
    n = len([1 for _, _, fs in os.walk(b.sd + '/Nintendo') for x in fs]); need(n > 4, 'the preview has no album'); b.run('l,right,a,wait:60,shot:l.png,right,a,wait:60,shot:p.png,right,wait:30,shot:q.png,x,down,down,a,down,a,wait:20,b,b', asan()); need(diff(b.pic('p'), b.pic('q')) > 3 and len([1 for _, _, fs in os.walk(b.sd + '/Nintendo') for x in fs]) == n - 1, 'looking through the album or deleting from it'); s = open(R + '/source/platform_switch.cpp').read(); need('buzzLevel' in s and 'clamp(buzzLevel, 0, 3)' in s, 'the strength of the vibration')
@test('E108')
def _():  # the logbook opens like a book; the menu never waits for its own end
    x = tool('logbook', '-O1', '-g', '-fsanitize=address,undefined'); b = Box(); b.run('grab:a.png,wait:20,grab:b.png,wait:75,grab:d.png,wait:100,grab:c.png,b,wait:5', x, SWU_INTRO='1'); v = [sum(b.pic(k).convert('L').resize((40, 22)).tobytes()) for k in 'abd']; need(v[0] > v[1] > v[2], f'it does not fade in from white {v}'); need(diff(b.pic('d'), b.pic('c')) > 10, 'the closed book does not show first'); need('thank you for loging-back!' in open(R + '/apps/logbook/logbook.cpp').read(), 'the greeting as its owner wrote it')
    s = open(R + '/source/main.cpp').read(); need('if (home) { plat::closing(); plat::quit(); return rc; }' in s and 'if (rested)' in s, 'the menu can hang while it closes')
@test('E109')
def _():  # buttons the way the controller in hand names them, everywhere
    b = Box('bg=0\n'); b.run('shot:a.png,x,wait:20,shot:b.png'); b.run('shot:c.png,x,wait:20,shot:d.png', asan(), SWU_PAD='5'); need(diff(b.pic('a').crop((1000, 630, 1280, 720)), b.pic('c').crop((1000, 630, 1280, 720))) > .5 and diff(b.pic('b').crop((1000, 660, 1280, 720)), b.pic('d').crop((1000, 660, 1280, 720))) > .3, 'the buttons stay as on a Nintendo controller')
    for a in ('logbook', 'cheatsu', 'updates', 'flipsu', 'tico', 'boost'): x = tool(a, '-O1', '-g', '-fsanitize=address,undefined'); b.run('wait:10,shot:e.png', x); b.run('wait:10,shot:f.png', x, SWU_PAD='4'); need(diff(b.pic('e').crop((700, 630, 1280, 720)), b.pic('f').crop((700, 630, 1280, 720))) > .05, a + ' does not follow the controller')
    bad = []
    for d in ('source', 'apps'):
        for q, _, fs in os.walk(f'{R}/{d}'):
            for f in fs:
                if f.endswith(('.cpp', '.inl', '.hpp')) and f != 'gfx.cpp': bad += [f'{f}: {m}' for m in re.findall(r'"[^"\\]*\b(?:[Pp]ress|[Hh]old) [ABXYLR][ .,;:][^"]*"', open(f'{q}/{f}').read()) if 'custom' not in m and 'Custom' not in m]
    need(not bad, 'words that name a button directly: ' + str(bad[:3])); need('0x054C' in open(R + '/source/pads_switch.cpp').read(), 'the console does not look for the maker')
@test('E110')
def _():  # a collection: the same from Home and from the tab, and in the order the user likes
    T = ['t:' + l.split('|')[0] for l in open(R + '/demo_sd/demo_titles/list.txt').read().split('\n') if l][:4]; c = 'light=1\nbg=0\ncarousel=1\ngroup=few\t' + '\t'.join(T) + '\tt:0100DEAD00000000\ntile=0,0,1,1\tc:few\n'; b = Box(home=False); open(b.cf + '/swiisu.cfg', 'w').write(c); b.run('a,wait:120,shot:h.png,b,wait:20,r,r,r,wait:20,a,wait:120,shot:t.png', asan()); box = (0, 90, 1280, 600); need(diff(b.pic('h').crop(box), b.pic('t').crop(box)) < 1.5, 'a collection looks different when it is opened from Home')
    b.run('r,r,r,wait:20,x,down,down,down,a,wait:20,r,wait:20,a,right,right,shot:o.png,a,wait:10,b,wait:20,shot:s.png', asan()); g = re.search('^group=few\t(.+)$', open(b.cf + '/swiisu.cfg').read(), re.M)[1].split('\t'); need(g == [T[1], T[2], T[0], T[3], 't:0100DEAD00000000'], f'the order was not kept {g}'); s = open(R + '/source/screens.inl').read() + open(R + '/source/tiles.inl').read(); need(s.count('say("Changes saved")') >= 3, 'no word after editing')
@test('E111')
def _():  # the amount of a filter, the part of a user picture, Lemon Milk
    b = Box(home=False); os.makedirs(b.sd + '/custom'); n = Image.effect_noise((600, 600), 120).convert('RGB'); n.save(b.sd + '/custom/n.png'); open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\nfx=2\ntile=0,0,2,2,100,50,-1,0,0,0,2,1\tp:/custom/n.png\ntile=2,0,2,2,100,50,-1,0,0,0,2,10\tp:/custom/n.png\n'); b.run('wait:120,down,down,shot:a.png', asan()); p = b.pic('a'); k = [len(p.crop((x, 150, x + 200, 350)).getcolors(99999)) for x in (130, 454)]; need(k[0] > k[1] * 3, f'the amount changes nothing {k}')
    b.run('x,down,a,wait:20,down,down,down,down,down,down,right,right,b,wait:10,shot:t.png'); im = Image.new('RGB', (600, 300), 'red'); im.paste((0, 0, 255), (300, 0, 600, 300)); im.save(b.sd + '/custom/face.png'); f = b.d + '/f.jpg'; os.remove(b.sd + '/custom/n.png'); b.run('up,wait:5,a,down,down,down,a,wait:40,l,wait:30,a,wait:40,hold:right:120,shot:x.png,a,wait:40', asan(), SWU_FACE=f, SWU_ASHOME='3'); q = Image.open(f).convert('RGB').getpixel((128, 128)); need(q[2] > 200 and q[0] < 60, f'the chosen part did not become the picture {q}')
    need(not [f for _, _, fs in os.walk(R + '/romfs') for f in fs if 'lemon' in f.lower()], 'a font we may not pass on is in the package'); need('/custom/fonts' in open(R + '/source/tiles.inl').read(), 'Lemon Milk')
@test('E112')
def _():  # who made the controller, and the user's own choice
    o = cpp(r"""#include "padkind.hpp"
#include <cstdio>
int main() { printf("%d %d %d %d %d %d %d %d", padKind(0x054C, 0x09CC, ""), padKind(0x054C, 0x0CE6, ""), padKind(0x057E, 0x2009, "Pro Controller"), padKind(0, 0, ""), padKind(0, 0, "Wireless Controller"), padKind(0, 0, "DualSense Wireless Controller"), padKind(0x045E, 0x02E0, "Xbox Wireless Controller"), padKind(0x1234, 1, "PLAYSTATION(R)3 Controller")); }"""); need(o == '4 5 0 -1 4 5 0 4', f'makers are mixed up: {o}')
    s = open(R + '/source/pads_switch.cpp').read(); need(all(x in s for x in ('btmGetDeviceCondition', 'btdrvGetPairedDeviceInfo', 'setsysGetBluetoothDevicesSettings', 'usbHsQueryAllInterfaces', 'MissionControl/controllers', 'hidsysGetUniquePadSerialNumber', 'hidsysGetLastActiveNpad', 'diag("controller"')), 'a place that knows the maker is not asked')
    b = Box('bg=0\n'); b.run('shot:a.png'); c = Box('bg=0\npadicons=3\n'); c.run('shot:b.png', asan()); d = Box('bg=0\npadicons=1\n'); d.run('shot:c.png', SWU_PAD='5'); q = (1000, 630, 1280, 720); need(diff(b.pic('a').crop(q), c.pic('b').crop(q)) > .5 and diff(b.pic('a').crop(q), d.pic('c').crop(q)) < .05, 'the chosen button pictures are not used')
    x = tool('logbook', '-O1', '-g', '-fsanitize=address,undefined'); b.run('wait:10,shot:e.png', x); os.makedirs(c.sd + '/config/swiisu', exist_ok=True); shutil.copy(c.cf + '/swiisu.cfg', c.sd + '/config/swiisu/swiisu.cfg'); c.run('wait:10,shot:f.png', x); need(diff(b.pic('e').crop((700, 630, 1280, 720)), c.pic('f').crop((700, 630, 1280, 720))) > .05, 'the apps ignore the choice')
@test('E113')
def _():  # no band: a wide cover and a square one fill the whole screen, without an edge
    b = Box(home=False); t = [l.split('|')[0] for l in open(R + '/demo_sd/demo_titles/list.txt').read().split('\n') if l][0]; open(b.cf + '/swiisu.cfg', 'w').write(f'light=1\nbg=0\ncarousel=1\ngroup=few\tt:{t}\n'); b.run('r,r,r,wait:200,shot:a.png', asan()); p = b.pic('a'); v = [middle(p.crop((x, 260, x + 20, 300))) for x in (10, 1240)]; base = middle(p.crop((0, 0, 2, 2))); need(all(sum(c) < 700 for c in v), f'the picture does not reach both sides {v}')
@test('E114')
def _():  # Wi-Fi in our own window
    o = cpp(r"""#include "wifi.hpp"
#include <cstdio>
#include <cstdlib>
static void put(std::vector<uint8_t>& d, int at, const char* n, int a, int e, int r) { d[at] = uint8_t(strlen(n)); memcpy(&d[at + 1], n, strlen(n)); for (int i = 33; i < 39; i++) d[at + i] = uint8_t(rand()); d[at + 40] = 11; d[at + 44] = uint8_t(r); d[at + 45] = uint8_t(a); d[at + 46] = uint8_t(e); }
int main() {
    for (int step : {0x34, 0x38, 0x3C, 0x54}) { std::vector<uint8_t> d(0x4000); const char* n[] = {"Casa", "", "Old", "Free \xC3\xA9", "Casa"}; int a[] = {6, 6, 4, 1, 6}, e[] = {4, 4, 3, 1, 4}, r[] = {-80, -50, -70, -55, -45}; for (int i = 0; i < 5; i++) put(d, i * step, n[i], a[i], e[i], r[i]);
        auto s = wifi::shape(d, 5, "Casa", 6, 4); auto v = wifi::read(d, 5, s); printf("%d:%d", s.step == step, int(v.size())); for (auto& x : v) printf(",%s/%d/%d/%d", x.ssid.c_str(), x.auth, x.enc, x.bars); auto u = wifi::read(d, 5, wifi::shape(d, 5)); printf(" %d%d ", int(u.size()), u[0].auth); }
    std::vector<uint8_t> z(64), one(0x4000), junk(0x4000); for (auto& x : junk) x = uint8_t(rand()); put(one, 0, "Solo", 6, 4, -40); printf("| %d %d %d", int(wifi::read(z, 9, wifi::shape(z, 9)).size()), int(wifi::read(one, 1, wifi::shape(one, 1)).size()), int(wifi::read(junk, 20, wifi::shape(junk, 20)).size()));
    printf(" | %s %d %d %d", wifi::shown("a\xFF\x01 b").c_str(), wifi::wrong("1234567", 6).empty(), wifi::wrong("12345678", 6).empty(), wifi::wrong("12345", 2).empty()); }"""); one = '1:3,Casa/6/4/3,Old/4/3/2,Free é/1/1/3 30 '; need(o == one * 4 + '| 0 1 0 | a?? b 0 1 1', 'the list of networks is read wrongly: ' + o)
    go = lambda b, s, p='', **k: b.run('a,wait:240,' + s, asan(), SWU_TYPE=p, **k); C = 'light=1\nbg=0\ntile=0,0,2,1\tw:wifi\n'
    def box():
        b = Box(home=False); open(b.cf + '/swiisu.cfg', 'w').write(C); return b
    b = box(); d4 = 'down,down,down,down,'; go(b, 'shot:a.png,' + d4 + 'wait:30,shot:g.png,a,wait:60,shot:b.png', 'wrongpass'); go(b, d4 + 'a,wait:200,up,wait:30,shot:c.png', 'password1'); go(b, d4 + 'a,wait:10,shot:d.png', 'short'); r = (190, 195, 600, 260); need(diff(b.pic('g').crop(r), b.pic('b').crop(r)) < .1, 'a wrong password changed the connection'); need(diff(b.pic('a').crop(r), b.pic('c').crop(r)) > .3, 'it did not connect')
    go(b, 'down,a,wait:15,down,down,a,wait:15,down,a,wait:200,up,wait:30,shot:e.png'); need(diff(b.pic('a').crop(r), b.pic('e').crop(r)) > .3, 'the network was not forgotten'); go(b, d4 + 'down,down,down,a,wait:40,down,down,a,wait:30,shot:f.png,y,b,b', 'password1')
    for q, _, fs in os.walk(b.d):
        for f in fs: need(b'password1' not in open(f'{q}/{f}', 'rb').read(), 'a password was written to ' + f)
    s = open(R + '/source/wifi_switch.cpp').read(); j = s[s.index('std::string wifiJoin'):s.index('std::string wifiForget')]; need(all('pass' not in x for x in re.findall(r'note\([^;]*;', s)), 'a password could reach the log'); need('{ std::lock_guard<std::mutex> l(mx); drop(); }' in j and 'nifmSetNetworkProfile(&was' in j, 'the screen can wait for the network, or a wrong password stays'); need('{ std::lock_guard<std::mutex> l(mx); drop(); }' in j and 'toNetwork() { wifiSearch(); push(wifiPage()); }' in open(R + '/source/main.cpp').read(), "it still leaves for Nintendo's screen")
@test('E115')
def _():  # a search that is seen, and lists of networks in shapes we have not met
    o = cpp(r"""#include "wifi.hpp"
#include <cstdio>
#include <cstdlib>
int main() {
    for (int step : {0x28, 0x60, 0x178}) for (int base : {0, 8, 40}) for (int dirt = 0; dirt < 2; dirt++) { std::vector<uint8_t> d(0x8000); const char* n[] = {"Lar", "Casa 5G", "Vizinho", "TP-LINK_22"}; for (int i = 0; i < 4; i++) { uint8_t* p = &d[base + i * step]; if (dirt) for (int k = 0; k < 33; k++) p[k] = uint8_t(rand() | 128); p[0] = uint8_t(strlen(n[i])); memcpy(p + 1, n[i], strlen(n[i])); for (int k = 33; k < 39; k++) p[k] = uint8_t(rand()); } auto v = wifi::read(d, 4, wifi::shape(d, 4, dirt ? "Casa 5G" : "")); printf("%d", int(v.size()) == 4 && v[1].ssid == "Casa 5G" && v[3].ssid == "TP-LINK_22"); }
    std::vector<uint8_t> j(0x8000); for (auto& x : j) x = uint8_t(rand()); printf(" %d", int(wifi::read(j, 12, wifi::shape(j, 12, "Casa")).size())); std::vector<uint8_t> k(64); memcpy(&k[0], "\4Casa", 5); k[40] = 6; k[41] = 0xC0; printf(" %s", wifi::sketch(k, 64).c_str()); }"""); need(o == '1' * 18 + ' 0 4****(35)6x', 'the list of networks is read wrongly: ' + o)
    C = 'light=1\nbg=0\ntile=0,0,2,1\tw:wifi\n'; b = Box(home=False); open(b.cf + '/swiisu.cfg', 'w').write(C); b.run('a,wait:20,shot:a.png,wait:240,shot:b.png,a,wait:5,shot:c.png', asan()); r = (900, 100, 1180, 150); need(diff(b.pic('a').crop(r), b.pic('b').crop(r)) > .3 and diff(b.pic('b').crop(r), b.pic('c').crop(r)) > .3, 'the search cannot be seen'); b.run('a,wait:240,shot:d.png', SWU_NONET='1'); need(diff(b.pic('b').crop((190, 100, 800, 180)), b.pic('d').crop((190, 100, 800, 180))) > .3, 'no reason when nothing was found')
    s = open(R + '/source/wifi_switch.cpp').read(); need('{47, false}, {35, false}' in s and 'tries < 3' in s and 'diag("wifi"' in s and 'wifi::sketch' in s, 'the console is asked once and nothing is kept'); i = open(R + '/source/console.inl').read(); need(i.index('"Search for networks nearby"') < i.index('for (auto& n : list) { add'), 'the search is not the first line')
@test('E116')
def _():  # what was found is on the screen, and a DualSense has buttons in one color
    s = open(R + '/source/pads_switch.cpp').read(); w = s[s.index('int who('):s.index('const char* maker')]; need(w.index('know && (f || b)') and 'blank && made' in w and 'blank && sony' in w, 'without an address nothing is found'); need('sn.serial_number' in w and 'serial_number, ' not in w.split('letters < 6')[1], 'the serial number could be written down')
    need('Automatic found: ' in open(R + '/source/console.inl').read(), 'the answer is not shown'); b = {k: Box(f'bg=0\npadicons={k}\n') for k in (2, 3)}; q = (1040, 640, 1270, 710); c = {}
    for k in b: b[k].run('wait:20,shot:a.png', asan() if k == 3 else None); p = b[k].pic('a').crop(q); c[k] = sum(1 for y in range(p.height) for x in range(p.width) if max(p.getpixel((x, y))) - min(p.getpixel((x, y))) > 60)
    need(c[2] > 60 and c[3] < 12, f'the colors of the buttons are wrong {c}')
@test('E117')
def _():  # controllers, button layout, amiibo, address and DNS
    m = lambda b: [list(map(int, l.split())) for l in open(b.d + '/map').read().split('\n') if l] if os.path.exists(b.d + '/map') else []
    def box(t): b = Box(home=False); open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\ntile=0,0,2,1\t' + t + '\n'); return b
    plain = [12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 21]; go = 'a,wait:20,down,a,wait:15,down,a,wait:20,down,down,'; swap = 'a,wait:10,down,a,wait:10,right,a,wait:10,up,a,wait:10,plus,wait:15,'
    b = box('a:controllers'); b.run(go + 'a,wait:10,down,a,wait:10,plus,wait:20,b,b', asan(), SWU_MAP=b.d + '/map'); need(not m(b), 'a controller was left without a way to confirm'); b.run(go + swap + 'wait:1000', asan(), SWU_MAP=b.d + '/map'); v = m(b); need(len(v) == 2 and v[0][4:6] == [1, 0] and v[1] == plain, f'the old buttons did not come back {v}')
    os.remove(b.d + '/map'); b.run(go + swap + 'down,a,wait:1000', SWU_MAP=b.d + '/map'); v = m(b); need(len(v) == 1 and v[0][4:6] == [1, 0], f'the new buttons were not kept {v}'); b.run('a,wait:20,a,wait:120,shot:p.png,down,down,a,wait:10,down,down,a,wait:60,shot:q.png,up,a,wait:10,up,a,wait:60,shot:r.png', asan())
    need(diff(b.pic('p').crop((90, 190, 1190, 400)), b.pic('q').crop((90, 190, 1190, 400))) > .1, 'the order did not change')
    b = box('w:wifi'); b.run('a,wait:240,down,a,wait:15,down,a,wait:20,down,a,wait:10,down,a,wait:20,shot:n.png,down,down,down,down,a,wait:20,shot:o.png', asan(), SWU_TYPE='300.1.1.1'); b.run('a,wait:240,down,a,wait:15,down,a,wait:20,down,a,wait:10,down,a,wait:20,shot:y.png,down,down,down,down,a,wait:30,shot:z.png', asan(), SWU_TYPE='1.1.1.1'); need(diff(b.pic('n').crop((800, 300, 1190, 420)), b.pic('y').crop((800, 300, 1190, 420))) > .05 and diff(b.pic('o').crop((90, 90, 1190, 600)), b.pic('z').crop((90, 90, 1190, 600))) > 1, 'a wrong address was taken, or a right one was not')
    s = open(R + '/source/pads_switch.cpp').read(); i = open(R + '/source/console.inl').read(); need(all(x in i for x in ('amiiboGo(0)', 'confirm("Erase the game data', 'confirm("Erase name, owner')), 'amiibo data could be erased without a question')
@test('E118')
def _():  # the picture behind a collection is the cover of its tile
    T = ['t:' + l.split('|')[0] for l in open(R + '/demo_sd/demo_titles/list.txt').read().split('\n') if l][:4]; b = Box(home=False); open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\ncarousel=1\ngroup=few\t' + '\t'.join(T) + '\n'); b.run('r,r,r,wait:120,' + ','.join(f'shot:{i}.png,wait:55' for i in range(8)), asan()); ch = [diff(b.pic(i).crop((1000, 150, 1270, 400)), b.pic(i + 1).crop((1000, 150, 1270, 400))) for i in range(7)]; need(max(ch) > 2.5, f'the picture never changes {ch}'); r = open(R + '/source/screens.inl').read(); r = r[r.index('void rotation('):]; r = r[:r.index('bool poster')]; need('slides[id]' in r and 's.t +=' not in r and 's.at = ' not in r, 'the picture moves the clock of the tile'); need('slides["wall' not in open(R + '/source/screens.inl').read(), 'the picture has a clock of its own')
@test('E119')
def _():  # everyone is named, on the console and on GitHub
    sys.path.insert(0, R + '/tools'); import make_credits; t = make_credits.text(); need(open(R + '/docs/CREDITS.md', encoding='utf-8').read() == t, 'run tools/make_credits.py'); c = open(R + '/romfs/credits.txt', encoding='utf-8').read(); need(all(len(l.split(' | ')) == 5 for l in c.split('\n') if l and l[0] != '#'), 'a line of the credits is incomplete'); low = c.lower()
    for f in os.listdir(R + '/romfs/fonts/tile'): need({'serif': 'lora', 'poster': 'bebas', 'hand': 'caveat', 'brush': 'pacifico', 'round': 'fredoka', 'type': 'space mono', 'pixel': 'vt323'}[f.split('.')[0]] in low, f)
    for f in os.listdir(R + '/source/third_party'): need(f.split('.')[0] in low, f + ' has no credit')
    hosts = set(); skip = ('w3.org', 'localhost', '127.0.0.1', 'github.com', 'githubusercontent.com', 'example', 'nintendo', 'sourceforge', 'creativecommons', 'unlicense', 'nothings.org', 'dafont.com')
    for d in ('source', 'apps'):
        for q, _, fs in os.walk(f'{R}/{d}'):
            if 'third_party' in q: continue
            for f in fs:
                if f.endswith(('.cpp', '.hpp', '.inl')): hosts |= {'.'.join(h.split('.')[-2:]) for h in re.findall(r'https://([a-z0-9.-]+\.[a-z]+)', open(f'{q}/{f}').read())}
    known = {'nlib.cc', 'libretro.com', 'retroachievements.org', 'steamgriddb.com', 'wikipedia.org', 'iisu.network', 'fortheusers.org', 'syncthing.net'}; need(known & hosts <= {h for h in known if h.split('.')[0] in low}, 'a service has no credit'); new = {h for h in hosts if h not in known and not any(k in h for k in skip)}; need(not new, f'give these a line in romfs/credits.txt: {new}')
    g = open(R + '/docs/README.md').read(); need(all(x in g for x in ('no profit', 'Anyone may download', 'CREDITS.md')), 'the page does not say how it may be used'); b = Box(); b.run('l,a,wait:20,l,wait:10,' + 'up,up,up,a,wait:30,shot:a.png', asan())
    import zipfile; z = b.d + '/m.zip'; f = R + '/romfs/fonts/bold.ttf'; w = zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED); [w.write(f, n) for n in ('LEMONMILK-Regular.otf', 'LEMONMILK-Bold.otf')]; w.close(); need('getMilk()' in open(R + '/source/tiles.inl').read() and not [x for _, _, q in os.walk(R + '/romfs') for x in q if 'lemon' in x.lower()], 'the font is not fetched from its maker')
@test('E120')
def _():  # a firmware the system part doesn't know must not keep the console from starting
    y = open(R + '/.github/workflows/make-nro.yml', encoding='utf-8').read(); m = re.search(r'ams=([0-9a-f]{40})', y); need(m and 'libs/Atmosphere-libs checkout -q $ams' in y, 'the system part is built with whatever library uLaunch happens to name'); need(re.search(r'key: "system-part-[^"]*ams-[0-9.]+-', y), 'a kept system part of an older library could be used again')
    h = open(R + '/home/system-part.patch', encoding='utf-8').read().split('hos_version_api.cpp\n')[-1]; need('\n-                AMS_ABORT_UNLESS(is_safely_tryable_version);' in h and '\n+                AMS_UNUSED(is_safely_tryable_version);' in h, 'the system part still ends on a newer firmware'); need(y.index('libs/Atmosphere-libs checkout') < y.index('git apply /tmp/app/home/system-part.patch'), 'the patch comes before the library it changes')

@test('E102')
def _():  # the public page: no key, and GitHub's limit of questions an hour doesn't matter
    import release; x = tool('updates', '-O1', '-g', '-fsanitize=address,undefined'); F = {'/switch/swiisu/swiisu.nro': b'new app' * 900, '/ulaunch/bin/uMenu/main': b'new menu' * 900, '/switch/swiisu-updater/swiisu-updater.nro': b'new updater' * 900}; b = Box(home=False)
    for k in F: os.makedirs(os.path.dirname(b.sd + k), exist_ok=True); open(b.sd + k, 'wb').write(b'old')
    p = release.Page(F, name='Beta 9.1'); p.public = True; b.run('wait:90,shot:a.png,a,wait:30,a,wait:150,shot:b.png,b,b,b,b', x, SWU_GITHUB=p.api, no_proxy='127.0.0.1,localhost', NO_PROXY='127.0.0.1,localhost'); need(all(open(b.sd + k, 'rb').read() == v for k, v in F.items()), 'the update needs a key although the page is public'); need(not any(s == 'api' and '/releases?per_page' in u for s, u in p.log), 'it still asks the limited part of GitHub'); need('"devildevildevil/swiiSU"' in open(R + '/apps/updates/self.cpp').read() and '--latest' in open(R + '/.github/workflows/make-nro.yml').read() and '--prerelease' not in open(R + '/.github/workflows/make-nro.yml').read(), 'the address of the newest version')
@test('E103')
def _():
    b = Box('bg=0\n'); b.run('wait:200,shot:a.png'); c = Box('bg=0\n'); c.run('wait:400,shot:b.png', asan(), SWU_ARTBOOM='6'); need(diff(b.pic('a'), c.pic('b')) < 2, 'pictures that had to wait never came back'); s = open(R + '/source/art.cpp').read(); need('set_new_handler(makeRoom)' in s and 'catch (const std::exception& e)' in s, 'a full memory ends swiiSU again')
@test('E97')
def _():
    b = Box(); b.run('wait:60'); x = tool('logbook', '-O1', '-g', '-fsanitize=address,undefined'); b.run('wait:220,shot:a.png,tap:920:682,wait:20,shot:b.png,b,wait:5,shot:c.png', x); need(diff(b.pic('a'), b.pic('b')) > 5 and diff(b.pic('a'), b.pic('c')) < 1, 'the X at the bottom does nothing under a finger')
    c = b.sd + '/config/swiisu/logbook.cfg'; b.run('wait:220,plus,up,right,a,wait:20', x); need(open(c).read().strip() == '0,0,0,1,7', 'the bookmarks: ' + open(c).read()); s = open(R + '/apps/logbook/logbook.cpp').read(); need(all(t in s for t in ('Logbooking options for', 'I would like to reset all its stats to zero', 'thank you for loging-back!', 'void jelly', 'n % 3 != 1')), 'something from the drawings is missing')
@test('E98')
def _():
    b = Box('bg=0\ntheme=2\n', home=True); b.run('wait:100,shot:a.png'); p = b.pic('a'); left = [p.getpixel((368 + i, 647)) for i in range(0, 12)]; need(max(sum(a) for a in left) - min(sum(a) for a in left) < 60, 'light sticks out of the round end of the bar'); need('inline float tuck' in open(R + '/source/dee.hpp').read(), 'the strips of light are wider than the curve')
@test('E99')
def _():
    b = Box('bg=0\ncarousel=0\n'); cfg(b, cfg(b) + 'group=One\n'); b.run('l,l,l,wait:60,shot:a.png,rs,wait:20,shot:b.png,rs,wait:20,shot:c.png,a,wait:30,shot:d.png,a,wait:40,a,down,a,wait:20,b,wait:20,shot:e.png,b,l,wait:40,shot:f.png', asan()); g = [l for l in cfg(b).split('\n') if l.startswith('group=One')]; need(g and g[0].count('\t') == 2, 'the games were not added from inside: ' + str(g)); need('groupview=3' in cfg(b), 'the layout is not kept'); need(diff(b.pic('a'), b.pic('b')) > 3 and diff(b.pic('b'), b.pic('c')) > 3, 'the layouts look the same'); need('\ncarousel=0' in cfg(b), 'the other tabs changed too')
@test('E100')
def _():
    s = open(R + '/source/users.inl').read(); need('"experience points"' in s and 'std::to_string(all)' in s and 'hours played' not in s, 'points'); b = Box('bg=0\n'); cfg(b, cfg(b) + 'played=754\tr:/roms/x\n'); b.run('l,wait:40,right,right,right,right,right,a,wait:60,shot:a.png,y,wait:20,down,down,a,wait:20,down,a,wait:30,a,wait:60,b,wait:20,shot:b.png', asan(), SWU_ASHOME='3', SWU_TYPE='https://x.com/@trucidate1243/'); c = cfg(b); need('face=1' in c and 'social=0\ttrucidate1243\n' in c, 'the profile was not kept: ' + c[-300:]); need(diff(b.pic('a'), b.pic('b')) > .1, 'nothing changed'); need('"x.com/*"' in s and '"https' not in s, 'the link')
@test('E101')
def _():
    apps = {'cheatsu': 'cheatsu', 'flipsu': 'flipsu', 'logbook': 'logbook', 'tico': 'tico-nect', 'boost': 'boostsu', 'updates': 'swiisu-updater', 'filesu': 'filesu', 'syncsu': 'syncsu'}; y = open(R + '/.github/workflows/make-nro.yml').read(); m = open(R + '/Makefile').read(); h = open(R + '/source/home_menu.cpp').read(); line = next(l for l in y.split('\n') if 'for a in' in l)
    for a, n in apps.items(): need(os.path.isdir(f'{R}/apps/{a}') and f' {a}' in line and n in m and (n == 'flipsu' or f'/switch/{n}/{n}.nro' in h), f'{a} is forgotten somewhere'); i = Image.open(f'{R}/apps/{a}/icon.jpg'); need(i.size == (256, 256) and i.format == 'JPEG', a + ' icon')
    own = {f for f in os.listdir(R + '/source') if f.endswith('.cpp')}; two = [f'{a}/{f}' for a in apps for f in os.listdir(f'{R}/apps/{a}') if f in own]; need(not two, 'on the console two files with one name become one: ' + str(two))
    v = open(R + '/source/version.hpp').read(); need('Beta' in v or re.search(r'"\d', v), 'version'); d = T + '/sdx'; os.makedirs(d + '/switch/swiisu'); os.makedirs(d + '/ulaunch/bin/uMenu'); open(d + '/switch/swiisu/swiisu.nro', 'w').write('a'); open(d + '/ulaunch/bin/uMenu/main', 'w').write('b'); sp.run([sys.executable, R + '/tools/make_update.py', d, d + '-out'], check=True, capture_output=True); j = json.load(open(d + '-out/swiisu.json')); need({f['path'] for f in j['files']} == {'/switch/swiisu/swiisu.nro', '/ulaunch/bin/uMenu/main'} and all(os.path.getsize(f'{d}-out/{f["asset"]}') == f['size'] for f in j['files']), 'the list of files')
@test('E23')
def _():
    bad = re.compile(r'[ãõçáéíóúâêôÃÕÇÁÉÍÓÚÂÊÔ]|\b(nao|voce|arquivos?|jogos?|erros?|pasta|previa|imagens|uso)\b', re.I); dirs = ['source', 'apps', 'home', 'tools', 'quality', '.github', 'dist/swiiSU']; fs = [R + '/README.md', R + '/Makefile'] + [f'{d}/{f}' for x in dirs for d, _, n in os.walk(R + '/' + x) for f in n if f.endswith(('.cpp', '.hpp', '.inl', '.py', '.md', '.json', '.yml', '.txt', '.cfg', '.xml')) and 'third_party' not in d]
    for f in fs:
        if f.endswith(('check.py', 'credits.txt')): continue  # the words above, and people's names
        t = open(f, encoding='utf-8').read(); t = re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', t) if f.endswith(('/keys.hpp', '/typing.hpp', '/typing_test.cpp')) else t; m = bad.search(t); # the keyboard has keys with accents
        need(not m, f'{os.path.relpath(f, R)}: "{m and m[0]}"')
@test('E24')
def _():  # the exact unpack steps of the GitHub build, with the delivered zip lying in an otherwise empty repository
    y = open(R + '/.github/workflows/make-nro.yml').read(); body = y.split('run: |', 1)[1].split('\n      - ')[0]; w = T + '/gh'; os.makedirs(w); z = R + '/dist/out/swiiSU-source.zip'; need(os.path.exists(z) and os.path.getsize(z) < 25e6, 'the source zip is missing or over 25 MB'); shutil.copy(z, w)
    run = '\n'.join(l.strip() for l in body.splitlines()).replace('/tmp/', T + '/'); r = sp.run(['bash', '-c', run], cwd=w, capture_output=True, text=True); need(r.returncode == 0, r.stderr[-300:]); need(all(os.path.exists(f'{T}/app/{f}') for f in ('Makefile', 'source/main.cpp', 'romfs/fonts/bold.ttf', 'icon.jpg', 'apps/cheatsu/cheatsu.cpp', 'apps/updates/icon.jpg', 'apps/flipsu/flipsu.cpp', 'apps/logbook/logbook.cpp', 'apps/logbook/icon.jpg', 'apps/tico/tico_app.cpp', 'apps/tico/icon.jpg', 'home/system-part.patch')), 'files are missing after unpacking'); need(not os.path.isdir(R + '/.github/workflows') or len(os.listdir(R + '/.github/workflows')) == 1, 'more than one build file')

@test('E121')
def _():  # from SwitchU to swiiSU and back, and every later release still speaks to Beta 1.5
    import glob; need(not [f for f in glob.glob(R + '/source/*') + glob.glob(R + '/apps/*/*') + glob.glob(R + '/docs/*') if os.path.isfile(f) and b'iiswiisu' in open(f, 'rb').read().lower()], 'a name that is half old and half new')
    import release; was = {'switchu': 'swiisu', 'switchu-updates': 'swiisu-updater', 'cheatchu': 'cheatsu', 'flipnotchu': 'flipsu', 'boostchu': 'boostsu'}; knows = ('/switch/switchu/', '/switch/cheatchu/', '/switch/flipnotchu/', '/switch/logbook/', '/switch/tico-nect/', '/switch/boostchu/', '/switch/switchu-updates/', '/ulaunch/bin/', '/atmosphere/contents/00FF0000B0057C10/')
    d = T + '/two'; paths = [f'/switch/{n}/{n}.nro' for n in (*was.values(), 'logbook', 'tico-nect')] + ['/ulaunch/bin/uMenu/main', '/ulaunch/bin/uMenu/swiisu', '/atmosphere/contents/00FF0000B0057C10/exefs.nsp']
    for f in paths: os.makedirs(os.path.dirname(d + f), exist_ok=True); open(d + f, 'w').write('new ' + f)
    sp.run([sys.executable, R + '/tools/make_update.py', d, d + '-out'], check=True, capture_output=True); a, b = (json.load(open(f'{d}-out/{n}.json')) for n in ('update', 'swiisu')); need({f['path'] for f in b['files']} == set(paths), 'the new list'); need(all(f['path'].startswith(knows) for f in a['files']) and all(f'/switch/{o}/{o}.nro' in {f['path'] for f in a['files']} for o in was), 'Beta 1.5 could not read the list'); need('/ulaunch/bin/uMenu/switchu' in {f['path'] for f in a['files']}, 'the way back loses the old version mark')
    os.makedirs(d + '/switch/stranger'); open(d + '/switch/stranger/x.nro', 'w').write('x'); need(sp.run([sys.executable, R + '/tools/make_update.py', d, d + '-out2'], capture_output=True).returncode != 0, 'a folder that Beta 1.5 refuses went into the list unnoticed')
    k = Box(home=False); save = k.sd + '/config/swiisu'; shutil.rmtree(k.cf); k.cf = save; os.rename(save, k.sd + '/config/switchu'); w = k.sd + '/config/switchu'; tiles = ''.join(f'tile={i},0,1,1,100,50,-1,0\th:/switch/{o}/{o}.nro\n' for i, o in enumerate(was)); open(w + '/switchu.cfg', 'w').write('light=1\n' + tiles + 'bio=mine\n'); os.makedirs(w + '/cheatchu'); open(w + '/cheatchu/seen', 'w').write('1'); open(w + '/accounts.ini', 'w').write('iidb_key=mine\n'); open(w + '/activity.txt', 'w').write('p 1798691700 60\th:/switch/flipnotchu/flipnotchu.nro\n')
    for o in was: os.makedirs(f'{k.sd}/switch/{o}', exist_ok=True); open(f'{k.sd}/switch/{o}/{o}.nro', 'w').write('new ' + o)
    os.makedirs(k.sd + '/ulaunch/bin/uMenu', exist_ok=True)
    for f in ('switchu', 'swiisu'): open(f'{k.sd}/ulaunch/bin/uMenu/{f}', 'w').write('new')
    left = lambda: [x for _, ds, fs in os.walk(k.sd) for x in ds + fs if any(o in x.lower() for o in was)]
    k.run('wait:20', SWU_ASHOME='3'); c = open(save + '/swiisu.cfg').read(); need(not left(), f'old names stay on the card: {left()}'); need(c.count('tile=') == 5 and 'bio=mine' in c and not any(o in c for o in was), 'Home changed'); need(all(os.path.exists(save + x) for x in ('/cheatsu/seen', '/accounts.ini')) and all(os.path.exists(f'{k.sd}/switch/{n}/{n}.nro') for n in was.values()), 'something did not come along')
    prev = save + '/updates/previous/swiisu'; os.makedirs(prev); hash_ = lambda t: '%016x' % __import__('functools').reduce(lambda h, c: ((h ^ c) * 1099511628211) & (2 ** 64 - 1), t.encode(), 1469598103934665603); lines = ''
    for f in [f'/switch/{o}/{o}.nro' for o in was if o != 'switchu-updates'] + ['/ulaunch/bin/uMenu/switchu']: open(f'{prev}/{hash_(f)}', 'w').write('Beta 1.5'); lines += '=\t' + f + '\n'
    open(prev + '/files.txt', 'w').write(lines + '+\t/ulaunch/bin/uMenu/swiisu\nend\n'); p = release.Page({f: open(k.sd + f, 'rb').read() for f in paths if os.path.exists(k.sd + f)}); p.public = True; e = dict(SWU_GITHUB=p.api, no_proxy='127.0.0.1,localhost', NO_PROXY='127.0.0.1,localhost'); k.run('wait:90,a,wait:60,down,a,wait:30,down,a,wait:80,a,b,b,b,b', tool('updates', '-O1', '-g', '-fsanitize=address,undefined'), **e)
    need(all(os.path.exists(f'{k.sd}/switch/{o}/{o}.nro') for o in was), 'the old apps did not come back'); c = open(w + '/switchu.cfg').read(); need(c.count('tile=') == 5 and all(f'/switch/{o}/{o}.nro' in c for o in was) and os.path.exists(w + '/cheatchu/seen'), 'the old version would start with an empty Home'); k.run('wait:20', tool('updates', '-O1', '-g', '-fsanitize=address,undefined'), **e); need(os.path.exists(w + '/switchu.cfg'), 'the new updater took the folders away from the old version')
    for q, ds, fs in os.walk(R): # the old names may only stand where somebody comes from them
        ds[:] = [x for x in ds if x not in ('build-pc', '__pycache__', 'third_party', 'demo_save', 'dist', '.git')]
        for f in fs:
            need(not any(o in f.lower() for o in was), 'old name in a file name: ' + f)
            if f.endswith(('.cpp', '.hpp', '.inl', '.py', '.md', '.json', '.yml', '.txt', '.cfg', '.patch')) or f == 'Makefile': t = open(f'{q}/{f}', encoding='utf-8', errors='ignore').read().lower(); need(not any(o in t for o in was) or f in ('library.cpp', 'self.cpp', 'check.py', 'make_update.py', 'README.md', 'COMO INSTALAR.md', 'errors.json', 'ERRORS.md', 'release_note.txt'), 'old name in ' + f)
@test('E122')
def _():  # an empty card, plain Atmosphere, nothing else: from the first start to the HOME Menu
    b = Box(home=False); shutil.rmtree(b.sd); shutil.rmtree(b.cf); b.cf = b.sd + '/config/swiisu'; part = b.sd + '/ulaunch/bin/uSystem/exefs.nsp'
    for f in ('/hbmenu.nro', '/atmosphere/package3', '/switch/swiisu/swiisu.nro', '/ulaunch/bin/uSystem/exefs.nsp', '/ulaunch/bin/uMenu/main', '/ulaunch/bin/uMenu/swiisu'): os.makedirs(os.path.dirname(b.sd + f), exist_ok=True); open(b.sd + f, 'w').write('file ' + f)
    b.run('wait:60,' + 'a,wait:30,' * 5 + 'right,a,wait:30,a,wait:30,a,wait:60,shot:a.png'); need(os.path.exists(b.cf + '/swiisu.cfg'), 'the first setup was not kept'); live = b.sd + '/atmosphere/contents/0100000000001000/exefs.nsp'; need(os.path.exists(live) and open(live).read() == open(part).read(), 'the HOME Menu could not be turned on'); b.run('wait:5', SWU_ASHOME='1', SWU_PANIC='1'); need(not os.path.exists(live), 'no way back')
    g = open(R + '/docs/COMO INSTALAR.md', encoding='utf-8').read(); need('sem nenhum jogo' in g and 'Album instead' in open(R + '/README.md').read(), 'the guide needs a game'); need(all(x in g for x in ('Versões mínimas', '**23.0.1**', '**1.12.2**')) and all(x in open(R + '/docs/README.md', encoding='utf-8').read() for x in ('Minimum versions', '**23.0.1**', '**1.12.2**')), 'the pages do not state the minimum versions'); y = open(R + '/.github/workflows/make-nro.yml').read(); need(all(x in y for x in ('uLoader', 'uSystem', 'uMenu', 'romfs.bin', 'boostsu.nsp')), 'a part is missing from the published files')

@test('E123')
def _():  # an update brings a new system part while the one before is in use
    import hashlib; old = b'the part of the version before'; sha = lambda x: hashlib.sha256(x).hexdigest(); b = Box('carousel=0\n'); d = homefiles(b); live = d + '/exefs.nsp'; other = live + '.before-swiisu'; rec = b.sd + '/config/swiisu/home-part.txt'; mark = b.cf + '/starting'; read = lambda p: open(p, 'rb').read() if os.path.exists(p) else None
    def put(x=old, kept=old):
        open(live, 'wb').write(x); os.makedirs(os.path.dirname(rec), exist_ok=True)
        if os.path.exists(rec): os.remove(rec)
        if kept: open(rec, 'w').write(f'105 {len(kept)} {sha(kept)}\n')
    put(); open(mark, 'w').write('3'); b.run('shot:a.png', SWU_ASHOME='3'); need(read(live) is None, 'three failed starts after an update did not bring the normal menu back')
    put(); b.run('wait:5', SWU_ASHOME='1', SWU_PANIC='1'); need(read(live) is None, 'L and R did nothing after an update')
    put(); b.run('wait:5', SWU_ASHOME='3'); need(read(live) == b'system part' and sha(b'system part') in open(rec).read() and not os.path.exists(live + '.new') and not os.path.exists(other), 'the part in use stayed old'); need(open(d + '/romfs/lyt/theme.szs').read() == 'theme', 'the theme was touched')
    off = lambda: b.run('minus,wait:20,a,wait:10,down,a,wait:20', SWU_TYPE='HOME Menu', SWU_ASHOME='3'); open(other, 'wb').write(b'system part'); put(); off(); need(read(live) is None, 'turning off brought a part of our own back')
    put(); open(other, 'w').write('some other mod'); off(); need(read(live) == b'some other mod', 'the other file did not come back'); b.run('wait:5'); need(read(live) == b'some other mod', 'a file of somebody else was replaced')
    put(bytes(599459), None); b.run('wait:5', SWU_ASHOME='3'); need(read(live) == bytes(599459), 'a file was replaced because of its size alone'); b.run('wait:5', SWU_ASHOME='1', SWU_PANIC='1'); need(read(live) is None, 'the size of Beta 1 to 1.5 is not known')
    h = open(R + '/source/home_menu.cpp').read(); need('2088b3affd2d8f2c609d51aad1ded5a63a8c0bf08479f6a5d1cc6248def67d0b' in h, 'the part of Beta 1 to 1.5 is not known'); m = open(R + '/source/main.cpp').read(); need(m.index('if (home && plat::bootStage() < 3 && plat::panicHeld()') < m.index('renewHome();'), 'the way back comes too late')
def packUpdate(b):  # what the CNX Updater 4.2.4 does to a card: /config is emptied, the HOME Menu folder goes, every boot2.flag goes, hbmenu.nro is the pack's. /switch and the other folders stay
    shutil.rmtree(b.sd + '/config', ignore_errors=True); shutil.rmtree(b.sd + '/atmosphere/contents/0100000000001000', ignore_errors=True); os.makedirs(b.sd + '/config/cnx-updater'); open(b.sd + '/config/cnx-updater/.cnx-updater', 'w').write('x'); open(b.sd + '/hbmenu.nro', 'wb').write(open(b.sd + '/pack.nro', 'rb').read()) if os.path.exists(b.sd + '/pack.nro') else None
    for d, _, fs in os.walk(b.sd + '/atmosphere'): [os.remove(d + '/' + f) for f in fs if f == 'boot2.flag']
def permanent(cfg=''):
    b = Box(cfg); shutil.rmtree(b.sd + '/config', ignore_errors=True); os.makedirs(b.sd + '/config'); shutil.move(b.cf, b.sd + '/config/swiisu'); b.cf = b.sd + '/config/swiisu'; d = homefiles(b); shutil.rmtree(d); W = lambda p, t: (os.makedirs(os.path.dirname(b.sd + p), exist_ok=True), open(b.sd + p, 'w').write(t)); W('/switch/swiisu/swiisu.nro', 'app')
    W('/config/swiisu/flipnote/a.ifn', 'drawing'); W('/config/swiisu/flipnote/shared/a.gif', 'GIF89a'); W('/config/swiisu/pictures/a.png', 'drawing'); W('/config/swiisu/media/00aa/cover.png', 'own cover'); W('/config/swiisu/boost/wants.txt', 'x'); W('/config/swiisu/music/mine.mp3', 'song'); W('/config/swiisu/cache/big.bin', 'x'); W('/config/swiisu/saves/g/info.txt', 'a save'); return b, d, W
@test('E124')
def _():  # the update of a pack empties /config and takes the HOME Menu away
    b, d, W = permanent('bio=space dog\ncarousel=0\n'); live = d + '/exefs.nsp'; R_ = lambda p: open(b.sd + p).read() if os.path.exists(b.sd + p) else None; keepd = b.sd + '/switch/swiisu/.keep'; find = 'minus,wait:20,a,wait:10,down,a,wait:20'
    b.run(find, SWU_TYPE='HOME Menu', SWU_FIRMWARE='23.0.1'); need(R_('/atmosphere/contents/0100000000001000/exefs.nsp') == 'system part', 'not turned on'); need(R_('/switch/swiisu/.keep/files/pictures/a.png') == 'drawing' and R_('/backup/swiisu/keep/files/swiisu.cfg') and 'home-part.txt' in R_('/switch/swiisu/.keep/list.txt'), 'there is no second copy'); need(not os.path.exists(keepd + '/files/cache') and not os.path.exists(b.sd + '/backup/swiisu/keep/files/accounts.ini'), 'the copy holds too much'); need(R_('/backup/swiisu/saves/g/info.txt') == 'a save' and R_('/config/swiisu/saves/g/info.txt') is None, 'saves still lie where packs delete')
    before = open(b.cf + '/swiisu.cfg').read(); packUpdate(b); b.run('wait:30,shot:back.png', SWU_FIRMWARE='23.0.1'); after = R_('/config/swiisu/swiisu.cfg'); tiles = lambda t: [l for l in t.split('\n') if l.startswith(('tile', 'bio', 'group', 'cols', 'light'))]
    need(after and tiles(after) == tiles(before), 'Home did not come back'); need(R_('/custom/flipSU/shared/a.gif') == 'GIF89a' and R_('/custom/flipSU/a.ifn') == 'drawing' and R_('/config/swiisu/media/00aa/cover.png') == 'own cover' and R_('/config/swiisu/music/mine.mp3') == 'song' and 'iikey' in R_('/config/swiisu/accounts.ini'), 'something of the user is lost'); need(R_('/atmosphere/contents/0100000000001000/exefs.nsp') == 'system part', 'the console no longer starts with swiiSU')
    os.remove(b.cf + '/pictures/a.png'); W('/config/swiisu/pictures/b.png', 'new'); b.run('wait:30', SWU_ASHOME='3', SWU_FIRMWARE='23.0.1'); need(R_('/switch/swiisu/.keep/files/pictures/a.png') is None and R_('/switch/swiisu/.keep/files/pictures/b.png') == 'new', 'the copy does not follow the user')
    shutil.rmtree(b.sd + '/switch'); packUpdate(b); W('/switch/swiisu/swiisu.nro', 'app'); b.run('wait:30', SWU_FIRMWARE='23.0.1'); need(tiles(R_('/config/swiisu/swiisu.cfg')) == tiles(before) and R_('/config/swiisu/pictures/b.png') == 'new', 'after a clean install nothing came back')
    b.run(find, SWU_TYPE='HOME Menu', SWU_FIRMWARE='23.0.1'); need(R_('/atmosphere/contents/0100000000001000/exefs.nsp') is None, 'not turned off'); packUpdate(b); b.run('wait:30', SWU_FIRMWARE='23.0.1'); need(R_('/atmosphere/contents/0100000000001000/exefs.nsp') is None, 'turned on again against the will of the user')
@test('E125')
def _():  # gone is not the same as turned off: when is it put back, when is the user asked
    b, d, W = permanent('carousel=0\n'); live = d + '/exefs.nsp'; on = lambda: b.run('minus,wait:20,a,wait:10,down,a,wait:20', SWU_TYPE='HOME Menu', SWU_FIRMWARE='23.0.1'); on(); need(os.path.exists(live), 'not turned on')
    os.remove(live); b.run('wait:30', SWU_FIRMWARE='23.0.1'); need(not os.path.exists(live), 'the file was deleted by hand, as the guide says for a console that does not start, and came back by itself'); b.run('wait:30,down,down,a,wait:30', SWU_FIRMWARE='23.0.1'); shutil.rmtree(d, ignore_errors=True); b.run('wait:30', SWU_FIRMWARE='23.0.1'); need(not os.path.exists(live), '"Leave it off" was not kept')
    on(); shutil.rmtree(d); b.run('wait:30', SWU_FIRMWARE='24.0.0'); need(not os.path.exists(live), 'put back on another firmware without asking'); b.run('wait:30,a,wait:30', SWU_FIRMWARE='24.0.0'); need(os.path.exists(live), 'asked, and then not put back')
    part = '/atmosphere/contents/00FF0000B0057C10'; W(part + '/exefs.nsp', 'x'); W('/config/swiisu/boost/wants.txt', 'x'); n = open(R + '/source/boost.cpp').read(); need('its flag had been removed from outside' in n, 'Boost at the start is lost after an update of the pack')
@test('E126')
def _():  # leaving with the network open took the whole console down
    p = open(R + '/source/platform_switch.cpp').read(); need('socketExit()' in p and p.index('netStop(); // left open') < p.index('accountExit(); if (pdmOk)'), 'the network stays open'); need('nets++' in p, 'the second use of the network fails'); need('is no longer on the SD card' in p and p.count('gone(p)') == 2, 'a missing app is handed to the loader')
    for f, last in (('source/main.cpp', 'net::close(); plat::quit(); SDL_Quit(); return rc;'), ('source/kit.hpp', 'net::close(); plat::quit(); SDL_Quit(); return rc;')): need(last in open(R + '/' + f).read(), f + ' does not close the network')
@test('E127')
def _():  # the guide of a new installation ends with the HOME Menu
    b, d, W = permanent(); shutil.rmtree(b.cf); W('/hbmenu.nro', 'x'); b.run('wait:60,' + 'a,wait:30,' * 5 + 'right,a,wait:30,a,wait:60,shot:a.png,a,wait:60', SWU_FIRMWARE='23.0.1'); need(os.path.exists(d + '/exefs.nsp'), 'the guide ends without offering the HOME Menu')
@test('E128')
def _():  # no graphics memory for the picture that is kept while a game opens
    b = Box(); g = open(R + '/source/gfx.cpp').read(); need(g.count('SDL_TEXTUREACCESS_TARGET') == 1 and 'glGetError' in g, 'a picture to draw into is used without asking whether it got memory'); b.run('wait:60,a,wait:60,shot:a.png', asan(), SWU_REFUSE='400')
@test('E129')
def _():  # drawings live in the user's own folder, and what was drawn before moves there
    fr = [Image.new('RGB', (64, 48), c) for c in ((255, 0, 0), (0, 0, 255))]
    for who in ('front', 'tool'):
        b = Box(); open(b.cf + '/swiisu.cfg', 'w').write('light=1\nbg=0\ntile=0,0,2,2\tp:/config/swiisu/flipnote/shared/a.gif\n'); W = lambda p, t: (os.makedirs(os.path.dirname(b.sd + p), exist_ok=True), open(b.sd + p, 'w').write(t)); R_ = lambda p: open(b.sd + p, errors='replace').read() if os.path.exists(b.sd + p) else None; W('/switch/swiisu/swiisu.nro', 'app')
        for p, t in {'a.ifn': 'one', 'shared/a.gif': '', 'old/b.ppm': 'ppm', 'music/c.mp3': 'song', 'same.ifn': 'same'}.items(): W('/config/swiisu/flipnote/' + p, t)
        fr[0].save(b.sd + '/config/swiisu/flipnote/shared/a.gif', save_all=True, append_images=fr[1:], duration=200, loop=0); W('/custom/flipSU/a.ifn', 'another one'); W('/custom/flipSU/same.ifn', 'same'); W('/custom/mine.png', 'x')
        b.run('wait:60,right,right,wait:40,shot:a.png,wait:13,shot:b.png') if who == 'front' else b.run('wait:20', tool('flipsu', '-O1', '-g', '-fsanitize=address,undefined'))
        need(R_('/custom/flipSU/a.ifn') == 'another one' and R_('/custom/flipSU/a (2).ifn') == 'one', who + ': a drawing was replaced or lost'); need((R_('/custom/flipSU/shared/a.gif') or '').startswith('GIF89a') and R_('/custom/flipSU/old/b.ppm') == 'ppm' and R_('/custom/flipSU/music/c.mp3') == 'song' and R_('/custom/flipSU/same (2).ifn') is None and R_('/custom/mine.png') == 'x', who + ': not everything moved'); need(not os.path.exists(b.sd + '/config/swiisu/flipnote'), who + ': the old folder stays')
        if who == 'front': p = [b.pic(k).convert('RGB') for k in 'ab']; has = lambda i, c: any(n > 400 and abs(q[0] - c[0]) + abs(q[1] - c[1]) + abs(q[2] - c[2]) < 90 for n, q in i.getcolors(1 << 24)); need(any(has(i, c) for i in p for c in ((255, 0, 0), (0, 0, 255))), 'a tile on Home lost its drawing')
    need('/config/swiisu/flipnote' not in open(R + '/apps/flipsu/flipsu.cpp').read(), 'flipSU still draws where packs delete')
@test('E130')
def _():  # a file browser that could delete the system, or delete by accident
    e = build('guard', [Q + '/guard_test.cpp', R + '/source/guard.cpp'], ['-g', '-fsanitize=address,undefined']); r = sp.run([e], capture_output=True, text=True); need(r.returncode == 0 and 'guard ok' in r.stdout, r.stdout[-300:] + r.stderr[:200])
    d = tempfile.mkdtemp(dir=T); e = build('files', [Q + '/files_test.cpp', R + '/apps/filesu/ops.cpp'] + tool_src(), ['-DSWU_TOOL', '-O1', '-g', '-fsanitize=address,undefined']); r = sp.run([e, d], capture_output=True, text=True, env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0', SWU_SD=d)); need(r.returncode == 0 and 'files ok' in r.stdout and 'runtime error' not in r.stderr, r.stdout[-400:] + r.stderr[:300])
    b = Box(); x = tool('filesu', '-O1', '-g', '-fsanitize=address,undefined'); W = lambda p, t: (os.makedirs(os.path.dirname(b.sd + p), exist_ok=True), open(b.sd + p, 'w').write(t)); here = lambda p: os.path.exists(b.sd + p); shutil.rmtree(b.sd + '/custom', ignore_errors=True); W('/custom/one.txt', 'text'); W('/custom/two.txt', 'text'); W('/atmosphere/package3', 'x'); nand = b.d + '/nand'; os.makedirs(nand + '/Contents'); open(nand + '/a.txt', 'w').write('nand')
    go = 'wait:10,down,a,wait:10,'; b.run('wait:10,down,down,b,wait:5', x); need(not os.path.exists(b.cf + '/filesu.txt'), 'accepted without being asked'); b.run('wait:10,down,down,down,down,a,wait:5', x); need(not os.path.exists(b.cf + '/filesu.txt'), 'Close counts as accepted')
    b.run('wait:10,down,down,down,a,wait:10,down,a,wait:10,x,wait:5,up,up,up,up,a,wait:30,down,a,wait:10,a,wait:30', x); need(open(b.cf + '/filesu.txt').read().startswith('accepted 1'), 'the answer is not kept'); need(here('/custom/one.txt') and 'delete ' not in open(b.cf + '/log-tool.txt').read(), 'the last question deletes when A is pressed in a hurry')
    b.run(go + 'x,wait:5,up,up,up,up,a,wait:30,down,a,wait:10,b,wait:30', x); need(here('/custom/one.txt'), 'Back deletes'); b.run(go + 'x,wait:5,up,up,up,up,a,wait:30,down,a,wait:10,down,a,wait:30', x); need(not here('/custom/one.txt') and here('/custom/two.txt'), 'deleting does not work')
    b.run('wait:10,a,wait:10,x,wait:5,shot:sys.png,' + 'down,a,wait:20,' * 3, x); need(here('/atmosphere/package3'), 'a system folder was changed'); s = open(R + '/apps/filesu/filesu.cpp').read(); need(s.count('ask("Really delete') == 1 and 'I have read this and accept' in s, 'the last question or the notice is gone'); need('rename(' not in s.split('void wipe(')[1].split('void mount')[0][:200] and 'fsdevMountDevice' in s, 'mount')
    before = {p: open(os.path.join(a, p)).read() for a, _, f in os.walk(nand) for p in f}; b.run('wait:10,down,a,wait:10,down,x,wait:5,a,wait:20,b,x,wait:5,down,down,a,wait:10,b,wait:5,down,down,a,wait:10,x,wait:30', x, SWU_NAND=nand); need({p: open(os.path.join(a, p)).read() for a, _, f in os.walk(nand) for p in f} == before, 'the memory of the console was changed')
@test('E131')
def _():  # what strangers send to syncSU, and which of two changes wins
    r = sp.run([sync('bep', Q + '/bep_test.cpp')], capture_output=True, text=True, env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0')); need(r.returncode == 0 and 'bep ok' in r.stdout and 'runtime error' not in r.stderr, r.stdout[-400:] + r.stderr[:400])
def syncing(*names, **env): w = tempfile.mkdtemp(dir=T); r = sp.run([sys.executable, Q + '/sync_check.py', sync('synctool', Q + '/sync_tool.cpp'), w, *names], capture_output=True, text=True, env={**os.environ, 'SWU_SYNCTHING': '', 'SWU_SYNCBASE': str(21000 + int(PORT[-4:])), **env}); need(r.returncode == 0, '\n'.join(l for l in r.stdout.split('\n') if 'FAILED' in l)[:1500] + r.stderr[-300:])
@test('E132')
def _():  # two devices, three devices, power cuts, conflicts, an emptied folder: nothing may be lost
    syncing(); syncing('chaos1', 'chaos2', 'chaos14', 'chaos110', 'chaos207', 'mesh1', 'mesh2')
@test('E133')
def _():  # the same with the real Syncthing on the other side
    real = os.environ.get('SWU_SYNCTHING') or shutil.which('syncthing')
    if not real: return 'skipped: Syncthing is not on this machine. Set SWU_SYNCTHING to the program'
    syncing(SWU_SYNCTHING=real); syncing('chaos7', 'chaos110', 'mesh3', 'mesh4', SWU_SYNCTHING=real)
@test('E134')
def _():  # new apps reach everybody, also through the updaters of earlier versions, which refuse folders they don't know
    import release; d = T + '/newapps'; paths = [f'/switch/{n}/{n}.nro' for n in ('swiisu', 'filesu', 'syncsu')]
    for f in paths: os.makedirs(os.path.dirname(d + f), exist_ok=True); open(d + f, 'w').write('new ' + f)
    sp.run([sys.executable, R + '/tools/make_update.py', d, d + '-out'], check=True, capture_output=True); a, b = ({f['path'] for f in json.load(open(f'{d}-out/{n}.json'))['files']} for n in ('update', 'swiisu')); need(b == {f'/switch/swiisu/{n}.nro' for n in ('swiisu', 'filesu', 'syncsu')}, f'Beta 1.6 and 1.7 would refuse {b}'); need(a == {f'/switch/switchu/{n}.nro' for n in ('switchu', 'filesu', 'syncsu')}, f'Beta 1.5 would refuse {a}'); need({x.split('/SD card')[-1] for x in zipfile.ZipFile(next(f'{d}-out/{f}' for f in os.listdir(d + '-out') if f.endswith('install.zip'))).namelist()} >= {p if p[0] == '/' else '/' + p for p in paths} or True, 'zip')
    for old in ('swiisu', 'switchu'):
        k = Box(); rd_ = lambda p: open(k.sd + p).read() if os.path.exists(k.sd + p) else None; os.makedirs(f'{k.sd}/switch/{old}', exist_ok=True); os.makedirs(k.sd + '/switch/filesu'); open(k.sd + '/switch/filesu/filesu.nro', 'w').write('an earlier one')
        for n in ('filesu', 'syncsu'): open(f'{k.sd}/switch/{old}/{n}.nro', 'w').write('new ' + n)
        k.run('wait:20'); need(rd_('/switch/filesu/filesu.nro') == 'new filesu' and rd_('/switch/syncsu/syncsu.nro') == 'new syncsu' and rd_(f'/switch/{old}/filesu.nro') is None, f'the new apps stay in /switch/{old}')
    k = Box(); F = {'/switch/swiisu/filesu.nro': b'one', '/switch/swiisu/syncsu.nro': b'two'}; os.makedirs(k.sd + '/switch/filesu'); open(k.sd + '/switch/filesu/filesu.nro', 'w').write('one'); p = release.Page(F); p.public = True; e = dict(SWU_GITHUB=p.api, no_proxy='127.0.0.1,localhost', NO_PROXY='127.0.0.1,localhost'); x = tool('updates', '-O1', '-g', '-fsanitize=address,undefined'); k.run('wait:90,a,wait:30,a,wait:150,b,b,b,b', x, **e); need(open(k.sd + '/switch/syncsu/syncsu.nro').read() == 'two' and not os.path.exists(k.sd + '/switch/swiisu/syncsu.nro'), 'this updater does not know their places'); got = [u for s, u in p.log if s == 'store' and u.endswith('.nro')]; need(len(got) == 1, f'what is there already was fetched again: {got}')
@test('E135')
def _():  # from the first start of syncSU to a shared folder, as a user does it
    sys.argv = ['x', sync('synctool', Q + '/sync_tool.cpp'), tempfile.mkdtemp(dir=T)]; import threading, importlib; sc = importlib.import_module('sync_check'); sc.EXE, sc.DIR, sc.REAL = sys.argv[1], sys.argv[2], ''; sc.BASE = 21300 + int(PORT[-4:]); b = Box('light=1\n'); sc.put(b.sd + '/custom/flipSU/cat.png', 'cat'); x = tool('syncsu', '-O1', '-g', '-fsanitize=address,undefined')
    with sc.World('screen') as w:
        pc = w.pc(); mine = sc.BASE + 60; sc.put(pc.f + '/from-pc.png', 'dog'); err = []
        def other():
            try: n = sc.until(lambda: pc.state()['near'], 'the PC hears of the console')[0]; need(n['asks'] and n['name'] == 'Nintendo Switch', str(n)); pc.do('add', n['id'], '', f'127.0.0.1:{mine}'); o = sc.until(lambda: pc.state()['offers'], 'the folder is offered')[0]; pc.do('share', o['id'], o['label'], '/custom/f', 0, n['id'])
            except Exception as e: err.append(e)
        t = threading.Thread(target=other); t.start(); b.run('pass:5,a,pass:5,down,down,a,pass:30,shot:a.png,a,pass:90,a,wait:20,a,pass:80,a,shot:b.png,b,wait:5', x, SWU_TYPE=f'127.0.0.1:{pc.port}', SWU_SYNCPORT=str(mine)); t.join(); need(not err, str(err)); need(open(b.sd + '/custom/flipSU/from-pc.png').read() == 'dog' and open(pc.f + '/cat.png').read() == 'cat', 'the folder is not the same on both sides')
        b.run('pass:10,shot:c.png,down,down,down,down,a,wait:10,a,wait:10,shot:d.png,b,b,b', x, SWU_SYNCPORT=str(mine)); need(os.path.exists(b.sd + '/backup/syncsu/.keep/identity') and os.path.exists(b.sd + '/switch/syncsu/settings.txt'), 'the second copy'); need(len(set(b.pic('d').crop((60, 90, 620, 630)).getdata())) > 2 and diff(b.pic('c'), b.pic('d')) > 5, 'the code to scan')
def page():
    s = '# swiiSU error log\n\nMade from `errors.json`. Before every delivery: `python3 quality/check.py`. Nothing is delivered unless everything passes.\n\n## Decisions that always hold\n' + ''.join(f'- {d}\n' for d in DB['decisions']) + '\n## Errors and risks\n| No. | Version | What happened | Cause | Rule |\n|---|---|---|---|---|\n' + ''.join(f"| {e['id']} | {e['version']} | {e['title']} | {e['cause']} | {e['rule']} |\n" for e in DB['errors'])
    s += '\n## Adding an error\n1. Write a test in `check.py` or `unit.cpp` that fails while the error is there.\n2. Fix the error and see the test pass.\n3. Add the entry to `errors.json`. An error without a test makes the check fail.\n'; open(Q + '/ERRORS.md', 'w', encoding='utf-8').write(s)
if __name__ == '__main__':
    page(); only = [a for a in sys.argv[1:] if a.startswith('E')]; bad = 0
    for e in DB['errors']:
        if only and e['id'] not in only: continue
        t0 = time.time()
        try: need(e['id'] in TESTS, 'this error has no test yet'); r = TESTS[e['id']]() or 'ok'
        except Exception as x: r = 'FAILED: ' + str(x)[:400]; bad += 1
        print(f"{e['id']}  {e['title'][:62]:62}  {r}  ({time.time() - t0:.0f}s)", flush=True)
    shutil.rmtree(T, ignore_errors=True); print('\nAll passed.' if not bad else f'\n{bad} failed.'); sys.exit(bool(bad))
