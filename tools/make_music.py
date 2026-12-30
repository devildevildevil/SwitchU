"""Makes the two built-in background tracks, romfs/music/*.ogg. Original music, written for this project. Needs numpy, scipy and ffmpeg."""
import os, subprocess, wave
import numpy as np
from scipy.signal import butter, sosfilt
R = 48000; OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'romfs', 'music'); os.makedirs(OUT, exist_ok=True)
hz = lambda m: 440 * 2 ** ((m - 69) / 12)
def env(n, a, r, hold):  # attack, hold, release in seconds
    t = np.arange(n) / R; return np.clip(t / a, 0, 1) * np.where(t < hold, 1, np.exp(-(t - hold) / r))
def low(x, f): return sosfilt(butter(2, f / (R / 2), output='sos'), x, axis=0)
def mallet(m, v, d=1.6):  # soft vibraphone
    n = int(d * R); t = np.arange(n) / R; f = hz(m); x = np.sin(2 * np.pi * f * t) * np.exp(-t * 2.6) + .28 * np.sin(2 * np.pi * f * 3.98 * t) * np.exp(-t * 9) + .10 * np.sin(2 * np.pi * f * 2 * t) * np.exp(-t * 4)
    return v * x * np.clip(t / .004, 0, 1) * np.clip((d - t) / .15, 0, 1) * (1 + .10 * np.sin(2 * np.pi * 4.6 * t))
def keys(m, v, d):  # gentle electric piano
    n = int((d + .9) * R); t = np.arange(n) / R; f = hz(m); i = 1.3 * np.exp(-t * 3.2); return v * np.sin(2 * np.pi * f * t + i * np.sin(2 * np.pi * f * t)) * env(n, .008, .28, d) * np.exp(-t * .55)
def pad(m, v, d):
    n = int((d + 1.6) * R); t = np.arange(n) / R; f = hz(m); x = sum(np.sin(2 * np.pi * f * k * (1 + e) * t + p) / k ** 1.9 for k in (1, 2, 3, 4) for e, p in ((.0016, 0), (-.0016, 1.7))); return v * x * env(n, .9, .6, d)
def bass(m, v, d):
    n = int((d + .3) * R); t = np.arange(n) / R; f = hz(m); return v * (np.sin(2 * np.pi * f * t) + .22 * np.sin(4 * np.pi * f * t)) * env(n, .012, .10, d) * np.exp(-t * .8)
def brush(v, seed, d=.09, c=6500): g = np.random.default_rng(seed); n = int(d * R); x = g.standard_normal(n); x -= low(x, c); return v * x * np.exp(-np.arange(n) / R * 42) * np.clip(np.arange(n) / R / .006, 0, 1)
class Song:
    def __init__(s, bpm, bars): s.b = 60 / bpm; s.n = int(round(bars * 4 * s.b * R)); s.x = np.zeros((s.n, 2)); s.wet = np.zeros((s.n, 2))
    def put(s, beat, y, pan=0., wet=.3):  # tails wrap around to the start, so the loop has no seam
        i = (int(beat * s.b * R) + np.arange(len(y))) % s.n; l, r = np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4)
        for c, g in ((0, l), (1, r)): np.add.at(s.x[:, c], i, y * g); np.add.at(s.wet[:, c], i, y * g * wet)
    def save(s, name, cut):
        g = np.random.default_rng(5); n = int(1.9 * R); ir = g.standard_normal((n, 2)) * np.exp(-np.arange(n) / R * 3.1)[:, None]; ir = low(ir, 3800); ir /= np.sqrt((ir ** 2).sum(0)); z = np.zeros((s.n, 2)); z[:n] = ir
        w = np.fft.irfft(np.fft.rfft(s.wet, axis=0) * np.fft.rfft(z, axis=0), s.n, axis=0); x = s.x + .9 * w; x = low(np.concatenate([x, x]), cut)[s.n:]; x = np.tanh(x / np.abs(x).max() * 1.25) * .62
        f = f'{OUT}/{name}.wav'; o = wave.open(f, 'wb'); o.setnchannels(2); o.setsampwidth(2); o.setframerate(R); o.writeframes((x * 32767).astype('<i2').tobytes()); o.close()
        subprocess.check_call(['ffmpeg', '-v', 'error', '-y', '-i', f, '-c:a', 'libvorbis', '-q:a', '2.5', '-map_metadata', '-1', '-fflags', '+bitexact', f'{OUT}/{name}.ogg']); os.remove(f)
def pearl():  # slow and airy, in D
    s = Song(76, 32); ch = [(38, (54, 57, 61, 64)), (35, (54, 57, 59, 62)), (31, (55, 59, 62, 66)), (33, (55, 57, 62, 64)), (38, (54, 57, 61, 64)), (30, (54, 57, 61, 64)), (31, (55, 59, 62, 66)), (33, (55, 59, 61, 64))]
    a = [(0, 78), (1.5, 76), (2, 73), (4, 74), (5.5, 69), (8, 71), (9.5, 74), (10, 78), (12, 76), (14, 73)]; b = [(0, 81), (1, 78), (2.5, 76), (4, 73), (6, 76), (8, 78), (9, 74), (10.5, 71), (12, 73), (13.5, 71), (14, 69)]
    for bar in range(32):
        lo, c = ch[bar % 8]; t = bar * 4
        for i, m in enumerate(c): s.put(t, pad(m, .050, 4 * s.b * .97), (i - 1.5) * .35, .5)
        s.put(t, bass(lo, .20, 2.4 * s.b), 0, .05); s.put(t + 2.5, bass(lo + 7, .11, 1.2 * s.b), 0, .05)
        if bar >= 8:
            for i, k in enumerate((0, 2, 1, 3, 2, 1, 3, 2)): s.put(t + i * .5, mallet(c[k] + 12, .034 + .012 * (i % 4 == 0), 1.2), -.5 + .14 * i, .55)
    for at, ph in ((8, a), (12, b), (16, a), (20, b), (24, a), (28, b)):
        for i, (bt, m) in enumerate(ph): s.put(at * 4 + bt, mallet(m, .150 if at != 16 else .10, 2.2), .15, .6); at == 20 and s.put(at * 4 + bt, mallet(m - 12, .06, 2.0), -.3, .5)
    s.save('Pearl', 9000)
def lobby():  # a relaxed lounge groove, in F
    s = Song(104, 32); ch = [(41, (57, 60, 64, 67)), (38, (57, 60, 65, 64)), (43, (58, 62, 65, 69)), (36, (58, 62, 64, 69)), (41, (57, 60, 64, 67)), (45, (55, 60, 64, 67)), (46, (57, 62, 65, 69)), (36, (58, 62, 64, 67))]
    a = [(0.5, 72), (1, 76), (2, 79), (3.5, 77), (4.5, 74), (6, 72), (8.5, 74), (9, 77), (10, 81), (11.5, 79), (12.5, 76), (14, 74)]; b = [(0, 84), (1.5, 81), (2.5, 79), (4, 76), (5.5, 79), (8, 81), (9.5, 77), (10.5, 74), (12, 76), (13, 72), (14.5, 74)]
    for bar in range(32):
        lo, c = ch[bar % 8]; t = bar * 4
        for bt, m, d in ((0, lo, 1.2), (1.5, lo + 7, .4), (2, lo + 7, 1.0), (3.5, lo + 12, .35)): s.put(t + bt, bass(m, .22, d * s.b), 0, .03)
        for bt in ((0, 1.5, 3) if bar % 2 == 0 else (1, 2.5)):
            for i, m in enumerate(c): s.put(t + bt, keys(m, .046, .42 * s.b), (i - 1.5) * .3, .3)
        for i in range(8): s.put(t + i * .5 + (.05 if i % 2 else 0), brush(.030 if i % 2 else .017, bar * 8 + i), .35, .15)
        if bar >= 4:
            for bt in (1, 3): s.put(t + bt, brush(.040, 900 + bar * 2 + int(bt), .16, 2600), -.15, .25)
    for at, ph in ((4, a), (8, b), (12, a), (20, a), (24, b), (28, a)):
        for bt, m in ph: s.put(at * 4 + bt, mallet(m, .125, 1.5), .12, .4); at >= 24 and s.put(at * 4 + bt, mallet(m - 12, .045, 1.3), -.35, .4)
    for bar in range(16, 20):
        for i, k in enumerate((0, 1, 2, 3, 2, 1)): s.put(bar * 4 + i * .5 + .5, mallet(ch[bar % 8][1][k] + 12, .07, 1.1), -.3 + .12 * i, .5)
    s.save('Lobby', 11000)
pearl(); lobby(); print({f: os.path.getsize(f'{OUT}/{f}') for f in sorted(os.listdir(OUT))})
