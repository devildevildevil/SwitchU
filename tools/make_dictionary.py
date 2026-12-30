"""Makes the Japanese word list of the keyboard from SKK-JISYO.ML (github.com/skk-dev/dict, GPL-2.0 or later). Usage: make_dictionary.py <SKK-JISYO.ML>
Every line: reading, tab, words by how common they are. Verbs and adjectives end in a Latin letter: the first sound of the ending that follows."""
import os, re, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); out = {}
for l in open(sys.argv[1], 'rb').read().decode('euc-jis-2004', 'ignore').split('\n'):
    if not l or l[0] == ';' or ' /' not in l: continue
    k, v = l.split(' /', 1); v = re.sub(r'\[[^\]]*\]', '', v)
    if not re.fullmatch(r'[ぁ-んー]+[a-z]?', k): continue
    w = [];
    for c in v.split('/'):
        c = c.split(';')[0].strip()
        if c and c[0] != '(' and c != k and c not in w and '\t' not in c and len(c) < 14: w.append(c)
    if w: out[k] = w[:14]
os.makedirs(R + '/romfs/keys', exist_ok=True); b = '\n'.join(k + '\t' + '/'.join(v) for k, v in sorted(out.items(), key=lambda x: x[0].encode())) + '\n'; open(R + '/romfs/keys/japanese.txt', 'w', encoding='utf-8').write(b); print(len(out), 'readings,', len(b.encode()) >> 10, 'KB')
