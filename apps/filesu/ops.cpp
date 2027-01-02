#include "ops.hpp"
#include "guard.hpp"
#include "library.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
namespace ops {
static std::string leaf(const std::string& p) { return p.substr(p.rfind('/') + 1); } static std::string up(const std::string& p) { size_t k = p.rfind('/'); return k == std::string::npos || k == 0 ? "/" : p.substr(0, k); }
static std::string join(const std::string& d, const std::string& n) { return (d == "/" ? "" : d) + "/" + n; }
static std::string low(std::string s) { for (auto& c : s) c = char(tolower((unsigned char)c)); return s; }
static bool before(const File& a, const File& b) { // folders first, and 2 before 10
    if (a.dir != b.dir) return a.dir; std::string x = low(a.name), y = low(b.name); size_t i = 0, j = 0; auto dig = [](char c) { return c >= '0' && c <= '9'; };
    while (i < x.size() && j < y.size()) { if (dig(x[i]) && dig(y[j])) { size_t p = i, q = j; while (p < x.size() && x[p] == '0') p++; while (q < y.size() && y[q] == '0') q++; size_t e = p, f = q; while (e < x.size() && dig(x[e])) e++; while (f < y.size() && dig(y[f])) f++; if (e - p != f - q) return e - p < f - q; int c = x.compare(p, e - p, y, q, f - q); if (c) return c < 0; i = e; j = f; } else { if (x[i] != y[j]) return (unsigned char)x[i] < (unsigned char)y[j]; i++; j++; } } return x.size() - i < y.size() - j || (x.size() - i == y.size() - j && a.name < b.name);
}
bool list(const std::string& dir, std::vector<File>& v) {
    v.clear(); DIR* d = opendir((dir + "/").c_str()); if (!d) return false;
    while (auto* e = readdir(d)) { std::string n = e->d_name; if (n == "." || n == "..") continue; File f; f.name = n;
#ifdef _WIN32
        struct stat s; f.dir = !stat((dir + "/" + n).c_str(), &s) && S_ISDIR(s.st_mode);
#else
        if (e->d_type == DT_UNKNOWN) { struct stat s; f.dir = !stat((dir + "/" + n).c_str(), &s) && S_ISDIR(s.st_mode); } else f.dir = e->d_type == DT_DIR;
#endif
        v.push_back(f); }
    closedir(d); std::sort(v.begin(), v.end(), before); return true;
}
void look(const std::string& p, File& f) { struct stat s; f.size = -1; f.time = 0; if (stat(p.c_str(), &s)) return; f.dir = S_ISDIR(s.st_mode); f.size = f.dir ? -1 : (long long)s.st_size; f.time = (long long)s.st_mtime; }
Sum sum(const std::string& p, Job* j) { Sum r; File f; look(p, f); if (!f.dir) { r.files = 1; r.bytes = std::max<long long>(0, f.size); return r; } r.dirs = 1; std::vector<File> v; if (!list(p, v)) { r.all = false; return r; } for (auto& i : v) { if (j && j->cancel) { r.all = false; break; } Sum s = sum(p + "/" + i.name, j); r.bytes += s.bytes; r.files += s.files; r.dirs += s.dirs; r.all &= s.all; } return r; }
std::string human(long long b) { char s[40]; if (b < 1000) snprintf(s, sizeof s, "%lld bytes", b); else if (b < 1024 * 1024) snprintf(s, sizeof s, "%.0f KB", b / 1024.0 + .49); else if (b < 1024ll * 1024 * 1024) snprintf(s, sizeof s, "%.1f MB", b / 1048576.0); else snprintf(s, sizeof s, "%.2f GB", b / 1073741824.0); return s; }
std::string wrongName(const std::string& n) { if (n.empty() || n == "." || n == "..") return "Write a name first."; for (unsigned char c : n) if (c < 32 || strchr("/\\:*?\"<>|", c)) return "A name can't have any of these: / \\ : * ? \" < > |"; if (n.back() == '.' || n.back() == ' ' || n[0] == ' ') return "A name can't start with a space, or end with a space or a dot."; return n.size() > 200 ? "This name is too long." : ""; }
std::string free(const std::string& dir, const std::string& name) { std::string n = name; size_t d = name.rfind('.'); if (d == std::string::npos || d == 0) d = name.size(); for (int k = 2; exists(dir + "/" + n); k++) n = name.substr(0, d) + " (" + std::to_string(k) + ")" + name.substr(d); return n; }
static std::string not_(const std::string& p) { std::string o = guard::owner(p); if (!o.empty()) return "“" + leaf(p) + "” belongs to " + o + ". It can only be looked at here."; o = guard::holds(p); return o.empty() ? "" : "“" + leaf(p) + "” holds parts of " + o + ". It can't be changed as a whole."; }
static std::string wipe(const std::string& card, const std::string& p, bool dir, Job& j) { // from the inside out; stops at the first thing that does not work
    if (j.cancel) return "Stopped."; if (!guard::change(p)) return not_(p); std::string full = card + p; j.note(leaf(p));
    if (dir) { std::vector<File> v; if (!list(full, v)) return "“" + leaf(p) + "” could not be read."; for (auto& i : v) { std::string e = wipe(card, p + "/" + i.name, i.dir, j); if (!e.empty()) return e; } if (rmdir(full.c_str()) != 0) return "“" + leaf(p) + "” could not be deleted."; }
    else { if (remove(full.c_str()) != 0) return "“" + leaf(p) + "” could not be deleted."; j.done++; } return "";
}
std::string erase(const std::string& card, const std::string& path, Job& j) { std::string p = guard::tidy(path); if (p.empty() || !guard::change(p)) return not_(p); File f; look(card + p, f); if (!exists(card + p)) return "“" + leaf(p) + "” is not there any more."; return wipe(card, p, f.dir, j); }
std::string move(const std::string& card, const std::string& path, const std::string& dir, std::string* to) {
    std::string p = guard::tidy(path), d = guard::tidy(dir); if (p.empty() || !guard::change(p)) return not_(p); if (d.empty() || !guard::put(d)) return "This folder belongs to " + guard::owner(d) + ". Nothing can be put here."; if (up(p) == d) return "It is already here."; if (low(d + "/").rfind(low(p) + "/", 0) == 0) return "A folder can't be moved into itself."; if (!exists(card + p)) return "“" + leaf(p) + "” is not there any more.";
    std::string n = free(card + (d == "/" ? "" : d), leaf(p)), t = join(d, n); if (!guard::owner(t).empty()) return not_(t); if (::rename((card + p).c_str(), (card + t).c_str()) != 0) return "“" + leaf(p) + "” could not be moved."; if (to) *to = t; return "";
}
std::string rename(const std::string& card, const std::string& path, const std::string& name) {
    std::string p = guard::tidy(path), w = wrongName(name); if (p.empty() || !guard::change(p)) return not_(p); if (!w.empty()) return w; std::string t = join(up(p), name); if (t == p) return ""; if (!guard::owner(t).empty()) return "This name is kept for " + guard::owner(t) + "."; bool caps = low(t) == low(p); if (!caps && exists(card + t)) return "There is already something called “" + name + "” here.";
    if (caps) { std::string m = card + up(p) + "/" + free(card + up(p), ".renaming"); if (::rename((card + p).c_str(), m.c_str()) != 0) return "The name could not be changed."; if (::rename(m.c_str(), (card + t).c_str()) != 0) { ::rename(m.c_str(), (card + p).c_str()); return "The name could not be changed."; } return ""; } // only capitals changed: the card takes both for the same name
    return ::rename((card + p).c_str(), (card + t).c_str()) == 0 ? "" : "The name could not be changed.";
}
std::string newFolder(const std::string& card, const std::string& dir, const std::string& name) { std::string d = guard::tidy(dir), w = wrongName(name); if (d.empty() || !guard::put(d)) return "This folder belongs to " + guard::owner(d) + ". Nothing can be put here."; if (!w.empty()) return w; std::string t = join(d, name); if (!guard::owner(t).empty()) return "This name is kept for " + guard::owner(t) + "."; if (exists(card + t)) return "There is already something called “" + name + "” here."; return mkdirOne(card + t) ? "" : "The folder could not be made."; }
static std::string one(const std::string& a, const std::string& b, Job& j) { // under another name until it is complete
    std::string t = b + ".copying"; FILE* f = fopen(a.c_str(), "rb"); if (!f) return "“" + leaf(a) + "” could not be read."; FILE* o = fopen(t.c_str(), "wb"); if (!o) { fclose(f); return "The SD card can't be written."; } std::vector<char> b_(1 << 20); long long got = 0; bool ok = true, rd = true;
    while (!j.cancel) { size_t n = fread(b_.data(), 1, b_.size(), f); if (!n) { rd = !ferror(f); break; } if (fwrite(b_.data(), 1, n, o) != n) { ok = false; break; } got += (long long)n; j.done += int(n >> 10); } fclose(f); ok = fclose(o) == 0 && ok; File s; look(t, s); ok = ok && s.size == got;
    if (j.cancel || !ok || !rd) { remove(t.c_str()); return j.cancel ? "Stopped." : !rd ? "“" + leaf(a) + "” could not be read to its end." : got >= 4294967295ll - (1 << 20) ? "“" + leaf(a) + "” is larger than 4 GB, and this SD card (FAT32) can't keep such a file." : "The SD card is full."; } if (::rename(t.c_str(), b.c_str()) != 0) { remove(t.c_str()); return "“" + leaf(a) + "” could not be written."; } return "";
}
static std::string tree(const std::string& a, const std::string& b, bool dir, Job& j) { if (j.cancel) return "Stopped."; j.note(leaf(a)); if (!dir) return one(a, b, j); if (!mkdirOne(b) && !exists(b)) return "The folder “" + leaf(b) + "” could not be made."; std::vector<File> v; if (!list(a, v)) return "“" + leaf(a) + "” could not be read."; for (auto& i : v) { std::string e = tree(a + "/" + i.name, b + "/" + i.name, i.dir, j); if (!e.empty()) return e; } return ""; }
std::string copy(const std::string& from, const std::string& card, const std::string& dir, Job& j) {
    std::string d = guard::tidy(dir); if (d.empty() || !guard::put(d)) return "This folder belongs to " + guard::owner(d) + ". Nothing can be put here."; if (!exists(from)) return "“" + leaf(from) + "” is not there any more."; File f; look(from, f); std::string into = card + (d == "/" ? "" : d); if (f.dir && low(into + "/").rfind(low(from) + "/", 0) == 0) return "A folder can't be copied into itself.";
    j.note("Looking"); Sum s = sum(from, &j); if (j.cancel) return "Stopped."; long long r = guard::room(card); if (r >= 0 && s.bytes + (8 << 20) > r) return "There is not enough room: " + human(s.bytes) + " are needed, " + human(r) + " are free."; j.total += int(s.bytes >> 10) + 1; std::string n = free(into, leaf(from)), t = join(d, n); if (!guard::owner(t).empty()) return not_(t); return tree(from, into + "/" + n, f.dir, j);
}
}
