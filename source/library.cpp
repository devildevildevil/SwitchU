#include "library.hpp"
#include "keep.hpp"
#include "activity.hpp"
#ifdef SWU_TOOL // the tools keep their own log
#define LOGFILE "/log-tool.txt"
#define LOGOLD "/log-tool-previous.txt"
#else
#define LOGFILE "/log.txt"
#define LOGOLD "/log-previous.txt"
#endif
#include "pack.hpp"
#include "job.hpp"
#include "tico.hpp"
#include <new>
#include <stdexcept>
#include <SDL2/SDL.h>
#include <cerrno>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <ctime>
#include <sys/stat.h>
#include <unistd.h>
#ifdef _WIN32
#include <direct.h>
#endif

// dirs: folder names accepted under /roms. cores: RetroArch cores, best first.
const std::vector<SystemDef> kSystems = {
    {"nes", "NES / Famicom", "NES", "cart", 0xC8553D, 0x7A2E22, "nes famicom fc fds", "nes fds unf zip 7z", "nestopia fceumm mesen quicknes"},
    {"snes", "Super Nintendo", "SNES", "cart", 0x7A6BB5, 0x40366F, "snes sfc superfamicom", "sfc smc fig zip 7z", "snes9x snes9x2010 bsnes"},
    {"n64", "Nintendo 64", "N64", "cart", 0x3E8E5A, 0x1D4D30, "n64", "z64 n64 v64 zip", "mupen64plus_next parallel_n64"},
    {"gb", "Game Boy", "GB", "handheld", 0x8A9A5B, 0x4C5830, "gb", "gb zip 7z", "gambatte sameboy mgba"},
    {"gbc", "Game Boy Color", "GBC", "handheld", 0x2FA39A, 0x155A58, "gbc", "gbc gb zip 7z", "gambatte sameboy mgba"},
    {"gba", "Game Boy Advance", "GBA", "handheld", 0x5B5FC7, 0x2C2F75, "gba", "gba zip 7z", "mgba vba_next gpsp"},
    {"nds", "Nintendo DS", "DS", "handheld", 0x8795A8, 0x465264, "nds ds", "nds zip", "melonds desmume"},
    {"gc", "GameCube", "GC", "disc", 0x6F5BA7, 0x382B62, "gc gamecube ngc", "iso rvz gcm ciso gcz wia tgc", "dolphin"},
    {"mastersystem", "Master System", "SMS", "cart", 0xB23A48, 0x5E1A25, "mastersystem sms master-system", "sms zip 7z", "genesis_plus_gx picodrive"},
    {"megadrive", "Mega Drive / Genesis", "MD", "cart", 0x34495E, 0x17212D, "megadrive genesis md", "md gen bin smd zip 7z", "genesis_plus_gx picodrive"},
    {"gamegear", "Game Gear", "GG", "handheld", 0x2D7DA6, 0x143F59, "gamegear gg game-gear", "gg zip 7z", "genesis_plus_gx"},
    {"segacd", "Sega CD / Mega-CD", "SCD", "disc", 0x4A6FA5, 0x22375A, "segacd megacd sega-cd", "cue chd m3u", "genesis_plus_gx picodrive"},
    {"saturn", "Saturn", "SAT", "disc", 0x586F7C, 0x27343C, "saturn", "cue chd m3u ccd", "yabasanshiro yabause kronos"},
    {"dreamcast", "Dreamcast", "DC", "disc", 0xE07A2F, 0x86410F, "dreamcast dc", "gdi cdi chd m3u", "flycast"},
    {"psx", "PlayStation", "PS1", "disc", 0x7D8597, 0x3A3F4B, "psx ps1 playstation", "cue chd pbp m3u iso", "pcsx_rearmed swanstation mednafen_psx"},
    {"psp", "PSP", "PSP", "handheld", 0x3C4F76, 0x18233A, "psp", "iso cso pbp chd", "ppsspp"},
    {"pcengine", "PC Engine / TurboGrafx", "PCE", "cart", 0xD1603D, 0x73301C, "pcengine tg16 pce", "pce cue chd zip", "mednafen_pce_fast mednafen_pce"},
    {"neogeo", "Neo Geo", "NEO", "arcade", 0xC9A227, 0x6F560C, "neogeo", "zip 7z", "fbneo"},
    {"arcade", "Arcade", "ARC", "arcade", 0xD64570, 0x73183A, "arcade fbneo mame", "zip 7z", "fbneo mame2003_plus"},
    {"3ds", "Nintendo 3DS", "3DS", "handheld", 0xC63D4A, 0x641C25, "3ds n3ds", "3ds 3dsx z3dsx cci zcci cxi zcxi", "citra"},
    {"wii", "Wii", "WII", "disc", 0x6FB3CF, 0x33617A, "wii", "iso rvz wbfs gcm ciso gcz wia wad", "dolphin"},
    {"ps2", "PlayStation 2", "PS2", "disc", 0x4F66A8, 0x232F55, "ps2 playstation2", "iso chd cso zso bin img", "play pcsx2"},
    {"virtualboy", "Virtual Boy", "VB", "handheld", 0xB3243A, 0x4E0F1B, "virtualboy vb", "vb vboy zip 7z", "mednafen_vb"},
    {"wonderswan", "WonderSwan", "WS", "handheld", 0x5E8C8A, 0x2B4443, "wonderswan wonderswancolor ws wsc", "ws wsc pc2 zip 7z", "mednafen_wswan"},
    {"sega32x", "Sega 32X", "32X", "cart", 0x3F4A73, 0x1A2038, "sega32x 32x sega-32x", "32x bin zip 7z", "picodrive"},
    {"sg1000", "SG-1000", "SG", "cart", 0x4C7FB0, 0x233E59, "sg1000 sg-1000 sc-3000", "sg sc zip 7z", "genesis_plus_gx"},
    {"atari2600", "Atari 2600", "2600", "cart", 0xA0673A, 0x4B2D18, "atari2600 atari-2600", "a26 bin zip 7z", "stella"},
    {"msx", "MSX", "MSX", "cart", 0x3D78B5, 0x1A3856, "msx msx1 msx2", "rom ri mx1 mx2 dsk cas m3u zip 7z", "bluemsx fmsx"},
    {"colecovision", "ColecoVision", "CV", "cart", 0x565B66, 0x24272E, "colecovision coleco", "col rom zip 7z", "bluemsx gearcoleco"},
    {"naomi", "NAOMI / Atomiswave", "NAOMI", "arcade", 0xD9722E, 0x733710, "naomi atomiswave", "zip 7z", "flycast"},
};
const SystemDef* sysDef(const std::string& id) { for (auto& s : kSystems) if (id == s.id) return &s; return nullptr; }

bool exists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0; }
bool readFile(const std::string& p, std::vector<uint8_t>& out) {
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    bool ok = n > 0 && n < 32 * 1024 * 1024;
    if (ok) { out.resize(n); ok = fread(out.data(), 1, n, f) == (size_t)n; }
    fclose(f); return ok;
}
#ifdef _WIN32 // Windows directory entries carry no type
static bool isDir(dirent*, const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode); }
#else
static bool isDir(dirent* e, const std::string& p) { struct stat st; return e->d_type == DT_DIR || (e->d_type == DT_UNKNOWN && stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)); }
#endif
static std::string lower(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static std::string clean(std::string s) { for (auto& c : s) if (c == '\t' || c == '\n' || c == '\r') c = ' '; return s; }
static bool hasWord(const char* list, const std::string& w) { return !w.empty() && (" " + std::string(list) + " ").find(" " + w + " ") != std::string::npos; }
static bool byName(const Entry& a, const Entry& b) { return lower(a.name) < lower(b.name); }
static thread_local bool cardOk = true; // set to false when a folder that should be readable isn't
std::vector<Item> listDir(const std::string& p) {
    std::vector<Item> v; DIR* d = opendir(p.c_str()); if (!d) { if (errno != ENOENT && errno != ENOTDIR) cardOk = false; return v; }
    while (dirent* e = (errno = 0, readdir(d))) {
        if (e->d_name[0] == '.') continue;
        bool dir = isDir(e, p + "/" + e->d_name);
        v.push_back({e->d_name, dir});
    }
    if (errno && errno != ENOENT) cardOk = false; closedir(d); return v; // some systems report the end of a folder as ENOENT
}

#define list listDir
bool mkdirOne(const std::string& p) {
#ifdef _WIN32
    return _mkdir(p.c_str()) == 0;
#else
    return mkdir(p.c_str(), 0777) == 0;
#endif
}
bool makeDirs(const std::string& p) { if (exists(p)) return true; size_t s = p.rfind('/'); if (s != std::string::npos && s > 0 && p[s - 1] != ':' && !makeDirs(p.substr(0, s))) return false; return mkdirOne(p) || exists(p); }
bool writeFile(const std::string& p, const std::vector<uint8_t>& b) { size_t s = p.rfind('/'); if (s != std::string::npos) makeDirs(p.substr(0, s)); std::string t = p + ".tmp"; FILE* f = fopen(t.c_str(), "wb"); if (!f) return false; bool ok = b.empty() || fwrite(b.data(), 1, b.size(), f) == b.size(); ok = fclose(f) == 0 && ok; if (ok) { remove(p.c_str()); ok = rename(t.c_str(), p.c_str()) == 0; } if (!ok) remove(t.c_str()); return ok; }
// ---- a short log of the last run, so a problem on the console can be found without guessing. Never holds names, keys or games ----
void note(const std::string& s) {
    static SDL_mutex* m = SDL_CreateMutex(); static bool begun = false; SDL_LockMutex(m); std::string f = plat::saveDir() + LOGFILE;
    if (!begun) { begun = true; makeDirs(plat::saveDir()); remove((plat::saveDir() + LOGOLD).c_str()); rename(f.c_str(), (plat::saveDir() + LOGOLD).c_str()); }
    if (FILE* o = fopen(f.c_str(), "a")) { fprintf(o, "%7.2f  %s\n", SDL_GetPerformanceCounter() / (double)SDL_GetPerformanceFrequency() - startedAt(), s.c_str()); fclose(o); } SDL_UnlockMutex(m);
}
char lastStep[64] = "nothing yet"; void step(const char* s) { snprintf(lastStep, sizeof lastStep, "%s", s); }
static std::string marker() { return plat::saveDir() + "/starting"; }
int crashes() { std::vector<uint8_t> b; int n = readFile(marker(), b) && !b.empty() ? b[0] - '0' : 0; n = n < 0 || n > 9 ? 0 : n; makeDirs(plat::saveDir()); std::string s(1, char('0' + std::min(9, n + 1))); writeFile(marker(), std::vector<uint8_t>(s.begin(), s.end())); return n; }
void healthy() { remove(marker().c_str()); }
double startedAt() { static double t = SDL_GetPerformanceCounter() / (double)SDL_GetPerformanceFrequency(); return t; }
bool writeSafe(const std::string& p, const std::string& s) { return writeFile(p, std::vector<uint8_t>(s.begin(), s.end())); } // a crash mid-write must not lose the old file

// ---- the user's own media: /config/swiisu/media/<key>/cover.png and so on ----
static const char* kMedia = "/config/swiisu/media"; static const char* kNames[4] = {"cover", "hero", "logo", "clip"};
std::string mediaKey(const std::string& id) { uint64_t h = 1469598103934665603ULL; for (unsigned char c : id) h = (h ^ c) * 1099511628211ULL; char b[20]; snprintf(b, sizeof b, "%016llx", (unsigned long long)h); return b; }
static Media readMedia(const std::string& key) { Media m; std::string d = std::string(kMedia) + "/" + key; for (auto& i : list(plat::sd() + d)) { size_t p = i.name.find('.'); if (i.dir || p == std::string::npos || i.name.find(".tmp") != std::string::npos) continue; for (int k = 0; k < 4; k++) if (i.name.substr(0, p) == kNames[k]) m.f[k] = d + "/" + i.name; } return m; }
Media mediaOf(const std::string& id) { return readMedia(mediaKey(id)); }
bool setMedia(const std::string& id, int slot, const std::vector<uint8_t>& b, const std::string& ext) {
    std::string d = plat::sd() + kMedia + "/" + mediaKey(id), f = d + "/" + kNames[slot] + "." + ext; if (!b.empty() && !writeFile(f, b)) return false;
    for (auto& i : list(d)) if (i.name.rfind(std::string(kNames[slot]) + ".", 0) == 0 && (b.empty() || d + "/" + i.name != f)) remove((d + "/" + i.name).c_str()); if (!b.empty()) writeSafe(d + "/item.txt", id + "\n"); return true;
}
void scanMedia(Library& l) { l.media.clear(); for (auto& i : list(plat::sd() + kMedia)) if (i.dir) l.media[i.name] = readMedia(i.name); }
std::vector<std::string> soundFiles() { std::vector<std::string> v; for (auto& i : list(plat::sd() + "/config/swiisu/sounds")) { size_t p = i.name.rfind('.'); if (i.dir || p == std::string::npos) continue; std::string x = lower(i.name.substr(p + 1)); if (x == "mp3" || x == "ogg" || x == "wav") v.push_back("/config/swiisu/sounds/" + i.name); } std::sort(v.begin(), v.end()); return v; }

// ---- backup of layout and settings; accounts are never included ----
static std::string backDir() { return plat::saveDir() + "/backups"; }
std::vector<std::string> backups() { std::vector<std::string> v; for (auto& i : list(backDir())) if (!i.dir && i.name.size() > 4 && i.name.substr(i.name.size() - 4) == ".cfg") v.push_back(i.name); std::sort(v.rbegin(), v.rend()); return v; }
std::string makeBackup() { flushSaves(); std::vector<uint8_t> b; if (!readFile(plat::saveDir() + "/swiisu.cfg", b)) return ""; char n[40]; time_t t = time(nullptr); strftime(n, sizeof n, "%Y-%m-%d %H.%M.%S.cfg", localtime(&t)); if (!writeFile(backDir() + "/" + n, b)) return ""; auto v = backups(); for (size_t i = 12; i < v.size(); i++) remove((backDir() + "/" + v[i]).c_str()); return n; }
bool restoreBackup(const std::string& n) { std::vector<uint8_t> b; if (!readFile(backDir() + "/" + n, b) || std::string(b.begin(), b.end()).find("light=") == std::string::npos) return false; makeBackup(); flushSaves(); return writeFile(plat::saveDir() + "/swiisu.cfg", b); }
void autoBackup() { auto v = backups(); if (!exists(plat::saveDir() + "/swiisu.cfg")) return; if (!v.empty()) { char n[40]; time_t t = time(nullptr) - 7 * 86400; strftime(n, sizeof n, "%Y-%m-%d %H.%M.%S.cfg", localtime(&t)); if (v[0] > n) return; } makeBackup(); }

// ---- homebrew ----
struct Assets { uint64_t base, iconOff, iconSize, nacpOff, nacpSize; };
static bool assets(FILE* f, Assets& a) {
    uint8_t h[0x20]; uint32_t size; uint64_t q[4]; char m[8];
    if (fread(h, 1, sizeof h, f) != sizeof h || memcmp(h + 0x10, "NRO0", 4)) return false;
    memcpy(&size, h + 0x18, 4);
    if (fseek(f, size, SEEK_SET) || fread(m, 1, 8, f) != 8 || memcmp(m, "ASET", 4) || fread(q, 8, 4, f) != 4) return false;
    a = {size, q[0], q[1], q[2], q[3]}; return true;
}
bool nroIcon(const std::string& p, std::vector<uint8_t>& out) {
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return false;
    Assets a; bool ok = assets(f, a) && a.iconSize > 0 && a.iconSize < 4 * 1024 * 1024;
    if (ok) { out.resize(a.iconSize); ok = !fseek(f, a.base + a.iconOff, SEEK_SET) && fread(out.data(), 1, a.iconSize, f) == a.iconSize; }
    fclose(f); return ok;
}
const char *kSelf = "/switch/swiisu/swiisu.nro", *kMenu = "/hbmenu.nro", *kKept = "/config/swiisu/hbmenu-original.nro";
static std::string nroTag(const std::string& p, long* size = nullptr) { // "name|version" from the file itself
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return ""; Assets a; char n[0x201] = {}, v[0x11] = {}; bool ok = assets(f, a) && a.nacpSize >= 0x3070;
    if (ok) { fseek(f, a.base + a.nacpOff, SEEK_SET); ok = fread(n, 1, 0x200, f) == 0x200; fseek(f, a.base + a.nacpOff + 0x3060, SEEK_SET); ok = ok && fread(v, 1, 0x10, f) == 0x10; }
    if (size) { fseek(f, 0, SEEK_END); *size = ftell(f); } fclose(f); return ok ? std::string(n) + "|" + v : "";
}
static bool ours(const std::string& t) { for (const char* n : {"swiiSU|", "SwitchU|", "ii" "SwitchU|", "Mare|"}) if (t.rfind(n, 0) == 0) return true; return false; } // the other three: earlier names of this project
static bool isOurs(const std::string& p) { return ours(nroTag(p)); }
bool copyChecked(const std::string& from, const std::string& to) { // writes, then reads back and compares
    std::vector<uint8_t> a(256 * 1024), b(256 * 1024); FILE* i = fopen(from.c_str(), "rb"); if (!i) return false; FILE* o = fopen(to.c_str(), "wb"); if (!o) { fclose(i); return false; }
    size_t n, total = 0; bool ok = true; while (ok && (n = fread(a.data(), 1, a.size(), i)) > 0) { ok = fwrite(a.data(), 1, n, o) == n; total += n; } ok = !ferror(i) && fclose(o) == 0 && ok && total > 0;
    if (ok) { rewind(i); o = fopen(to.c_str(), "rb"); ok = o != nullptr; while (ok) { n = fread(a.data(), 1, a.size(), i); size_t m = fread(b.data(), 1, b.size(), o); ok = n == m && !memcmp(a.data(), b.data(), n); if (!n) break; } if (o) fclose(o); }
    fclose(i); if (!ok) remove(to.c_str()); return ok;
}
static bool install(const std::string& from) { // the menu file is only replaced once a verified copy is ready
    std::string menu = plat::sd() + kMenu, fresh = menu + ".new", old = menu + ".old"; if (!copyChecked(from, fresh)) return false; remove(old.c_str());
    if (rename(menu.c_str(), old.c_str()) != 0) { remove(fresh.c_str()); return false; }
    if (rename(fresh.c_str(), menu.c_str()) != 0) { rename(old.c_str(), menu.c_str()); remove(fresh.c_str()); return false; }
    remove(old.c_str()); return true;
}
bool isMain() { return isOurs(plat::sd() + kMenu); }
static const char* kWanted = "/config/swiisu/menu.txt"; // the user chose swiiSU as the Homebrew Menu. Packs bring their own hbmenu.nro
bool menuLost() { std::string f = plat::sd() + kWanted; if (isMain()) { if (!exists(f)) writeSafe(f, "on\n"); return false; } return exists(f) && isOurs(plat::sd() + kSelf) && !nroTag(plat::sd() + kMenu).empty(); }
std::string setMain(bool on) {
    std::string d = plat::sd(); if (!on) { remove((d + kWanted).c_str()); keep::one("menu.txt"); } if (on == isMain()) return "";
    if (on) {
        if (!isOurs(d + kSelf)) return "swiiSU must be at /switch/swiisu/swiisu.nro on the SD card first."; if (nroTag(d + kMenu).empty()) return "No Homebrew Menu was found to keep as a backup.";
        if (!copyChecked(d + kMenu, d + kKept)) return "The Homebrew Menu could not be backed up. Is the SD card full?"; if (!install(d + kSelf)) return "The change could not be saved. Nothing was replaced."; writeSafe(d + kWanted, "on\n"); keep::one("menu.txt"); return "";
    }
    if (nroTag(d + kKept).empty()) return "The original Homebrew Menu backup is missing. Copy a fresh hbmenu.nro to the SD card instead."; return install(d + kKept) ? "" : "The Homebrew Menu could not be put back. Nothing was changed.";
}
void refreshMain() { std::string d = plat::sd(); long a = 0, b = 0; std::string x = nroTag(d + kSelf, &a), y = nroTag(d + kMenu, &b); if (ours(x) && ours(y) && (x != y || a != b)) install(d + kSelf); }
static void addNro(Library& l, const std::string& rel, const std::string& file) {
    Entry e; e.kind = Kind::Homebrew; e.id = "h:" + rel; e.path = rel; e.name = file.substr(0, file.size() - 4); e.sub = "Homebrew";
    if (FILE* f = fopen((plat::sd() + rel).c_str(), "rb")) {
        Assets a = {}; char n[0x201] = {}, au[0x101] = {}, v[0x11] = {};
        if (assets(f, a) && a.nacpSize >= 0x3070) {
            uint64_t o = a.base + a.nacpOff;
            for (int i = 0; i < 16 && !n[0]; i++) { fseek(f, o + i * 0x300, SEEK_SET); if (fread(n, 1, 0x200, f) + fread(au, 1, 0x100, f) != 0x300) break; }
            fseek(f, o + 0x3060, SEEK_SET); if (fread(v, 1, 0x10, f) != 0x10) v[0] = 0;
        }
        fclose(f); e.bare = a.iconSize == 0;
        if (n[0]) e.name = clean(n);
        if (au[0]) e.sub = clean(au) + (v[0] ? "  ·  v" + clean(v) : "");
    }
    l.homebrew.push_back(e);
}
static bool isNro(const std::string& n) { return n.size() > 4 && lower(n.substr(n.size() - 4)) == ".nro"; }

static bool cardThere() { DIR* d = opendir((plat::sd() + "/").c_str()); if (!d) return false; bool any = readdir(d) != nullptr; closedir(d); return any; }
void scanFixed(Library& l) {
    l.titles.clear(); l.homebrew.clear();
    for (auto& t : plat::titles()) {
        char id[24]; snprintf(id, sizeof id, "t:%016llX", (unsigned long long)t.id);
        Entry e; e.kind = Kind::Title; e.id = id; e.tid = t.id; e.name = clean(t.name); e.sub = clean(t.author); e.minutes = t.minutes; e.last = t.last; e.first = t.first; e.opens = t.opens;
        l.titles.push_back(e);
    }
    std::string base = plat::sd() + "/switch";
    for (auto& i : list(base)) {
        if (!i.dir) { if (isNro(i.name)) addNro(l, "/switch/" + i.name, i.name); continue; }
        for (auto& j : list(base + "/" + i.name)) if (!j.dir && isNro(j.name)) addNro(l, "/switch/" + i.name + "/" + j.name, j.name);
    }
    if (exists(plat::sd() + "/retroarch_switch.nro")) addNro(l, "/retroarch_switch.nro", "retroarch_switch.nro");
    std::sort(l.titles.begin(), l.titles.end(), byName); std::sort(l.homebrew.begin(), l.homebrew.end(), byName);
}

// ---- emulated games ----
static std::string prettify(const std::string& s) { // "Name (USA) [!]" -> "Name"
    std::string o; int d = 0;
    for (char c : s) { if (c == '(' || c == '[') d++; else if ((c == ')' || c == ']') && d) d--; else if (!d) o += c == '_' ? ' ' : c; }
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o.empty() ? s : o;
}
static std::string unxml(std::string s) {
    const char* m[][2] = {{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&#39;", "'"}, {"&amp;", "&"}};
    for (auto& r : m) for (size_t p = 0; (p = s.find(r[0], p)) != std::string::npos; p++) s.replace(p, strlen(r[0]), r[1]);
    return clean(s);
}
static std::string tag(const std::string& s, const char* t) {
    std::string o = std::string("<") + t + ">", c = std::string("</") + t + ">";
    size_t a = s.find(o); if (a == std::string::npos) return ""; a += o.size();
    size_t b = s.find(c, a); return b == std::string::npos ? "" : unxml(s.substr(a, b - a));
}
struct Meta { std::string name, desc; };
static std::map<std::string, Meta> gamelist(const std::string& dir, const std::string& folder) { // ES-DE metadata
    std::map<std::string, Meta> m; std::vector<uint8_t> b;
    if (!readFile(plat::sd() + "/ES-DE/gamelists/" + folder + "/gamelist.xml", b) && !readFile(dir + "/gamelist.xml", b)) return m;
    std::string s(b.begin(), b.end());
    for (size_t p = 0; (p = s.find("<game>", p)) != std::string::npos;) {
        size_t e = s.find("</game>", p); if (e == std::string::npos) break;
        std::string g = s.substr(p, e - p), path = tag(g, "path"); p = e;
        if (path.rfind("./", 0) == 0) path = path.substr(2);
        if (!path.empty()) m[path] = {tag(g, "name"), tag(g, "desc")};
    }
    return m;
}
typedef std::map<std::string, std::string> ArtMap; // file stem -> picture, listed once per system
static void addArt(ArtMap& m, const std::string& rel) {
    for (auto& i : list(plat::sd() + rel)) {
        size_t d = i.name.rfind('.'); if (i.dir || d == std::string::npos) continue;
        std::string x = lower(i.name.substr(d + 1));
        if (x == "png" || x == "jpg" || x == "jpeg" || x == "webp" || (x == "gif" && rel.find("/platforms") == std::string::npos)) m.emplace(i.name.substr(0, d), rel + "/" + i.name);
    }
}
static void walk(Library& l, const SystemDef& s, const std::string& root, const std::string& rel, int depth, std::map<std::string, Meta>& meta, ArtMap& art) {
    auto items = list(plat::sd() + root + rel); bool discs = !strcmp(s.icon, "disc");
    for (auto& i : items) {
        if (i.dir) { if (depth < 3 && i.name != "media") walk(l, s, root, rel + "/" + i.name, depth + 1, meta, art); continue; }
        size_t d = i.name.rfind('.'); if (d == std::string::npos) continue;
        std::string stem = i.name.substr(0, d);
        if (!hasWord(s.exts, lower(i.name.substr(d + 1)))) continue;
        if (discs && lower(i.name.substr(d)) != ".m3u") { // a playlist replaces its separate discs
            size_t k = stem.find(" (Disc"); std::string whole = stem.substr(0, k) + ".m3u";
            if (k != std::string::npos && std::any_of(items.begin(), items.end(), [&](const Item& x) { return x.name == whole; })) continue;
        }
        Entry e; e.kind = Kind::Rom; e.sys = s.id; e.path = root + rel + "/" + i.name; e.id = "r:" + e.path; e.sub = s.name; e.name = prettify(stem);
        auto m = meta.find((rel + "/" + i.name).substr(1));
        if (m != meta.end()) { if (!m->second.name.empty()) e.name = m->second.name; e.desc = m->second.desc; }
        auto a = art.find(stem); if (a != art.end()) e.art = a->second;
        e.name = clean(e.name); l.roms.push_back(e);
    }
}
bool scanAll(Library& l) { // false when the SD card stopped answering part-way: the result must then be thrown away
    cardOk = cardThere(); if (!cardOk) return false; scanFixed(l); scanRoms(l); scanMedia(l); return cardOk && cardThere();
}
void scanRoms(Library& l) {
    l.roms.clear();
    for (std::string home : {"/roms", "/tico/roms"}) { if (home != "/roms" && !exists(plat::sd() + home)) continue; // TICO's own folder counts too
        for (auto& i : list(plat::sd() + home)) {
            if (!i.dir) continue;
            for (auto& s : kSystems) {
                if (!hasWord(s.dirs, lower(i.name))) continue;
                std::string root = home + "/" + i.name; auto meta = gamelist(plat::sd() + root, i.name); ArtMap art;
                addArt(art, "/config/swiisu/art/" + std::string(s.id)); // the user's own icons win
                for (auto base : {root + "/media/", "/ES-DE/downloaded_media/" + i.name + "/"}) for (auto k : {"covers", "miximages", "screenshots"}) addArt(art, base + k);
                addArt(art, "/tico/assets/covers/" + i.name); walk(l, s, root, "", 0, meta, art); break;
            }
        }
    }
    std::sort(l.roms.begin(), l.roms.end(), byName);
}
bool loadRomCache(Library& l) {
    std::vector<uint8_t> b; if (!readFile(plat::saveDir() + "/roms.cache", b)) return false;
    l.roms.clear(); std::string s(b.begin(), b.end());
    for (size_t p = 0; p < s.size();) {
        size_t e = s.find('\n', p); if (e == std::string::npos) break;
        std::vector<std::string> f; size_t q = p;
        while (true) { size_t t = s.find('\t', q); if (t == std::string::npos || t > e) { f.push_back(s.substr(q, e - q)); break; } f.push_back(s.substr(q, t - q)); q = t + 1; }
        p = e + 1; if (f.size() != 5) continue;
        auto* d = sysDef(f[0]); if (!d) continue;
        Entry r; r.kind = Kind::Rom; r.sys = f[0]; r.path = f[1]; r.id = "r:" + r.path; r.name = f[2]; r.art = f[3]; r.desc = f[4]; r.sub = d->name; l.roms.push_back(r);
    }
    return !l.roms.empty();
}
// Names and play time of installed games, so Home is complete the moment it opens. The console is asked again right after.
void loadNames(Library& l) {
    std::vector<uint8_t> b; if (!readFile(plat::saveDir() + "/names.cache", b)) return; std::string s(b.begin(), b.end());
    for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p); if (e == std::string::npos) break; std::vector<std::string> f; for (size_t q = p; q <= e;) { size_t t = std::min(e, s.find('\t', q)); f.push_back(s.substr(q, t - q)); q = t + 1; } p = e + 1; if (f.size() != 5 && f.size() != 7) continue;
        Entry r; r.name = f[1]; r.sub = f[2]; if (f[0].size() == 18 && f[0].rfind("t:", 0) == 0) { r.kind = Kind::Title; r.id = f[0]; r.tid = strtoull(f[0].c_str() + 2, nullptr, 16); r.minutes = atoi(f[3].c_str()); r.last = strtoull(f[4].c_str(), nullptr, 10); if (f.size() == 7) { r.opens = atoi(f[5].c_str()); r.first = strtoull(f[6].c_str(), nullptr, 10); } l.titles.push_back(r); } else if (f[0].rfind("h:/", 0) == 0) { r.kind = Kind::Homebrew; r.id = f[0]; r.path = f[0].substr(2); l.homebrew.push_back(r); } }
}
void saveNames(const Library& l) {
    std::string s; auto one = [&](const Entry& e) { std::string n = e.name + "\t" + e.sub; if (std::count(n.begin(), n.end(), '\t') != 1 || n.find('\n') != std::string::npos) return; s += e.id + "\t" + n + "\t" + std::to_string(e.minutes) + "\t" + std::to_string(e.last) + "\t" + std::to_string(e.opens) + "\t" + std::to_string(e.first) + "\n"; }; for (auto& e : l.titles) one(e); for (auto& e : l.homebrew) one(e);
    std::vector<uint8_t> b; std::string f = plat::saveDir() + "/names.cache"; if (!readFile(f, b) || b.size() != s.size() || memcmp(b.data(), s.data(), s.size())) writeSafe(f, s);
}
void saveRomCache(const Library& l) {
    std::string s; for (auto& r : l.roms) s += r.sys + "\t" + r.path + "\t" + r.name + "\t" + r.art + "\t" + r.desc + "\n";
    std::vector<uint8_t> b; std::string f = plat::saveDir() + "/roms.cache"; if (!readFile(f, b) || b.size() != s.size() || memcmp(b.data(), s.data(), s.size())) writeSafe(f, s); // most starts change nothing
}
int runJob(void* p) {
    plat::backgroundThread(); auto* j = (Job*)p; try { j->result = j->run(*j); } catch (const std::bad_alloc&) { j->result = "There was not enough memory for this. Close the open game and try again."; } catch (const std::exception& e) { j->result = std::string("This did not work: ") + e.what(); } j->finished = true; return 0;
}
std::vector<Emu> emulatorsFor(const SystemDef& s, const Library& l) {
    std::vector<Emu> v; std::string c = s.cores;
    for (size_t p = 0; p < c.size();) {
        size_t e = c.find(' ', p); if (e == std::string::npos) e = c.size();
        std::string n = c.substr(p, e - p), path = "/retroarch/cores/" + n + "_libretro_libnx.nro"; p = e + 1;
        if (exists(plat::sd() + path)) v.push_back({"RetroArch: " + n, path});
    }
    for (auto& m : tico::modules()) for (auto& k : m.systems) if (k.sys == s.id) { v.push_back({m.name + " (TICO)", m.nro}); break; }
    size_t top = v.size(); for (auto& h : l.homebrew) { if (homeTool(h.path) || h.path == "/switch/flipsu/flipsu.nro") continue; std::string w = lower(h.name); w = w.substr(0, w.find(' ')); Emu e{h.name, h.path}; if (w.size() > 3 && c.find(w) != std::string::npos) v.insert(v.begin() + top++, e); else v.push_back(e); } // standalone emulators are ordinary homebrew; the ones made for this console come first
    return v;
}

// ---- background music ----
static const char* kSongs = "/config/swiisu/music";
const char* kAdded = "/config/swiisu/music/from-pc";
std::string addSong(Store& st, const std::string& file) { // five at most: the newest comes in, the oldest goes
    st.added.erase(std::remove(st.added.begin(), st.added.end(), file), st.added.end()); st.added.erase(std::remove_if(st.added.begin(), st.added.end(), [](const std::string& f) { return !exists(plat::sd() + f); }), st.added.end()); st.added.push_back(file); std::string gone; while (st.added.size() > 5) { gone = st.added.front(); st.added.erase(st.added.begin()); if (gone.rfind(kAdded, 0) == 0) remove((plat::sd() + gone).c_str()); } st.save(); return gone;
}
std::vector<std::string> songs() { std::vector<std::string> v = {"@Pearl", "@Lobby"}, own; for (auto& i : list(plat::sd() + kSongs)) { std::string n = lower(i.name); size_t p = n.rfind('.'); if (i.dir || p == std::string::npos || n[0] == '.') continue; n = n.substr(p); if (n == ".mp3" || n == ".ogg" || n == ".wav") own.push_back(std::string(kSongs) + "/" + i.name); } std::sort(own.begin(), own.end()); v.insert(v.end(), own.begin(), own.end()); return v; }
std::string songFile(const std::string& c) { // the user's own iiSU track comes first when nothing was chosen
    if (c == "off") return ""; if (c == "@Pearl" || c == "@Lobby") return plat::res() + "/music/" + c.substr(1) + ".ogg"; if (!c.empty() && exists(plat::sd() + c)) return plat::sd() + c;
    for (auto& s : songs()) if (s[0] == '/' && lower(s.substr(s.rfind('/'))).find("iisu") != std::string::npos) return plat::sd() + s; return plat::res() + "/music/Pearl.ogg";
}
std::string songName(const std::string& c) { if (c == "off") return "Off"; std::string f = c.empty() ? songFile(c) : c; if (f[0] == '@') return f.substr(1); f = f.substr(f.rfind('/') + 1); return f.substr(0, f.rfind('.')); }

// ---- library ----
void Library::index(const Store& st) {
    dark = !st.light;
    auto own = [&](Entry& e) { auto m = media.find(mediaKey(e.id)); Media x; if (m != media.end()) x = m->second; e.cover = x.f[0]; e.hero = x.f[1]; e.logo = x.f[2]; e.clip = x.f[3]; auto w = st.desc.find(e.id); if (w != st.desc.end()) e.desc = w->second; else if (e.kind == Kind::Homebrew) e.desc = e.path == "/switch/cheatsu/cheatsu.nro" ? "Cheat Engine for Nintendo Switch Games, based on swiiSU." : e.path == "/switch/flipsu/flipsu.nro" ? "Flipnote-based homebrew" : e.path == "/switch/logbook/logbook.nro" ? "Activity log-based homebrew" : e.path == "/switch/boostsu/boostsu.nro" ? "Faster when a game needs it, normal when it doesn't" : e.path == "/switch/tico-nect/tico-nect.nro" ? "More emulators for swiiSU, from the TICO project" : ""; if (e.kind == Kind::Rom || e.kind == Kind::Homebrew) { auto t = st.minutes.find(e.id); e.minutes = t == st.minutes.end() ? 0 : t->second; } };
    auto mine = activity::totals(activity::own()); byId.clear(); face.clear(); groups.clear(); for (auto* v : {&titles, &homebrew, &roms, &actions}) for (auto& e : *v) { own(e); Entry q = e; if (v != &actions) activity::apply(q, mine); byId[q.id] = q; } // the lists keep the raw numbers, everything shown comes from byId
    for (auto& r : roms) if (!r.art.empty() || !r.cover.empty()) face.emplace("s:" + r.sys, r.id);
    for (auto& r : st.recent) { auto* e = find(r.first); if (e && e->kind == Kind::Rom && (!e->art.empty() || !e->cover.empty())) { std::string k = "s:" + e->sys; bool first = true; for (auto& q : st.recent) { if (&q == &r) break; auto* o = find(q.first); if (o && o->sys == e->sys && (!o->art.empty() || !o->cover.empty())) first = false; } if (first) face[k] = e->id; } } // the last game played represents its console
    for (auto& g : st.groups) { Entry e; e.kind = Kind::Collection; e.id = "c:" + g.name; e.name = g.name; e.icon = "folder"; int n = 0; for (auto& i : g.ids) if (find(i)) { if (!n++) face["c:" + g.name] = i; } e.sub = std::to_string(n) + (n == 1 ? " item" : " items"); own(e); groups.push_back(e); }
    for (auto& e : groups) byId[e.id] = e; for (auto e : systems()) { own(e); byId[e.id] = e; }
}
std::vector<Entry> Library::groupOf(const Store& st, const std::string& id) const { std::vector<Entry> v; for (auto& g : st.groups) if ("c:" + g.name == id) for (auto& i : g.ids) if (auto* e = find(i)) v.push_back(*e); return v; }
std::vector<Entry> Library::systems() const {
    std::vector<Entry> v;
    for (auto& s : kSystems) {
        int n = 0; for (auto& r : roms) n += r.sys == s.id;
        if (!n) continue;
        Entry e; e.kind = Kind::System; e.id = std::string("s:") + s.id; e.sys = s.id; e.name = s.name; e.icon = s.icon; e.sub = std::to_string(n) + (n == 1 ? " game" : " games"); e.packIcon = pack::icon(s.id, dark); e.packTitle = pack::title(s.id); v.push_back(e);
    }
    return v;
}
std::vector<Entry> Library::romsOf(const std::string& sys) const { std::vector<Entry> v; for (auto& r : roms) if (r.sys == sys) v.push_back(r); return v; }
std::vector<Entry> Library::search(const std::string& q) const {
    std::vector<Entry> v; std::string k = lower(q);
    for (auto* l : {&titles, &roms, &homebrew, &actions}) for (auto& e : *l) if (lower(e.name).find(k) != std::string::npos) v.push_back(e);
    return v;
}
const Entry* Library::find(const std::string& id) const { auto i = byId.find(id); return i == byId.end() ? nullptr : &i->second; }

// ---- settings are written on their own thread, so a slow SD card never holds up the picture ----
struct Saver { SDL_mutex* m = SDL_CreateMutex(); SDL_cond* c = SDL_CreateCond(); SDL_Thread* th = nullptr; std::string path, text; bool pending = false, writing = false, failed = false, run = false; };
static Saver& sv() { static Saver s; return s; }
static int saverTh(void*) {
    plat::backgroundThread(); Saver& s = sv(); SDL_LockMutex(s.m);
    while (true) { if (!s.pending) { if (!s.run) break; SDL_CondWait(s.c, s.m); continue; } std::string p = s.path, t = std::move(s.text); s.pending = false; s.writing = true; SDL_UnlockMutex(s.m); bool ok = writeSafe(p, t); SDL_LockMutex(s.m); s.writing = false; if (!ok) s.failed = true; SDL_CondBroadcast(s.c); }
    SDL_UnlockMutex(s.m); return 0;
}
void startSaves() { Saver& s = sv(); if (s.th) return; s.run = true; s.th = SDL_CreateThreadWithStackSize(saverTh, "save", 256 * 1024, nullptr); if (!s.th) s.run = false; }
void putLater(const std::string& p, const std::string& t) { Saver& s = sv(); if (!s.th) { if (!writeSafe(p, t)) s.failed = true; return; } SDL_LockMutex(s.m); s.path = p; s.text = t; s.pending = true; SDL_CondBroadcast(s.c); SDL_UnlockMutex(s.m); }
void flushSaves() { Saver& s = sv(); if (!s.th) return; SDL_LockMutex(s.m); while (s.pending || s.writing) SDL_CondWait(s.c, s.m); SDL_UnlockMutex(s.m); }
void stopSaves() { Saver& s = sv(); if (!s.th) return; SDL_LockMutex(s.m); s.run = false; SDL_CondBroadcast(s.c); SDL_UnlockMutex(s.m); SDL_WaitThread(s.th, nullptr); s.th = nullptr; }
bool saveFailed() { Saver& s = sv(); SDL_LockMutex(s.m); bool f = s.failed; s.failed = false; SDL_UnlockMutex(s.m); return f; }
// This project had other names before. Whatever is still on the card under them moves to the new one: folders, settings and the paths inside them.
static const char *kOld = "iiswitchu", *kOlder = "mare";
static const struct { const char *was, *is; } kWas[] = { // the names up to Beta 1.5. Whole apps first, then folders
    {"/switch/switchu/switchu.nro", "/switch/swiisu/swiisu.nro"}, {"/switch/switchu-updates/switchu-updates.nro", "/switch/swiisu-updater/swiisu-updater.nro"}, {"/switch/cheatchu/cheatchu.nro", "/switch/cheatsu/cheatsu.nro"},
    {"/switch/flipnotchu/flipnotchu.nro", "/switch/flipsu/flipsu.nro"}, {"/switch/boostchu/boostchu.nro", "/switch/boostsu/boostsu.nro"}, {"/switch/connect-to-tico/connect-to-tico.nro", "/switch/tico-nect/tico-nect.nro"},
    {"/config/switchu/cheatchu/", "/config/swiisu/cheatsu/"}, {"/config/switchu/", "/config/swiisu/"}};
const char* kDrawings = "/custom/flipSU"; // the user's own folder: packs empty /config, and nobody else touches this one
static void swapAll(std::string& s, const std::string& a, const std::string& b) { for (size_t p = 0; (p = s.find(a, p)) != std::string::npos; p += b.size()) s.replace(p, a.size(), b); }
void modern(std::string& s) {
    std::string o = kOld; swapAll(s, "/switch/" + o + "-flipnote/" + o + "-flipnote.nro", "/switch/flipsu/flipsu.nro"); swapAll(s, "/switch/" + o + "-ce/" + o + "-ce.nro", "/switch/cheatsu/cheatsu.nro"); swapAll(s, "/switch/" + o + "-updates/" + o + "-updates.nro", "/switch/swiisu-updater/swiisu-updater.nro"); swapAll(s, "/switch/" + o + "/" + o + ".nro", kSelf); for (const char* n : {kOld, kOlder}) swapAll(s, std::string("/config/") + n + "/", "/config/swiisu/");
    for (auto& w : kWas) swapAll(s, w.was, w.is); swapAll(s, "/config/swiisu/flipnote/", std::string(kDrawings) + "/");
}
bool wentBack() { return exists(plat::sd() + "/config/switchu"); } // to a version with the old name: that folder is the true one then
std::string formerly(const std::string& path) { if (path == "/ulaunch/bin/uMenu/swiisu") return exists(plat::sd() + "/ulaunch/bin/uMenu/switchu") ? "/ulaunch/bin/uMenu/switchu" : ""; for (auto& w : kWas) if (path == w.is && exists(plat::sd() + w.was)) return w.was; return ""; }
static bool remade(const std::string& f) { for (const char* n : {"log", "diagnostics.txt", "latest.txt", "wants.txt", "state.txt", "names.cache", "roms.cache"}) if (f.rfind(n, 0) == 0) return true; return false; } // written anew all the time
static void moveInto(const std::string& from, const std::string& to) { // nothing that is already there is replaced
    if (!exists(from)) return; if (!exists(to) && rename(from.c_str(), to.c_str()) == 0) return; makeDirs(to); for (auto& i : list(from)) { std::string a = from + "/" + i.name, b = to + "/" + i.name; if (i.dir) moveInto(a, b); else if (!exists(b)) rename(a.c_str(), b.c_str()); else if (remade(i.name)) remove(a.c_str()); } rmdir(from.c_str());
}
static bool same(const std::string& a, const std::string& b) { std::vector<uint8_t> x, y; return readFile(a, x) && readFile(b, y) && x == y; }
static int takeOver(const std::string& from, const std::string& to) { // everything moves; a file with the same name but something else inside gets a number
    int n = 0; if (!exists(from)) return 0; makeDirs(to); for (auto& i : list(from)) { std::string a = from + "/" + i.name, b = to + "/" + i.name; if (i.dir) { n += takeOver(a, b); continue; } if (exists(b)) { if (same(a, b)) { remove(a.c_str()); continue; } size_t d = i.name.rfind('.'); if (d == std::string::npos) d = i.name.size(); for (int k = 2; exists(b); k++) b = to + "/" + i.name.substr(0, d) + " (" + std::to_string(k) + ")" + i.name.substr(d); } n += rename(a.c_str(), b.c_str()) == 0; } rmdir(from.c_str()); return n;
}
static bool beforeDrawings() { // the swiiSU on this card is from before Beta 1.8, which draws in the settings folder: the user put it back
    std::vector<uint8_t> b; std::string s = plat::sd() + "/ulaunch/bin/uMenu/"; if (!readFile(s + "swiisu", b)) return exists(s + "switchu"); std::string v(b.begin(), b.end()); size_t p = v.find("beta.1."); return p != std::string::npos && atoi(v.c_str() + p + 7) < 8;
}
static void copyTree(const std::string& from, const std::string& to) { makeDirs(to); for (auto& i : list(from)) { std::string a = from + "/" + i.name, b = to + "/" + i.name; if (i.name == ".stfolder") continue; if (i.dir) copyTree(a, b); else if (!exists(b)) copyChecked(a, b); } }
void drawingsBack() { std::string s = plat::sd(); if (beforeDrawings() && exists(s + kDrawings)) copyTree(s + kDrawings, s + "/config/swiisu/flipnote"); } // copies: the originals stay, and equal ones are dropped when the user comes forward again
void moveDrawings() { std::string s = plat::sd(), was = s + "/config/swiisu/flipnote"; if (!exists(was) || !exists(s + "/switch") || beforeDrawings()) return; int n = takeOver(was, s + kDrawings); if (n) note("drawings moved to " + std::string(kDrawings) + ": " + std::to_string(n) + " files"); }
static std::string dirOf(const std::string& p) { return p.substr(0, p.rfind('/')); } static std::string starOf(const std::string& p) { size_t q = p.rfind('/') + 1; return p.substr(0, q) + "." + p.substr(q) + ".star"; } // the Homebrew Menu keeps its favorites like this
static void dropApp(const std::string& f) { remove(f.c_str()); remove(starOf(f).c_str()); rmdir(dirOf(f).c_str()); }
static void settleNew() { // an app that is new in this version. The updaters up to Beta 1.7 refuse a list with a folder they don't know, so it arrives in the folder of swiiSU and moves to its own here
    std::string s = plat::sd(); for (const std::string a : {"filesu", "syncsu"}) for (const char* d : {"/switch/swiisu/", "/switch/switchu/"}) { std::string f = s + d + a + ".nro", to = s + "/switch/" + a + "/" + a + ".nro"; if (!exists(f) || plat::runningFrom() == to.substr(s.size())) continue; makeDirs(s + "/switch/" + a); remove(to.c_str()); if (rename(f.c_str(), to.c_str()) == 0) { note(a + " is new here"); rmdir((s + d).c_str()); } }
}
void adoptOldName() {
    std::string s = plat::sd(), n = s + "/config/swiisu", o = kOld, menu = s + "/ulaunch/bin/uMenu/";
#ifdef SWU_TOOL
    if (!exists(s + kSelf) && !exists(menu + "swiisu")) return; // the user went back to a version with the old name: only this tool is new, and that version still needs its folders
#endif
    bool moved = exists(s + "/config/switchu") || exists(s + kWas[0].was); for (const char* k : {"switchu", kOld, kOlder}) moveInto(s + "/config/" + k, n); for (const char* k : {"cheatchu", "ce"}) if (exists(n + "/" + k)) moveInto(n + "/" + k, n + "/cheatsu"); moveInto(n + "/updates/previous/switchu", n + "/updates/previous/swiisu");
    moveInto(n + "/saves", s + "/backup/swiisu/saves");
    std::string d = plat::saveDir(); for (const char* k : {"switchu", kOld, kOlder}) { std::string f = d + "/" + k + ".cfg"; if (exists(f) && !exists(d + "/swiisu.cfg")) rename(f.c_str(), (d + "/swiisu.cfg").c_str()); }
    std::string live = s + "/atmosphere/contents/0100000000001000/exefs.nsp.before-"; for (const std::string& k : {std::string("switchu"), o}) if (exists(live + k) && !exists(live + "swiisu")) rename((live + k).c_str(), (live + "swiisu").c_str());
    for (auto& w : kWas) { // our own files only
        std::string was = w.was, is = w.is; if (was.size() < 4 || was.compare(was.size() - 4, 4, ".nro")) continue; std::string a = n + "/media/" + mediaKey("h:" + was), b = n + "/media/" + mediaKey("h:" + is); if (exists(a) && !exists(b)) rename(a.c_str(), b.c_str()); // pictures the user gave this app
        if (!exists(s + was)) continue; bool open = plat::runningFrom() == was; if (!exists(s + is)) { makeDirs(dirOf(s + is)); if (open) { copyChecked(s + was, s + is); continue; } if (rename((s + was).c_str(), (s + is).c_str()) != 0) continue; rename(starOf(s + was).c_str(), starOf(s + is).c_str()); rmdir(dirOf(s + was).c_str()); } else if (!open) { if (!exists(starOf(s + is))) rename(starOf(s + was).c_str(), starOf(s + is).c_str()); dropApp(s + was); } // a running file stays until the next start
    }
    const char* apps[][2] = {{"", "/switch/swiisu/swiisu.nro"}, {"-ce", "/switch/cheatsu/cheatsu.nro"}, {"-flipnote", "/switch/flipsu/flipsu.nro"}, {"-updates", "/switch/swiisu-updater/swiisu-updater.nro"}}; // the oldest ones go once the new one is there
    for (auto& a : apps) { std::string f = "/switch/" + o + a[0] + "/" + o + a[0] + ".nro"; if (exists(s + f) && exists(s + a[1]) && plat::runningFrom() != f) dropApp(s + f); }
    if (exists(menu + "swiisu")) for (const std::string& k : {std::string("switchu"), o}) remove((menu + k).c_str()); if (exists(s + "/swiiSU-GUIDE.html")) for (const char* f : {"/SwitchU-GUIDE.html", "/SwitchU-README.md", "/ii" "SwitchU-GUIDE.html", "/ii" "SwitchU-README.md"}) remove((s + f).c_str());
    settleNew();
#ifndef SWU_TOOL
    if (moved && isMain()) refreshMain(); // the copy in the place of the Homebrew Menu would otherwise start with an empty folder of its own
#else
    (void)moved;
#endif
}
void oldNameAgain() { // the user puts a version from before the new name back: it only knows the old folders
    std::string s = plat::sd(), n = s + "/config/swiisu", o = s + "/config/switchu", d = plat::saveDir(); if (exists(d + "/swiisu.cfg") && !exists(d + "/switchu.cfg")) rename((d + "/swiisu.cfg").c_str(), (d + "/switchu.cfg").c_str());
    for (const std::string& f : {d + "/switchu.cfg", n + "/activity.txt", n + "/activity-reset.txt", n + "/boost/games.txt"}) { std::vector<uint8_t> b; if (!readFile(f, b)) continue; std::string t(b.begin(), b.end()), w = t; for (auto& k : kWas) if (std::string(k.was).find("connect-to-tico") == std::string::npos) swapAll(t, k.is, k.was); if (t != w) writeSafe(f, t); }
    for (auto& w : kWas) { std::string a = n + "/media/" + mediaKey(std::string("h:") + w.is), b = n + "/media/" + mediaKey(std::string("h:") + w.was); if (std::string(w.was).find("connect-to-tico") == std::string::npos && exists(a) && !exists(b)) rename(a.c_str(), b.c_str()); }
    remove((n + "/home-part.txt").c_str()); moveInto(s + "/backup/swiisu/saves", n + "/saves"); moveInto(n + "/cheatsu", n + "/cheatchu"); moveInto(n + "/updates/previous/swiisu", n + "/updates/previous/switchu"); std::string live = s + "/atmosphere/contents/0100000000001000/exefs.nsp.before-"; if (exists(live + "swiisu")) rename((live + "swiisu").c_str(), (live + "switchu").c_str()); moveInto(n, o);
}
// frame colors per console, upper left to lower right, matching the Starter Pack
static const struct { const char* id; uint32_t a, b; } kFrames[] = {{"nes", 0xDC2326, 0xDE2A72}, {"snes", 0xF32C4B, 0x9B95E4}, {"n64", 0x2FB652, 0xF83557}, {"gb", 0x88C89C, 0xC8C8C8}, {"gbc", 0xFFCC00, 0xA0E415}, {"gba", 0x6450CD, 0x9FB8E6}, {"nds", 0xFF74A3, 0xA8FCFF}, {"gc", 0x8863FF, 0x95A1FE}, {"mastersystem", 0xE11413, 0xDF6693}, {"megadrive", 0x025FA6, 0xDB2752}, {"gamegear", 0xEE4265, 0x82FFB9}, {"segacd", 0x047BF7, 0x26F586}, {"saturn", 0x5E6A9F, 0xE96C6D}, {"dreamcast", 0xFF8500, 0xFF4C00}, {"psx", 0xA7B5B7, 0xC7ACFE}, {"psp", 0xFF40E4, 0x864BFE}, {"pcengine", 0xE14C48, 0x6178F4}, {"neogeo", 0xD8E48A, 0x657DE2}, {"arcade", 0xF35962, 0x497AF2}};
void frameColors(const std::string& sys, uint32_t& a, uint32_t& b) { a = 0xFE0100; b = 0xFE6E71; if (sys == "homebrew") { a = 0x3CE08B; b = 0xA7FCEB; } for (auto& f : kFrames) if (sys == f.id) { a = f.a; b = f.b; } }

// ---- saved choices ----
void Store::load() {
    std::vector<uint8_t> b; if (!readFile(plat::saveDir() + "/swiisu.cfg", b)) return;
    fresh = false; std::vector<Slot> old; std::string s(b.begin(), b.end()); modern(s);
    for (size_t p = 0; p < s.size();) {
        size_t e = s.find('\n', p); if (e == std::string::npos) e = s.size();
        std::string ln = s.substr(p, e - p); p = e + 1; size_t q = ln.find('='); if (q == std::string::npos) continue;
        std::string k = ln.substr(0, q), v = ln.substr(q + 1); size_t t = v.find('\t');
        if ((k == "tile" || k == "slot") && t != std::string::npos) { Slot q; q.ref = v.substr(t + 1); q.x = q.y = 0; q.w = q.h = 1; size_t u = q.ref.find('\t'); if (u != std::string::npos) { q.art = q.ref.substr(u + 1); q.ref.resize(u); u = q.art.find('\t'); if (u != std::string::npos) { q.opt = q.art.substr(u + 1); q.art.resize(u); } } int got = sscanf(v.c_str(), "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &q.x, &q.y, &q.w, &q.h, &q.zoom, &q.px, &q.py, &q.look, &q.turn, &q.flip, &q.filter, &q.amount); q.filter = std::clamp(q.filter, 0, 2); q.amount = std::clamp(q.amount, 1, 10); q.turn = std::clamp(q.turn, -90, 90); q.flip &= 3; if (got == 7 && q.art.empty() && q.ref.rfind("p:", 0)) { q.zoom = 100; q.px = 50; q.py = -1; } q.look = std::clamp(q.look, 0, 3); q.zoom = std::clamp(q.zoom, 100, 400); q.px = std::clamp(q.px, 0, 100); q.py = std::clamp(q.py, -1, 100); if (got >= 4 && q.w > 0 && q.h > 0 && q.w <= HOME_COLS && q.h <= HOME_ROWS && q.x >= 0 && q.x < 100 * HOME_COLS) { if (k == "tile" && isFree(q.x, q.y, q.w, q.h)) slots.push_back(q); else old.push_back(q); } }
        else if (k == "recent" && t != std::string::npos) recent.push_back({v.substr(t + 1), strtoull(v.c_str(), nullptr, 10)});
        else if (k == "played" && t != std::string::npos) minutes[v.substr(t + 1)] = atoi(v.c_str());
        else if (k == "open" && t != std::string::npos) { openId = v.substr(t + 1); openAt = strtoull(v.c_str(), nullptr, 10); }
        else if (k == "frame" && t != std::string::npos) frame[v.substr(0, t)] = v.substr(t + 1);
        else if (k == "group") { Group g; size_t a = 0; while (true) { size_t z = v.find('\t', a); std::string x = v.substr(a, z == std::string::npos ? z : z - a); if (!a) g.name = x; else if (!x.empty()) g.ids.push_back(x); if (z == std::string::npos) break; a = z + 1; } if (!g.name.empty()) groups.push_back(g); }
        else if (k == "desc" && t != std::string::npos) desc[v.substr(0, t)] = v.substr(t + 1); else if (k == "bare") bare.insert(v); else if (k == "loose") loose.insert(v); else if (k == "order") order.push_back(v); else if (k == "padicons") padIcons = std::clamp(atoi(v.c_str()), 0, 3); else if (k == "haptic") haptic = std::clamp(atoi(v.c_str()), 0, 3); else if (k == "gifface" && t != std::string::npos) gifFace[v.substr(0, t)] = v.substr(t + 1); else if (k == "later") later.insert(v); else if (k == "song") added.push_back(v); else if (k == "bio") bio = v; else if (k == "face") face = std::clamp(atoi(v.c_str()), 0, 2); else if (k == "groupview") groupView = std::clamp(atoi(v.c_str()), 0, 3); else if (k == "social" && t != std::string::npos) { social = atoi(v.c_str()); handle = v.substr(t + 1); } else if (k == "theme") look = atoi(v.c_str()) == 2 ? 2 : 0; else if (k == "fxvol") fxVol = std::clamp(atoi(v.c_str()), 0, 10);
        else if (k == "frames") frames = v == "1"; else if (k == "carousel") carousel = v == "1"; else if (k == "clips") clips = v == "1"; else if (k == "music") music = v; else if (k == "musicvol") musicVol = std::clamp(atoi(v.c_str()), 1, 10); else if (k == "hd") hd = v == "1";
        else if (k == "emu" && t != std::string::npos) emu[v.substr(0, t)] = v.substr(t + 1);
        else if (k == "bg") bg = std::clamp(atoi(v.c_str()), 0, 2); else if (k == "fx") fx = std::clamp(atoi(v.c_str()), 0, 2); else if (k == "slow") slow = v == "1"; else if (k == "panel") homePanel = v == "1"; else if (k == "light") light = v == "1"; else if (k == "sound") sound = v == "1";
        else if (k == "accent") accent = std::clamp(atoi(v.c_str()), 0, 5); else if (k == "cols") cols = std::clamp(atoi(v.c_str()), 5, 7);
    }
    for (auto& q : old) add(q.ref, q.w, q.h); // tiles from the scrolling Home of version 0.2
}
void Store::save() const {
    std::string s = "light=" + std::to_string(light) + "\nsound=" + std::to_string(sound) + "\naccent=" + std::to_string(accent) + "\nbg=" + std::to_string(bg) + "\nfx=" + std::to_string(fx) + "\nslow=" + std::to_string(slow) + "\npanel=" + std::to_string(homePanel) + "\ncols=" + std::to_string(cols) + "\n";
    for (auto& p : slots) s += "tile=" + std::to_string(p.x) + "," + std::to_string(p.y) + "," + std::to_string(p.w) + "," + std::to_string(p.h) + "," + std::to_string(p.zoom) + "," + std::to_string(p.px) + "," + std::to_string(p.py) + "," + std::to_string(p.look) + (p.turn || p.flip || p.filter ? "," + std::to_string(p.turn) + "," + std::to_string(p.flip) : "") + (p.filter ? "," + std::to_string(p.filter) + "," + std::to_string(p.amount) : "") + "\t" + p.ref + (p.art.empty() && p.opt.empty() ? "" : "\t" + p.art) + (p.opt.empty() ? "" : "\t" + p.opt) + "\n";
    for (auto& r : recent) s += "recent=" + std::to_string(r.second) + "\t" + r.first + "\n";
    s += std::string("frames=") + (frames ? "1" : "0") + "\ncarousel=" + (carousel ? "1" : "0") + "\nclips=" + (clips ? "1" : "0") + "\nmusic=" + music + "\nmusicvol=" + std::to_string(musicVol) + "\nhd=" + (hd ? "1" : "0") + "\n";
    for (auto& m : minutes) s += "played=" + std::to_string(m.second) + "\t" + m.first + "\n"; if (!openId.empty()) s += "open=" + std::to_string(openAt) + "\t" + openId + "\n"; for (auto& f : frame) s += "frame=" + f.first + "\t" + f.second + "\n";
    for (auto& g : groups) { s += "group=" + g.name; for (auto& i : g.ids) s += "\t" + i; s += "\n"; }
    for (auto& e : emu) s += "emu=" + e.first + "\t" + e.second + "\n";
    for (auto& d : desc) s += "desc=" + d.first + "\t" + d.second + "\n"; for (auto& b : bare) s += "bare=" + b + "\n"; for (auto& b : loose) s += "loose=" + b + "\n"; for (auto& o : order) s += "order=" + o + "\n"; if (padIcons) s += "padicons=" + std::to_string(padIcons) + "\n"; if (haptic != 1) s += "haptic=" + std::to_string(haptic) + "\n"; for (auto& g : gifFace) s += "gifface=" + g.first + "\t" + g.second + "\n"; for (auto& l : later) s += "later=" + l + "\n"; for (auto& a : added) s += "song=" + a + "\n"; s += "fxvol=" + std::to_string(fxVol) + "\n"; if (!bio.empty()) s += "bio=" + bio + "\n"; if (face) s += "face=" + std::to_string(face) + "\n"; if (groupView) s += "groupview=" + std::to_string(groupView) + "\n"; if (social >= 0 && !handle.empty()) s += "social=" + std::to_string(social) + "\t" + handle + "\n"; if (look) s += "theme=" + std::to_string(look) + "\n";
    putLater(plat::saveDir() + "/swiisu.cfg", s);
}
bool Store::pinned(const std::string& id) const { return std::any_of(slots.begin(), slots.end(), [&](const Slot& s) { return s.ref == id; }); }
int Store::at(int x, int y) const { for (size_t i = 0; i < slots.size(); i++) { auto& s = slots[i]; if (x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + s.h) return (int)i; } return -1; }
bool Store::isFree(int x, int y, int w, int h, int skip) const {
    if (x < 0 || y < 0 || y + h > HOME_ROWS || x % HOME_COLS + w > HOME_COLS) return false; // never across two pages
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int a = at(x + i, y + j); if (a >= 0 && a != skip) return false; }
    return true;
}
void Store::add(const std::string& ref, int w, int h) { for (int p = 0;; p++) for (int y = 0; y < HOME_ROWS; y++) for (int x = 0; x < HOME_COLS; x++) if (isFree(p * HOME_COLS + x, y, w, h)) { Slot q; q.ref = ref; q.x = p * HOME_COLS + x; q.y = y; q.w = w; q.h = h; slots.push_back(q); save(); return; } }
void Store::remove(const std::string& ref) { slots.erase(std::remove_if(slots.begin(), slots.end(), [&](const Slot& s) { return s.ref == ref; }), slots.end()); save(); }
void Store::place(int i, int x, int y, int w, int h) { // whatever was there moves to the nearest free space, starting with the space just left
    Slot me = slots[i]; int ox = me.x, oy = me.y; { int pg = std::max(0, x) / HOME_COLS * HOME_COLS; x = pg + std::clamp(x - pg, 0, HOME_COLS - w); y = std::clamp(y, 0, HOME_ROWS - h); } std::vector<Slot> keep, out; me.x = x; me.y = y; me.w = w; me.h = h; 
    for (size_t k = 0; k < slots.size(); k++) if ((int)k != i) { auto& s = slots[k]; bool hit = s.x < x + w && x < s.x + s.w && s.y < y + h && y < s.y + s.h; (hit ? out : keep).push_back(s); }
    keep.push_back(me); slots = keep;
    for (auto& s : out) {
        bool ok = isFree(ox, oy, s.w, s.h); if (ok) { s.x = ox; s.y = oy; }
        for (int p = x / HOME_COLS; !ok; p++) for (int r = 0; r < HOME_ROWS && !ok; r++) for (int c = 0; c < HOME_COLS && !ok; c++) if (isFree(p * HOME_COLS + c, r, s.w, s.h)) { s.x = p * HOME_COLS + c; s.y = r; ok = true; }
        slots.push_back(s);
    }
}
const char* kCustom = "/custom";
std::string kindOf(const std::string& f) { size_t p = f.rfind('.'); std::string x = p == std::string::npos ? "" : lower(f.substr(p + 1)); return x == "gif" ? "GIF" : x == "png" || x == "jpg" || x == "jpeg" || x == "webp" || x == "bmp" ? "Picture" : x == "mp3" || x == "ogg" || x == "wav" ? "Music" : ""; }
std::vector<std::string> customFiles(bool sound) { // also one folder deep
    std::vector<std::string> v; auto in = [&](const std::string& d) { for (auto& i : list(plat::sd() + d)) { std::string k = i.dir ? "" : kindOf(i.name); if (!k.empty() && (k == "Music") == sound && i.name.find_first_of("\t\n") == std::string::npos) v.push_back(d + "/" + i.name); } }; in(kCustom); for (auto& i : list(plat::sd() + kCustom)) if (i.dir && i.name[0] != '.') in(std::string(kCustom) + "/" + i.name); std::sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); }); return v;
}
std::vector<std::string> pictures() { ArtMap m; addArt(m, "/config/swiisu/pictures"); std::vector<std::string> v; for (auto& p : m) v.push_back(p.second); return v; }
std::vector<std::string> drawings() { std::vector<std::string> v; for (auto& i : list(plat::sd() + kDrawings + "/shared")) if (!i.dir && i.name.size() > 4 && lower(i.name.substr(i.name.size() - 4)) == ".gif") v.push_back(std::string(kDrawings) + "/shared/" + i.name); std::sort(v.begin(), v.end()); return v; }
void Store::played(const std::string& id, uint64_t now) {
    recent.erase(std::remove_if(recent.begin(), recent.end(), [&](auto& r) { return r.first == id; }), recent.end());
    recent.insert(recent.begin(), {id, now}); if (recent.size() > 60) recent.resize(60); save();
}
