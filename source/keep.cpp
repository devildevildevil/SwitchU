#include "keep.hpp"
#include "library.hpp"
#include <atomic>
#include <ctime>
#include <mutex>
#include <sys/stat.h>
namespace keep {
static const char* kPlaces[] = {"/switch/swiisu/.keep", "/backup/swiisu/keep"}; // the first holds everything, the second only the small files: it is the folder that even a clean install leaves alone
static std::string home() { return plat::saveDir(); } static std::string mark() { return home() + "/keep.txt"; } // this file in the settings folder says: nobody has emptied it
static std::atomic<bool> ending{false}; static std::mutex mx;
struct Row { long long size = 0, time = 0; }; typedef std::map<std::string, Row> Rows;
static bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
static bool skip(const std::string& r) { // what can be made or fetched again
    for (auto p : {"cache/", "updates/", "saves/", "log.", "log-", "diagnostics.txt", "names.cache", "roms.cache", "system-font", "starting", "keep.txt", "cheatsu/search.bin", "backups/package3", "backups/hekate"}) if (starts(r, p)) return true;
    for (auto e : {".tmp", ".part", ".new", ".next"}) { size_t n = std::string(e).size(); if (r.size() > n && r.compare(r.size() - n, n, e) == 0) return true; } return false;
}
static bool small(const std::string& r, const Row& w) { return w.size <= 4 << 20 && !starts(r, "media/") && !starts(r, "platforms/") && r != "accounts.ini"; } // keys stay out of the folder that people copy around
static void walk(const std::string& rel, Rows& v, int deep) {
    for (auto& i : listDir(home() + (rel.empty() ? "" : "/" + rel))) { std::string r = rel.empty() ? i.name : rel + "/" + i.name; if (r.find('\t') != std::string::npos || r.find('\n') != std::string::npos) continue; if (i.dir) { if (deep < 5 && !skip(r + "/")) walk(r, v, deep + 1); continue; } struct stat s; if (!skip(r) && !stat((home() + "/" + r).c_str(), &s) && s.st_size <= 24 << 20) v[r] = {(long long)s.st_size, (long long)s.st_mtime}; }
}
static long long read(const std::string& place, Rows& v) { // 0: no complete copy here
    std::vector<uint8_t> b; v.clear(); if (!readFile(place + "/list.txt", b)) return 0; std::string s(b.begin(), b.end()); long long at = 0; if (sscanf(s.c_str(), "swiisu keep 1 %lld", &at) != 1 || s.size() < 5 || s.compare(s.size() - 5, 5, "\nend\n")) return 0;
    for (size_t p = s.find('\n') + 1; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)); std::string l = s.substr(p, e - p); p = e + 1; Row r; int n = 0; if (sscanf(l.c_str(), "%lld %lld\t%n", &r.size, &r.time, &n) == 2 && n) v[l.substr(n)] = r; } return at > 0 ? at : 1;
}
static void save(const std::string& place, const Rows& v, long long was) { std::string s = "swiisu keep 1 " + std::to_string(std::max<long long>(was + 1, time(nullptr))) + "\n"; for (auto& r : v) s += std::to_string(r.second.size) + " " + std::to_string(r.second.time) + "\t" + r.first + "\n"; makeDirs(place); writeSafe(place + "/list.txt", s + "end\n"); }
static bool put(const std::string& from, const std::string& to) { makeDirs(to.substr(0, to.rfind('/'))); std::string t = to + ".tmp"; if (!copyChecked(from, t)) return false; remove(to.c_str()); if (rename(t.c_str(), to.c_str()) == 0) return true; remove(t.c_str()); return false; }
static bool noCard() { return !exists(plat::sd() + "/switch"); } // taken out or failing: nothing is made in its place
static bool between() { return exists(plat::sd() + "/config/switchu"); } // the user went back to a version with the old name: that folder is the true one
int bring() {
    std::lock_guard<std::mutex> g(mx); if (noCard() || exists(mark()) || between()) return 0; Rows best, r; long long at = 0; std::string from; for (auto p : kPlaces) { std::string d = plat::sd() + p; long long t = read(d, r); if (t > at && !r.empty() && exists(d + "/files/swiisu.cfg")) { at = t; best = r; from = d; } } if (!at) return 0;
    makeDirs(home()); if (exists(home() + "/swiisu.cfg")) makeBackup(); int n = 0, bad = 0; for (auto& i : best) { std::string f = from + "/files/" + i.first; if (!exists(f)) continue; (put(f, home() + "/" + i.first) ? n : bad)++; }
    if (!bad) writeSafe(mark(), "Made by swiiSU. If this file is missing, the folder was emptied from outside, and swiiSU brings everything back from /switch/swiisu/.keep\n"); note("the settings folder had been emptied: " + std::to_string(n) + " files are back" + (bad ? ", " + std::to_string(bad) + " could not be written" : "")); return n;
}
void mirror(bool quick) {
    std::lock_guard<std::mutex> g(mx); if (noCard() || !exists(home() + "/swiisu.cfg") || between()) return; bool known = exists(mark()); Rows had[2], now; long long at[2]; for (int i = 0; i < 2; i++) { at[i] = read(plat::sd() + kPlaces[i], had[i]); if (at[i] && !known) return; } // emptied, and not brought back yet: the copy must not follow
    if (quick && !at[0]) return; if (quick) { for (auto& i : listDir(home())) { struct stat s; if (!i.dir && !skip(i.name) && !stat((home() + "/" + i.name).c_str(), &s) && s.st_size <= 1 << 20) now[i.name] = {(long long)s.st_size, (long long)s.st_mtime}; } } else walk("", now, 0);
    for (int i = 0; i < 2; i++) {
        std::string d = plat::sd() + kPlaces[i]; Rows want = quick ? had[i] : Rows(); if (quick && !at[i]) continue; bool whole = true; int n = 0; if (quick) for (auto r = want.begin(); r != want.end();) if (r->first.find('/') == std::string::npos && !now.count(r->first) && !exists(home() + "/" + r->first)) { remove((d + "/files/" + r->first).c_str()); r = want.erase(r); n++; } else ++r;
        for (auto& r : now) { if (i && !small(r.first, r.second)) continue; if (ending && !quick) { whole = false; break; } auto o = had[i].find(r.first); std::string to = d + "/files/" + r.first; if (o != had[i].end() && o->second.size == r.second.size && o->second.time == r.second.time && exists(to)) { want[r.first] = r.second; continue; } if (put(home() + "/" + r.first, to)) { want[r.first] = r.second; n++; } else whole = false; }
        if (!whole) for (auto& r : had[i]) if (!want.count(r.first) && exists(d + "/files/" + r.first)) want.insert(r); // cut short: what was kept before still counts
        if (!quick && whole) for (auto& r : had[i]) if (!now.count(r.first)) { remove((d + "/files/" + r.first).c_str()); n++; } // thrown away by the user
        if (!n && at[i]) continue; save(d, want, at[i]);
    }
    if (!known) { Rows r; if (read(plat::sd() + kPlaces[0], r)) writeSafe(mark(), "Made by swiiSU. If this file is missing, the folder was emptied from outside, and swiiSU brings everything back from /switch/swiisu/.keep\n"); }
}
void one(const char* file) {
    std::lock_guard<std::mutex> g(mx); if (noCard() || !exists(mark()) || between()) return; struct stat s; bool here = !stat((home() + "/" + file).c_str(), &s);
    for (auto p : kPlaces) { std::string d = plat::sd() + p; Rows r; long long at = read(d, r); if (!at) continue; std::string to = d + "/files/" + file; if (here && put(home() + "/" + file, to)) r[file] = {(long long)s.st_size, (long long)s.st_mtime}; else { remove(to.c_str()); r.erase(file); } save(d, r, at); }
}
void stop() { ending = true; }
}
