"""Writes docs/CREDITS.md from romfs/credits.txt, the one list of everything and everyone SwitchU owes something to."""
import os
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def text():
    o = ['# Credits', '', 'SwitchU is made by a fan, for fans, without profit. None of it would exist without the people below. Everything keeps its own license and belongs to its makers. Something missing or wrong? Open an issue and it will be corrected.']
    for l in open(R + '/romfs/credits.txt', encoding='utf-8').read().split('\n'):
        if l.startswith('## '): o += ['', l, '', '| What | By | Used for | License |', '|---|---|---|---|']
        elif l and l[0] != '#': n, w, f, c, u = [x.strip() for x in l.split(' | ')]; o.append(f'| [{n}]({u}) | {w} | {f} | {c} |')
    return '\n'.join(o) + '\n'
if __name__ == '__main__': open(R + '/docs/CREDITS.md', 'w', encoding='utf-8').write(text())
