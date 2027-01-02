"""A stand-in for swiiSU's private page on GitHub: asks for the key, and sends downloads on to another address, where the key must not arrive. Used by check.py."""
import hashlib, http.server, json, threading
KEY = 'github_pat_' + 'A1b2' * 10
class Page:
    def __init__(s, files, name='Beta 9', build=900, tamper=None, extra=None):
        s.files = files; s.log = []; s.names = {}; s.tamper = tamper; s.public = False; me = s
        class Store(http.server.BaseHTTPRequestHandler):
            def log_message(h, *a): pass
            def do_GET(h):
                me.log.append(('store', h.path)); 
                if h.headers.get('Authorization'): h.send_response(400); h.end_headers(); return
                b = me.names.get(h.path[1:]); h.send_response(200 if b is not None else 404); h.send_header('Content-Length', str(len(b or b''))); h.end_headers(); h.wfile.write(b or b'')
        class Api(http.server.BaseHTTPRequestHandler):
            def log_message(h, *a): pass
            def do_GET(h):
                if h.path.startswith('/web/'):
                    me.log.append(('web', h.path)); part = h.path.split('/releases/')[1]; ok = me.public and (part in ('latest/download/update.json', 'latest/download/swiisu.json') or part.startswith('download/' + me.tag + '/'))
                    if h.headers.get('Authorization'): h.send_response(400); h.send_header('Content-Length', '0'); h.end_headers(); return
                    h.send_response(302 if ok else 404); h.send_header('Location', me.store + '/' + h.path.rsplit('/', 1)[1]); h.send_header('Content-Length', '0'); h.end_headers(); return
                me.log.append(('api', h.path)); a = h.headers.get('Authorization', '')
                if a != 'Bearer ' + KEY: h.send_response(401 if a else 404); h.send_header('Content-Length', '0'); h.end_headers(); return
                if '/assets/' in h.path:
                    if h.headers.get('Accept') != 'application/octet-stream': h.send_response(415); h.end_headers(); return
                    h.send_response(302); h.send_header('Location', me.store + '/' + h.path.rsplit('/', 1)[1]); h.send_header('Content-Length', '0'); h.end_headers(); return
                b = json.dumps(me.releases).encode(); h.send_response(200); h.send_header('Content-Length', str(len(b))); h.end_headers(); h.wfile.write(b)
        s.s1 = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Store); s.s2 = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Api); s.store = f'http://localhost:{s.s1.server_port}'; s.api = f'http://127.0.0.1:{s.s2.server_port}'
        for x in (s.s1, s.s2): threading.Thread(target=x.serve_forever, daemon=True).start()
        s.publish(files, name, build, extra)
    def publish(s, files, name, build, extra=None):
        l = []; assets = []
        for i, (p, d) in enumerate(files.items()): a = f'{i:02}-{p.rsplit("/", 1)[1]}'; l.append({'path': p, 'asset': a, 'size': len(d), 'sha256': hashlib.sha256(d).hexdigest()}); s.names[a] = d if a != s.tamper else d[:-1] + b'!'; assets.append((a, len(d)))
        l += extra or []; m = json.dumps({'format': '1', 'name': name, 'build': build, 'tag': name.lower().replace(' ', '-'), 'date': '2026-12-31', 'notes': 'A test.', 'files': l}).encode(); 
        for n in ('update.json', 'swiisu.json'): s.names[n] = m; assets.append((n, len(m)))
        s.tag = name.lower().replace(' ', '-'); s.releases = [{'tag_name': 'draft', 'draft': True, 'assets': []}, {'tag_name': 'old-page', 'draft': False, 'published_at': '2026-12-01T00:00:00Z', 'assets': [{'name': 'x.nro', 'size': 1, 'url': 'x'}]}, {'tag_name': name.lower().replace(' ', '-'), 'draft': False, 'published_at': '2026-12-31T00:00:00Z', 'assets': [{'name': a, 'size': n, 'url': f'{s.api}/repos/x/releases/assets/{a}'} for a, n in assets]}]
