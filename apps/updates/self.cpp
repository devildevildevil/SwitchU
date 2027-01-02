#include "self.hpp"
#include "boost.hpp"
#include "json.hpp"
#include "library.hpp"
#include "net.hpp"
#include "unzip.hpp"
#include <algorithm>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
namespace self {
const char* kRepo = "devildevildevil/swiiSU"; static const char* kRepos[] = {kRepo, "devildevildevil/SwitchU"}; static const char* kList = "swiisu.json"; /* update.json is for versions up to Beta 1.5, which only accept the folders they know */ const char* kNoKey = "swiiSU's page on GitHub can't be read without a key right now. Connect it once with a key that may only read it.";
static std::string dir() { return plat::sd() + "/config/swiisu/updates"; } static std::string next() { return dir() + "/next"; } static std::string prev() { return dir() + "/previous/swiisu"; }
static std::string text(const std::string& f) { std::vector<uint8_t> b; return readFile(f, b) ? std::string(b.begin(), b.end()) : ""; }
std::string key() { std::string s = text(dir() + "/github.txt"), o; for (char c : s) { if (c == '\n' || c == '\r') break; if ((unsigned char)c > 32) o += c; } return looksRight(o) ? o : ""; }
bool looksRight(const std::string& k) { if (k.size() < 30 || k.size() > 255 || (k.rfind("github_pat_", 0) && k.rfind("ghp_", 0))) return false; return std::all_of(k.begin(), k.end(), [](unsigned char c) { return isalnum(c) || c == '_'; }); }
bool setKey(const std::string& k) { makeDirs(dir()); if (k.empty()) { remove((dir() + "/github.txt").c_str()); return true; } return writeSafe(dir() + "/github.txt", k + "\n"); }
static std::string auth(const char* accept) { std::string k = key(); return (k.empty() ? "" : "Authorization: Bearer " + k + "\n") + "Accept: " + accept; }
static std::string arrived(const std::string& p) { // a new app travels in the folder of swiiSU, because older updaters refuse folders they do not know. Its place is its own folder
    const std::string d = "/switch/swiisu/"; if (p.rfind(d, 0) != 0 || p.size() < d.size() + 5 || p.compare(p.size() - 4, 4, ".nro") != 0) return p; std::string n = p.substr(d.size(), p.size() - d.size() - 4); if (n == "swiisu" || n.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos) return p; return "/switch/" + n + "/" + n + ".nro";
}
static bool allowed(const std::string& p) { // an update may only touch what belongs to swiiSU
    if (p.find("..") != std::string::npos || p.find("//") != std::string::npos || p.find(':') != std::string::npos || p.find('\\') != std::string::npos || p.back() == '/') return false; for (auto s : {"/switch/swiisu/", "/switch/cheatsu/", "/switch/flipsu/", "/switch/logbook/", "/switch/tico-nect/", "/switch/boostsu/", "/switch/filesu/", "/switch/syncsu/", "/switch/swiisu-updater/", "/ulaunch/bin/", "/atmosphere/contents/00FF0000B0057C10/"}) if (p.rfind(s, 0) == 0) return p.find("/flags/") == std::string::npos; return false;
}
bool parse(const std::string& s, Edition& e) {
    Json d = Json::parse(s); if (d["format"].s != "1") return false; e.name = d["name"].s; e.build = atoi(d["build"].s.c_str()); e.notes = d["notes"].s; e.tag = d["tag"].s; e.date = d["date"].s; e.files.clear();
    for (auto& f : d["files"].a) { File x; x.path = f["path"].s; x.asset = f["asset"].s; x.sha = f["sha256"].s; x.size = atoll(f["size"].s.c_str()); if (x.path.empty() || !allowed(x.path) || x.asset.empty() || x.sha.size() != 64 || x.size <= 0) { e.files.clear(); return false; } x.path = arrived(x.path); e.files.push_back(x); } return !e.name.empty() && e.build > 0 && !e.files.empty();
}
static bool direct(Edition& e, const char* repo, Job* j) { // the public page itself: no key, and no limit of questions an hour
    const char* t = getenv("SWU_GITHUB"); std::string web = std::string(t ? std::string(t) + "/web" : "https://github.com") + "/" + repo + "/releases/"; std::vector<uint8_t> b; Edition x; if (!net::get(web + "latest/download/" + kList, b, "", j).empty() || !parse(std::string(b.begin(), b.end()), x) || x.tag.empty()) return false;
    for (char c : x.tag) if (!isalnum((unsigned char)c) && c != '-' && c != '.') return false; for (auto& f : x.files) { for (char c : f.asset) if (!isalnum((unsigned char)c) && c != '-' && c != '.') return false; f.url = web + "download/" + x.tag + "/" + f.asset; } e = x; return true;
}
std::string latest(Edition& e, Job* j) {
    for (const char* r : kRepos) { if (direct(e, r, j)) return ""; if (j && j->cancel) return "Stopped."; } // the page had another name before
    const char* t = getenv("SWU_GITHUB"); std::string api = t ? t : "https://api.github.com"; std::vector<uint8_t> b; std::string r; for (const char* p : kRepos) { r = net::get(api + "/repos/" + p + "/releases?per_page=10", b, auth("application/vnd.github+json"), j); if (r.rfind("Nothing was found", 0)) break; } if (r.rfind("The account or key", 0) == 0) return key().empty() ? "GitHub answers 60 questions an hour. Try again later." : kNoKey; if (r.rfind("Nothing was found", 0) == 0) return kNoKey; if (!r.empty()) return r; // GitHub calls a private page "not found"
    Json list = Json::parse(std::string(b.begin(), b.end())); std::string bad = "No version of swiiSU was found on its page.";
    for (auto& d : list.a) { // newest first
        if (d["draft"].s == "true") continue; std::string man; for (auto& a : d["assets"].a) if (a["name"].s == kList) man = a["url"].s; if (man.rfind(api, 0) != 0) continue; r = net::get(man, b, auth("application/octet-stream"), j); if (!r.empty()) return r; Edition x; if (!parse(std::string(b.begin(), b.end()), x)) { bad = "The list of files on GitHub couldn't be read."; continue; } x.tag = d["tag_name"].s; if (x.date.empty()) x.date = d["published_at"].s.substr(0, 10);
        bool all = true; for (auto& f : x.files) { for (auto& a : d["assets"].a) if (a["name"].s == f.asset && atoll(a["size"].s.c_str()) == f.size) f.url = a["url"].s; all &= f.url.rfind(api, 0) == 0; } if (!all) { bad = "This version is still being published. Try again in a few minutes."; continue; } e = x; return "";
    } return bad;
}
static std::string shaOf(const std::string& f, Job* j) { FILE* o = fopen(f.c_str(), "rb"); if (!o) return ""; unzip::Sha h; std::vector<uint8_t> b(1 << 16); size_t n; while ((n = fread(b.data(), 1, b.size(), o)) > 0) { h.add(b.data(), n); if (j && j->cancel) break; } bool bad = ferror(o); fclose(o); return bad || (j && j->cancel) ? "" : h.end(); }
static bool same(const std::string& f, const File& x, Job* j) { struct stat s; return !stat(f.c_str(), &s) && (int64_t)s.st_size == x.size && shaOf(f, j) == x.sha; }
static std::string later(const std::string& p) { return p + ".next"; }
std::vector<size_t> differing(const Edition& e, Job* j) { std::vector<size_t> v; std::string r = plat::sd(); for (size_t i = 0; i < e.files.size(); i++) { if (j) j->note("Comparing " + e.files[i].path.substr(e.files[i].path.rfind('/') + 1)); auto& f = e.files[i]; if (!same(r + f.path, f, j) && !(exists(r + later(f.path)) && same(r + later(f.path), f, j))) v.push_back(i); } return v; }
static std::string plan() { return dir() + "/changing.txt"; } // written before the first file moves, removed after the last
static std::string waiting(size_t i) { return next() + "/" + std::to_string(i) + ".bin"; }
struct Move { std::string from, to; };
static std::vector<Move> moves(const std::string& f) { std::vector<Move> v; std::string s = text(f); if (s.size() < 5 || s.compare(s.size() - 4, 4, "end\n")) return v; for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)), t = s.find('\t', p); if (t < e) v.push_back({s.substr(p, t - p), s.substr(t + 1, e - t - 1)}); p = e + 1; } return v; }
static std::string mine() { return "/switch/swiisu-updater/swiisu-updater.nro"; }
static bool swap(const Move& m, bool keep) { // new file in, old one kept
    std::string r = plat::sd(), to = r + m.to, old = prev() + "/" + mediaKey(m.to); makeDirs(to.substr(0, to.rfind('/'))); if (exists(to)) { if (keep) { remove(old.c_str()); if (rename(to.c_str(), old.c_str())) return false; } else if (remove(to.c_str())) return false; } if (!rename(m.from.c_str(), to.c_str())) return true; if (keep && exists(old)) rename(old.c_str(), to.c_str()); return false;
}
std::string install(const Edition& e, const std::vector<size_t>& w, Job& j, bool& restart) {
    restart = false; std::string root = plat::sd(); if (w.empty()) return ""; makeDirs(next()); size_t n = 0;
    for (size_t i : w) { auto& f = e.files[i]; n++; if (j.cancel) return "Stopped."; std::string name = f.path.substr(f.path.rfind('/') + 1); j.note(std::to_string(n) + " of " + std::to_string(w.size()) + ": " + name); j.total = j.done = 0; if (same(waiting(i), f, nullptr)) continue; std::string r = net::save(f.url, waiting(i), f.size, f.sha, &j, f.url.find("/releases/download/") != std::string::npos ? "" : auth("application/octet-stream")); if (!r.empty()) return r; } // what arrived earlier and is still right is not fetched twice
    j.canCancel = false; j.total = j.done = 0; j.note("Putting the new files in place"); for (size_t i : w) if (!same(waiting(i), e.files[i], nullptr)) return "A file changed on the SD card after it was checked. Nothing was replaced. Try again.";
    for (size_t i : w) if (e.files[i].path.rfind(boost::kPart, 0) == 0) { boost::turn(boost::Off); for (int k = 0; k < 60 && boost::alive(); k++) SDL_Delay(100); if (boost::alive()) return "Boost is still running. Close the open game and try again."; }
    makeDirs(prev()); std::vector<Move> v; std::string s, own; for (size_t i : w) { auto& f = e.files[i]; bool me = f.path == mine(); if (me) own = f.path; std::string to = me ? later(f.path) : f.path; v.push_back({waiting(i), to}); s += waiting(i) + "\t" + to + "\n"; restart |= f.path.rfind("/ulaunch/bin/uSystem/", 0) == 0; }
    if (!writeSafe(plan(), s + "end\n")) return "A file could not be written. Is the SD card full?"; std::string list, bad; size_t k = 0; for (; k < v.size(); k++) { bool had = exists(root + v[k].to); if (!swap(v[k], true)) { bad = "“" + v[k].to.substr(v[k].to.rfind('/') + 1) + "” is in use. Restart the console and try again before opening anything else."; break; } list += std::string(had ? "=" : "+") + "\t" + v[k].to + "\n"; }
    if (!bad.empty()) { while (k-- > 0) { std::string to = root + v[k].to, old = prev() + "/" + mediaKey(v[k].to); rename(to.c_str(), v[k].from.c_str()); if (exists(old)) rename(old.c_str(), to.c_str()); } remove(plan().c_str()); return bad + " Nothing was changed."; }
    for (auto& m : v) { std::string was = formerly(m.to); if (was.empty()) continue; std::string old = prev() + "/" + mediaKey(was); remove(old.c_str()); if (copyChecked(root + was, old)) list += "=\t" + was + "\n"; } // forward again from a version with the old names: that one can be put back too
    writeSafe(prev() + "/files.txt", list + "end\n"); remove(plan().c_str()); if (restart) renewHome(); note("swiiSU " + e.name + ": " + std::to_string(w.size()) + " files replaced"); return "";
}
void recover() { auto v = moves(plan()); for (auto& m : v) { modern(m.from); modern(m.to); } if (v.empty()) { remove(plan().c_str()); return; } makeDirs(prev()); int n = 0; for (auto& m : v) if (exists(m.from)) n += swap(m, true); note("an update was cut short and has been finished, files: " + std::to_string(n)); remove(plan().c_str()); }
void finish(const std::string& own) { std::string r = plat::sd(), n = r + later(own), to = r + own; if (!exists(n)) return; std::string old = prev() + "/" + mediaKey(own); makeDirs(prev()); if (exists(to)) { remove(old.c_str()); if (rename(to.c_str(), old.c_str())) return; } if (rename(n.c_str(), to.c_str()) && exists(old)) rename(old.c_str(), to.c_str()); }
bool canUndo() { return !moves(prev() + "/files.txt").empty(); }
std::string undo(bool* off) { // the updater itself stays new: it can always go forward again
    std::string root = plat::sd(), bad; if (exists(root + boost::kPart)) { boost::turn(boost::Off); for (int k = 0; k < 60 && boost::alive(); k++) SDL_Delay(100); } bool before = false; for (auto& m : moves(prev() + "/files.txt")) { if (m.to.size() > 5 && m.to.compare(m.to.size() - 5, 5, ".next") == 0) continue; std::string now = m.to; modern(now); if (now != m.to) { before = true; remove((root + now).c_str()); rmdir((root + now.substr(0, now.rfind('/'))).c_str()); makeDirs(root + m.to.substr(0, m.to.rfind('/'))); } std::string to = root + m.to, old = prev() + "/" + mediaKey(m.to); if (m.from == "+") { remove(to.c_str()); if (arrived(m.to) != m.to) remove((root + arrived(m.to)).c_str()); continue; } if (!exists(old)) { bad = "Some of the old files are missing."; continue; } remove(to.c_str()); if (rename(old.c_str(), to.c_str())) bad = "Some files are in use. Restart the console and try again."; } if (bad.empty()) { remove((prev() + "/files.txt").c_str()); if (before && homeOn() && homeTooNewForOld()) { *off = setHome(false).empty(); note("that version can't be the HOME Menu on this firmware: Nintendo's menu comes with the next restart"); } else renewHome(); drawingsBack(); if (before) { const char* tool = "/switch/switchu-updates/switchu-updates.nro"; if (!exists(root + tool)) { makeDirs(root + "/switch/switchu-updates"); copyChecked(root + mine(), root + tool); } /* that version looks for it there */ oldNameAgain(); } } return bad;
}
}
