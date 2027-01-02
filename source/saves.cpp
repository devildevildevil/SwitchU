#include "saves.hpp"
#include "library.hpp"
#include <algorithm>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
namespace saves {
static std::string vault() { return plat::sd() + "/backup/swiisu/saves"; } // not in /config: packs empty that folder
static uint32_t crc(uint32_t c, const uint8_t* p, size_t n) { static uint32_t t[256]; if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; t[i] = k; } c = ~c; while (n--) c = t[(c ^ *p++) & 255] ^ (c >> 8); return ~c; }
std::string human(int64_t b) { char s[32]; if (b < 1024 * 1024) snprintf(s, sizeof s, "%d KB", int((b + 1023) / 1024)); else snprintf(s, sizeof s, "%.1f MB", b / 1048576.0); return s; }
static bool walk(const std::string& root, const std::string& rel, std::vector<SaveFile>& out, int depth = 0) { // folders first, so they exist before their files
    DIR* d = opendir((root + rel + "/").c_str()); if (!d) return false; std::vector<std::string> dirs; bool ok = depth < 24;
    while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n == "." || n == "..") continue; struct stat st; std::string p = rel + "/" + n; if (stat((root + p).c_str(), &st)) { ok = false; continue; } if (S_ISDIR(st.st_mode)) dirs.push_back(p); else out.push_back({p, 0, (int64_t)st.st_size, false}); }
    closedir(d); for (auto& p : dirs) { out.push_back({p, 0, 0, true}); ok = walk(root, p, out, depth + 1) && ok; } return ok;
}
static bool sum(const std::string& f, uint32_t& c, int64_t& n) { FILE* i = fopen(f.c_str(), "rb"); if (!i) return false; std::vector<uint8_t> b(128 * 1024); size_t k; c = 0; n = 0; while ((k = fread(b.data(), 1, b.size(), i)) > 0) { c = crc(c, b.data(), k); n += k; } bool ok = !ferror(i); fclose(i); return ok; }
static void wipe(const std::string& root) { std::vector<SaveFile> v; walk(root, "", v); for (auto& f : v) if (!f.dir) ::remove((root + f.path).c_str()); for (auto i = v.rbegin(); i != v.rend(); ++i) if (i->dir) rmdir((root + i->path).c_str()); }
static std::string field(const std::string& s) { std::string o; for (char c : s) o += c == '\n' || c == '\t' || c == '\r' ? ' ' : c; return o; }
static bool readInfo(const std::string& dir, SaveCopy& c) {
    std::vector<uint8_t> b; if (!readFile(dir + "/info.txt", b)) return false; std::string s(b.begin(), b.end()); c.dir = dir; bool end = false;
    for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p); if (e == std::string::npos) break; std::string l = s.substr(p, e - p); p = e + 1; size_t q = l.find('='); if (q == std::string::npos) continue; std::string k = l.substr(0, q), v = l.substr(q + 1);
        if (k == "tid") c.tid = v; else if (k == "title") c.title = v; else if (k == "nand") c.nand = v; else if (k == "nandname") c.nandName = v; else if (k == "uid") c.uid = v; else if (k == "user") c.user = v; else if (k == "device") c.device = v == "1"; else if (k == "safety") c.safety = v == "1"; else if (k == "time") c.time = strtoull(v.c_str(), nullptr, 10); else if (k == "end") end = true;
        else if (k == "dir") c.files.push_back({v, 0, 0, true}); else if (k == "file") { SaveFile f; size_t a = v.find('\t'), z = v.find('\t', a + 1); if (a == std::string::npos || z == std::string::npos) return false; f.crc = strtoul(v.c_str(), nullptr, 16); f.size = strtoll(v.c_str() + a + 1, nullptr, 10); f.path = v.substr(z + 1); if (f.path.find("/../") != std::string::npos) return false; c.bytes += f.size; c.files.push_back(f); } }
    return end && c.tid.size() == 16;
}
std::vector<SaveCopy> copies() {
    std::vector<SaveCopy> v; for (auto& t : listDir(vault())) if (t.dir) for (auto& d : listDir(vault() + "/" + t.name)) if (d.dir && (d.name.size() < 5 || d.name.substr(d.name.size() - 5) != ".part")) { SaveCopy c; if (readInfo(vault() + "/" + t.name + "/" + d.name, c)) v.push_back(c); }
    std::stable_sort(v.begin(), v.end(), [](const SaveCopy& a, const SaveCopy& b) { return a.time > b.time; }); return v;
}
std::vector<SaveFile> look(const SaveInfo& s, std::string& err) { std::vector<SaveFile> v; std::string root; int64_t jr = 0; err = plat::saveOpen(s, false, root, jr); if (err.empty()) { if (!walk(root, "", v)) err = "Part of this save could not be read."; plat::saveClose(); } return v; }
bool matches(const SaveCopy& c, const SaveInfo& s) {
    std::string root; int64_t jr = 0; if (!plat::saveOpen(s, false, root, jr).empty()) return false; std::vector<SaveFile> v; bool ok = walk(root, "", v); size_t n = 0, m = 0; for (auto& f : v) n += !f.dir; for (auto& f : c.files) m += !f.dir; ok = ok && n == m;
    for (auto& f : c.files) { if (!ok) break; if (f.dir) continue; uint32_t k; int64_t z; ok = sum(root + f.path, k, z) && k == f.crc && z == f.size; } plat::saveClose(); return ok;
}
void remove(const SaveCopy& c) { if (c.dir.rfind(vault() + "/", 0) != 0) return; wipe(c.dir); rmdir(c.dir.c_str()); }
std::string backup(const SaveInfo& s, Job& j, bool safety, SaveCopy* out) {
    std::string root; int64_t jr = 0; std::string e = plat::saveOpen(s, false, root, jr); if (!e.empty()) return e;
    std::vector<SaveFile> v; time_t now = ::time(nullptr); char t[32]; strftime(t, sizeof t, "%Y%m%d-%H%M%S", localtime(&now)); std::string dir = vault() + "/" + s.tid + "/" + plat::nandId() + "-" + t + "-" + (s.device ? "device" : s.uid.substr(0, 8)) + (safety ? "-safety" : ""), part = dir + ".part";
    for (int n = 2; exists(dir) || exists(part); n++) { dir = dir.substr(0, dir.find('~')) + "~" + std::to_string(n); part = dir + ".part"; }
    if (!walk(root, "", v)) e = "Part of this save could not be read, so no copy was made."; else if (!makeDirs(part + "/data")) e = "The SD card can't be written.";
    std::vector<uint8_t> b(256 * 1024); std::string info = "tid=" + s.tid + "\ntitle=" + field(s.title) + "\nnand=" + plat::nandId() + "\nnandname=" + field(plat::nandName()) + "\nuid=" + s.uid + "\nuser=" + field(s.user) + "\ndevice=" + (s.device ? "1" : "0") + "\nsafety=" + (safety ? "1" : "0") + "\ntime=" + std::to_string((long long)now) + "\n";
    for (auto& f : v) {
        if (!e.empty()) break; if (j.cancel) { e = "Stopped."; break; } if (f.dir) { if (!makeDirs(part + "/data" + f.path)) e = "The SD card can't be written."; info += "dir=" + f.path + "\n"; continue; }
        FILE* i = fopen((root + f.path).c_str(), "rb"); FILE* o = i ? fopen((part + "/data" + f.path).c_str(), "wb") : nullptr; if (!i || !o) e = i ? "The SD card can't be written." : "Part of this save could not be read, so no copy was made."; size_t n; f.size = 0;
        while (e.empty() && (n = fread(b.data(), 1, b.size(), i)) > 0) { f.crc = crc(f.crc, b.data(), n); f.size += n; if (fwrite(b.data(), 1, n, o) != n) e = "The SD card is full or can't be written."; }
        if (i) { if (e.empty() && ferror(i)) e = "Part of this save could not be read, so no copy was made."; fclose(i); } if (o && fclose(o) && e.empty()) e = "The SD card is full or can't be written.";
        uint32_t c; int64_t z; if (e.empty() && (!sum(part + "/data" + f.path, c, z) || c != f.crc || z != f.size)) e = "The copy didn't match the original, so it was thrown away."; char h[40]; snprintf(h, sizeof h, "file=%08x\t%lld\t", f.crc, (long long)f.size); info += h + f.path + "\n";
    }
    plat::saveClose(); if (e.empty() && !writeSafe(part + "/info.txt", info + "end=1\n")) e = "The SD card can't be written."; if (e.empty() && rename(part.c_str(), dir.c_str())) e = "The copy could not be finished.";
    if (!e.empty()) { wipe(part); rmdir(part.c_str()); return e; } if (out) { *out = SaveCopy(); if (!readInfo(dir, *out)) return "The copy could not be read back."; } return "";
}
static std::string verify(const SaveCopy& c) { for (auto& f : c.files) { if (f.dir) continue; uint32_t k; int64_t z; if (!sum(c.dir + "/data" + f.path, k, z) || k != f.crc || z != f.size) return "This copy is damaged, so it was not used. Your save here is unchanged."; } return ""; }
static std::string write(const SaveCopy& c, const SaveInfo& t, Job& j) { // clears the save, writes in steps the save's journal can hold, reads back
    std::string root; int64_t jr = 0; std::string e = plat::saveOpen(t, true, root, jr); if (!e.empty()) return e; wipe(root); if (!plat::saveCommit()) e = "The save could not be cleared."; 
    size_t step = size_t(std::max<int64_t>(16 * 1024, std::min<int64_t>(256 * 1024, jr / 4))); int64_t room = std::max<int64_t>(step, jr / 2); std::vector<uint8_t> b(step);
    for (auto& f : c.files) {
        if (!e.empty()) break; std::string to = root + f.path; if (f.dir) { if (mkdirOne(to) || exists(to)) { if (!plat::saveCommit()) e = "The save could not be written."; } else e = "The save could not be written."; continue; }
        FILE* i = fopen((c.dir + "/data" + f.path).c_str(), "rb"); FILE* o = fopen(to.c_str(), "wb"); if (!i || !o) e = "The save could not be written."; size_t n; int64_t held = 0;
        while (e.empty() && (n = fread(b.data(), 1, b.size(), i)) > 0) { if (held + (int64_t)n > room) { bool ok = fclose(o) == 0 && plat::saveCommit(); o = ok ? fopen(to.c_str(), "ab") : nullptr; if (!o) { e = "The save could not be written."; break; } held = 0; } if (fwrite(b.data(), 1, n, o) != n) e = "The save could not be written. It may not fit."; held += n; }
        if (i) { if (e.empty() && ferror(i)) e = "The SD card could not be read."; fclose(i); } if (o && fclose(o) && e.empty()) e = "The save could not be written. It may not fit."; if (e.empty() && !plat::saveCommit()) e = "The save could not be written."; j.done++;
    }
    for (auto& f : c.files) { if (!e.empty()) break; if (f.dir) continue; uint32_t k; int64_t z; if (!sum(root + f.path, k, z) || k != f.crc || z != f.size) e = "The written save didn't match the copy."; } plat::saveClose(); return e;
}
std::string restore(const SaveCopy& c, const SaveInfo& t, Job& j) {
    if (c.tid != t.tid || c.device != t.device) return "This copy belongs to a different game."; std::string e = verify(c); if (!e.empty()) return e; SaveCopy safe; bool had = plat::saveExists(t);
    if (had) { e = backup(t, j, true, &safe); if (!e.empty()) return "Nothing was changed: a safety copy of the current save could not be made. " + e; } if (j.cancel) return "Stopped. Nothing was changed.";
    j.canCancel = false; plat::holdHome(true); e = plat::savePrepare(t, c.bytes); if (!e.empty()) { plat::holdHome(false); return e; } j.total = j.total + (int)c.files.size(); e = write(c, t, j);
    if (!e.empty()) { if (had) { std::string u = write(safe, t, j); e += u.empty() ? " Your previous save was put back." : " Putting the previous save back also failed. It is safe on the SD card: choose the newest safety copy for this game."; } else e += " This game had no save here before."; }
    plat::holdHome(false); j.canCancel = true; return e;
}
}
