#include "tree.hpp"
#include "guard.hpp"
#include "library.hpp"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifdef _WIN32
#include <io.h>
#define SEEK _lseeki64
static int fsync(int fd) { return _commit(fd); }
typedef struct _stat64 Stat; static int look64(const char* p, Stat* s) { return _stat64(p, s); } static bool grow(int fd, int64_t n) { return _chsize_s(fd, n) == 0; }
#else
#define SEEK lseek
typedef struct stat Stat; static int look64(const char* p, Stat* s) { return stat(p, s); } static bool grow(int fd, int64_t n) { return ftruncate(fd, n) == 0; }
#endif
static const int64_t kSpare = 48ll << 20, kAhead = 24ll << 20; static const int kPulls = 12; int32_t Tree::ids = 0; // free room that always stays; bytes asked for in advance; files at a time
static std::string up(const std::string& n) { size_t k = n.rfind('/'); return k == std::string::npos ? "" : n.substr(0, k); } static std::string leaf(const std::string& n) { return n.substr(n.rfind('/') + 1); }
static bool readAll(int fd, char* d, size_t n) { while (n) { auto r = ::read(fd, d, (unsigned)std::min<size_t>(n, 4 << 20)); if (r <= 0) return false; d += r; n -= (size_t)r; } return true; } static bool writeAll(int fd, const char* d, size_t n) { while (n) { auto r = ::write(fd, d, (unsigned)std::min<size_t>(n, 4 << 20)); if (r <= 0) return false; d += r; n -= (size_t)r; } return true; }
static bool drop(const std::string& p) { DIR* d = opendir(p.c_str()); if (!d) return false; bool some = false; while (auto* e = readdir(d)) some |= strcmp(e->d_name, ".") && strcmp(e->d_name, ".."); closedir(d); return !some && rmdir(p.c_str()) == 0; } // only an empty folder, whatever the system behind it would do with a full one
static std::string hex(const std::string& s, size_t n) { uint8_t h[32]; sec::sha(s.data(), s.size(), h); std::string o; char b[3]; for (size_t i = 0; i < n; i++) { snprintf(b, 3, "%02x", h[i]); o += b; } return o; }
static std::string stamp(int64_t t) { time_t x = (time_t)t; struct tm* l = localtime(&x); char b[40] = "20000101-000000"; if (l) strftime(b, sizeof b, "%Y%m%d-%H%M%S", l); return b; }
static void split(const std::string& n, std::string& stem, std::string& ext) { size_t d = n.rfind('.'), s = n.rfind('/'); if (d == std::string::npos || (s != std::string::npos && d < s) || d == (s == std::string::npos ? 0 : s + 1)) d = n.size(); stem = n.substr(0, d); ext = n.substr(d); }
static bool ours(const std::string& n) { std::string l = leaf(n); return l == ".stfolder" || l == ".stversions" || l == ".stignore" || (l.rfind(".syncthing.", 0) == 0 && l.size() > 4 && l.substr(l.size() - 4) == ".tmp") || l.rfind("~syncthing~", 0) == 0; } // what belongs to the synchronizing itself
static bool ourPath(const std::string& n) { for (size_t a = 0; a <= n.size();) { size_t b = std::min(n.size(), n.find('/', a)); if (ours(n.substr(a, b - a))) return true; a = b + 1; } return false; }
static void num(std::string& b, uint64_t v, int n) { for (int i = 0; i < n; i++) b += char(v >> (8 * i)); } static uint64_t num(const char* d, int n) { uint64_t v = 0; for (int i = 0; i < n; i++) v |= uint64_t(uint8_t(d[i])) << (8 * i); return v; }
static std::string record(const std::string& p) { uint8_t h[32]; sec::sha(p.data(), p.size(), h); std::string r; num(r, p.size(), 4); r.append((char*)h, 4); return r + p; }
std::string Tree::fold(const std::string& s) { // the letters of the languages that are likely in names: Latin, Greek and Cyrillic
    std::string o; for (size_t i = 0; i < s.size();) { uint8_t c = s[i]; if (c < 128) { o += char(c >= 'A' && c <= 'Z' ? c + 32 : c); i++; continue; } if ((c & 0xE0) != 0xC0 || i + 1 >= s.size()) { o += char(c); i++; continue; }
        uint32_t u = (c & 31) << 6 | (uint8_t(s[i + 1]) & 63); if (u >= 0xC0 && u <= 0xDE && u != 0xD7) u += 32; else if (u >= 0x100 && u <= 0x17E && u != 0x130 && u != 0x131 && u != 0x138 && u != 0x149 && u != 0x178) { bool odd = (u >= 0x139 && u <= 0x148) || u >= 0x179; if ((u & 1) == (odd ? 1u : 0u)) u++; } else if (u >= 0x391 && u <= 0x3A9) u += 32; else if (u >= 0x410 && u <= 0x42F) u += 32; else if (u >= 0x400 && u <= 0x40F) u += 80;
        o += char(0xC0 | u >> 6); o += char(0x80 | (u & 63)); i += 2; } return o;
}
std::string Tree::wrong(const std::string& n) {
    if (n.size() > 600) return "Its name is too long for the SD card"; for (size_t a = 0; a <= n.size();) { size_t b = std::min(n.size(), n.find('/', a)); std::string p = n.substr(a, b - a); if (p.empty() || p == "." || p == "..") return "Its name is not allowed"; for (unsigned char c : p) if (c < 32 || strchr("\\:*?\"<>|", c)) return std::string("An SD card can't keep a name with “") + (c < 32 ? "a hidden character" : std::string(1, char(c))) + "”"; if (p.back() == '.' || p.back() == ' ') return "An SD card can't keep a name that ends with a dot or a space"; if (p.size() > 250) return "Its name is too long for the SD card"; a = b + 1; } return "";
}
Tree::Tree(const std::string& c, const std::string& p, const std::string& s, const std::string& i, const sec::Id& m) : id(i), card(c), path(p), root(c + p), store(s), file(s + "/index/" + hex(i, 12) + ".idx"), tag(hex(i, 8)), me(m), my(sec::number(m)) { now = [] { return (int64_t)time(nullptr); }; }
Tree::~Tree() { for (auto& p : pulls) if (p.fd >= 0) ::close(p.fd); endRead(); if (fdLog >= 0) { logged += record("E"); flush(); ::close(fdLog); } }
std::string Tree::aside() const { std::string n; for (unsigned char c : label.empty() ? id : label) n += c < 32 || strchr("/\\:*?\"<>|", c) ? '-' : char(c); while (!n.empty() && (n.back() == '.' || n.back() == ' ')) n.pop_back(); return card + "/backup/syncsu/" + (n.empty() ? tag : n); } // where replaced and deleted files wait
void Tree::change(Mode m) { if (m == mode) return; mode = m; for (auto& i : mine) if (i.second.off) i.second.dsize = -1; if (m != Send && trouble != Lost) makeDirs(marker()); considerAll(); look(); } // what was changed while it only received counts from now on
int64_t Tree::clock() const { return (int64_t)SDL_GetTicks64() / 1000; }
bool Tree::there() const { Stat s; return !look64(root.c_str(), &s) && S_ISDIR(s.st_mode) && (mode == Send || !look64(marker().c_str(), &s)); } // a folder that is only sent is never written to, not even for the mark
std::string Tree::open(bool first) {
    makeDirs(store + "/index"); makeDirs(store + "/parts"); if (mode != Send && !guard::put(path)) return "This folder belongs to " + guard::owner(path) + "."; if (first) { if (mode != Send) { makeDirs(root); makeDirs(marker()); } ::remove(file.c_str()); }
    bool had = load(); if (!had) { mine.clear(); order.clear(); lower.clear(); same.clear(); fresh(); if (!rewrite()) return "The SD card can't be written."; } trouble = there() ? Fine : Lost; if (trouble == Lost) say(label + ": the folder is not there any more"); return "";
}
void Tree::fresh() { sec::random(&index, sizeof index); index |= 1; } // a new beginning: the others then ask for everything once
// ---- the list on the card: every change is added at the end, so a power cut costs the last lines at most, and those are found again by looking at the files ----
static const char* kHead = "syncSU list 1\n";
static std::string line(const Own& i) { std::string p(1, char(1 | (i.off ? 2 : 0) | (i.young ? 4 : 0))); num(p, (uint64_t)i.dsize, 8); num(p, (uint64_t)i.dtime, 8); return p + bep::put(i); }
void Tree::log(const Own& i) { logged += record(line(i)); records++; if (logged.size() > 256 << 10) flush(); }
void Tree::flush() { if (logged.empty() || fdLog < 0) return; if (!writeAll(fdLog, logged.data(), logged.size())) { trouble = Card; say(label + ": the SD card can't be written"); } fsync(fdLog); logged.clear(); }
bool Tree::load() {
    if (!exists(file) && exists(file + ".new")) ::rename((file + ".new").c_str(), file.c_str()); // the power went between the two
    int fd = ::open(file.c_str(), O_RDONLY | O_BINARY); if (fd < 0) return false; std::string b; { Stat s; if (look64(file.c_str(), &s) || s.st_size > 512 << 20) { ::close(fd); return false; } b.resize((size_t)s.st_size); } bool ok = readAll(fd, &b[0], b.size()); ::close(fd); size_t h = strlen(kHead); if (!ok || b.size() < h + 8 || b.compare(0, h, kHead) != 0) return false;
    size_t p = h; index = num(&b[p], 8); p += 8; if (!index) return false; records = 0; bool ended = false; while (p + 8 <= b.size()) { size_t n = (size_t)num(&b[p], 4); if (n < 1 || n > b.size() - p - 8) break; uint8_t c[32]; sec::sha(&b[p + 8], n, c); if (memcmp(c, &b[p + 4], 4) != 0) break; ended = n == 1; if (ended) { p += 8 + n; continue; } if (n < 18) break; Own i; const char* d = &b[p + 8]; if (!bep::get(d + 17, n - 17, i)) break; i.off = d[0] & 2; i.young = d[0] & 4; i.dsize = (int64_t)num(d + 1, 8); i.dtime = (int64_t)num(d + 9, 8); auto o = mine.find(i.name); if (o != mine.end()) unlink(o->second); seq = std::max(seq, i.seq); link(i); mine[i.name] = std::move(i); records++; p += 8 + n; }
    for (auto o = order.rbegin(); o != order.rend() && young.size() < 500; ++o) if (mine[o->second].young) young.push_front(o->second);
    if (p != b.size() || !ended) { fresh(); return rewrite(); } /* not closed in peace: the others may know of lines that are lost here, and only a new beginning tells them everything again */ if (records > (int)mine.size() * 2 + 500) return rewrite(); fdLog = ::open(file.c_str(), O_WRONLY | O_APPEND | O_BINARY); return fdLog >= 0;
}
bool Tree::rewrite() {
    if (fdLog >= 0) { ::close(fdLog); fdLog = -1; } logged.clear(); std::string t = file + ".new", b = kHead; num(b, index, 8); int fd = ::open(t.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0644); if (fd < 0) return false; bool ok = true; records = 0;
    for (auto& i : mine) { b += record(line(i.second)); records++; if (b.size() > 1 << 20) { ok = ok && writeAll(fd, b.data(), b.size()); b.clear(); } } ok = ok && writeAll(fd, b.data(), b.size()) && fsync(fd) == 0; ok = ::close(fd) == 0 && ok; if (!ok) { ::remove(t.c_str()); return false; } ::remove(file.c_str()); if (::rename(t.c_str(), file.c_str()) != 0) return false; fdLog = ::open(file.c_str(), O_WRONLY | O_APPEND | O_BINARY); return fdLog >= 0;
}
void Tree::link(const Own& i) { order[i.seq] = i.name; if (i.gone) return; lower[fold(i.name)] = i.name; if (i.file() && !i.off && !i.all.empty() && i.size) same.insert({i.all, i.name}); }
void Tree::unlink(const Own& i) { order.erase(i.seq); if (i.gone) return; auto l = lower.find(fold(i.name)); if (l != lower.end() && l->second == i.name) lower.erase(l); auto r = same.equal_range(i.all); for (auto k = r.first; k != r.second; ++k) if (k->second == i.name) { same.erase(k); break; } }
void Tree::set(Own i, bool quiet) { // the new state of one name. quiet: only how it lies on the card, nothing for the others
    auto o = mine.find(i.name); if (o != mine.end()) unlink(o->second); if (!quiet || o == mine.end()) i.seq = ++seq; i.odd = false; i.invalid = false; link(i); log(i); std::string n = i.name; mine[n] = std::move(i); consider(n);
}
// ---- what everybody has to end up with ----
const bep::Info* Tree::winner(const std::string& n) const { const bep::Info* w = nullptr; for (auto& o : others) { if (!o.second.here) continue; auto f = o.second.files.find(n); if (f == o.second.files.end() || f->second.invalid || f->second.odd) continue; if (!w || bep::beats(f->second, *w)) w = &f->second; } return w; }
bool Tree::needs(const std::string& n) {
    cannot.erase(n); if (mode == Send) return false; const bep::Info* w = winner(n); if (!w) return false; auto m = mine.find(n); if (m == mine.end() ? w->gone : m->second.off ? w->ver.against(m->second.ver) != bep::Newer : m->second.gone && !w->gone && w->file() && w->ver.against(m->second.ver) == bep::Apart ? false : w->ver == m->second.ver || !bep::beats(*w, m->second)) return false;
    if (!w->gone) { std::string e = w->link() ? "It is a link, and an SD card can't keep links" : wrong(n); if (e.empty() && !guard::owner(path + "/" + n).empty()) e = "This place belongs to " + guard::owner(path + "/" + n); if (e.empty() && path.size() + n.size() > 700) e = "Its name is too long for the SD card"; if (!e.empty()) { cannot[n] = e; return false; } } return true;
}
void Tree::consider(const std::string& n) { if (needs(n)) { need.insert(n); any = true; } else { need.erase(n); later.erase(n); } }
void Tree::considerAll() { std::set<std::string> v = need; for (auto& c : cannot) v.insert(c.first); for (auto& o : others) if (o.second.here) for (auto& f : o.second.files) v.insert(f.first); need.clear(); for (auto& n : v) consider(n); }
void Tree::fail(const std::string& n, const std::string& why, int secs) { later[n] = {why, clock() + secs}; }
void Tree::meet(const sec::Id& d) { others[d].here = true; considerAll(); }
void Tree::leave(const sec::Id& d) { dropped(d); auto o = others.find(d); if (o == others.end() || !o->second.here) return; o->second.here = false; considerAll(); }
void Tree::forget(const sec::Id& d) { leave(d); others.erase(d); }
void Tree::setIndex(const sec::Id& d, uint64_t x) { Other& o = others[d]; if (o.index == x && x) return; o.index = x; o.last = 0; if (!o.files.empty()) { o.files.clear(); if (o.here) considerAll(); } }
void Tree::take(const sec::Id& d, bep::Index& x, bool update) {
    Other& o = others[d]; std::set<std::string> touched; if (!update) { for (auto& f : o.files) touched.insert(f.first); o.files.clear(); o.last = 0; }
    for (auto& f : x.files) { if (ourPath(f.name)) continue; auto m = mine.find(f.name); if (m != mine.end() && f.hashes && m->second.hashes && m->second.all == f.all && *m->second.hashes == *f.hashes) f.hashes = m->second.hashes; o.last = std::max(o.last, f.seq); touched.insert(f.name); later.erase(f.name); if (f.gone && !later.empty()) { std::string k = fold(f.name); for (auto& l : later) if (l.first.size() == f.name.size() && fold(l.first) == k) l.second.second = 0; } std::string n = f.name; o.files[n] = std::move(f); } o.last = std::max(o.last, x.last); if (o.here) for (auto& n : touched) consider(n);
}
std::vector<bep::Info> Tree::news(int64_t from, size_t most, int64_t& last) const {
    std::vector<bep::Info> v; size_t w = 0; last = from; if (trouble != Fine || hush) return v; for (auto i = order.upper_bound(from); i != order.end() && v.size() < most && w < 1 << 20; ++i) { const Own& m = mine.at(i->second); bep::Info f = m; if (m.off) { f.invalid = true; f.ver.c.clear(); f.hashes = nullptr; f.all.clear(); f.before.clear(); } w += 120 + f.name.size() + f.blocks() * 48; last = i->first; v.push_back(std::move(f)); } return v;
}
bool Tree::read(const bep::Request& r, std::string& data) {
    auto m = mine.find(r.name); if (r.temp || trouble != Fine || m == mine.end() || m->second.gone || m->second.off || !m->second.file() || r.at + r.size > m->second.size) return false; int fd = ::open(full(r.name).c_str(), O_RDONLY | O_BINARY); if (fd < 0) { look(); return false; }
    data.resize((size_t)r.size); bool ok = SEEK(fd, r.at, SEEK_SET) == r.at && readAll(fd, &data[0], data.size()); ::close(fd); if (ok && r.hash.size() == 32) { uint8_t h[32]; sec::sha(data.data(), data.size(), h); ok = memcmp(h, r.hash.data(), 32) == 0; } if (!ok) { data.clear(); look(); } return ok; // changed since it was looked at: nothing wrong goes out
}
// ---- looking at the card ----
void Tree::endRead() { if (fdRead >= 0) ::close(fdRead); fdRead = -1; delete sum; sum = nullptr; hashes.clear(); inBlock = readAt = 0; }
bool Tree::lookStep(int ms) {
    uint64_t t = SDL_GetTicks64() + ms;
    if (walk == Rest) { if (trouble == Doubt) return false; if (trouble == Lost) { int64_t c = clock(); if (c - tried < 5) return false; tried = c; if (!there()) return false; say(label + ": the folder is there again"); } if (!there()) { trouble = Lost; need.clear(); say(label + ": the folder is not there any more"); return true; } trouble = Fine; wantLook = again = false; dirs = {""}; seen.clear(); todo.clear(); twice = {young.begin(), young.end()}; young.clear(); walk = Dirs; hush = true; }
    if (walk == Dirs) { while (!dirs.empty() && SDL_GetTicks64() < t) {
            std::string d = dirs.back(); dirs.pop_back(); DIR* h = opendir((d.empty() ? root : full(d)).c_str()); if (!h) { if (d.empty() || there()) { trouble = Card; say(label + ": “" + d + "” can't be read"); } walk = Rest; hush = false; return true; } // nothing is taken for deleted because it can't be read
            while (auto* e = readdir(h)) { std::string n = e->d_name; if (n == "." || n == "..") continue; n = d.empty() ? n : d + "/" + n; if (ours(n) || (mode != Send && !guard::owner(path + "/" + n).empty())) continue; Stat s; if (look64(full(n).c_str(), &s)) { again = true; seen.insert(n); continue; } auto m = mine.find(n); bool had = m != mine.end() && !m->second.gone; seen.insert(n);
                if (S_ISDIR(s.st_mode)) { dirs.push_back(n); if (had && m->second.dir()) continue; if (mode == Receive) continue; Own i; if (m != mine.end()) i.ver = m->second.ver; i.name = n; i.type = 1; i.perm = 0755; i.time = now(); i.by = my; i.ver.bump(my, (uint64_t)now()); const bep::Info* w = winner(n); if (w && w->dir() && !w->gone) static_cast<bep::Info&>(i) = *w; set(i); continue; }
                int64_t sz = (int64_t)s.st_size, tm = (int64_t)s.st_mtime; if (had && m->second.file() && m->second.dsize == sz && m->second.dtime == tm && (tm || sz > 16 << 20) && (!sz || sz > 1 << 20 || !twice.count(n))) continue; if (mode == Receive && m == mine.end()) continue; if (mode == Receive && m->second.gone) continue; todo.push_back({n, sz, tm}); }
            closedir(h); } if (dirs.empty()) { walk = Reading; buf.resize(1 << 20); hush = false; suspects(); if (mode != Receive) for (auto& m : mine) if (!m.second.gone && !seen.count(m.first)) { hush = true; break; } } return true; }
    if (walk == Reading) { if (todo.empty()) { walk = Missing; return true; } readSome(ms); return true; }
    missing(); walk = Rest; hush = false; buf = std::vector<uint8_t>(); if (again) wantLook = true; if (!cleaned) { cleaned = true; tidyOld(); } flush(); return true;
}
void Tree::suspects() { // a file that was moved over another one keeps its time. When both had the same size and time, only reading tells them apart
    std::set<std::pair<int64_t, int64_t>> gone_; for (auto& m : mine) if (!m.second.gone && m.second.file() && m.second.dsize && !seen.count(m.first)) gone_.insert({m.second.dsize, m.second.dtime}); if (gone_.empty()) return; std::set<std::string> on; for (auto& f : todo) on.insert(f.name); std::vector<Found> v; int64_t all = 0;
    for (auto& m : mine) if (!m.second.gone && m.second.file() && seen.count(m.first) && !on.count(m.first) && gone_.count({m.second.dsize, m.second.dtime})) { v.push_back({m.first, m.second.dsize, m.second.dtime}); all += m.second.dsize; } if (all <= 256 << 20) todo.insert(todo.end(), v.begin(), v.end());
}
bool Tree::readSome(int ms) { // one file, a piece at a time
    Found f = todo.front(); uint64_t t = SDL_GetTicks64() + ms; if (fdRead < 0) { fdRead = ::open(full(f.name).c_str(), O_RDONLY | O_BINARY); if (fdRead < 0) { again = false; fail(f.name, "It can't be read", 60); todo.pop_front(); return true; } sum = new sec::Sha; } const int64_t bs = bep::blockFor(f.size);
    auto close1 = [&] { uint8_t h[32]; sum->end(h); hashes.append((char*)h, 32); delete sum; sum = new sec::Sha; inBlock = 0; };
    while (readAt < f.size) { int64_t n = std::min<int64_t>({(int64_t)buf.size(), f.size - readAt, bs - inBlock}); if (!readAll(fdRead, (char*)buf.data(), (size_t)n)) { endRead(); todo.pop_front(); again = true; return true; } sum->add(buf.data(), (size_t)n); readAt += n; inBlock += n; if (inBlock == bs) close1(); if (SDL_GetTicks64() >= t && readAt < f.size) return true; }
    if (inBlock || !f.size) close1(); std::string h = hashes; endRead(); todo.pop_front(); Stat s; if (look64(full(f.name).c_str(), &s) || (int64_t)s.st_size != f.size || (int64_t)s.st_mtime != f.time) { again = true; return true; } settled(f, h); return true; // still being written: next time
}
void Tree::settled(const Found& f, const std::string& h) {
    auto m = mine.find(f.name); bool had = m != mine.end() && !m->second.gone; std::string all = bep::hashAll(h); if (had && m->second.file() && m->second.size == f.size && m->second.all == all) { Own i = m->second; i.dsize = f.size; i.dtime = f.time; bool was = i.off; i.off = i.young = false; set(i, !was); return; } // touched, but the same
    if (mode == Receive) { if (!had) return; Own i = m->second; i.dsize = f.size; i.dtime = f.time; if (!i.off) say(label + ": " + f.name + " was changed here, and this folder only receives"); bool was = i.off; i.off = true; set(i, was); return; }
    Own i; i.name = f.name; i.size = i.dsize = f.size; i.dtime = now() - f.time < 3 && f.time - now() < 3 ? -1 : f.time; /* so fresh that a second change could carry the same time: it is read once more next time */ i.time = f.time > 0 ? f.time : now(); i.block = bep::blockFor(f.size); i.hashes = std::make_shared<const std::string>(h); i.all = all; i.by = my; if (m != mine.end()) { i.ver = m->second.ver; i.perm = m->second.perm; if (had) i.before = m->second.all; }
    const bep::Info* k = nullptr; for (auto& o : others) { if (!o.second.here) continue; auto g = o.second.files.find(f.name); if (g != o.second.files.end() && !g->second.invalid && !g->second.odd && g->second.same(i) && g->second.ver.against(i.ver) != bep::Older && (!k || bep::beats(g->second, *k))) k = &g->second; } // somebody has exactly this already: it is the same file, not a new change
    if (k) static_cast<bep::Info&>(i) = *k; else i.ver.bump(my, (uint64_t)now()); set(i);
}
void Tree::missing() { // what was here and is not any more
    std::vector<std::string> v; int files = 0, lost = 0; for (auto& m : mine) { if (m.second.gone || (mode == Receive && m.second.off)) continue; files += m.second.file(); if (seen.count(m.first)) continue; v.push_back(m.first); lost += m.second.file(); } seen.clear(); if (v.empty()) { accepted = false; return; } if (!there()) { trouble = Lost; need.clear(); return; }
    if (mode != Receive && !accepted && files >= 10 && lost * 2 > files) { trouble = Doubt; gone = lost; say(label + ": " + std::to_string(lost) + " of " + std::to_string(files) + " files are suddenly gone. Nothing is deleted elsewhere before you say so"); return; } accepted = false;
    for (auto& n : v) { Own i = mine[n]; if (mode == Receive) { i.off = true; set(i); continue; } i.gone = true; i.off = false; i.size = i.dsize = i.dtime = 0; i.hashes = nullptr; i.all.clear(); i.before.clear(); i.by = my; i.time = now(); i.ns = 0; i.ver.bump(my, (uint64_t)now()); set(i); }
}
void Tree::decide(bool everywhere) {
    if (everywhere && trouble == Doubt) { accepted = true; trouble = Fine; look(); return; } if (mode != Send) { makeDirs(root); makeDirs(marker()); } std::vector<std::string> v; for (auto& m : mine) { Stat s; if (!m.second.gone && look64(full(m.first).c_str(), &s)) v.push_back(m.first); } // everything comes back from the others: what is not here counts as never seen
    for (auto& n : v) { unlink(mine[n]); mine.erase(n); } fresh(); rewrite(); trouble = there() ? Fine : Lost; for (auto& o : others) { o.second.files.clear(); o.second.last = 0; o.second.index = 0; } need.clear(); later.clear(); look();
}
void Tree::fetchAgain() { std::vector<std::string> v; for (auto& m : mine) if (m.second.off) v.push_back(m.first); for (auto& n : v) { Stat s; if (!look64(full(n).c_str(), &s) && S_ISREG(s.st_mode)) keep(n); unlink(mine[n]); mine.erase(n); consider(n); } if (!v.empty()) rewrite(); look(); }
void Tree::tidyOld() { // replaced and deleted files stay for 30 days
    const std::string top = aside(); std::vector<std::string> d{top}; std::string limit = stamp(now() - 30 * 86400); int n = 0; std::vector<std::string> all; while (!d.empty()) { std::string p = d.back(); d.pop_back(); DIR* h = opendir(p.c_str()); if (!h) continue; if (p != top) all.push_back(p); while (auto* e = readdir(h)) { std::string l = e->d_name; if (l == "." || l == "..") continue; Stat s; if (look64((p + "/" + l).c_str(), &s)) continue; if (S_ISDIR(s.st_mode)) { d.push_back(p + "/" + l); continue; } size_t k = l.rfind('~'); if (k != std::string::npos && l.size() >= k + 16 && l[k + 9] == '-' && l.compare(k + 1, 15, limit) < 0 && l.compare(k + 1, 2, "20") == 0) n += ::remove((p + "/" + l).c_str()) == 0; } closedir(h); }
    std::sort(all.rbegin(), all.rend()); for (auto& p : all) drop(p); if (n) say(label + ": " + std::to_string(n) + " old versions from before " + limit.substr(0, 8) + " removed");
}
// ---- getting what the others have ----
std::string Tree::parents(const std::string& n) { // the folders above exist, in exactly this spelling
    std::string d = up(n); if (d.empty()) return ""; std::string e = parents(d); if (!e.empty()) return e; auto l = lower.find(fold(d)); if (l != lower.end() && l->second != d) return "There is already “" + l->second + "”, and an SD card does not tell capitals from small letters"; auto m = mine.find(d); if (m != mine.end() && !m->second.gone && m->second.file()) return "A file with the name of its folder is in the way"; Stat s; if (look64(full(d).c_str(), &s)) { if (!mkdirOne(full(d))) return "The folder “" + d + "” could not be made"; } else if (!S_ISDIR(s.st_mode)) return "A file with the name of its folder is in the way"; return "";
}
std::string Tree::keep(const std::string& n) { // out of the way, but not lost
    std::string a, b, v = aside() + "/"; split(n, a, b); std::string t = v + a + "~" + stamp(now()) + b; for (int k = 1; exists(t); k++) t = v + a + "~" + stamp(now() + k) + b; makeDirs(up(t)); return ::rename(full(n).c_str(), t.c_str()) == 0 ? t : "";
}
std::string Tree::conflict(const std::string& n, uint64_t by) { // both stay: ours gets a name of its own, the same way Syncthing does it
    sec::Id x{}; for (int i = 0; i < 8; i++) x[i] = uint8_t(by >> (56 - 8 * i)); std::string a, b; split(n, a, b); std::string t = a + ".sync-conflict-" + stamp(now()) + "-" + sec::brief(x) + b; if (exists(full(t)) || ::rename(full(n).c_str(), full(t).c_str()) != 0) return ""; say(label + ": " + n + " was changed on two devices. Both are kept"); return t;
}
std::string Tree::clear(const std::string& n, const bep::Info& now_, bool& retry) { // makes the place free. "" when it is
    Stat s; retry = false; if (look64(full(n).c_str(), &s)) return ""; auto m = mine.find(n); bool had = m != mine.end() && !m->second.gone; if (S_ISDIR(s.st_mode)) { if (drop(full(n))) return ""; retry = true; return "A folder with the same name is in the way"; }
    const bool known = had && m->second.file() && m->second.dsize == (int64_t)s.st_size && m->second.dtime == (int64_t)s.st_mtime; if (!known) { if (mode == Receive) { return keep(n).empty() ? "The file here could not be put aside" : ""; } look(); retry = true; return "It was just changed here"; } // what was not looked at yet is never overwritten
    if (n.find(".sync-conflict-") == std::string::npos && (m->second.off || bep::clash(now_, m->second))) { Own i = m->second; std::string t = conflict(n, now_.by); if (t.empty()) return "The file here could not be put aside"; if (mode != Receive) { i.name = t; i.off = false; i.ver.c.clear(); i.ver.bump(my, (uint64_t)now()); i.by = my; i.before.clear(); Stat k; if (!look64(full(t).c_str(), &k)) i.dtime = (int64_t)k.st_mtime; set(i); } return ""; }
    return keep(n).empty() ? "The file here could not be put aside" : "";
}
void Tree::revive(Own& i) { // deleted here, changed there, without knowing of each other: what somebody worked on stays. Syncthing 1.x and 2.x decide this differently, so the result is newer than both and everybody takes it
    auto m = mine.find(i.name); if (mode != Both || i.gone || !i.file() || m == mine.end() || !m->second.gone || i.ver.against(m->second.ver) != bep::Apart) return; i.ver.join(m->second.ver); i.ver.bump(my, (uint64_t)now()); i.by = my;
}
bool Tree::giveWay(const std::string& d) { // a file here, and a folder with something in it there, and neither side can go on. The folder wins, and the file stays beside it under another name
    if (d.empty() || mode != Both) return false; if (giveWay(up(d))) return true; auto m = mine.find(d); Stat s; if (m == mine.end() || m->second.gone || !m->second.file() || need.count(d) || look64(full(d).c_str(), &s) || !S_ISREG(s.st_mode)) return false; if ((int64_t)s.st_size != m->second.dsize || (int64_t)s.st_mtime != m->second.dtime) { look(); return false; }
    Own i = m->second, u; std::string t = conflict(d, my); if (t.empty()) return false; u.name = d; u.type = 1; u.perm = 0755; u.ver = i.ver; u.ver.bump(my, (uint64_t)now()); u.by = my; u.time = now(); i.name = t; i.ver.c.clear(); i.ver.bump(my, (uint64_t)now()); i.by = my; i.before.clear(); if (!look64(full(t).c_str(), &s)) i.dtime = (int64_t)s.st_mtime; mkdirOne(full(d)); set(u); set(i); return true;
}
int Tree::begin(const std::string& n) { // 1: done or under way, 0: not now
    const bep::Info* w = winner(n); if (!w) { need.erase(n); return 1; } const bep::Info f = *w; auto l = lower.find(fold(n));
    if (l != lower.end() && l->second != n) { std::string o = l->second; const bep::Info* q = need.count(o) ? winner(o) : nullptr; if (q && q->gone && f.file() && mine[o].file() && mine[o].same(f) && !mine[o].off) { std::string e = parents(n), t = store + "/parts/capitals"; Stat s; if (e.empty() && !look64(full(o).c_str(), &s) && (int64_t)s.st_size == mine[o].dsize && (int64_t)s.st_mtime == mine[o].dtime && ::rename(full(o).c_str(), t.c_str()) == 0) { if (::rename(t.c_str(), full(n).c_str()) != 0) { ::rename(t.c_str(), full(o).c_str()); fail(n, "Its name could not be changed", 60); return 0; } Own g; static_cast<bep::Info&>(g) = *q; Own i; static_cast<bep::Info&>(i) = f; look64(full(n).c_str(), &s); i.dsize = f.size; i.dtime = (int64_t)s.st_mtime; set(g); set(i); return 1; } } // only the capitals changed
        if (q && q->gone && remove(o, *q)) return 1; fail(n, "There is already “" + o + "”, and an SD card does not tell capitals from small letters", 120); return 0; }
    std::string e = parents(n); if (!e.empty()) { if (giveWay(up(n))) return 1; fail(n, e, 10); return 0; } auto m = mine.find(n); bool had = m != mine.end() && !m->second.gone; bool retry;
    if (f.dir()) { Stat s; if (look64(full(n).c_str(), &s) || !S_ISDIR(s.st_mode)) { e = clear(n, f, retry); if (e.empty() && !mkdirOne(full(n))) e = "The folder could not be made"; if (!e.empty()) { fail(n, e, retry ? 5 : 60); return 0; } } Own i; static_cast<bep::Info&>(i) = f; set(i); return 1; }
    if (had && !m->second.off && m->second.same(f)) { Own i; static_cast<bep::Info&>(i) = f; i.dsize = m->second.dsize; i.dtime = m->second.dtime; set(i); return 1; } // the same content: only its history is new
    { Stat s; if (!look64(full(n).c_str(), &s) && S_ISDIR(s.st_mode) && !drop(full(n))) { // a folder here, a file there. When something lives in the folder, it stays, and the other side keeps its file under another name
        bool left = false; for (auto k = mine.upper_bound(n + "/"); k != mine.end() && k->first.rfind(n + "/", 0) == 0 && !left; ++k) { const bep::Info* q = k->second.gone || !need.count(k->first) ? nullptr : winner(k->first); left = !k->second.gone && !(q && q->gone); } if (left && mode == Both && had && m->second.dir()) { Own u = m->second; u.ver.bump(my, (uint64_t)now()); u.by = my; u.time = std::max(now(), f.time + 1); u.ns = 0; set(u); return 1; }
        look(); fail(n, "A folder with the same name is in the way", 4); return 0; } }
    Pull p; p.f = f; p.part = store + "/parts/" + tag + "-" + hex(id + "\n" + n + "\n" + f.all, 16) + ".part"; p.st.assign(f.blocks(), 0); auto r = same.equal_range(f.all); for (auto k = r.first; k != r.second; ++k) { const std::string o = k->second; Stat s; const Own& i = mine[o]; if (look64(full(o).c_str(), &s) || (int64_t)s.st_size != i.dsize || (int64_t)s.st_mtime != i.dtime) continue; p.from = o; p.whole = true; const bep::Info* q = need.count(o) ? winner(o) : nullptr; if (!q || !q->gone || q->ver.against(i.ver) != bep::Newer) continue;
        e = clear(n, f, retry); if (!e.empty()) { fail(n, e, retry ? 5 : 60); return 0; } if (::rename(full(o).c_str(), full(n).c_str()) != 0) break; Own g, t; static_cast<bep::Info&>(g) = *q; static_cast<bep::Info&>(t) = f; t.dsize = f.size; t.dtime = look64(full(n).c_str(), &s) ? 0 : (int64_t)s.st_mtime; revive(t); set(t); set(g); return 1; } // moved or copied on the other side: it does not have to come over the network
    if (p.from.empty() && had && !m->second.off && m->second.file() && m->second.block == f.block && m->second.hashes) p.from = n; Stat s; bool part = !look64(p.part.c_str(), &s) && (int64_t)s.st_size <= f.size && s.st_size > 0; long long room = guard::room(card); if (room >= 0 && f.size - (part ? (int64_t)s.st_size : 0) + kSpare > room) { fail(n, "The SD card is full", 60); return 0; }
    p.fd = ::open(p.part.c_str(), (part ? O_RDWR : O_RDWR | O_CREAT | O_TRUNC) | O_BINARY, 0644); if (p.fd < 0) { fail(n, "The SD card can't be written", 60); return 0; } if (f.size >= 4294967295ll && !part && !grow(p.fd, f.size)) { ::close(p.fd); ::remove(p.part.c_str()); fail(n, "It is larger than 4 GB, and this SD card (FAT32) can't keep such a file", 3600); return 0; } if (!f.size) p.wrote = f.blocks(); else p.checking = part; pulls.push_back(std::move(p)); return 1;
}
void Tree::stop(Pull& p) { if (p.fd >= 0) ::close(p.fd); p.fd = -1; }
bool Tree::advance(Pull& p, int ms, const Ask& ask, bool& dead) { // one piece of one file; true when something happened
    uint64_t t = SDL_GetTicks64() + ms; bool did = false; const size_t n = p.f.blocks(); std::string b; auto good = [&](size_t i) { uint8_t h[32]; sec::sha(b.data(), b.size(), h); return memcmp(h, p.f.hash(i), 32) == 0; }; dead = false; const bep::Info* w = winner(p.f.name); if (!w || w->all != p.f.all || !need.count(p.f.name)) { dead = true; return true; } // meanwhile there is a newer one
    if (p.checking) { while (p.wrote < n) { b.resize((size_t)p.f.len(p.wrote)); if (SEEK(p.fd, p.f.at(p.wrote), SEEK_SET) < 0 || !readAll(p.fd, &b[0], b.size()) || !good(p.wrote)) { p.checking = false; break; } p.st[p.wrote++] = 2; if (SDL_GetTicks64() >= t) return true; } p.checking = false; did = true; }
    int from = -1; const Own* old = nullptr; if (!p.from.empty()) { auto m = mine.find(p.from); if (m != mine.end() && !m->second.gone) old = &m->second; } auto local = [&](size_t i) { return old && !p.bad.count(me) && (p.whole || (i < old->blocks() && !memcmp(old->hash(i), p.f.hash(i), 32) && old->len(i) == p.f.len(i))); };
    while (p.wrote < n) { auto e = p.early.find(p.wrote); if (e != p.early.end()) { b = std::move(e->second); p.early.erase(e); p.held -= (int64_t)b.size(); } else if (!p.st[p.wrote] && local(p.wrote)) { if (from < 0) from = ::open(full(p.from).c_str(), O_RDONLY | O_BINARY); b.resize((size_t)p.f.len(p.wrote)); if (from < 0 || SEEK(from, p.f.at(p.wrote), SEEK_SET) < 0 || !readAll(from, &b[0], b.size()) || !good(p.wrote)) { p.bad.insert(me); break; } } else break;
        if (SEEK(p.fd, p.f.at(p.wrote), SEEK_SET) < 0 || !writeAll(p.fd, b.data(), b.size())) { if (from >= 0) ::close(from); long long r = guard::room(card); fail(p.f.name, r >= 0 && r < kSpare ? "The SD card is full" : p.f.at(p.wrote) + (int64_t)b.size() > 4294967295ll ? "It is larger than 4 GB, and this SD card (FAT32) can't keep such a file" : "The SD card can't be written", 60); dead = true; return true; }
        p.st[p.wrote++] = 2; did = true; if (SDL_GetTicks64() >= t) break; }
    if (from >= 0) ::close(from);
    for (size_t i = p.wrote; i < n && ahead < kAhead; i++) { if (p.st[i] || local(i)) continue; const sec::Id* to = nullptr; bep::Request r; r.id = ids + 1; r.folder = id; r.name = p.f.name; r.at = p.f.at(i); r.size = int32_t(p.f.len(i)); r.hash.assign(p.f.hash(i), 32); r.block = int32_t(i); bool some = false;
        for (auto& o : others) { if (!o.second.here || p.bad.count(o.first)) continue; auto f = o.second.files.find(p.f.name); if (f == o.second.files.end() || f->second.invalid || f->second.odd || f->second.gone || f->second.all != p.f.all) continue; some = true; if (ask(o.first, r)) { to = &o.first; break; } }
        if (!some && p.asked.empty()) { fail(p.f.name, "No connected device can give it right now", 30); dead = true; return true; } if (!to) break; ids = ids >= 0x7FFFFFF0 ? 0 : ids + 1; p.asked[r.id] = {*to, i}; p.st[i] = 1; p.held += r.size; ahead += r.size; did = true; } return did;
}
bool Tree::answer(const sec::Id& d, bep::Response& r) {
    for (auto& p : pulls) { auto a = p.asked.find(r.id); if (a == p.asked.end() || a->second.first != d) continue; size_t i = a->second.second; p.asked.erase(a); uint8_t h[32]; bool ok = !r.code && (int64_t)r.data.size() == p.f.len(i); if (ok) { sec::sha(r.data.data(), r.data.size(), h); ok = memcmp(h, p.f.hash(i), 32) == 0; } if (!ok) { p.st[i] = 0; p.held -= p.f.len(i); p.bad.insert(d); return true; } moved += (int64_t)r.data.size(); p.early[i] = std::move(r.data); return true; } return false;
}
void Tree::dropped(const sec::Id& d) { for (auto& p : pulls) for (auto a = p.asked.begin(); a != p.asked.end();) { if (a->second.first != d) { ++a; continue; } p.st[a->second.second] = 0; p.held -= p.f.len(a->second.second); a = p.asked.erase(a); } }
bool Tree::finish(Pull& p) { // complete and checked: it takes its place
    bool ok = fsync(p.fd) == 0; ok = ::close(p.fd) == 0 && ok; p.fd = -1; const std::string n = p.f.name, t = full(n); if (!ok) { fail(n, "The SD card can't be written", 60); return false; } std::string e = parents(n); bool retry = false; if (!e.empty()) { fail(n, e, 10); return false; }
    Stat s; const std::string note = store + "/swap"; bool was = !look64(t.c_str(), &s); if (was) writeSafe(note, t + "\n" + p.part + "\n"); e = clear(n, p.f, retry); if (!e.empty()) { ::remove(note.c_str()); fail(n, e, retry ? 5 : 60); return false; } ok = ::rename(p.part.c_str(), t.c_str()) == 0; if (was) ::remove(note.c_str()); if (!ok) { fail(n, "It could not be put in its place", 30); look(); return false; }
    Own i; static_cast<bep::Info&>(i) = p.f; i.dsize = p.f.size; i.dtime = look64(t.c_str(), &s) ? 0 : (int64_t)s.st_mtime; i.young = true; young.push_back(n); if (young.size() > 500) young.pop_front(); revive(i); set(i); return true;
}
void Tree::recover(const std::string& store, std::function<void(const std::string&)> say) { // the power went while a file took the place of its older version: the old one is already aside, the new one is complete
    std::vector<uint8_t> b; std::string f = store + "/swap"; if (!readFile(f, b)) return; std::string s(b.begin(), b.end()); size_t a = s.find('\n'), c = s.find('\n', a + 1); if (a != std::string::npos && c != std::string::npos) { std::string t = s.substr(0, a), p = s.substr(a + 1, c - a - 1); if (!exists(t) && exists(p) && ::rename(p.c_str(), t.c_str()) == 0) say("the last file was put in its place: " + t); } ::remove(f.c_str());
}
bool Tree::remove(const std::string& n, const bep::Info& w) { // deleted on another device
    auto m = mine.find(n); Stat s; Own i; static_cast<bep::Info&>(i) = w; if (m == mine.end() || m->second.gone || look64(full(n).c_str(), &s)) { set(i); return true; }
    if (mode == Both && m->second.file() && !m->second.off && w.ver.against(m->second.ver) == bep::Apart && (w.before.empty() || w.before != m->second.all)) { Own u = m->second; u.ver.join(w.ver); u.ver.bump(my, (uint64_t)now()); u.by = my; set(u); return true; } // and the other way round
    if (S_ISDIR(s.st_mode)) { if (drop(full(n))) { set(i); return true; } bool left = false; for (auto k = mine.upper_bound(n + "/"); k != mine.end() && k->first.rfind(n + "/", 0) == 0; ++k) left |= !k->second.gone && !need.count(k->first); if (mode == Receive) { set(i); return true; } if (left) { Own u = m->second; u.ver = w.ver; u.ver.bump(my, (uint64_t)now()); u.by = my; u.time = now(); set(u); return true; } look(); fail(n, "The folder is not empty here", 30); return false; } // something new lies in it: then it stays, everywhere
    bool retry; std::string e = clear(n, w, retry); if (!e.empty()) { fail(n, e, retry ? 5 : 60); return false; } set(i); return true;
}
void Tree::tidyParts() { for (auto& o : others) if (o.second.here && o.second.last) { any = false; break; } if (any) return; DIR* h = opendir((store + "/parts").c_str()); if (!h) return; std::vector<std::string> v; while (auto* e = readdir(h)) if (!strncmp(e->d_name, tag.c_str(), tag.size())) v.push_back(e->d_name); closedir(h); for (auto& n : v) ::remove((store + "/parts/" + n).c_str()); } // everything arrived: nothing half is left behind
bool Tree::pullStep(int ms, const Ask& ask) {
    if (trouble != Fine) return false; if (need.empty() && pulls.empty()) { if (any) tidyParts(); return false; } uint64_t t = SDL_GetTicks64() + ms; bool did = false; ahead = 0; for (auto& p : pulls) ahead += p.held;
    for (auto p = pulls.begin(); p != pulls.end();) { bool dead = false; did |= advance(*p, std::max(1, ms / (int)pulls.size()), ask, dead); if (dead) { bool over = !need.count(p->f.name); stop(*p); if (over) ::remove(p->part.c_str()); p = pulls.erase(p); continue; } if (!p->checking && p->wrote == p->f.blocks()) { finish(*p); p = pulls.erase(p); did = true; continue; } ++p; }
    const int64_t at = clock(); bool waiting = false; while ((int)pulls.size() < kPulls && ahead < kAhead && SDL_GetTicks64() < t) { // new ones: folders and files first, in order
        auto i = need.upper_bound(cursor); std::string n; for (; i != need.end(); ++i) { cursor = *i; auto l = later.find(*i); if (l != later.end() && l->second.second > at) continue; const bep::Info* w = winner(*i); if (!w || w->gone) continue; bool on = false; for (auto& p : pulls) on |= p.f.name == *i; if (on) continue; n = *i; break; } if (n.empty()) { cursor.clear(); waiting = true; break; } later.erase(n); did |= begin(n) == 1; }
    if (waiting && pulls.empty()) { std::vector<std::string> v; bool open = false; for (auto i = need.rbegin(); i != need.rend(); ++i) { const bep::Info* w = winner(*i); auto l = later.find(*i); bool wait = l != later.end() && l->second.second > at; if (w && !w->gone) { open |= !wait; continue; } if (w && !wait) v.push_back(*i); } if (!open) for (auto& n : v) { if (SDL_GetTicks64() >= t) { did = true; break; } const bep::Info* w = winner(n); if (w && w->gone && need.count(n)) { bep::Info c = *w; later.erase(n); did |= remove(n, c); } } } // then what was deleted, from the inside out
    return did;
}
bool Tree::step(int ms, const Ask& ask) {
    if ((walk != Rest || wantLook) && lookStep(ms)) return true; return pullStep(ms, ask);
}
Tree::Sums Tree::sums() const { Sums s; for (auto& m : mine) if (!m.second.gone) { if (m.second.dir()) s.dirs++; else { s.files++; s.bytes += m.second.size; } } for (auto& n : need) { const bep::Info* w = winner(n); if (!w) continue; if (w->gone) s.needGone++; else if (w->file()) { s.needFiles++; s.needBytes += w->size; } } for (auto& p : pulls) s.needBytes -= std::min<int64_t>(p.f.size, int64_t(p.wrote) * p.f.block); return s; }
std::vector<std::pair<std::string, std::string>> Tree::problems() const { std::vector<std::pair<std::string, std::string>> v; for (auto& c : cannot) v.push_back(c); for (auto& l : later) if (l.second.first != "It was just changed here") v.push_back({l.first, l.second.first}); return v; }
int Tree::conflicts() const { int n = 0; for (auto& m : mine) n += !m.second.gone && m.first.find(".sync-conflict-") != std::string::npos; return n; }
std::vector<std::string> Tree::working() const { std::vector<std::string> v; for (auto& p : pulls) v.push_back(p.f.name); return v; }
