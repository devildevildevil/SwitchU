#include "art.hpp"
#include "gfx.hpp"
#include "settings.hpp"
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <atomic>
#include <new>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <deque>
#include <sys/stat.h>
namespace art { float faceRound = .5f; }
namespace art {
static const int N = 288, BW = 64, BH = 36, UP = 5;
struct Req { Entry e; int size; std::string key; }; struct Done { std::string id; SDL_Surface *tile, *blur; bool full = false, clear = false; };
static std::unordered_map<std::string, Art> cache; static std::deque<Req> want, later, ready; static std::deque<Done> done; static std::unordered_map<std::string, int> fails; static uint32_t rest; static size_t total, limit = 40u << 20;
static SDL_mutex* mx; static SDL_cond* cv; static SDL_Thread* th; static bool run; static uint32_t tick; static int inflight;

// Everything the picture thread makes is on this list until it is handed over, so nothing is lost when the memory runs out in the middle.
static std::vector<SDL_Surface*> held; static SDL_Surface* own(SDL_Surface* s) { held.push_back(s); return s; }
static SDL_Surface* newSurface(int w, int h) { SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888); if (!s) throw std::bad_alloc(); return own(s); }
static void freeSurface(SDL_Surface* s) { if (!s) return; auto i = std::find(held.begin(), held.end(), s); if (i != held.end()) held.erase(i); SDL_FreeSurface(s); }
// A little memory is kept aside. When an allocation fails anywhere, it is given back, the allocation is tried again, and the pictures make room.
static std::atomic<void*> spare{nullptr}; static std::atomic<bool> tight{false}; static const size_t SPARE = 8u << 20;
static void makeRoom() { tight = true; if (void* p = spare.exchange(nullptr)) free(p); else throw std::bad_alloc(); }
static SDL_Surface* scaled(SDL_Surface* s, SDL_Rect src, int w, int h) { // area average: smooth when shrinking
    SDL_Surface* o = newSurface( w, h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int x0 = src.x + x * src.w / w, x1 = std::max(x0 + 1, src.x + (x + 1) * src.w / w), y0 = src.y + y * src.h / h, y1 = std::max(y0 + 1, src.y + (y + 1) * src.h / h);
        uint32_t c[4] = {}, n = 0;
        for (int j = y0; j < y1 && j < s->h; j++) for (int i = x0; i < x1 && i < s->w; i++, n++) { auto* p = (uint8_t*)s->pixels + j * s->pitch + i * 4; for (int k = 0; k < 4; k++) c[k] += p[k]; }
        auto* q = (uint8_t*)o->pixels + y * o->pitch + x * 4; for (int k = 0; k < 4; k++) q[k] = n ? c[k] / n : 0;
    }
    return o;
}
static void blur(SDL_Surface* s, int r, int passes) {
    std::vector<uint8_t> t(s->w * s->h * 4);
    while (passes--) for (int dir = 0; dir < 2; dir++) {
        for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) for (int k = 0; k < 4; k++) {
            int v = 0; for (int i = -r; i <= r; i++) { int a = dir ? x : std::clamp(x + i, 0, s->w - 1), b = dir ? std::clamp(y + i, 0, s->h - 1) : y; v += ((uint8_t*)s->pixels)[b * s->pitch + a * 4 + k]; }
            t[(y * s->w + x) * 4 + k] = v / (2 * r + 1);
        }
        for (int y = 0; y < s->h; y++) memcpy((uint8_t*)s->pixels + y * s->pitch, &t[y * s->w * 4], s->w * 4);
    }
}
static SDL_Rect cover(int w, int h, float asp) { return float(w) / h > asp ? SDL_Rect{int((w - h * asp) / 2), 0, int(h * asp), h} : SDL_Rect{0, int((h - w / asp) / 2), w, int(w / asp)}; }
static SDL_Surface* decode(const std::vector<uint8_t>& b) { SDL_Surface* raw = IMG_Load_RW(SDL_RWFromConstMem(b.data(), (int)b.size()), 1); if (!raw) return nullptr; if (raw->format->format == SDL_PIXELFORMAT_ABGR8888) return own(raw); own(raw); SDL_Surface* s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ABGR8888, 0); if (!s) throw std::bad_alloc(); own(s); freeSurface(raw); return s; }
static std::string diskDir() { return plat::saveDir() + "/cache/art"; }
static std::string where(const Req& q, std::string& src) { // the name covers the source file's size and date, so a changed picture gets a new copy
    const Entry& e = q.e; src.clear(); if (e.id.rfind("user", 0) == 0) return ""; if (!e.cover.empty()) src = plat::sd() + e.cover; else if (e.kind == Kind::Homebrew) src = plat::sd() + e.path; else if (e.kind != Kind::Title && !e.art.empty()) src = e.art[0] == '@' ? e.art.substr(1) : plat::sd() + e.art;
    std::string k; if (src.empty()) { if (e.kind != Kind::Title) return ""; k = e.id; } else { struct stat st; if (stat(src.c_str(), &st)) return ""; k = src + "|" + std::to_string((long long)st.st_size) + "|" + std::to_string((long long)st.st_mtime); }
    std::string h = mediaKey(k + "|" + std::to_string(q.size) + (src.size() > 4 && src.compare(src.size() - 4, 4, ".png") == 0 ? "c" : "")); return diskDir() + "/" + h.substr(0, 2) + "/" + h.substr(2);
}
// Prepared copies use the small, lossless QOI format, written and read right here: the console's picture library ends the whole app when saving a JPEG fails.
static std::vector<uint8_t> pack4(SDL_Surface* s) {
    std::vector<uint8_t> o; o.reserve(s->w * s->h * 2 + 32); auto be = [&](uint32_t v) { for (int k = 24; k >= 0; k -= 8) o.push_back(uint8_t(v >> k)); }; for (char c : {'q', 'o', 'i', 'f'}) o.push_back(uint8_t(c)); be(s->w); be(s->h); o.push_back(4); o.push_back(0);
    uint8_t seen[64][4] = {}, p[4] = {0, 0, 0, 255}; int run = 0;
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
        const uint8_t* c = (const uint8_t*)s->pixels + y * s->pitch + x * 4; bool last = y == s->h - 1 && x == s->w - 1; if (!memcmp(c, p, 4)) { if (++run == 62 || last) { o.push_back(uint8_t(0xC0 | (run - 1))); run = 0; } continue; }
        if (run) { o.push_back(uint8_t(0xC0 | (run - 1))); run = 0; } int h = (c[0] * 3 + c[1] * 5 + c[2] * 7 + c[3] * 11) % 64;
        if (!memcmp(seen[h], c, 4)) o.push_back(uint8_t(h)); else { memcpy(seen[h], c, 4); if (c[3] == p[3]) { int dr = int8_t(c[0] - p[0]), dg = int8_t(c[1] - p[1]), db = int8_t(c[2] - p[2]), gr = dr - dg, gb = db - dg;
            if (dr >= -2 && dr < 2 && dg >= -2 && dg < 2 && db >= -2 && db < 2) o.push_back(uint8_t(0x40 | (dr + 2) << 4 | (dg + 2) << 2 | (db + 2))); else if (gr >= -8 && gr < 8 && dg >= -32 && dg < 32 && gb >= -8 && gb < 8) { o.push_back(uint8_t(0x80 | (dg + 32))); o.push_back(uint8_t((gr + 8) << 4 | (gb + 8))); } else { o.push_back(0xFE); o.insert(o.end(), c, c + 3); } } else { o.push_back(0xFF); o.insert(o.end(), c, c + 4); } }
        memcpy(p, c, 4);
    }
    for (int k = 0; k < 7; k++) o.push_back(0); o.push_back(1); return o;
}
static SDL_Surface* unpack4(const std::vector<uint8_t>& b) { // null when anything is off
    if (b.size() < 22 || memcmp(b.data(), "qoif", 4)) return nullptr; auto be = [&](int i) { return uint32_t(b[i]) << 24 | b[i + 1] << 16 | b[i + 2] << 8 | b[i + 3]; }; uint32_t w = be(4), h = be(8); if (!w || !h || w > 1280 || h > 1280) return nullptr;
    SDL_Surface* s = newSurface( int(w), int(h)); if (!s) return nullptr; uint8_t seen[64][4] = {}, p[4] = {0, 0, 0, 255}; size_t i = 14, end = b.size() - 8; int run = 0;
    for (uint32_t y = 0; y < h; y++) for (uint32_t x = 0; x < w; x++) {
        if (run) run--; else { if (i >= end) { freeSurface(s); return nullptr; } int t = b[i++]; if (t == 0xFE || t == 0xFF) { size_t n = t == 0xFE ? 3 : 4; if (i + n > end) { freeSurface(s); return nullptr; } memcpy(p, &b[i], n); i += n; } else if (t < 0x40) memcpy(p, seen[t], 4); else if (t < 0x80) { p[0] += (t >> 4 & 3) - 2; p[1] += (t >> 2 & 3) - 2; p[2] += (t & 3) - 2; } else if (t < 0xC0) { if (i >= end) { freeSurface(s); return nullptr; } int g = (t & 63) - 32, m = b[i++]; p[0] += g - 8 + (m >> 4); p[1] += g; p[2] += g - 8 + (m & 15); } else run = t & 63; memcpy(seen[(p[0] * 3 + p[1] * 5 + p[2] * 7 + p[3] * 11) % 64], p, 4); }
        memcpy((uint8_t*)s->pixels + y * s->pitch + x * 4, p, 4);
    }
    return s;
}
static void keep(SDL_Surface* s, const std::string& f) { makeDirs(f.substr(0, f.rfind('/'))); if (!writeFile(f + ".tmp", pack4(s))) { remove((f + ".tmp").c_str()); return; } remove(f.c_str()); if (rename((f + ".tmp").c_str(), f.c_str()) != 0) remove((f + ".tmp").c_str()); }
static bool seeThrough(SDL_Surface* s) { int n = 0; for (int y = 0; y < s->h; y += 3) for (int x = 0; x < s->w; x += 3) n += ((uint8_t*)s->pixels)[y * s->pitch + x * 4 + 3] < 200; return n * 100 > (s->w / 3 + 1) * (s->h / 3 + 1); }
static Done make(const Req& q) {
    const Entry& e = q.e; std::vector<uint8_t> b; Done d{q.key, nullptr, nullptr}; std::string src, disk = where(q, src); SDL_Surface* s = nullptr; bool pack = e.id.rfind("k:", 0) == 0;
    step("reading a prepared picture"); if (!disk.empty() && readFile(disk, b)) s = unpack4(b);
    if (!s) {
        step(e.kind == Kind::Title ? "reading a game icon from the console" : "reading a picture"); bool ok = false; if (e.id.rfind("user", 0) == 0) ok = e.id.size() > 5 ? plat::iconOf(e.id.substr(5), b) : plat::userIcon(b); else if (e.cover.empty() && e.kind == Kind::Title) ok = plat::titleIcon(e.tid, b); else if (e.cover.empty() && e.kind == Kind::Homebrew) ok = nroIcon(plat::sd() + e.path, b); else if (src.size() > 4 && src.compare(src.size() - 4, 4, ".mp4") == 0) ok = plat::videoThumb(src, b); else if (!src.empty()) ok = readFile(src, b);
        step("decoding a picture"); SDL_Surface* o = ok ? decode(b) : nullptr; if (!o && e.kind == Kind::Title && !e.cover.empty() && plat::titleIcon(e.tid, b)) { o = decode(b); disk.clear(); } // a damaged cover: the console's own icon instead
        step("resizing a picture"); if (!o) return d; int ow = o->w, oh = o->h;
        if (q.size != Square) { float k = std::min(1.f, q.size == Wide ? 512.f / std::max(ow, oh) : q.size == Large ? 840.f / std::max(ow, oh) : std::min(1280.f / ow, 1280.f / oh)); if (k < 1) { s = scaled(o, {0, 0, ow, oh}, std::max(1, int(ow * k)), std::max(1, int(oh * k))); freeSurface(o); } else s = o; }
        else {
            float asp = float(ow) / oh; bool box = asp < .8f || asp > 1.25f; SDL_Surface* t = scaled(o, cover(ow, oh, 1), box ? 48 : N, box ? 48 : N);
            if (box && seeThrough(o)) { SDL_FillRect(t, nullptr, 0); freeSurface(t); t = newSurface(N, N); SDL_FillRect(t, nullptr, 0); int w = asp > 1 ? N : int(N * asp), h = asp > 1 ? int(N / asp) : N; SDL_Surface* f = scaled(o, {0, 0, ow, oh}, w, h); SDL_SetSurfaceBlendMode(f, SDL_BLENDMODE_NONE); SDL_Rect at{(N - w) / 2, (N - h) / 2, w, h}; SDL_BlitSurface(f, nullptr, t, &at); freeSurface(f); } // nothing behind a picture without a background
            else if (box) { // boxes that aren't square sit on a soft copy of themselves, so nothing gets cropped
                blur(t, 4, 2); SDL_Surface* bg = newSurface( N, N);
                SDL_SetSurfaceBlendMode(t, SDL_BLENDMODE_NONE); SDL_SoftStretchLinear(t, nullptr, bg, nullptr); freeSurface(t); t = bg;
                int w = asp > 1 ? N : int(N * asp), h = asp > 1 ? int(N / asp) : N; SDL_Surface* f = scaled(o, {0, 0, ow, oh}, w, h);
                SDL_Rect at{(N - w) / 2, (N - h) / 2, w, h}; SDL_BlitSurface(f, nullptr, t, &at); freeSurface(f);
            }
            freeSurface(o); s = t;
        }
        bool slow = src.empty() || e.kind == Kind::Homebrew || pack || b.size() > 90 * 1024 || ow * oh > 2 * s->w * s->h; if (!disk.empty() && slow) { step("storing a prepared picture"); keep(s, disk); } step("finishing a picture"); // small originals load just as fast
    }
    d.clear = seeThrough(s); if (q.size != Square) { d.tile = s; return d; }
    SDL_Surface* t = s; d.tile = t; if (pack || t->w != N || t->h != N) return d; // the pack's icons already have their own shape
    d.blur = scaled(t, cover(N, N, 16 / 9.f), BW, BH); blur(d.blur, 3, 3); for (int i = 0; i < BW * BH; i++) ((uint8_t*)d.blur->pixels)[i / BW * d.blur->pitch + i % BW * 4 + 3] = 255;
    SDL_Surface* big = newSurface( BW * UP, BH * UP); // enlarge smoothly
    SDL_SetSurfaceBlendMode(d.blur, SDL_BLENDMODE_NONE); SDL_SoftStretchLinear(d.blur, nullptr, big, nullptr); freeSurface(d.blur); d.blur = big;
    float R = N * (e.id.rfind("user", 0) == 0 ? faceRound : .10f);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float dx = std::max(0.f, std::fabs(x + .5f - N / 2.f) - (N / 2.f - R)), dy = std::max(0.f, std::fabs(y + .5f - N / 2.f) - (N / 2.f - R)); if (dx <= 0 || dy <= 0) continue;
        float a = std::clamp(R - std::sqrt(dx * dx + dy * dy) + .5f, 0.f, 1.f); uint8_t* p = (uint8_t*)t->pixels + y * t->pitch + x * 4; p[3] = uint8_t(p[3] * a);
    }
    return d;
}
static Done safely(const Req& q) { // a picture that doesn't fit into the memory is asked for again later
    static int boom = getenv("SWU_ARTBOOM") ? atoi(getenv("SWU_ARTBOOM")) : 0; Done d{q.key, nullptr, nullptr};
    try { if (boom && --boom < 6 && boom >= 0) { newSurface(64, 64); throw std::bad_alloc(); } d = make(q); held.clear(); } catch (const std::exception& e) { for (auto* s : held) SDL_FreeSurface(s); held.clear(); d = {q.key, nullptr, nullptr, true}; tight = true; static int told = 0; if (told++ < 5) note(std::string("a picture had to wait: ") + e.what() + ", " + q.e.id); } return d;
}
static int work(void*) {
    plat::backgroundThread();
    SDL_LockMutex(mx);
    while (run) {
        if (want.empty() && later.empty() && ready.empty()) { SDL_CondWait(cv, mx); continue; }
        if (want.empty() && later.empty()) { // nothing to show: prepare the next one, slowly
            Req q = std::move(ready.front()); ready.pop_front(); SDL_UnlockMutex(mx); std::string src, d = where(q, src); if (!d.empty() && !exists(d)) { Done x = safely(q); if (x.tile) SDL_FreeSurface(x.tile); if (x.blur) SDL_FreeSurface(x.blur); step("waiting"); SDL_Delay(15); } SDL_LockMutex(mx); continue;
        }
        Req q; if (!want.empty()) { q = std::move(want.back()); want.pop_back(); } else { q = std::move(later.front()); later.pop_front(); } // what is on screen first, newest first; then what is likely next
        inflight++; SDL_UnlockMutex(mx); Done d = safely(q); step("waiting"); SDL_LockMutex(mx); inflight--; done.push_back(d);
    }
    SDL_UnlockMutex(mx); return 0;
}
void start(size_t l) { limit = l; spare = malloc(SPARE); std::set_new_handler(makeRoom); mx = SDL_CreateMutex(); cv = SDL_CreateCond(); run = true; th = SDL_CreateThreadWithStackSize(work, "art", 512 * 1024, nullptr); }
static void drop(Art& a) { if (a.tile) SDL_DestroyTexture(a.tile); if (a.blur) SDL_DestroyTexture(a.blur); total -= a.bytes; a.bytes = 0; a.tile = a.blur = nullptr; }
void prepare(std::vector<std::pair<Entry, int>> v) { if (!mx || off) return; SDL_LockMutex(mx); ready.clear(); for (auto& p : v) ready.push_back({p.first, p.second, ""}); SDL_CondSignal(cv); SDL_UnlockMutex(mx); }
void clear() {
    SDL_LockMutex(mx); want.clear(); later.clear(); ready.clear(); fails.clear(); for (auto& d : done) { SDL_FreeSurface(d.tile); SDL_FreeSurface(d.blur); } done.clear(); SDL_UnlockMutex(mx);
    for (auto& c : cache) drop(c.second); cache.clear();
}
void clearDisk() { for (auto& i : listDir(diskDir())) if (i.dir) { std::string d = diskDir() + "/" + i.name; for (auto& f : listDir(d)) if (!f.dir) remove((d + "/" + f.name).c_str()); } }
void forget(const std::string& id) { for (auto& k : {id, id + "#1", id + "#2", id + "#3"}) { auto i = cache.find(k); if (i != cache.end() && (i->second.tile || i->second.missing)) { drop(i->second); cache.erase(i); } } }
void stop() { SDL_LockMutex(mx); run = false; SDL_CondSignal(cv); SDL_UnlockMutex(mx); SDL_WaitThread(th, nullptr); clear(); SDL_DestroyCond(cv); SDL_DestroyMutex(mx); }
bool busy() { SDL_LockMutex(mx); bool b = !want.empty() || !later.empty() || !done.empty() || inflight; SDL_UnlockMutex(mx); return b; }
size_t used() { return total; }
static bool none(const Entry& e) { return ((e.kind == Kind::System || e.kind == Kind::Collection) && e.cover.empty()) || (e.kind == Kind::Action && e.id.rfind("user", 0) != 0 && e.art.empty()) || (e.kind == Kind::Rom && e.art.empty() && e.cover.empty()); }
bool off = false;
static Art* ask(const Entry& e, int size, bool now) {
    if (off || none(e)) return nullptr; static std::string k; k = e.id; if (size) { k += '#'; k += char('0' + size); }
    auto it = cache.find(k);
    if (it == cache.end()) { if (tick < rest) return nullptr; Art& a = cache[k]; a.used = tick; a.asked = now; SDL_LockMutex(mx); (now ? want : later).push_back({e, size, k}); SDL_CondSignal(cv); SDL_UnlockMutex(mx); return nullptr; }
    Art& a = it->second; a.used = tick; if (a.tile) return &a;
    if (now && !a.asked && !a.missing) { a.asked = true; SDL_LockMutex(mx); for (auto i = later.begin(); i != later.end(); ++i) if (i->key == k) { want.push_back(std::move(*i)); later.erase(i); break; } SDL_UnlockMutex(mx); } // it came on screen before its turn
    return nullptr;
}
Art* peek(const Entry& e, int size) { auto it = cache.find(size ? e.id + "#" + char('0' + size) : e.id); if (it == cache.end() || !it->second.tile) return nullptr; it->second.used = tick; return &it->second; }
bool roomy() { return limit >= 32u << 20; }
Art* get(const Entry& e, int size) { return ask(e, size, true); }
void soon(const Entry& e, int size) { ask(e, size, false); }
static SDL_Texture* up(SDL_Surface* s, size_t& n) { if (!s) return nullptr; n += (size_t(s->w) * s->h * 4 + 0x1FFFF) & ~size_t(0x1FFFF); SDL_Texture* t = gfx::full() ? nullptr : SDL_CreateTextureFromSurface(gfx::ren, s); if (t) SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_FreeSurface(s); return t; }
void upload(float dt) {
    tick++; Done d{"", nullptr, nullptr}; bool got = false; static uint32_t calm = 0; if (tight.exchange(false)) { calm = tick; gfx::lighten(); limit = std::max<size_t>(12u << 20, std::min(limit, std::max<size_t>(total, 1)) / 4 * 3); } if (!spare && tick - calm > 120) spare = malloc(SPARE);
    SDL_LockMutex(mx); if (!done.empty() && tick >= rest) { d = done.front(); done.pop_front(); got = true; } // one per frame keeps scrolling smooth
    for (auto* q : {&want, &later}) for (auto i = q->begin(); i != q->end();) { auto c = cache.find(i->key); if (c != cache.end() && tick - c->second.used > 14) { cache.erase(c); i = q->erase(i); } else ++i; } // scrolled past before it was loaded: don't bother
    SDL_UnlockMutex(mx);
    if (got) { Art& a = cache[d.id]; drop(a); bool read = d.tile || d.full; a.clear = d.clear; a.tile = up(d.tile, a.bytes); a.blur = up(d.blur, a.bytes); total += a.bytes; a.age = 0; if (!a.used) a.used = tick; if (!a.tile) {
            int& n = fails[d.id]; if (d.full) rest = tick + 30; else if (read) { gfx::refused++; gfx::lighten(); limit = std::max<size_t>(12u << 20, std::min(limit, total) / 4 * 3); rest = tick + 12; } // the graphics memory is full: keep less, and ask again in a moment. The picture itself is fine
            drop(a); if (++n < (read ? 40 : 3)) { if (read) cache.erase(d.id); else { a.missing = true; a.retry = tick + 60 * n; } } else a.missing = true; } }
    for (auto c = cache.begin(); c != cache.end();) { c->second.age += dt; if (c->second.retry && tick > c->second.retry) c = cache.erase(c); else ++c; }
    while (total > limit || cache.size() > 220) {
        auto old = cache.end(); for (auto it = cache.begin(); it != cache.end(); ++it) if ((it->second.tile || it->second.missing) && tick - it->second.used > 2 && (old == cache.end() || it->second.used < old->second.used)) old = it;
        if (old == cache.end()) break; drop(old->second); cache.erase(old);
    }
}
}
