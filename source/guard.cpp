#include "guard.hpp"
#include <cstdlib>
#include <cstring>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/statvfs.h>
#endif
namespace guard {
static const struct { const char *path, *who; } kParts[] = { // all lower case: the card does not tell capitals apart
    {"/atmosphere", "Atmosphère"}, {"/bootloader", "Hekate"}, {"/nintendo", "the console: games and pictures in Nintendo's own format"}, {"/emummc", "the emuMMC, the system that is running"}, {"/sept", "Atmosphère"}, {"/warmboot_mariko", "Hekate"}, {"/ulaunch", "the HOME Menu"}, {"/system volume information", "the SD card"},
    {"/switch/swiisu", "swiiSU"}, {"/switch/swiisu-updater", "swiiSU"}, {"/switch/cheatsu", "swiiSU"}, {"/switch/flipsu", "swiiSU"}, {"/switch/boostsu", "swiiSU"}, {"/switch/logbook", "swiiSU"}, {"/switch/tico-nect", "swiiSU"}, {"/switch/filesu", "swiiSU"}, {"/switch/syncsu", "swiiSU"}, {"/config/swiisu", "swiiSU: your Home and settings"},
    {"/hbmenu.nro", "the Homebrew Menu"}, {"/payload.bin", "the start of the console"}, {"/boot.dat", "the start of the console"}, {"/boot.ini", "the start of the console"}, {"/exosphere.ini", "Atmosphère"}};
static std::string low(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static bool under(const std::string& p, const std::string& d) { return p == d || (p.size() > d.size() && p.compare(0, d.size(), d) == 0 && p[d.size()] == '/'); }
static bool ofGame(const std::string& p) { // /atmosphere/contents/<a game>: mods and cheats, put there by the user. Everything else in that folder is a part of the system or a background program
    const std::string c = "/atmosphere/contents/"; if (p.size() < c.size() + 16 || p.compare(0, c.size(), c) != 0 || (p.size() > c.size() + 16 && p[c.size() + 16] != '/')) return false;
    std::string id = p.substr(c.size(), 16); if (id.find_first_not_of("0123456789abcdef") != std::string::npos) return false; unsigned long long n = strtoull(id.c_str(), nullptr, 16); return n >= 0x0100000000010000ull && n < 0x0200000000000000ull;
}
std::string tidy(const std::string& p) {
    std::vector<std::string> v; for (size_t i = 0; i < p.size();) { size_t e = p.find('/', i); if (e == std::string::npos) e = p.size(); std::string n = p.substr(i, e - i); i = e + 1; while (!n.empty() && n != "." && n != ".." && (n.back() == '.' || n.back() == ' ')) n.pop_back(); if (n.empty() || n == ".") continue; if (n == "..") return ""; v.push_back(n); } // the card itself drops dots and spaces at the end of a name
    std::string o; for (auto& n : v) o += "/" + n; return o.empty() ? "/" : o;
}
std::string owner(const std::string& path) {
    std::string t = tidy(path), p = low(t); if (t.empty()) return "nobody: this path leaves the SD card"; if (p == "/") return ""; if (ofGame(p)) return "";
    for (auto& k : kParts) if (under(p, k.path)) return k.who; if (p.find('/', 1) == std::string::npos && p.size() > 4 && p.compare(p.size() - 4, 4, ".bin") == 0 && (p.rfind("/hekate", 0) == 0 || p.rfind("/fusee", 0) == 0 || p.rfind("/atmosphere", 0) == 0)) return "the start of the console"; return "";
}
std::string holds(const std::string& path) { std::string p = low(tidy(path)); if (p == "/" || p.empty()) return "the whole SD card"; for (auto& k : kParts) { std::string d = k.path; if (d != p && under(d, p)) return k.who; } return ""; }
long long room(const std::string& root) {
#ifdef _WIN32
    ULARGE_INTEGER f; return GetDiskFreeSpaceExA(root.empty() ? "." : root.c_str(), &f, nullptr, nullptr) ? (long long)f.QuadPart : -1;
#else
    struct statvfs s; if (statvfs((root + "/").c_str(), &s) != 0) return -1; return (long long)s.f_bavail * (long long)s.f_frsize;
#endif
}
}
