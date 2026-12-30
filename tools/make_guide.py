"""Turns README.md into one page that opens in any browser without internet. Usage: make_guide.py <output.html>"""
import base64, html, os, re, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); L = open(R + '/README.md', encoding='utf-8').read().split('\n'); out = []; nav = []; i = 0
def inline(t):
    keep = []; t = re.sub(r'`([^`]+)`', lambda m: keep.append('<code>' + html.escape(m[1]) + '</code>') or f'\0{len(keep) - 1}\0', t); t = html.escape(t, quote=False)
    t = re.sub(r'\[([^\]]+)\]\(([^)]+)\)', r'<a href="\2">\1</a>', t); t = re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', t); t = re.sub(r'(?<!\w)\*(.+?)\*(?!\w)', r'<i>\1</i>', t); return re.sub('\0(\\d+)\0', lambda m: keep[int(m[1])], t)
while i < len(L):
    s = L[i]
    if m := re.match(r'(#+) (.*)', s):
        n = len(m[1]); a = re.sub(r'\W+', '-', m[2].lower()).strip('-')
        if n == 2: out.append(('</section>' if nav else '') + f'<section id="{a}">'); nav.append((a, m[2]))
        step = re.match(r'Step (\d) - (.*)', m[2]); out.append(f'<h3 class="step"><span>{step[1]}</span>{inline(step[2])}</h3>' if step else f'<h{n}>{inline(m[2])}</h{n}>'); i += 1
    elif s.startswith('|'):
        rows = []
        while i < len(L) and L[i].startswith('|'): rows.append([c.strip() for c in L[i].strip().strip('|').split('|')]); i += 1
        head = '<thead><tr>' + ''.join(f'<th>{inline(c)}</th>' for c in rows[0]) + '</tr></thead>'; out.append('<div class="t"><table>' + head + '<tbody>' + ''.join('<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>' for r in rows[2:]) + '</tbody></table></div>')
    elif re.match(r'(- |\d+\. )', s):
        k = 'ul' if s[0] == '-' else 'ol'; p = r'- ' if k == 'ul' else r'\d+\. '; out.append(f'<{k}>')
        while i < len(L) and re.match(p, L[i]): out.append('<li>' + inline(re.sub('^' + p, '', L[i])) + '</li>'); i += 1
        out.append(f'</{k}>')
    elif s.strip(): out.append('<p>' + inline(s) + '</p>'); i += 1
    else: i += 1
font = lambda f: base64.b64encode(open(f'{R}/romfs/fonts/{f}.ttf', 'rb').read()).decode()
css = '''@font-face{font-family:C;font-weight:700;src:url(data:font/ttf;base64,%s)}@font-face{font-family:C;font-weight:400;src:url(data:font/ttf;base64,%s)}
*{box-sizing:border-box}body{margin:0;background:#ecedf5;color:#3f3848;font:17px/1.6 C,system-ui,sans-serif}main{max-width:860px;margin:0 auto;padding:40px 20px 80px}h1{font-size:46px;margin:0 0 8px}h2{font-size:29px;margin:0 0 12px}h3{font-size:21px;margin:34px 0 8px}
section{background:#fff;border-radius:26px;padding:28px 32px;margin:22px 0;box-shadow:0 6px 22px #5a4c861f}nav{display:flex;flex-wrap:wrap;gap:8px;margin:22px 0}nav a{background:#fff;border-radius:99px;padding:6px 15px;color:#5048a8;text-decoration:none;font-size:15px}#install{border:4px solid #8f8cf0}
.step{display:flex;align-items:center;gap:12px}.step span{flex:none;width:36px;height:36px;border-radius:50%%;background:linear-gradient(135deg,#5f6fd6,#8a6be0);color:#fff;display:grid;place-items:center}a{color:#5048a8}code{background:#eeeef8;border-radius:7px;padding:2px 6px;font:14.5px/1.4 ui-monospace,Consolas,monospace;overflow-wrap:anywhere}
li{margin:6px 0}.t{overflow-x:auto;margin:14px 0}table{border-collapse:collapse;width:100%%}th,td{text-align:left;vertical-align:top;padding:9px 12px;border-bottom:1px solid #e4e4f0}th{color:#6c6478;font-size:15px}
@media(prefers-color-scheme:dark){body{background:#17151f;color:#f3f1fa}section,nav a{background:#24212f;box-shadow:none}code{background:#353145}a,nav a{color:#b9b4ff}th{color:#b3adc2}th,td{border-color:#3a3648}}@media print{body{background:#fff;color:#000}nav{display:none}section{box-shadow:none;padding:0;break-inside:auto}}''' % (font('bold'), font('medium'))
cut = next(k for k, o in enumerate(out) if '<section' in o); page = ''.join(out[:cut]) + '<nav>' + ''.join(f'<a href="#{a}">{html.escape(t)}</a>' for a, t in nav) + '</nav>' + ''.join(out[cut:]) + '</section>'
open(sys.argv[1], 'w', encoding='utf-8').write(f'<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>SwitchU guide</title><style>{css}</style></head><body><main>{page}</main></body></html>')
