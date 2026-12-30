#include "engine.hpp"
#include "json.hpp"
#include "library.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <unordered_map>
#include <sys/stat.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
namespace ce {
static const size_t BLOCK = 2u << 20, PAGE = 4096, WORDS = PAGE / 4, KEEP = 4000000, LIST = 1500000; static const uint64_t REACH = 0x1000;
const char* kindName(Kind k) { static const char* n[] = {"whole number", "decimal", "precise decimal", "small number", "tiny number"}; return n[k]; }
int width(Kind k) { return k == F64 ? 8 : k == I16 ? 2 : k == I8 ? 1 : 4; }
double number(uint64_t b, Kind k) { if (k == F32) { float f; uint32_t u = uint32_t(b); memcpy(&f, &u, 4); return f; } if (k == F64) { double d; memcpy(&d, &b, 8); return d; } return k == I32 ? double(int32_t(b)) : k == I16 ? double(uint16_t(b)) : double(uint8_t(b)); }
uint64_t bits(double v, Kind k) { if (k == F32) { float f = float(v); uint32_t u; memcpy(&u, &f, 4); return u; } if (k == F64) { uint64_t u; memcpy(&u, &v, 8); return u; } int64_t i = int64_t(std::llround(v)); return k == I32 ? uint32_t(i) : k == I16 ? uint16_t(i) : uint8_t(i); }
std::string shown(uint64_t b, Kind k) { char s[48]; double v = number(b, k); if (k == F32 || k == F64) snprintf(s, sizeof s, std::fabs(v) >= 1e7 || (v != 0 && std::fabs(v) < .001) ? "%.4g" : "%.2f", v); else snprintf(s, sizeof s, "%lld", (long long)v); return s; }
std::string text(const Hit& h) { uint64_t b = 0; return rd(h.at, &b, width(h.kind)) ? shown(b, h.kind) : "?"; }
bool write(const Hit& h, double v) { uint64_t b = bits(v, h.kind); return wr(h.at, &b, width(h.kind)); }

// ---- the console: Atmosphere's own cheat service ----
#ifdef __SWITCH__
static Service srv; static bool up = false;
struct Extent { u64 base, size; }; struct Meta { u64 pid, tid; Extent main, heap, alias, aslr; u8 build[0x20]; }; static_assert(sizeof(Meta) == 0x70, "format");
struct Def { char name[0x40]; u32 n, ops[0x100]; }; struct Item { bool on; u32 id; Def def; }; struct Ice { u64 at, val; u8 w; };
std::string attach(Game& g) {
    if (!up) { up = R_SUCCEEDED(smGetService(&srv, "dmnt:cht")); if (!up) return "Atmosphère's cheat service did not answer. Is dmnt turned off?"; } u8 has = 0; serviceDispatchOut(&srv, 65000, has); if (!has) { if (R_FAILED(serviceDispatch(&srv, 65003))) return "No game is open. Start a game, press HOME, then open Cheatchu again."; svcSleepThread(100000000); }
    Meta m = {}; if (R_FAILED(serviceDispatchOut(&srv, 65002, m))) return "The game could not be read. Go back to it once and try again."; g.pid = m.pid; g.tid = m.tid; g.main = m.main.base; g.mainSize = m.main.size; char b[20]; g.build.clear(); for (int i = 0; i < 8; i++) { snprintf(b, sizeof b, "%02X", m.build[i]); g.build += b; } serviceDispatch(&srv, 65005); return "";
}
void detach() { if (up) serviceClose(&srv); up = false; }
bool rd(uint64_t at, void* to, size_t n) { const struct { u64 at, n; } in = {at, n}; return R_SUCCEEDED(serviceDispatchIn(&srv, 65102, in, .buffer_attrs = {SfBufferAttr_Out | SfBufferAttr_HipcMapAlias}, .buffers = {{to, n}})); }
bool wr(uint64_t at, const void* from, size_t n) { const struct { u64 at, n; } in = {at, n}; return R_SUCCEEDED(serviceDispatchIn(&srv, 65103, in, .buffer_attrs = {SfBufferAttr_In | SfBufferAttr_HipcMapAlias}, .buffers = {{from, n}})); }
std::vector<Region> regions() {
    std::vector<Region> v; Meta m = {}; serviceDispatchOut(&srv, 65002, m); std::vector<MemoryInfo> b(256); u64 off = 0;
    while (true) { u64 n = 0; if (R_FAILED(serviceDispatchInOut(&srv, 65101, off, n, .buffer_attrs = {SfBufferAttr_Out | SfBufferAttr_HipcMapAlias}, .buffers = {{b.data(), b.size() * sizeof(MemoryInfo)}})) || !n) break; for (u64 i = 0; i < n; i++) { auto& q = b[i]; if ((q.perm & Perm_Rw) != Perm_Rw) continue; u32 t = q.type & 0xFF; bool own = q.addr >= m.main.base && q.addr < m.main.base + m.main.size; if (own || t == MemType_Heap) v.push_back({q.addr, q.size, own ? 0 : 1}); } off += n; if (n < b.size()) break; } return v;
}
std::vector<Live> live() { std::vector<Live> v; std::vector<Item> b(32); u64 off = 0; while (true) { u64 n = 0; if (R_FAILED(serviceDispatchInOut(&srv, 65201, off, n, .buffer_attrs = {SfBufferAttr_Out | SfBufferAttr_HipcMapAlias}, .buffers = {{b.data(), b.size() * sizeof(Item)}})) || !n) break; for (u64 i = 0; i < n; i++) v.push_back({b[i].id, std::string(b[i].def.name, strnlen(b[i].def.name, 0x40)), b[i].on}); off += n; if (n < b.size()) break; } return v; }
bool toggle(uint32_t id) { return R_SUCCEEDED(serviceDispatchIn(&srv, 65203, id)); }
bool add(const Cheat& c, bool on, uint32_t* id) { static Def d; memset(&d, 0, sizeof d); snprintf(d.name, sizeof d.name, "%s", c.name.c_str()); if (c.ops.empty() || c.ops.size() > 0x100) return false; d.n = u32(c.ops.size()); memcpy(d.ops, c.ops.data(), c.ops.size() * 4); u8 in = on; u32 out = 0; Result r = serviceDispatchInOut(&srv, 65204, in, out, .buffer_attrs = {SfBufferAttr_In | SfBufferAttr_HipcMapAlias | SfBufferAttr_FixedSize}, .buffers = {{&d, sizeof d}}); if (id) *id = out; return R_SUCCEEDED(r); }
bool frozen(uint64_t at) { Ice e = {}; return R_SUCCEEDED(serviceDispatchInOut(&srv, 65302, at, e)); }
bool freeze(const Hit& h, bool on) { if (frozen(h.at) == on) return true; if (!on) return R_SUCCEEDED(serviceDispatchIn(&srv, 65304, h.at)); const struct { u64 at, w; } in = {h.at, u64(width(h.kind))}; u64 v = 0; return R_SUCCEEDED(serviceDispatchInOut(&srv, 65303, in, v)); }
#else
// ---- on a PC: a small made-up game, so everything can be tested ----
Fake& fake() {
    static Fake f; if (f.heap.empty()) {
        f.code.assign(1 << 20, 0); uint32_t z = 99, cs = getenv("SWU_CE_SHIFT") ? atoi(getenv("SWU_CE_SHIFT")) & ~3 : 0; for (size_t i = 0; i + 4 <= f.code.size(); i += 4) { z = z * 1664525 + 1013904223; uint32_t v = z % 7 ? z : 0xB9000000; memcpy(&f.code[i], &v, 4); } const uint32_t hit[4] = {0x4B010000, 0xB9002C60, 0x1E2E1000, 0xBD002E60}; memcpy(&f.code[0x4000 + cs], hit, 16); f.data.assign(1 << 20, 0); f.heap.assign(12 << 20, 0); uint32_t r = 7; for (size_t i = 0; i + 4 <= f.heap.size() / 2; i += 4) { r = r * 1103515245 + 12345; uint32_t v = (r >> 8) % 5000; if (r % 5 == 0) memcpy(&f.heap[i], &v, 4); }
        auto put64 = [](std::vector<uint8_t>& m, size_t at, uint64_t v) { memcpy(&m[at], &v, 8); }; uint32_t shift = getenv("SWU_CE_SHIFT") ? atoi(getenv("SWU_CE_SHIFT")) : 0; put64(f.data, 0x1230 + shift, f.heapAt + 0x700100); put64(f.heap, 0x700100 + 0x40, f.heapAt + 0x810000); put64(f.heap, 0x810000 + 0x18, f.heapAt + 0x900200); // player -> bag -> wallet
        uint32_t money = getenv("SWU_CE_MONEY") ? atoi(getenv("SWU_CE_MONEY")) : 12345; float hp = getenv("SWU_CE_HP") ? float(atof(getenv("SWU_CE_HP"))) : 80; memcpy(&f.heap[0x900200 + 0x5C], &money, 4); memcpy(&f.heap[0x810000 + 0x80], &hp, 4); }
    return f;
}
static std::map<uint64_t, uint64_t> ice; static std::vector<Live> cheats;
std::string attach(Game& g) { if (getenv("SWU_CE_NONE")) return "No game is open. Start a game, press HOME, then open Cheatchu again."; Fake& f = fake(); g.tid = 0x0100D0000000A000ULL; g.pid = 1; g.main = f.main; g.mainSize = 0x300000; g.build = "AABBCCDD00112233"; return ""; }
void detach() {}
static uint8_t* spot(uint64_t at, size_t n) { Fake& f = fake(); if (at >= f.main && at + n <= f.main + f.code.size()) return &f.code[at - f.main]; if (at >= f.dataAt && at + n <= f.dataAt + f.data.size()) return &f.data[at - f.dataAt]; if (at >= f.heapAt && at + n <= f.heapAt + f.heap.size()) return &f.heap[at - f.heapAt]; return nullptr; }
bool rd(uint64_t at, void* to, size_t n) { auto* p = spot(at, n); if (p) memcpy(to, p, n); return p; } bool wr(uint64_t at, const void* from, size_t n) { auto* p = spot(at, n); if (p) memcpy(p, from, n); return p; }
std::vector<Region> regions() { Fake& f = fake(); return {{f.dataAt, f.data.size(), 0}, {f.heapAt, f.heap.size(), 1}}; }
std::vector<Live> live() { return cheats; } bool toggle(uint32_t id) { for (auto& c : cheats) if (c.id == id) c.on = !c.on; return true; } bool add(const Cheat& c, bool on, uint32_t* id) { cheats.push_back({uint32_t(cheats.size() + 1), c.name, on}); if (id) *id = cheats.back().id; return true; }
bool frozen(uint64_t at) { return ice.count(at); } bool freeze(const Hit& h, bool on) { if (on) ice[h.at] = 1; else ice.erase(h.at); return true; }
#endif

// ---- reading everything, a block at a time ----
static std::string sweep(Job& j, const std::function<bool(uint64_t, const uint8_t*, size_t, const Region&)>& f) {
    auto v = regions(); if (v.empty()) return "The game's memory could not be read."; uint64_t all = 0, did = 0; for (auto& r : v) all += r.size; j.total = int(all >> 20) + 1; j.done = 0; std::vector<uint8_t> b(BLOCK);
    for (auto& r : v) for (uint64_t o = 0; o < r.size; o += BLOCK) { if (j.cancel) return "Stopped."; size_t n = size_t(std::min<uint64_t>(BLOCK, r.size - o)); if (rd(r.base + o, b.data(), n) && !f(r.base + o, b.data(), n, r)) return ""; did += n; j.done = int(did >> 20); } return "";
}
static bool near(double a, double v) { return v == std::floor(v) ? std::fabs(a - v) < 1 : std::fabs(a - v) < .011; } // games often show 99.6 as 99 or 100
static bool good(float f) { float a = std::fabs(f); return a > 1e-3f && a < 1e8f; }
static bool hold(Cmp c, uint64_t was, uint64_t now, Kind k, double v) {
    double a = number(was, k), b = number(now, k); bool fl = k == F32 || k == F64; if (fl && !(std::isfinite(a) && std::isfinite(b))) return false; double e = fl ? std::max(1e-4, std::fabs(a) * 1e-5) : 0; switch (c) { case Equal: return fl ? near(b, v) : b == v; case Changed: return std::fabs(a - b) > e; case Same: return std::fabs(a - b) <= e; case More: return b > a + e; default: return b < a - e; }
}
std::string Search::first(double v, bool small, Job& j) {
    clear(); std::vector<Hit> h; bool full = false, whole = v == std::floor(v) && std::fabs(v) < 4e9; uint32_t want = uint32_t(int64_t(v)); float lo = whole ? float(v - 1) : float(v - .011), hi = whole ? float(v + 1) : float(v + .011); j.note("Looking for " + shown(bits(v, whole ? I32 : F32), whole ? I32 : F32));
    std::string e = sweep(j, [&](uint64_t at, const uint8_t* p, size_t n, const Region&) {
        auto put = [&](size_t i, uint64_t x, Kind k) { if (h.size() >= KEEP) { full = true; return false; } h.push_back({at + i, x, k}); return true; };
        if (small) { if (v >= 0 && v < 65536 && whole) for (size_t i = 0; i + 2 <= n; i += 2) { uint16_t x; memcpy(&x, p + i, 2); if (x == uint16_t(want) && !put(i, x, I16)) return false; } if (v >= 0 && v < 256 && whole) for (size_t i = 1; i < n; i += 2) if (p[i] == uint8_t(want) && !put(i, p[i], I8)) return false; return true; }
        for (size_t i = 0; i + 4 <= n; i += 4) { uint32_t x; memcpy(&x, p + i, 4); if (!x && v != 0) continue; if (whole && x == want) { if (!put(i, x, I32)) return false; continue; } float f; memcpy(&f, &x, 4); if (f > lo && f < hi && v != 0 && !put(i, x, F32)) return false; }
        if (v != 0) for (size_t i = 0; i + 8 <= n; i += 8) { double d; memcpy(&d, p + i, 8); if (d > v - (whole ? 1 : .011) && d < v + (whole ? 1 : .011)) { uint64_t x; memcpy(&x, p + i, 8); if (!put(i, x, F64)) return false; } } return true; });
    if (!e.empty()) return e; if (full) return "This number is far too common. Wait until it is a less ordinary one, such as 1,287 instead of 5."; if (h.empty()) return small ? "This number was not found." : "none"; hits.swap(h); count = hits.size(); active = true; unknown = false; steps = 1; return "";
}
// ---- values that can't be seen: everything is remembered on the SD card, one page after another ----
static std::string dir() { return plat::sd() + "/config/switchu/cheatchu"; } static std::string snap(int i) { return dir() + "/snapshot" + std::to_string(i & 1) + ".bin"; }
struct Leaf { uint64_t at; uint8_t on[WORDS / 8]; uint8_t data[PAGE]; };
static Kind guess(uint32_t x) { float f; memcpy(&f, &x, 4); return good(f) ? F32 : I32; }
static bool likely(uint32_t x) { float f; memcpy(&f, &x, 4); return x && (good(f) || x <= 100000000u); }
std::string Search::firstUnknown(Job& j) {
    clear(); makeDirs(dir()); FILE* f = fopen(snap(0).c_str(), "wb"); if (!f) return "The SD card could not be written."; std::vector<Leaf> buf(256); size_t k = 0; uint64_t total = 0, size = 0; bool bad = false; auto flush = [&] { if (k && fwrite(buf.data(), sizeof(Leaf), k, f) != k) bad = true; size += k * sizeof(Leaf); k = 0; return !bad && size < 1800000000ULL; };
    j.note("Remembering everything, this takes a while"); std::string e = sweep(j, [&](uint64_t at, const uint8_t* p, size_t n, const Region&) { for (size_t o = 0; o + PAGE <= n; o += PAGE) { Leaf& l = buf[k]; memset(l.on, 0, sizeof l.on); int c = 0; for (size_t w = 0; w < WORDS; w++) { uint32_t x; memcpy(&x, p + o + w * 4, 4); if (x && likely(x)) { l.on[w >> 3] |= 1 << (w & 7); c++; } } if (!c) continue; l.at = at + o; memcpy(l.data, p + o, PAGE); total += c; if (++k == buf.size() && !flush()) return false; } return true; });
    flush(); bad |= fclose(f) != 0; if (!e.empty()) return e; if (bad) return "The SD card is full."; count = total; active = unknown = true; steps = 1; return total ? "" : "Nothing was found.";
}
std::string Search::next(Cmp c, double v, Job& j) {
    if (!unknown) { // a list of places
        std::vector<Hit> out; std::vector<uint8_t> b(65536); j.total = int(hits.size() / 1000) + 1; for (size_t i = 0; i < hits.size();) { if (j.cancel) return "Stopped."; uint64_t base = hits[i].at; size_t e = i; while (e < hits.size() && hits[e].at >= base && hits[e].at + 8 <= base + b.size()) e++; if (e == i) e = i + 1; size_t n = size_t(hits[e - 1].at - base) + width(hits[e - 1].kind); bool ok = rd(base, b.data(), n); for (size_t q = i; q < e; q++) { Hit h = hits[q]; uint64_t now = 0; int w = width(h.kind); if (ok) memcpy(&now, &b[size_t(h.at - base)], w); else if (!rd(h.at, &now, w)) continue; if (hold(c, h.val, now, h.kind, v)) { h.val = now; out.push_back(h); } } i = e; j.done = int(i / 1000); }
        if (out.empty()) return "none"; hits.swap(out); count = hits.size(); steps++; test.clear(); before.clear(); return "";
    }
    FILE* in = fopen(snap(steps - 1).c_str(), "rb"); if (!in) return "The remembered values are gone. Start over."; fseek(in, 0, SEEK_END); long size = ftell(in); fseek(in, 0, SEEK_SET); FILE* o = fopen(snap(steps).c_str(), "wb"); if (!o) { fclose(in); return "The SD card could not be written."; }
    std::vector<Leaf> a(256), k; std::vector<uint8_t> now(256 * PAGE); std::vector<Hit> list; uint64_t total = 0; bool bad = false; j.total = int(size >> 20) + 1; size_t n; std::string err;
    while ((n = fread(a.data(), sizeof(Leaf), a.size(), in)) > 0) {
        if (j.cancel) { err = "Stopped."; break; } k.clear(); for (size_t i = 0; i < n;) { size_t e = i + 1; while (e < n && a[e].at == a[e - 1].at + PAGE) e++; if (rd(a[i].at, now.data(), (e - i) * PAGE)) for (size_t q = i; q < e; q++) { Leaf& l = a[q]; const uint8_t* m = &now[(q - i) * PAGE]; int keep = 0; for (size_t w = 0; w < WORDS; w++) { if (!l.on[w >> 3]) { w |= 7; continue; } if (!(l.on[w >> 3] >> (w & 7) & 1)) continue; uint32_t was, is; memcpy(&was, l.data + w * 4, 4); memcpy(&is, m + w * 4, 4); Kind kd = guess(was); if ((kd == I32 && is > 200000000u) || !hold(c, was, is, kd, v)) { l.on[w >> 3] &= ~(1 << (w & 7)); continue; } keep++; if (list.size() <= LIST) list.push_back({l.at + w * 4, is, kd}); } if (keep) { total += keep; memcpy(l.data, m, PAGE); k.push_back(l); } } i = e; }
        if (!k.empty() && fwrite(k.data(), sizeof(Leaf), k.size(), o) != k.size()) { bad = true; break; } j.done = int(ftell(in) >> 20); }
    fclose(in); bad |= fclose(o) != 0; if (!err.empty()) return err; if (bad) return "The SD card is full."; if (!total) return "none"; count = total; steps++; if (total <= LIST) { hits.swap(list); unknown = false; for (int i : {0, 1}) remove(snap(i).c_str()); } return "";
}
void Search::clear() { hits.clear(); test.clear(); before.clear(); count = 0; unknown = active = false; steps = 0; label.clear(); for (int i : {0, 1}) remove(snap(i).c_str()); remove((dir() + "/search.bin").c_str()); }
void Search::save(const Game& g) const {
    if (!active) return; makeDirs(dir()); FILE* f = fopen((dir() + "/search.bin").c_str(), "wb"); if (!f) return; uint64_t h[8] = {0x31454349, g.tid, g.pid, count, uint64_t(unknown), uint64_t(steps), hits.size(), test.size()}; fwrite(h, 8, 8, f); char l[64] = {}; snprintf(l, sizeof l, "%s", label.c_str()); fwrite(l, 1, 64, f);
    for (auto& x : hits) { uint64_t p[2] = {x.at << 4 | x.kind, x.val}; fwrite(p, 8, 2, f); } for (size_t i = 0; i < test.size(); i++) { uint64_t p[2] = {uint64_t(test[i]), before[i]}; fwrite(p, 8, 2, f); } fclose(f);
}
bool Search::load(const Game& g) {
    FILE* f = fopen((dir() + "/search.bin").c_str(), "rb"); if (!f) return false; uint64_t h[8] = {}; char l[65] = {}; bool ok = fread(h, 8, 8, f) == 8 && fread(l, 1, 64, f) == 64 && h[0] == 0x31454349 && h[1] == g.tid && h[2] == g.pid && h[6] <= KEEP && h[7] <= 4096; // after the game was closed, every place is a different one
    if (ok) { hits.resize(h[6]); std::vector<uint64_t> b(h[6] * 2 + 2); ok = fread(b.data(), 16, h[6], f) == h[6]; for (size_t i = 0; ok && i < h[6]; i++) hits[i] = {b[i * 2] >> 4, b[i * 2 + 1], Kind(b[i * 2] & 15)}; test.clear(); before.clear(); for (size_t i = 0; ok && i < h[7]; i++) { uint64_t p[2]; ok = fread(p, 8, 2, f) == 2 && p[0] < hits.size(); if (ok) { test.push_back(int(p[0])); before.push_back(p[1]); } } }
    fclose(f); if (!ok) { hits.clear(); return false; } count = h[3]; unknown = h[4]; steps = int(h[5]); label = l; active = true; return true;
}
// ---- the way back to a value: who points at it, and who points at that ----
bool follow(const Chain& c, uint64_t& at) { Game g; if (!attach(g).empty()) return false; at = g.main + c.base; for (size_t i = 0; i < c.off.size(); i++) { uint64_t p = 0; if (!rd(at, &p, 8) || !p) return false; at = p + c.off[i]; } return true; }
std::vector<Chain> pointers(uint64_t target, Job& j) {
    struct Node { uint64_t at; int up; uint32_t off; }; std::vector<Node> all{{target, -1, 0}}; size_t from = 0; std::vector<Chain> out; Game g; if (!attach(g).empty()) return out; for (auto& r : regions()) if (!r.kind && target >= r.base && target < r.base + r.size) { Chain c; c.base = target - g.main; return {c}; }
    for (int level = 0; level < 5 && out.size() < 6 && !j.cancel; level++) {
        std::vector<std::pair<uint64_t, int>> t; for (size_t i = from; i < all.size(); i++) t.push_back({all[i].at, int(i)}); if (t.empty()) break; std::sort(t.begin(), t.end()); uint64_t lo = t.front().first - REACH, span = t.back().first - lo; from = all.size(); std::vector<Node> found; std::vector<Chain> here; j.note("Finding the way back, step " + std::to_string(level + 1));
        std::string e = sweep(j, [&](uint64_t at, const uint8_t* p, size_t n, const Region& r) { for (size_t i = 0; i + 8 <= n; i += 8) { uint64_t x; memcpy(&x, p + i, 8); if (x - lo > span) continue; auto q = std::lower_bound(t.begin(), t.end(), std::make_pair(x, 0)); if (q == t.end() || q->first - x > REACH || (x & 3)) continue; Node m{at + i, q->second, uint32_t(q->first - x)}; if (r.kind) { if (found.size() < 200000) found.push_back(m); } else { Chain c; c.base = m.at - g.main; c.off.push_back(m.off); for (int u = m.up; all[u].up >= 0; u = all[u].up) c.off.push_back(all[u].off); here.push_back(c); } } return true; });
        if (!e.empty()) break; auto sum = [](const Chain& c) { uint64_t s = 0; for (auto o : c.off) s += o; return s; }; std::sort(here.begin(), here.end(), [&](const Chain& a, const Chain& b) { return sum(a) < sum(b); }); if (here.size() > 6) here.resize(6); out.insert(out.end(), here.begin(), here.end());
        std::sort(found.begin(), found.end(), [](const Node& a, const Node& b) { return a.off < b.off; }); if (found.size() > 4000) found.resize(4000); all.insert(all.end(), found.begin(), found.end()); }
    std::vector<Chain> sure; for (auto& c : out) { uint64_t a; if (follow(c, a) && a == target) sure.push_back(c); } return sure;
}
// ---- cheats in Atmosphere's own format ----
Cheat make(const std::string& name, const Chain& c, Kind k, uint64_t v) {
    Cheat o; o.name = name; int w = width(k); if (c.off.empty()) { o.ops = {uint32_t(w) << 24 | uint32_t(c.base >> 32 & 0xFF), uint32_t(c.base), }; if (w == 8) o.ops.push_back(uint32_t(v >> 32)); o.ops.push_back(uint32_t(v)); return o; }
    o.ops = {0x580F0000u | uint32_t(c.base >> 32 & 0xFF), uint32_t(c.base)}; for (size_t i = 0; i + 1 < c.off.size(); i++) { o.ops.push_back(0x580F1000u); o.ops.push_back(c.off[i]); } if (c.off.back()) { o.ops.push_back(0x780F0000u); o.ops.push_back(c.off.back()); } o.ops.push_back(0x600F0000u | uint32_t(w) << 24); o.ops.push_back(uint32_t(v >> 32)); o.ops.push_back(uint32_t(v)); return o;
}
std::string print(const Cheat& c) { // one instruction per line
    std::string s = (c.master ? "{" : "[") + c.name + (c.master ? "}\n" : "]\n"); char b[12]; for (size_t i = 0; i < c.ops.size();) { uint32_t x = c.ops[i]; int t = x >> 28, w = x >> 24 & 15, n = 1; if (t == 0) n = w == 8 ? 4 : 3; else if (t == 1) n = w == 8 ? 4 : 3; else if (t == 3) n = (x >> 24 & 1) ? 1 : 2; else if (t == 4 || t == 6) n = 3; else if (t == 5 || t == 7) n = 2; else if (t == 9) n = (x >> 8 & 15) ? (w == 8 ? 3 : 2) : 1; else if (t == 10) n = (x >> 8 & 15) >= 2 ? 2 : 1; if (t == 0 && w != 8) n = 3; for (int k = 0; k < n && i < c.ops.size(); k++, i++) { snprintf(b, sizeof b, k ? " %08X" : "%08X", c.ops[i]); s += b; } s += "\n"; } return s + "\n";
}
std::string filePath(const Game& g, const std::string& build) { char b[24]; snprintf(b, sizeof b, "%016llX", (unsigned long long)g.tid); return plat::sd() + "/atmosphere/contents/" + b + "/cheats/" + (build.empty() ? g.build : build) + ".txt"; }
std::vector<Cheat> parse(const std::string& s) {
    std::vector<Cheat> v; for (size_t p = 0; p < s.size();) { char c = s[p]; if (c == '[' || c == '{') { size_t e = s.find(c == '[' ? ']' : '}', p); if (e == std::string::npos) break; v.push_back({s.substr(p + 1, e - p - 1), {}, c == '{'}); p = e + 1; } else if (isxdigit((unsigned char)c)) { size_t e = p; while (e < s.size() && isxdigit((unsigned char)s[e])) e++; if (e - p == 8 && !v.empty()) v.back().ops.push_back(uint32_t(strtoul(s.substr(p, 8).c_str(), nullptr, 16))); p = e; } else p++; } return v;
}
std::string keep(const Game& g, const Cheat& c) {
    std::string f = filePath(g); std::vector<uint8_t> b; readFile(f, b); std::string s(b.begin(), b.end()); for (auto& o : parse(s)) if (o.name == c.name) return "There is already a cheat with this name."; if (!s.empty() && s.back() != '\n') s += "\n"; makeDirs(f.substr(0, f.rfind('/'))); return writeSafe(f, s + (s.empty() ? "" : "\n") + print(c)) ? "" : "The cheat could not be saved. Is the SD card full?";
}
std::vector<Old> others(const Game& g) { std::vector<Old> v; std::string f = filePath(g), d = f.substr(0, f.rfind('/')); for (auto& i : listDir(d)) { std::string n = i.name; if (i.dir || n.size() != 20 || n.substr(16) != ".txt" || n.substr(0, 16) == g.build) continue; std::vector<uint8_t> b; if (!readFile(d + "/" + n, b)) continue; Old o{n.substr(0, 16), parse(std::string(b.begin(), b.end()))}; if (!o.cheats.empty()) v.push_back(o); } return v; }
// Follows a cheat without changing anything. True when every step lands in real memory and it would write something.
struct Look { uint64_t main, from, to; std::vector<Region> r; bool in(uint64_t a, size_t n) const { auto i = std::upper_bound(r.begin(), r.end(), a, [](uint64_t x, const Region& q) { return x < q.base; }); return i != r.begin() && (--i, a - i->base < i->size && n <= i->size - (a - i->base)); } };
static int uses(const std::vector<uint32_t>& ops, std::vector<uint64_t>& bases, const Look& m) { // 0 nothing, 1 data, 2 changes the program itself
    bases.clear(); int r = 0; for (size_t i = 0; i < ops.size();) { uint32_t x = ops[i]; int t = x >> 28, w = x >> 24 & 15, reg = x >> 20 & 15, n = 1; if (t == 0) { n = w == 8 ? 4 : 3; if (!reg && i + 1 < ops.size()) { uint64_t o = uint64_t(x & 0xFF) << 32 | ops[i + 1]; if (o < m.from) return 2; r = 1; bases.push_back(o); } } else if (t == 1) n = w == 8 ? 4 : 3; else if (t == 3) n = w & 1 ? 1 : 2; else if (t == 4 || t == 6) n = 3; else if (t == 5) { n = 2; if (!(x >> 12 & 15) && !reg && i + 1 < ops.size()) { bases.push_back(uint64_t(x & 0xFF) << 32 | ops[i + 1]); if (bases.back() < m.from) return 2; r = 1; } } else if (t == 7) n = 2; else if (t >= 9) return r; i += n; } return r;
}
static bool dry(const std::vector<uint32_t>& ops, int64_t d, const Look& m, std::vector<uint32_t>* moved) {
    uint64_t R[16] = {}; int wrote = 0; if (moved) *moved = ops; auto shift = [&](size_t i, uint64_t o) { if (moved) { (*moved)[i] = (ops[i] & ~0xFFu) | uint32_t((o + d) >> 32 & 0xFF); (*moved)[i + 1] = uint32_t(o + d); } return m.main + o + d; };
    for (size_t i = 0; i < ops.size();) { uint32_t x = ops[i]; int t = x >> 28, w = x >> 24 & 15, reg = x >> 20 & 15, r = x >> 16 & 15, n = 1; uint64_t o = i + 1 < ops.size() ? uint64_t(x & 0xFF) << 32 | ops[i + 1] : 0;
        if (t == 0) { n = w == 8 ? 4 : 3; if (reg) return false; if (!m.in(shift(i, o) + R[r], w)) return false; wrote++; } else if (t == 1) { n = w == 8 ? 4 : 3; if (!reg) shift(i, o); } else if (t == 2 || t == 8) n = 1; else if (t == 3) n = w & 1 ? 1 : 2; else if (t == 4) { n = 3; if (i + 2 < ops.size()) R[r] = uint64_t(ops[i + 1]) << 32 | ops[i + 2]; }
        else if (t == 5) { n = 2; int mode = x >> 12 & 15; uint64_t a = mode == 0 ? (reg ? 0 : shift(i, o)) : mode == 1 ? R[r] + o : 0; if (!a || !m.in(a, w)) return false; R[r] = 0; if (!rd(a, &R[r], w)) return false; } else if (t == 6) { n = 3; if (!m.in(R[r], w)) return false; wrote++; } else if (t == 7) { n = 2; int op = x >> 12 & 15; if (op == 0) R[r] += ops[i + 1]; else if (op == 1) R[r] -= ops[i + 1]; else return false; } else return false; i += n; } return wrote > 0;
}
std::string adapt(const std::vector<Cheat>& in, std::vector<Moved>& out, int& code, Job& j) {
    Game g; std::string e = attach(g); if (!e.empty()) return e; Look m; m.main = g.main; m.r = regions(); std::sort(m.r.begin(), m.r.end(), [](const Region& a, const Region& b) { return a.base < b.base; }); m.from = ~0ull; m.to = 0; for (auto& r : m.r) if (!r.kind) { m.from = std::min(m.from, r.base - g.main); m.to = std::max(m.to, r.base + r.size - g.main); } if (m.to <= m.from || m.to - m.from > (200u << 20)) return "This game keeps its data in a way that can't be compared.";
    std::vector<uint8_t> d(size_t(m.to - m.from)); for (auto& r : m.r) if (!r.kind) for (uint64_t o = 0; o < r.size; o += BLOCK) rd(r.base + o, &d[size_t(r.base + o - g.main - m.from)], size_t(std::min<uint64_t>(BLOCK, r.size - o))); struct Todo { const Cheat* c; std::vector<uint64_t> b; }; std::vector<Todo> todo; std::vector<uint64_t> b; for (auto& c : in) { int u = uses(c.ops, b, m); if (u == 2) code++; else if (u == 1) todo.push_back({&c, b}); }
    const int64_t FAR = 8 << 20; std::vector<bool> lives(d.size() / 8 + 1); for (size_t i = 0; i + 8 <= d.size(); i += 8) { uint64_t x; memcpy(&x, &d[i], 8); if (x && m.in(x, 8)) lives[i / 8] = true; } auto ptr = [&](uint64_t o) { return o >= m.from && o <= m.to - 8 && !((o - m.from) & 7) && lives[size_t(o - m.from) / 8]; }; j.total = 1024;
    for (int round = 0; round < 6 && !todo.empty() && !j.cancel; round++) { // cheats that live together move together: take the distance that suits the most of them
        std::map<uint64_t, int> seen; for (auto& t : todo) for (auto o : t.b) seen[o]++; std::vector<std::pair<int, int64_t>> best; j.done = 0; std::vector<uint64_t> bases; for (auto& s : seen) bases.push_back(s.first);
        for (int64_t s = 0; s <= FAR; s += 8) { if ((s & 0x1FFF) == 0) { j.done = int(s * 1024 / FAR); if (j.cancel) break; } for (int sg : {1, -1}) { if (!s && sg < 0) continue; int n = 0; for (auto o : bases) n += ptr(uint64_t(int64_t(o) + s * sg)); if (n * 2 >= (int)bases.size() || n >= 4) best.push_back({n, s * sg}); } }
        std::stable_sort(best.begin(), best.end(), [](auto& a, auto& c) { return a.first > c.first; }); if (best.size() > 800) best.resize(800); int top = 0; int64_t at = 0; for (auto& x : best) { if (j.cancel || top >= 4 * (int)todo.size()) break; int n = 0; std::set<uint64_t> kinds; for (auto& t : todo) if (dry(t.c->ops, x.second, m, nullptr)) { n++; kinds.insert(t.b[0]); } int score = n + 3 * (int)kinds.size(); if (score > top) { top = score; at = x.second; } }
        if (!top) break; std::vector<Todo> rest; for (auto& t : todo) { std::vector<uint32_t> o; if (dry(t.c->ops, at, m, &o)) out.push_back({{t.c->name, o}, at}); else rest.push_back(t); } todo.swap(rest); }
    return j.cancel ? "Stopped." : "";
}
// ---- cheats that change the program ----
static bool original(const std::string& n) { std::string l; for (char c : n) l += char(tolower((unsigned char)c)); for (auto w : {"restore", "original", "default", "disable", "revert"}) if (l.find(w) != std::string::npos) return true; for (size_t p = l.find("off"); p != std::string::npos; p = l.find("off", p + 1)) if ((!p || !isalpha((unsigned char)l[p - 1])) && (p + 3 >= l.size() || !isalpha((unsigned char)l[p + 3]))) return true; return false; } // "Infinite health OFF" puts the game's own instructions back
struct Patch { size_t op; uint64_t at; uint32_t val; };
static bool patches(const Cheat& c, uint64_t end, std::vector<Patch>& v) { // only plain writes into the program, perhaps behind a button
    v.clear(); for (size_t i = 0; i < c.ops.size();) { uint32_t x = c.ops[i]; int t = x >> 28, w = x >> 24 & 15; if (t == 2 || t == 8) { i++; continue; } if (t || (x >> 20 & 15) || (w != 4 && w != 8) || i + (w == 8 ? 3 : 2) >= c.ops.size()) return false; uint64_t at = uint64_t(x & 0xFF) << 32 | c.ops[i + 1]; if ((at & 3) || at + w > end) return false; if (w == 4) v.push_back({i, at, c.ops[i + 2]}); else { v.push_back({i, at, c.ops[i + 3]}); v.push_back({i, at + 4, c.ops[i + 2]}); } i += w == 8 ? 4 : 3; } return !v.empty(); }
std::string adaptCode(const std::vector<Cheat>& build, std::vector<Moved>& out, Job& j) {
    Game g; std::string e = attach(g); if (!e.empty()) return e; uint64_t end = g.mainSize; for (auto& r : regions()) if (!r.kind) end = std::min(end, r.base - g.main); std::unordered_map<uint64_t, uint32_t> was; std::set<uint64_t> unsure; std::vector<Patch> p; const uint64_t MAX = 1ull << 32;
    for (auto& c : build) if (original(c.name) && patches(c, MAX, p)) for (auto& q : p) { auto it = was.find(q.at); if (it == was.end()) was[q.at] = q.val; else if (it->second != q.val) unsure.insert(q.at); }
    struct Todo { const Cheat* c; std::vector<Patch> p; std::vector<uint32_t> old; }; std::vector<Todo> todo; std::unordered_map<uint32_t, std::vector<uint32_t>> found; for (auto& c : build) { if (!patches(c, MAX, p)) continue; Todo t{&c, p, {}}; bool ok = true, puts = original(c.name); for (auto& q : p) { auto it = was.find(q.at); bool jump = (q.val >> 26 & 31) == 5 || (q.val & 0x1F000000) == 0x10000000; ok &= it != was.end() && !unsure.count(q.at) && (puts || !jump); if (!ok) break; t.old.push_back(it->second); } if (!ok) continue; for (auto w : t.old) found[w]; todo.push_back(std::move(t)); } // a new instruction that jumps somewhere would land in the wrong place
    if (todo.empty()) return ""; std::vector<uint8_t> b(BLOCK); j.note("Comparing the program"); j.total = int(end >> 20) + 1; for (uint64_t o = 0; o < end; o += BLOCK) { if (j.cancel) return "Stopped."; size_t n = size_t(std::min<uint64_t>(BLOCK, end - o)); j.done = int(o >> 20); if (!rd(g.main + o, b.data(), n)) for (size_t i = 0; i < n; i += 65536) { size_t k = std::min<size_t>(65536, n - i); if (!rd(g.main + o + i, &b[i], k)) memset(&b[i], 0, k); } for (size_t i = 0; i + 4 <= n; i += 4) { uint32_t x; memcpy(&x, &b[i], 4); auto it = found.find(x); if (it != found.end() && it->second.size() < 5000) it->second.push_back(uint32_t(o + i)); } }
    for (auto& t : todo) { std::vector<size_t> by(t.p.size()); for (size_t i = 0; i < by.size(); i++) by[i] = i; std::sort(by.begin(), by.end(), [&](size_t a, size_t c) { return t.p[a].at < t.p[c].at; }); std::vector<uint64_t> to(t.p.size()); bool ok = true; int64_t far = 0;
        for (size_t i = 0; ok && i < by.size();) { size_t k = i + 1; while (k < by.size() && t.p[by[k]].at - t.p[by[k - 1]].at <= 0x400) k++; size_t rare = i; for (size_t q = i; q < k; q++) if (found[t.old[by[q]]].size() < found[t.old[by[rare]]].size()) rare = q; auto& pos = found[t.old[by[rare]]]; int hits = 0; uint64_t at = 0; if (pos.empty() || pos.size() >= 5000) { ok = false; break; }
            for (auto x : pos) { bool all = true; for (size_t q = i; all && q < k; q++) { uint32_t y = 0; all = q == rare || (rd(g.main + x + (t.p[by[q]].at - t.p[by[rare]].at), &y, 4) && y == t.old[by[q]]); } if (all) { hits++; at = x; if (hits > 1) break; } }
            if (hits != 1) { ok = false; break; } int64_t d = int64_t(at) - int64_t(t.p[by[rare]].at); if (std::llabs(d) > (8 << 20)) ok = false; far = d; for (size_t q = i; q < k; q++) to[by[q]] = t.p[by[q]].at + d; i = k; }
        if (!ok) continue; Cheat c = *t.c; for (size_t i = 0; i < t.p.size(); i++) if (!i || t.p[i].op != t.p[i - 1].op) { c.ops[t.p[i].op] = (c.ops[t.p[i].op] & ~0xFFu) | uint32_t(to[i] >> 32 & 0xFF); c.ops[t.p[i].op + 1] = uint32_t(to[i]); } else if (to[i] != to[i - 1] + 4) ok = false; if (ok) out.push_back({c, far}); }
    return "";
}
// ---- the online list, and what is kept on the card ----
std::vector<Old> database(const std::string& json) {
    std::vector<Old> v; Json d = Json::parse(json); for (auto& b : d.o) { if (b.first.size() != 16 || b.first.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos) continue; Old o; for (char c : b.first) o.build += char(toupper((unsigned char)c)); for (auto& c : b.second.o) for (auto& x : parse(c.second.s)) if (!x.ops.empty()) o.cheats.push_back(x); if (!o.cheats.empty()) v.push_back(std::move(o)); } std::stable_sort(v.begin(), v.end(), [](const Old& a, const Old& b) { return a.cheats.size() > b.cheats.size(); }); return v; }
static std::string plain(std::string n) { std::string o; for (char c : n) { if (c == '[' || c == '{') c = '('; if (c == ']' || c == '}') c = ')'; if ((unsigned char)c < 32) c = ' '; o += c; } while (!o.empty() && o.back() == ' ') o.pop_back(); size_t a = o.find_first_not_of(' '); o = a == std::string::npos ? "Cheat" : o.substr(a); if (o.size() > 58) { o.resize(58); while (!o.empty() && (o.back() & 0xC0) == 0x80) o.pop_back(); if (!o.empty() && (o.back() & 0x80)) o.pop_back(); } return o; }
static std::string toggles(const Game& g) { std::string f = filePath(g); return f.substr(0, f.rfind('/')) + "/toggles.txt"; }
int store(const Game& g, const std::vector<Cheat>& in) {
    std::string f = filePath(g); std::vector<uint8_t> b; readFile(f, b); std::string s(b.begin(), b.end()); std::set<std::string> have; size_t count = 0; std::set<std::string> body; bool master = false; for (auto& c : parse(s)) { have.insert(c.name); count++; master |= c.master; body.insert(print({"", c.ops})); } for (auto& c : live()) have.insert(c.name); int n = 0; std::vector<Cheat> now; if (!s.empty() && s.back() != '\n') s += "\n";
    for (auto c : in) { if (c.ops.empty() || c.ops.size() > 0x100 || count >= 120 || (c.master && master) || !body.insert(print({"", c.ops})).second) continue; c.name = plain(c.name); std::string base = c.name; for (int k = 2; have.count(c.name) && k < 100; k++) c.name = base + " " + std::to_string(k); std::string t = print(c); if (s.size() + t.size() > 60000) continue; have.insert(c.name); s += t; count++; n++; master |= c.master; now.push_back(c); } // one line too much and Atmosphere ignores the whole file
    if (!n) return 0; makeDirs(f.substr(0, f.rfind('/'))); if (!writeSafe(f, s)) return -1; for (auto& c : now) if (!c.master) add(c, false); remember(g); return n;
}
void remember(const Game& g) { // without this list, a new cheat could be on when the game starts
    std::string f = toggles(g), s; std::set<std::string> done; for (auto& c : live()) if (c.id && done.insert(c.name).second) s += "[" + c.name + "]\n" + (c.on ? "true\n" : "false\n"); std::vector<uint8_t> b; readFile(filePath(g), b); for (auto& c : parse(std::string(b.begin(), b.end()))) if (!c.master && !c.ops.empty() && done.insert(c.name).second) s += "[" + c.name + "]\nfalse\n"; if (!s.empty() && s.size() < 65000) { makeDirs(f.substr(0, f.rfind('/'))); writeSafe(f, s); } }
}
