#include "bep.hpp"
#include <algorithm>
#include <cstring>
namespace bep {
static const size_t kMost = 500u * 1000 * 1000; // no message of Syncthing is larger
Order Version::against(const Version& o, bool* higher) const {
    size_t i = 0, j = 0; Order r = Same; if (higher) *higher = false;
    while (i < c.size() || j < o.c.size()) {
        bool mine = i < c.size(), his = j < o.c.size(); int d = 0; // 1: this side counted further for this device, -1: the other one did
        if (mine && his && c[i].first == o.c[j].first) { d = c[i].second > o.c[j].second ? 1 : c[i].second < o.c[j].second ? -1 : 0; i++; j++; }
        else if (mine && (!his || c[i].first < o.c[j].first)) { d = c[i].second > 0 ? 1 : 0; i++; } else { d = o.c[j].second > 0 ? -1 : 0; j++; }
        if (d > 0) { if (r == Older) { if (higher) *higher = false; return Apart; } r = Newer; } if (d < 0) { if (r == Newer) { if (higher) *higher = true; return Apart; } r = Older; }
    } return r;
}
void Version::bump(uint64_t device, uint64_t now) { size_t i = 0; while (i < c.size() && c[i].first < device) i++; if (i < c.size() && c[i].first == device) c[i].second = std::max(c[i].second + 1, now); else c.insert(c.begin() + i, {device, std::max<uint64_t>(1, now)}); }
void Version::join(const Version& o) { for (auto& k : o.c) { size_t i = 0; while (i < c.size() && c[i].first < k.first) i++; if (i < c.size() && c[i].first == k.first) c[i].second = std::max(c[i].second, k.second); else c.insert(c.begin() + i, k); } } // knows of both
int32_t blockFor(int64_t size) { int32_t b = 128 << 10; while (b < 16 << 20 && size >= 2000ll * b) b *= 2; return b; }
std::string hashAll(const std::string& h) { uint8_t o[32]; sec::sha(h.data(), h.size(), o); return std::string((char*)o, 32); }
bool beats(const Info& a, const Info& b) { bool high; Order o = a.ver.against(b.ver, &high); if (o == Newer) return true; if (o == Older) return false; if (a.invalid != b.invalid) return b.invalid; if (o == Same) return false; if (a.time != b.time) return a.time > b.time; if (a.ns != b.ns) return a.ns > b.ns; return high; }
bool clash(const Info& now, const Info& had) { Order o = now.ver.against(had.ver); if (o == Newer || o == Same) return false; if (now.before.empty() || now.all.empty()) return true; return now.before != had.all; }
// ---- bytes ----
struct Out { std::string b;
    void var(uint64_t v) { while (v > 127) { b += char(v | 128); v >>= 7; } b += char(v); } void num(int f, uint64_t v) { if (v) { var(uint64_t(f) << 3); var(v); } } void sig(int f, int64_t v) { num(f, (uint64_t)v); }
    void str(int f, const char* d, size_t n) { var(uint64_t(f) << 3 | 2); var(n); b.append(d, n); } void str(int f, const std::string& s) { if (!s.empty()) str(f, s.data(), s.size()); } void msg(int f, const Out& o) { str(f, o.b.data(), o.b.size()); } };
struct In { const uint8_t *p, *e; bool ok = true; int f = 0, w = 0; uint64_t v = 0; const char* d = nullptr; size_t n = 0;
    In(const char* a, size_t k) : p((const uint8_t*)a), e(p + k) {}
    uint64_t var() { uint64_t r = 0; for (int s = 0; s < 70; s += 7) { if (p >= e) { ok = false; return 0; } uint8_t c = *p++; if (s < 64) r |= uint64_t(c & 127) << s; if (c < 128) return r; } ok = false; return 0; }
    bool next() { // one field: v for numbers, d and n for the rest
        if (!ok || p >= e) return false; uint64_t t = var(); if (!ok) return false; f = int(t >> 3); w = int(t & 7); v = 0; d = nullptr; n = 0; if (!f || t >> 32) return ok = false;
        if (w == 0) v = var(); else if (w == 2) { uint64_t k = var(); if (!ok || k > uint64_t(e - p)) return ok = false; d = (const char*)p; n = size_t(k); p += n; } else if (w == 1 || w == 5) { size_t k = w == 1 ? 8 : 4; if (size_t(e - p) < k) return ok = false; p += k; } else return ok = false; return ok; }
    std::string s() const { return d ? std::string(d, n) : std::string(); } };
static bool idOf(const In& i, sec::Id& id) { if (i.n != 32) return false; memcpy(id.data(), i.d, 32); return true; }
static std::string frameOf(Type t, const std::string& b) { Out h; h.num(1, t); std::string o; o += char(h.b.size() >> 8); o += char(h.b.size()); o += h.b; for (int s = 24; s >= 0; s -= 8) o += char(b.size() >> s); return o + b; }
static Out pack(const Info& f) {
    Out o; o.str(1, f.name); o.num(2, f.type); o.sig(3, f.size); o.num(4, f.perm); o.sig(5, f.time); o.num(6, f.gone); o.num(7, f.invalid); o.num(8, f.noPerm); Out v; for (auto& k : f.ver.c) { Out c; c.num(1, k.first); c.num(2, k.second); v.msg(1, c); } o.msg(9, v); o.sig(10, f.seq); o.sig(11, f.ns); o.num(12, f.by); o.num(13, f.block);
    for (size_t i = 0; i < f.blocks(); i++) { Out b; b.sig(1, f.at(i)); b.sig(2, f.len(i)); b.str(3, f.hash(i), 32); o.msg(16, b); } o.str(18, f.all); o.str(20, f.before); return o;
}
std::string put(const Info& f) { return pack(f).b; }
bool get(const char* d, size_t n, Info& f) {
    f = Info(); f.noPerm = false; In i(d, n); std::string h; std::vector<int64_t> sizes; bool enc = false;
    while (i.next()) switch (i.f) {
        case 1: f.name = i.s(); break; case 2: f.type = int(i.v); break; case 3: f.size = (int64_t)i.v; break; case 4: f.perm = uint32_t(i.v); break; case 5: f.time = (int64_t)i.v; break; case 6: f.gone = i.v; break; case 7: f.invalid = i.v; break; case 8: f.noPerm = i.v; break;
        case 9: { In v(i.d, i.n); while (v.next()) if (v.f == 1) { In c(v.d, v.n); uint64_t a = 0, b = 0; while (c.next()) { if (c.f == 1) a = c.v; if (c.f == 2) b = c.v; } if (!c.ok || f.ver.c.size() >= 1024) return false; f.ver.c.push_back({a, b}); } if (!v.ok) return false; std::sort(f.ver.c.begin(), f.ver.c.end()); break; }
        case 10: f.seq = (int64_t)i.v; break; case 11: f.ns = int32_t(i.v); break; case 12: f.by = i.v; break; case 13: f.block = int32_t(i.v); break;
        case 16: { In b(i.d, i.n); int64_t s = 0; std::string k; while (b.next()) { if (b.f == 2) s = int32_t(b.v); if (b.f == 3) k = b.s(); } if (!b.ok) return false; if (k.size() != 32) f.odd = true; k.resize(32); h += k; sizes.push_back(s); break; }
        case 18: f.all = i.s(); break; case 19: enc = i.n > 0; break; case 20: f.before = i.s(); break; }
    if (!i.ok || f.name.empty() || f.size < 0 || f.seq < 0) return false; if (f.block < 128 << 10) f.block = 128 << 10; if (f.block > 16 << 20 || enc) f.odd = true; if (f.type < 0 || f.type > 4) f.odd = true;
    if (f.file() && !f.gone && !f.invalid && !f.odd) { int64_t left = f.size; for (size_t k = 0; k < sizes.size(); k++) { int64_t want = std::min<int64_t>(f.block, left); if (sizes[k] != want) f.odd = true; left -= sizes[k]; } if (left != 0) f.odd = true; f.hashes = std::make_shared<const std::string>(std::move(h)); f.all = hashAll(*f.hashes); } else f.all.clear(); if (f.before.size() != 32) f.before.clear();
    if (f.gone) f.size = 0; return true;
}
std::string put(const Hello& h) { Out o; o.str(1, h.device); o.str(2, h.client); o.str(3, h.version); o.num(4, 1); o.sig(5, h.time); std::string r("\x2E\xA7\xD9\x0B", 4); r += char(o.b.size() >> 8); r += char(o.b.size()); return r + o.b; }
int take(const std::string& in, Hello& h) { if (in.size() < 4) return 0; if (memcmp(in.data(), "\x2E\xA7\xD9\x0B", 4) != 0) return -1; if (in.size() < 6) return 0; size_t n = size_t((uint8_t)in[4]) << 8 | (uint8_t)in[5]; if (n > 32767) return -1; if (in.size() < 6 + n) return 0; In i(in.data() + 6, n); while (i.next()) { if (i.f == 1) h.device = i.s().substr(0, 200); if (i.f == 2) h.client = i.s().substr(0, 200); if (i.f == 3) h.version = i.s().substr(0, 200); } return i.ok ? int(6 + n) : -1; }
std::string put(const Cluster& c) { Out o; for (auto& f : c.folders) { Out x; x.str(1, f.id); x.str(2, f.label); x.num(3, f.type); x.num(7, f.stop); for (auto& m : f.with) { Out d; d.str(1, (const char*)m.id.data(), 32); d.str(2, m.name); d.str(3, std::string("dynamic")); d.sig(6, m.seq); d.num(8, m.index); x.msg(16, d); } o.msg(1, x); } o.num(2, c.secondary); return frameOf(TCluster, o.b); }
bool get(const std::string& b, Cluster& c) {
    In i(b.data(), b.size()); while (i.next()) { if (i.f == 2) c.secondary = i.v; if (i.f != 1) continue; Folder f; In x(i.d, i.n); while (x.next()) { if (x.f == 1) f.id = x.s(); if (x.f == 2) f.label = x.s(); if (x.f == 3) f.type = int(x.v); if (x.f == 7) f.stop = int(x.v); if (x.f == 16) { Member m; In d(x.d, x.n); bool got = false; while (d.next()) { if (d.f == 1) got = idOf(d, m.id); if (d.f == 2) m.name = d.s(); if (d.f == 6) m.seq = (int64_t)d.v; if (d.f == 8) m.index = d.v; if (d.f == 10) m.secret = d.n > 0; } if (!d.ok || !got) return false; f.with.push_back(m); } } if (!x.ok || f.id.empty() || f.id.size() > 1024) return false; c.folders.push_back(f); } return i.ok;
}
std::string put(const Index& x, bool up) { Out o; o.str(1, x.folder); for (auto& f : x.files) o.msg(2, pack(f)); o.sig(3, x.last); if (up) o.sig(4, x.prev); return frameOf(up ? TUpdate : TIndex, o.b); }
bool get(const std::string& b, Index& x) { In i(b.data(), b.size()); while (i.next()) { if (i.f == 1) x.folder = i.s(); if (i.f == 2) { x.files.emplace_back(); if (!get(i.d, i.n, x.files.back())) return false; } if (i.f == 3) x.last = (int64_t)i.v; if (i.f == 4) x.prev = (int64_t)i.v; } return i.ok; }
std::string put(const Request& r) { Out o; o.num(1, r.id); o.str(2, r.folder); o.str(3, r.name); o.sig(4, r.at); o.sig(5, r.size); o.str(6, r.hash); o.num(7, r.temp); o.num(9, r.block); return frameOf(TRequest, o.b); }
bool get(const std::string& b, Request& r) { In i(b.data(), b.size()); while (i.next()) { if (i.f == 1) r.id = int32_t(i.v); if (i.f == 2) r.folder = i.s(); if (i.f == 3) r.name = i.s(); if (i.f == 4) r.at = (int64_t)i.v; if (i.f == 5) r.size = int32_t(i.v); if (i.f == 6) r.hash = i.s(); if (i.f == 7) r.temp = i.v; if (i.f == 9) r.block = int32_t(i.v); } return i.ok && r.at >= 0 && r.size >= 0 && r.size <= 16 << 20; }
std::string put(const Response& r) { Out o; o.num(1, r.id); o.str(2, r.data); o.num(3, r.code); return frameOf(TResponse, o.b); }
bool get(const std::string& b, Response& r) { In i(b.data(), b.size()); while (i.next()) { if (i.f == 1) r.id = int32_t(i.v); if (i.f == 2) r.data = i.s(); if (i.f == 3) r.code = int32_t(i.v); } return i.ok; }
std::string ping() { return frameOf(TPing, ""); } std::string bye(const std::string& w) { Out o; o.str(1, w); return frameOf(TClose, o.b); } std::string getBye(const std::string& b) { In i(b.data(), b.size()); std::string r; while (i.next()) if (i.f == 1) r = i.s(); return r.substr(0, 300); }
static bool unpack(const uint8_t* s, size_t n, std::string& out, size_t size) { // LZ4, one block
    out.clear(); out.reserve(size); const uint8_t* e = s + n;
    while (s < e) { uint8_t t = *s++; size_t l = t >> 4; if (l == 15) { uint8_t c; do { if (s >= e) return false; c = *s++; l += c; } while (c == 255); } if (l > size_t(e - s) || out.size() + l > size) return false; out.append((const char*)s, l); s += l; if (s >= e) break;
        if (e - s < 2) return false; size_t back = s[0] | s[1] << 8; s += 2; if (!back || back > out.size()) return false; size_t m = t & 15; if (m == 15) { uint8_t c; do { if (s >= e) return false; c = *s++; m += c; } while (c == 255); } m += 4; if (out.size() + m > size) return false; size_t p = out.size() - back; for (size_t k = 0; k < m; k++) out += out[p + k]; }
    return out.size() == size;
}
int frame(const char* d, size_t n, int& type, std::string& body, std::string& why) {
    if (n < 2) return 0; const uint8_t* u = (const uint8_t*)d; size_t h = size_t(u[0]) << 8 | u[1]; if (h > 32767) { why = "a message without sense"; return -1; } if (n < 2 + h + 4) return 0; In i(d + 2, h); int pressed = 0; type = 0; while (i.next()) { if (i.f == 1) type = int(i.v); if (i.f == 2) pressed = int(i.v); } if (!i.ok) { why = "a message without sense"; return -1; }
    size_t m = size_t(u[2 + h]) << 24 | size_t(u[3 + h]) << 16 | size_t(u[4 + h]) << 8 | u[5 + h]; if (m > kMost) { why = "a message that is too large"; return -1; } if (n < 6 + h + m) return 0; const char* b = d + 6 + h;
    if (!pressed) body.assign(b, m); else { if (m < 4 || pressed != 1) { why = "a message that can't be unpacked"; return -1; } const uint8_t* q = (const uint8_t*)b; size_t size = size_t(q[0]) << 24 | size_t(q[1]) << 16 | size_t(q[2]) << 8 | q[3]; if (size > kMost || !unpack(q + 4, m - 4, body, size)) { why = "a message that can't be unpacked"; return -1; } }
    return int(6 + h + m);
}
std::string announce(const sec::Id& me, const std::vector<std::string>& a, int64_t inst) { Out o; o.str(1, (const char*)me.data(), 32); for (auto& s : a) o.str(2, s); o.sig(3, inst); return std::string("\x2E\xA7\xD9\x0B", 4) + o.b; }
bool heard(const char* d, size_t n, sec::Id& id, std::vector<std::string>& a, int64_t& inst) { if (n < 4 || memcmp(d, "\x2E\xA7\xD9\x0B", 4) != 0) return false; In i(d + 4, n - 4); bool got = false; while (i.next()) { if (i.f == 1) got = idOf(i, id); if (i.f == 2 && a.size() < 32) a.push_back(i.s()); if (i.f == 3) inst = (int64_t)i.v; } return i.ok && got; }
}
