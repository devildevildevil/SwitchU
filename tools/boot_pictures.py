"""Puts SwitchU's pictures in the place of the two that a pack hides inside Atmosphere's package3: the full-screen one of the boot module
and the logo that is drawn while the system starts. Nothing else changes, and everything is checked before the file is written.
Usage: boot_pictures.py <package3> <new package3> [folder for before/after pictures]. Needs g++, rsvg-convert, Pillow."""
import hashlib, os, re, struct, subprocess as sp, sys, tempfile
from PIL import Image
R = os.path.dirname(os.path.abspath(__file__)); T = tempfile.mkdtemp()
def unblz(d):  # line by line what the kernel does (kern_k_initial_process_reader.cpp), in one buffer: a run is copied UPWARDS, so one that overlaps its own source turns to garbage
    cs, hs, add = struct.unpack('<III', d[-12:]); raw = d[:len(d) - cs]; o = bytearray(d[len(d) - cs:]) + bytearray(add); i, w = cs - hs, cs + add
    while w > 0:
        i -= 1; ctl = o[i]
        for _ in range(8):
            if ctl & 0x80:
                i -= 2; v = o[i] | o[i + 1] << 8; n = min((v >> 12) + 3, w); off = (v & 0xFFF) + 3; w -= n
                for k in range(n): o[w + k] = o[w + off + k]
            else: i -= 1; w -= 1; o[w] = o[i]
            ctl = ctl << 1 & 0xFF
            if not w: break
    return raw + bytes(o)
def blz(d, size):
    if not os.path.exists(T + '/blz'): sp.run(['g++', '-O2', '-std=c++17', R + '/blz.cpp', '-o', T + '/blz'], check=True)
    open(T + '/i', 'wb').write(d); r = sp.run([T + '/blz', T + '/i', T + '/o', str(size)], capture_output=True, text=True); assert r.returncode == 0, 'the new picture does not fit: ' + r.stdout; z = open(T + '/o', 'rb').read(); assert len(z) == size and unblz(z) == d, 'packing failed'; return z
def contents(p):
    assert p[:4] == b'PK31' and len(p) == 0x800000, 'this is not a package3 that is known'; r = {}
    for i in range(32):
        o, s, t = struct.unpack('<IIB', p[0x40 + 32 * i:0x49 + 32 * i]); n = p[0x50 + 32 * i:0x60 + 32 * i].split(b'\0')[0]
        if t == 0xCC: break
        r[n.decode()] = (o, s)
    return r
def change(p, name, pixels, find):
    at, size = contents(p)[name]; k = bytes(p[at:at + size]); assert k[:4] == b'KIP1'; flags = k[0x1F]; seg = [struct.unpack('<4I', k[0x20 + 16 * i:0x30 + 16 * i]) for i in range(3)]; pos = 0x100; parts = []
    for s in seg: parts.append(k[pos:pos + s[2]]); pos += s[2]
    assert pos == size and flags & 2; ro = unblz(parts[1]); assert len(ro) == seg[1][1]; where = find(ro); assert where is not None, 'no picture in ' + name; new = ro[:where] + pixels + ro[where + len(pixels):]; assert len(new) == len(ro); z = blz(new, len(parts[1])); body = k[:0x100] + parts[0] + z + parts[2]; assert len(body) == size
    h = body; old = hashlib.sha256(k).digest(); assert p.count(old) == 1, 'no checksum found'; q = p[:at] + bytes(h) + p[at + size:]; q = q.replace(old, hashlib.sha256(bytes(h)).digest())
    diff = [i for i in range(0, len(q), 4096) if q[i:i + 4096] != p[i:i + 4096]]; ro_at = at + 0x100 + len(parts[0]); assert all(i < 0x1000 or ro_at - 4096 < i < ro_at + len(z) for i in diff) and len(q) == len(p); return q, ro[where:where + len(pixels)]
def opaque(n):  # a picture is a long stretch where every fourth byte is 255
    def f(d):
        for ph in range(4):
            m = re.search(b'\xff{%d,}' % n, d[ph::4])
            if m: return m.start() * 4 + ph - 3
    return f
def bgra(f, size): im = Image.open(f).convert('RGBA'); assert im.size == size; im.putalpha(255); return im.tobytes('raw', 'BGRA')
if __name__ == '__main__':
    p = open(sys.argv[1], 'rb').read(); sp.run([sys.executable, R + '/make_boot_art.py', T, '--package'], check=True); q, a = change(p, 'boot', bgra(T + '/boot.png', (1280, 720)), opaque(1280 * 720)); q, b = change(q, 'Loader', bgra(T + '/logo.png', (308, 315)), opaque(308 * 315)); open(sys.argv[2], 'wb').write(q); print('ok, both pictures replaced')
    if len(sys.argv) > 3:
        os.makedirs(sys.argv[3], exist_ok=True); show = lambda d, s, n: Image.frombuffer('RGBA', s, d, 'raw', 'BGRA', 0, 1).convert('RGB').save(f'{sys.argv[3]}/{n}.png'); show(a, (1280, 720), 'before-boot'); show(b, (308, 315), 'before-logo')
        for n, s, f, c in (('boot', (1280, 720), opaque(1280 * 720), 'after-boot'), ('Loader', (308, 315), opaque(308 * 315), 'after-logo')): at, size = contents(q)[n]; k = q[at:at + size]; t, r = struct.unpack('<I', k[0x28:0x2c])[0], struct.unpack('<I', k[0x38:0x3c])[0]; d = unblz(k[0x100 + t:0x100 + t + r]); o = f(d); show(d[o:o + s[0] * s[1] * 4], s, c)
