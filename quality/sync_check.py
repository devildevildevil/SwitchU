"""syncSU at work, without its screen: python3 quality/sync_check.py <program made from sync_tool.cpp> <folder to work in> [names of tests]
With SWU_SYNCTHING=<the program syncthing> the other side is the real one, as it runs on PCs and servers; without it, a second syncSU."""
import hashlib, json, os, random, re, shutil, subprocess as sp, sys, time, urllib.request
REAL = os.environ.get('SWU_SYNCTHING', ''); BASE = int(os.environ.get('SWU_SYNCBASE', '23100'))
def put(p, b, t=None):
    os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'wb').write(b if isinstance(b, bytes) else b.encode())
    if t: os.utime(p, (t, t))
def rd(p): return open(p, encoding='utf-8', errors='replace').read()
def tree(d):
    o = {}
    for r, ds, fs in os.walk(d):
        ds[:] = [x for x in ds if x not in ('.stfolder', '.stversions')]; o.update({os.path.relpath(r + '/' + x, d): 'dir' for x in ds})
        for x in fs:
            if x.startswith('.syncthing.'): continue
            try: o[os.path.relpath(r + '/' + x, d)] = hashlib.md5(open(r + '/' + x, 'rb').read()).hexdigest()
            except OSError: pass
    return o
def diff(a, b): A, B = tree(a), tree(b); return {k: (A.get(k), B.get(k)) for k in set(A) | set(B) if A.get(k) != B.get(k)}
def until(f, why, t=60):
    e = time.time() + t; last = None
    while time.time() < e:
        try:
            last = f()
            if last: return last
        except (AssertionError, KeyError, StopIteration, TypeError, OSError) as x: last = x
        time.sleep(.25)
    raise AssertionError(f'{why}: {last}')
class Su:  # a console, or a PC that runs the same
    n = 0
    def __init__(s, root, name):
        Su.n = Su.n % 36 + 1; s.port = BASE + Su.n; s.d = f'{root}/{name}'; s.card = s.d + '/card'; s.f = s.card + '/custom/f'; os.makedirs(s.card + '/switch'); os.makedirs(s.card + '/custom'); s.start()
    def start(s):
        s.p = sp.Popen([EXE, s.card, s.card + '/switch/syncsu', str(s.port), str(BASE + 90)], stdin=sp.PIPE, stdout=sp.PIPE, stderr=open(s.d + '/err.txt', 'a'), text=True, env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0', SWU_SD=s.card, SWU_SAVE=s.d + '/cfg')); s.id = json.loads(s.p.stdout.readline())['me']
    def do(s, c, *a): s.p.stdin.write(c + ' ' + '|'.join(str(x) for x in a) + '\n'); s.p.stdin.flush()
    def state(s): s.do('state'); return json.loads(s.p.stdout.readline())
    def folder(s): return next(f for f in s.state()['folders'] if f['id'] == 'ff')
    def look(s): s.do('look')
    def quiet(s): return s.folder()['done']
    def on(s): return s.state()['devices'][0]['on']
    def knows(s, o): s.do('add', o.id, o.__class__.__name__, f'127.0.0.1:{o.port}')
    def share(s, *o, mode=0): s.do('share', 'ff', 'F', '/custom/f', mode, *[x.id for x in o])
    def hold(s, yes): s.do('pause', 'ff', int(yes))
    def quit(s): s.do('quit'); s.p.wait(30); e = open(s.d + '/err.txt').read(); assert s.p.returncode == 0 and 'ERROR' not in e and 'runtime error' not in e, (s.p.returncode, e[:2500])
    def kill(s): s.p.kill(); s.p.wait()
class St:  # the real Syncthing
    def __init__(s, root, name):
        Su.n = Su.n % 36 + 1; s.port = BASE + Su.n; s.gui = s.port + 40; s.home = f'{root}/{name}'; s.f = s.home + '/f'; os.makedirs(s.f); [os.path.exists(s.home + '/config.xml') or sp.run([REAL, 'generate', '--home=' + s.home, x], capture_output=True) for x in ('--no-port-probing', '--no-default-folder')]; x = rd(s.home + '/config.xml'); s.key = re.search('<apikey>([^<]+)', x)[1]; s.id = re.search('<device id="([^"]+)"', x)[1]; x = x.replace('127.0.0.1:8384', f'127.0.0.1:{s.gui}').replace('<listenAddress>default', f'<listenAddress>tcp://0.0.0.0:{s.port}')
        for k, v in dict(globalAnnounceEnabled='false', localAnnounceEnabled='false', relaysEnabled='false', natEnabled='false', crashReportingEnabled='false', urAccepted='-1', startBrowser='false', reconnectionIntervalS='3', autoUpgradeIntervalH='0').items(): x = re.sub(f'<{k}>[^<]*', f'<{k}>{v}', x)
        open(s.home + '/config.xml', 'w').write(x); s.start()
    def start(s): s.p = sp.Popen([REAL, 'serve', '--home=' + s.home, '--no-browser', '--no-restart', '--no-upgrade'], stdout=open(s.home + '/log.txt', 'a'), stderr=sp.STDOUT); until(lambda: s.ask('GET', 'system/ping'), 'Syncthing starts')
    def ask(s, m, p, d=None): r = urllib.request.Request(f'http://127.0.0.1:{s.gui}/rest/{p}', method=m, data=None if d is None else json.dumps(d).encode(), headers={'X-API-Key': s.key}); b = urllib.request.build_opener(urllib.request.ProxyHandler({})).open(r, timeout=20).read(); return json.loads(b) if b.strip()[:1] in (b'{', b'[') else b.decode()
    def look(s): s.ask('POST', 'db/scan?folder=ff')
    def quiet(s): x = s.ask('GET', 'db/status?folder=ff'); return x['state'] == 'idle' and not x['needTotalItems']
    def knows(s, o): s.ask('POST', 'config/devices', dict(deviceID=o.id, name=o.__class__.__name__, addresses=[f'tcp://127.0.0.1:{o.port}'])); s.other = o.id
    def share(s, *o, mode=0): s.ask('POST', 'config/folders', dict(id='ff', label='F', path=s.f, devices=[{'deviceID': x.id} for x in (s, *o)], rescanIntervalS=3600, fsWatcherEnabled=False))
    def hold(s, yes): s.ask('POST', f'system/{"pause" if yes else "resume"}?device={s.other}')
    def quit(s): s.p.terminate(); s.p.wait(30)
    kill = quit
class World:
    def __init__(s, name): s.root = f'{DIR}/{name}'; shutil.rmtree(s.root, ignore_errors=True); os.makedirs(s.root); s.all = []
    def pc(s, name='PC'): x = (St if REAL else Su)(s.root, name); s.all.append(x); return x
    def console(s): x = Su(s.root, 'console'); s.all.append(x); return x
    def pair(s, first=None, mode=0):
        a, c = s.pc(), s.console()
        if first: first(a.f, c.f)
        a.knows(c); c.knows(a); a.share(c); c.share(a, mode=mode); until(lambda: a.quiet() and c.quiet(), 'the first exchange'); return a, c, a.f, c.f
    def __enter__(s): return s
    def __exit__(s, t, v, b):
        for x in s.all:
            if t: x.p.kill()
            elif x.p.poll() is None: x.quit()
def settle(a, c, why, t=90):
    def same(): a.look(); c.look(); time.sleep(.6); return not diff(a.f, c.f) and a.quiet() and c.quiet()
    try: until(same, why, t)
    except AssertionError as e: raise AssertionError(f'{e} {list(diff(a.f, c.f).items())[:6]} {c.folder()}')
def kept(c): return [x for x in tree(c.card + '/backup/syncsu') if not x.startswith('.keep')]
TESTS = {}
def test(f): TESTS[f.__name__] = f; return f
@test
def change():  # new, changed and deleted, on either side; what others replace or delete is kept here
    with World('change') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + '/one.txt', 'first'), put(A + '/d/two.txt', 'zwei'), put(A + '/gone.txt', 'bye'), put(S + '/three.txt', 'drei'), put(S + '/empty.txt', '')]); settle(a, c, 'start'); put(A + '/one.txt', 'second version'); os.remove(A + '/gone.txt'); settle(a, c, 'changed on the PC'); k = kept(c); assert any('one~' in x for x in k) and any('gone~' in x for x in k), k
        put(S + '/three.txt', 'four now'); shutil.rmtree(S + '/d'); settle(a, c, 'changed here'); assert not os.path.exists(A + '/d') and rd(A + '/three.txt') == 'four now'; put(S + '/three.txt', 'four NOW'); time.sleep(3.2); settle(a, c, 'the same size in the same second'); assert rd(A + '/three.txt') == 'four NOW' and not c.folder()['conflicts']
        put(S + '/t1.sav', 'a' * 99); put(S + '/t2.sav', 'b' * 99); n = int(time.time()) - 500; [os.utime(S + f'/t{i}.sav', (n, n)) for i in (1, 2)]; settle(a, c, 'two alike'); os.rename(S + '/t2.sav', S + '/t1.sav'); settle(a, c, 'one moved over the other, with the same size and time'); assert rd(A + '/t1.sav') == 'b' * 99
@test
def move():  # a file that only moved is not copied, and not fetched again
    with World('move') as w: a, c, A, S = w.pair(lambda A, S: [put(A + f'/roms/g{i}.bin', os.urandom(900_000)) for i in range(4)]); settle(a, c, 'start'); os.rename(A + '/roms', A + '/games'); os.rename(A + '/games/g1.bin', A + '/games/G1.bin'); settle(a, c, 'moved'); os.rename(S + '/games', S + '/x'); settle(a, c, 'moved here'); assert not any('.bin' in x for x in kept(c)), kept(c)
@test
def conflict():  # changed on both sides without knowing of each other: nothing is lost
    with World('conflict') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + f'/{x}.txt', 'base') for x in ('n', 'm', 'k', 'l', 'same')] + [put(A + '/thing/in.txt', 'in')]); settle(a, c, 'start'); time.sleep(3.2); settle(a, c, 'start'); a.hold(True); until(lambda: not c.folder()['done'], 'apart'); n = int(time.time())
        put(A + '/n.txt', 'PC is newer', n); put(S + '/n.txt', 'console is older', n - 50); put(A + '/m.txt', 'PC is older', n - 50); put(S + '/m.txt', 'console is newer', n); os.remove(A + '/k.txt'); put(S + '/k.txt', 'changed here, deleted there', n - 30); os.remove(S + '/l.txt'); put(A + '/l.txt', 'deleted here, changed there', n + 30); put(A + '/same.txt', 'both the same', n - 9); put(S + '/same.txt', 'both the same', n - 5); shutil.rmtree(A + '/thing'); put(A + '/thing', 'a file now'); put(S + '/thing/more.txt', 'more')
        a.look(); c.look(); time.sleep(3); a.hold(False); settle(a, c, 'together again', 120); t = {rd(A + '/' + x) for x, v in tree(A).items() if v != 'dir'}; assert {'PC is newer', 'console is older', 'PC is older', 'console is newer', 'changed here, deleted there', 'deleted here, changed there', 'both the same', 'more'} <= t, t; assert rd(A + '/n.txt') == 'PC is newer' and rd(A + '/m.txt') == 'console is newer' and sum('same' in x for x in tree(A)) == 1
@test
def shapes():  # a file on one side, a folder with something in it on the other, under the same name; whoever is newer
    for late in (0, 1):
        with World('shapes') as w:
            a, c, A, S = w.pair(lambda A, S: [put(A + '/q.txt', 'q')]); settle(a, c, 'start'); a.hold(True); until(lambda: not c.folder()['done'], 'apart'); put(S + '/one', 'a file here'); put(A + '/two', 'a file there'); time.sleep(1.2)
            for x in (0, 1): (put(A + '/one/in.txt', 'inside one'), a.look()) if x == late else (put(S + '/two/in.txt', 'inside two'), put(S + '/one', 'a newer file here'), c.look()); time.sleep(2.2)
            c.look(); time.sleep(2); a.hold(False); settle(a, c, 'both can go on', 100); t = {rd(A + '/' + x) for x, v in tree(A).items() if v != 'dir'}; assert {'inside one', 'inside two', 'a newer file here', 'a file there'} <= t, (t, tree(A))
@test
def power():  # the power goes again and again
    random.seed(5)
    with World('power') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + '/old.bin', os.urandom(6_000_000)), put(A + '/a.txt', 'x')]); settle(a, c, 'start'); put(A + '/big.bin', os.urandom(25_000_000)); put(A + '/old.bin', os.urandom(6_000_000)); [put(A + f'/many/{i}.txt', str(i) * i) for i in range(150)]; a.look()
        for _ in range(10): time.sleep(random.random()); c.kill(); c.start()
        settle(a, c, 'after ten power cuts', 120); f = tree(A); assert len(f) == 154 and not any('conflict' in x for x in f), len(f); assert not os.listdir(c.card + '/switch/syncsu/parts')
        put(c.card + '/switch/syncsu/parts/p', 'complete'); os.rename(S + '/a.txt', c.card + '/aside'); put(c.card + '/switch/syncsu/swap', f'{S}/a.txt\n{c.card}/switch/syncsu/parts/p\n'); c.kill(); c.start(); until(lambda: os.path.exists(S + '/a.txt'), 'the exchange is finished'); assert rd(S + '/a.txt') == 'complete'; settle(a, c, 'after the cut in the middle of an exchange'); assert os.path.exists(A + '/a.txt')
@test
def doubt():  # something else emptied the folder: nothing is deleted elsewhere
    with World('doubt') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + f'/{i}.txt', f'file {i}') for i in range(20)]); settle(a, c, 'start'); [os.remove(S + f'/{i}.txt') for i in range(15)]; c.look(); until(lambda: c.folder()['trouble'] == 2, 'it asks'); time.sleep(2); a.look(); assert len(tree(A)) == 20; c.do('decide', 'ff', 0); settle(a, c, 'back'); assert len(tree(S)) == 20
        c.kill(); shutil.rmtree(S); c.start(); until(lambda: c.folder()['trouble'] == 1, 'the folder is gone'); time.sleep(3); assert len(tree(A)) == 20; c.do('decide', 'ff', 0); settle(a, c, 'the folder is back'); assert len(tree(S)) == 20; [os.remove(S + f'/{i}.txt') for i in range(15)]; c.look(); until(lambda: c.folder()['trouble'] == 2, 'it asks again'); c.do('decide', 'ff', 1); settle(a, c, 'deleted everywhere'); assert len(tree(A)) == 5
@test
def server():  # PC and console never talk to each other, only to the server
    with World('server') as w:
        a, b, c = w.pc('PC'), w.pc('SERVER'), w.console(); put(a.f + '/from-pc.txt', 'pc'); put(c.f + '/from-console.txt', 'console'); a.knows(b); b.knows(a); b.knows(c); c.knows(b); a.share(b); b.share(a, c); o = until(lambda: c.state()['offers'], 'the server offers the folder'); assert o[0]['id'] == 'ff', o; c.share(b); settle(a, c, 'over the server'); assert set(tree(a.f)) == {'from-pc.txt', 'from-console.txt'}
        a.quit(); put(c.f + '/while-off.txt', 'hi'); os.remove(c.f + '/from-pc.txt'); c.look(); until(lambda: not diff(b.f, c.f), 'the server has it'); c.quit(); a.start(); until(lambda: not diff(a.f, b.f), 'the PC gets it while the console is off'); put(a.f + '/later.txt', 'later'); a.look(); until(lambda: not diff(a.f, b.f), 'the server again'); c.start(); settle(a, c, 'the console asks only the server')
@test
def names():  # what an SD card can't keep stays where it is, and is said
    if not REAL: return
    with World('names') as w:
        bad = ['a:b.txt', 'what?.txt', 'x|y', 'star*.bin', 'end.', 'space ', 'sub/back\\slash.txt']; a, c = w.pc(), w.console(); [put(a.f + '/' + x, x) for x in bad]; put(a.f + '/A\u00e7\u00e3o \u2615.txt', 'ok'); put(a.f + '/fine/deep/x.txt', 'ok'); put(a.f + '/Readme.txt', '1'); os.symlink('Readme.txt', a.f + '/link'); a.knows(c); c.knows(a); a.share(c); c.share(a); until(lambda: len(tree(c.f)) == 6, 'the good ones'); until(lambda: len(c.folder()['problems']) == len(bad) + 1, 'said for each')
        put(a.f + '/README.txt', '2'); a.look(); until(lambda: any('capitals' in p[1] for p in c.folder()['problems']), 'two names that differ in capitals'); assert rd(c.f + '/Readme.txt') == '1'; os.remove(a.f + '/Readme.txt'); a.look(); until(lambda: 'README.txt' in tree(c.f) and 'Readme.txt' not in tree(c.f), 'the twin takes over'); time.sleep(1); assert len(tree(a.f)) == len(bad) + 6, sorted(tree(a.f))
@test
def ways():  # only receive, only send
    with World('ways') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + f'/{i}.txt', f'file {i}') for i in range(12)], mode=2); until(lambda: not diff(A, S), 'start'); [os.remove(S + f'/{i}.txt') for i in range(8)]; put(S + '/9.txt', 'changed here'); put(S + '/new.txt', 'new here'); c.look(); until(lambda: c.folder()['missing'] == 9, 'nine differ'); time.sleep(2); a.look(); assert len(tree(A)) == 12 and rd(A + '/9.txt') == 'file 9'
        put(A + '/1.txt', 'one again'); put(A + '/9.txt', 'nine from the PC'); a.look(); until(lambda: rd(S + '/1.txt') == 'one again' and rd(S + '/9.txt') == 'nine from the PC', 'newer ones still come'); assert any('changed here' in rd(S + '/' + x) for x in tree(S) if 'conflict' in x), tree(S); c.do('again', 'ff'); until(lambda: all(rd(S + f'/{i}.txt') == rd(A + f'/{i}.txt') for i in range(12)), 'what was missing comes back'); assert 'new.txt' not in tree(A); c.do('mode', 'ff', 0); until(lambda: 'new.txt' in tree(A), 'both ways'); settle(a, c, 'both ways')
        c.do('mode', 'ff', 1); time.sleep(1); put(A + '/only-pc.txt', 'x'); put(A + '/1.txt', 'the PC changes'); a.look(); put(S + '/2.txt', 'console says'); c.look(); until(lambda: rd(A + '/2.txt') == 'console says', 'only send'); time.sleep(2); assert not os.path.exists(S + '/only-pc.txt') and rd(S + '/1.txt') == 'one again'
@test
def memory():  # its own folder is gone: name, devices and folders come back from the second copy, and nothing is deleted or doubled
    with World('memory') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + f'/{i}.txt', f'file {i}') for i in range(12)]); settle(a, c, 'start'); me = c.id; c.quit(); shutil.rmtree(c.card + '/switch/syncsu'); put(A + '/1.txt', 'newer on the PC'); put(A + '/new.txt', 'new'); a.look(); c.start(); assert c.id == me; settle(a, c, 'as before'); f = tree(A); assert len([x for x in f if 'conflict' not in x]) == 13 and not any('conflict' in x and not x.startswith('1.') for x in f) and rd(A + '/1.txt') == 'newer on the PC', f
        c.quit(); i = c.card + '/switch/syncsu/index'; n = i + '/' + os.listdir(i)[0]; b = open(n, 'rb').read(); open(n, 'wb').write(b[:len(b) * 2 // 3] + b'garbage' * 30); c.start(); settle(a, c, 'after a damaged list'); assert not {x for x in tree(A)} - set(f), tree(A)
@test
def strangers():  # whoever knocks without being invited gets nothing, and disturbs nobody
    import socket, ssl
    with World('strangers') as w:
        a, c, A, S = w.pair(lambda A, S: [put(A + '/x.txt', 'x')]); settle(a, c, 'start'); r = random.Random(3); keep = []
        for i in range(60):
            s = socket.create_connection(('127.0.0.1', c.port), 5); keep.append(s); s.settimeout(.3); k = i % 4
            try:
                if k == 0: s.sendall(r.randbytes(r.randrange(1, 4000)))
                elif k == 1: s.sendall(b'GET / HTTP/1.1\r\nHost: x\r\n\r\n')
                elif k == 2: x = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT); x.check_hostname = False; x.verify_mode = ssl.CERT_NONE; t = x.wrap_socket(s); t.sendall(b'\x2e\xa7\xd9\x0b\0\0'); assert not t.recv(100), 'an answer without a certificate'
            except (OSError, ssl.SSLError): pass
        u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); [u.sendto(r.choice([b'', b'\x2e\xa7\xd9\x0b']) + r.randbytes(r.randrange(1, 900)), ('127.0.0.1', BASE + 90)) for _ in range(300)]
        put(A + '/y.txt', 'y'); settle(a, c, 'still working'); [s.close() for s in keep]; z = Su(w.root, 'stranger'); w.all.append(z); z.knows(c); until(lambda: c.state()['near'] and c.state()['near'][0]['asks'], 'a device that is not known asks'); time.sleep(1); z.share(c); time.sleep(3); assert not z.state()['devices'][0]['on'] and z.state()['devices'][0]['waits'] and not c.state()['offers'] and not tree(z.f), z.state()
def chaos(seed, three=False):  # whatever comes to mind, with power cuts and pauses; in the end both must be the same
    R = random.Random(seed); words = ['a', 'b', 'Gr\u00f6\u00dfe', 'c d', 'save.sav', 'x.txt', 'roms', 'pic.png', '\u00e9']
    def act(D):
        t = tree(D); fs = [x for x, v in t.items() if v != 'dir']; ds = [''] + [x for x, v in t.items() if v == 'dir']; k = R.random(); two = lambda d: (d + '/' if d else '') + R.choice(words) + str(R.randrange(4))
        try:
            if k < .45 or not fs: n = two(R.choice(ds)); put(D + '/' + (n if R.random() > .3 or n.count('/') > 3 else two(n)), os.urandom(R.choice([0, 3, 1000, 200_000, 1_500_000])))
            elif k < .6: put(D + '/' + R.choice(fs), os.urandom(R.randrange(1, 300_000)))
            elif k < .75: os.remove(D + '/' + R.choice(fs))
            elif k < .9: os.rename(D + '/' + R.choice(fs), D + '/' + two(R.choice(ds)))
            else:
                x = R.choice(ds)
                if x and R.random() < .5: shutil.rmtree(D + '/' + x)
                elif x: os.rename(D + '/' + x, D + '/dir' + str(R.randrange(4)))
        except OSError: pass
    with World(f'chaos{seed}') as w:
        if three: # a server that talks to both, and both to each other
            b, a, c = w.pc('SERVER'), w.pc('PC'), w.console(); b.knows(a); a.knows(b); b.knows(c); a.knows(c); c.knows(a); c.knows(b); b.share(a, c); a.share(b, c); c.share(a, b); A, S = a.f, c.f; until(lambda: a.quiet() and b.quiet() and c.quiet(), 'the first exchange')
        else: a, c, A, S = w.pair(); b = None
        for _ in range(12):
            off = R.random() < .35
            if off: a.hold(True)
            for _ in range(R.randrange(1, 9)): act(b.f if b and R.random() < .3 else A if R.random() < .5 else S); time.sleep(R.random() * .15)
            [x.look() for x in (a, b, c) if x]; time.sleep(R.random() * 1.5)
            if R.random() < .35: c.kill(); c.start()
            if c.folder()['trouble'] == 2: c.do('decide', 'ff', R.randrange(2))
            if off: a.hold(False)
        def quiet():
            for x in (a, b, c):
                if isinstance(x, Su) and x.folder()['trouble'] == 2: x.do('decide', 'ff', 1)
            [x.look() for x in (a, b, c) if x]; time.sleep(1.5); return not diff(A, S) and not (b and diff(A, b.f)) and all(x.quiet() for x in (a, b, c) if x)
        try: until(quiet, f'chaos {seed}', 120)
        except AssertionError as e: raise AssertionError(f'{e} {list(diff(A, S).items())[:6]} {c.folder()} {c.state()["events"][:8]}')
if __name__ == '__main__':
    EXE, DIR = sys.argv[1:3]; only = sys.argv[3:]; bad = 0
    for n in only or TESTS:
        t = time.time()
        try: chaos(int(n[5:])) if n.startswith('chaos') else chaos(int(n[4:]), True) if n.startswith('mesh') else TESTS[n](); print(f'ok {n} {time.time() - t:.0f} s', flush=True)
        except Exception as e: bad += 1; print(f'FAILED {n}: {e!r}'[:1800], flush=True)
    sys.exit(bad)
