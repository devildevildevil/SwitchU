#include "tico.hpp"
#include "json.hpp"
#include "library.hpp"
#include "net.hpp"
#include "unzip.hpp"
#include <algorithm>
#include <cstring>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif
namespace tico {
const std::vector<Pack> kPacks = {
    {"mgba", "mGBA", "ticohq/tico-mgba", "Game Boy Advance", "gba", ""}, {"gambatte", "Gambatte", "ticohq/tico-gambatte", "Game Boy, Game Boy Color", "gb gbc", ""},
    {"fceumm", "FCEUmm", "ticohq/tico-fceumm", "NES", "nes", ""}, {"snes9x", "Snes9x", "ticohq/tico-snes9x", "Super Nintendo", "snes", ""},
    {"mupen64plus", "Mupen64Plus", "ticohq/tico-mupen64plus", "Nintendo 64", "n64", ""}, {"drastic", "DraStic", "ticohq/tico-drasticDS", "Nintendo DS", "nds", ""},
    {"dekopon", "Dekopon", "danfromtico/tico-dekopon", "Nintendo 3DS", "3ds", "Heavy for a console that is not overclocked"}, {"dolphin", "Dolphin", "ticohq/tico-dolphin", "GameCube, Wii", "gc wii", "Heavy for a console that is not overclocked"},
    {"beetle_vb", "Beetle VB", "ticohq/tico-beetle-vb", "Virtual Boy", "virtualboy", ""}, {"genesis_plus_gx", "Genesis Plus GX", "ticohq/tico-genesisplusgx", "Mega Drive, Master System, Game Gear, Sega CD", "megadrive mastersystem gamegear segacd sg1000", ""},
    {"picodrive", "PicoDrive", "ticohq/tico-picodrive", "Sega 32X", "sega32x", ""}, {"yabasanshiro", "YabaSanshiro", "ticohq/tico-yabasanshiro", "Saturn", "saturn", ""},
    {"flycast", "Flycast", "ticohq/tico-flycast", "Dreamcast, NAOMI, Atomiswave", "dreamcast naomi", ""}, {"duckstation", "DuckStation", "ticohq/tico-duckstation", "PlayStation", "psx", "Needs a PlayStation BIOS"},
    {"nethersx2", "NetherSX2", "ticohq/tico-NetherSX2", "PlayStation 2", "ps2", "Needs a PlayStation 2 BIOS. Heavy for a console that is not overclocked"}, {"ppsspp", "PPSSPP", "ticohq/tico-ppsspp", "PSP", "psp", ""},
    {"fbneo", "FinalBurn Neo", "ticohq/tico-fbneo", "Arcade, Neo Geo", "arcade neogeo", ""}, {"beetle_cygne", "Beetle Cygne", "ticohq/tico-beetle-cygne", "WonderSwan", "wonderswan", ""},
    {"stella", "Stella", "ticohq/tico-stella", "Atari 2600", "atari2600", ""}, {"bluemsx", "blueMSX", "ticohq/tico-blueMSX", "MSX, ColecoVision", "msx colecovision", ""},
};
static const char* kRoot = "/tico/modules";
static std::string low(std::string s) { for (auto& c : s) c = char(tolower((unsigned char)c)); return s; }
static std::string plain(const std::string& s) { // module.json may carry comments, which JSON itself doesn't know
    std::string o; bool q = false; for (size_t i = 0; i < s.size(); i++) { char c = s[i]; if (q) { o += c; if (c == '\\' && i + 1 < s.size()) o += s[++i]; else if (c == '"') q = false; continue; } if (c == '"') q = true; if (c == '/' && i + 1 < s.size() && s[i + 1] == '/') { while (i < s.size() && s[i] != '\n') i++; o += '\n'; continue; } if (c == '/' && i + 1 < s.size() && s[i + 1] == '*') { i = s.find("*/", i + 2); if (i == std::string::npos) break; i++; continue; } o += c; } return o;
}
const std::vector<Module>& modules(bool again) {
    static std::vector<Module> v; static bool done = false; if (done && !again) return v; done = true; v.clear(); if (!exists(plat::sd() + kRoot)) return v;
    for (auto& i : listDir(plat::sd() + kRoot)) { if (!i.dir) continue; std::string d = std::string(kRoot) + "/" + i.name; std::vector<uint8_t> b; if (!readFile(plat::sd() + d + "/module.json", b)) continue; Json j = Json::parse(plain(std::string(b.begin(), b.end()))); Module m; m.id = j["id"].s; m.name = j["name"].s; m.launch = j["launch"].s; std::string n = j["nro"].s; if (m.id.empty() || n.empty() || n.find('/') != std::string::npos || !exists(plat::sd() + d + "/" + n)) continue; m.nro = d + "/" + n; if (m.launch.empty()) m.launch = "\"{nro}\" \"{rom}\" \"{title}\"";
        for (auto& s : j["systems"].a) { std::string slug = s["slug"].s; for (auto& k : kSystems) if ((" " + std::string(k.dirs) + " ").find(" " + low(slug) + " ") != std::string::npos) { m.systems.push_back({slug, k.id}); break; } } v.push_back(m); }
    std::sort(v.begin(), v.end(), [](const Module& a, const Module& b) { return low(a.name) < low(b.name); }); return v;
}
std::string app() { for (auto p : {"/switch/tico/tico.nro", "/switch/tico.nro"}) if (exists(plat::sd() + p)) return p; return ""; }
bool owns(const std::string& n) { return n.rfind(std::string(kRoot) + "/", 0) == 0; }
std::string args(const std::string& nro, const std::string& sys, const std::string& rom, const std::string& title) {
    for (auto& m : modules()) if (m.nro == nro) {
        std::string slug, dir = rom.substr(0, rom.rfind('/')); for (auto& s : m.systems) if (s.sys == sys && (slug.empty() || low(dir).find("/" + low(s.slug)) != std::string::npos)) slug = s.slug; if (slug.empty() && !m.systems.empty()) slug = m.systems[0].slug; // one emulator may know a console under two names, such as WonderSwan and WonderSwan Color
        std::string sd = "sdmc:", out; std::string t = title; for (auto& c : t) if (c == '"') c = '\''; const std::pair<const char*, std::string> k[] = {{"{nro}", sd + nro}, {"{slug}", slug}, {"{rom}", sd + rom}, {"{title}", t}, {"{roms}", sd + "/tico/roms/" + slug + "/"}, {"{saves}", sd + "/tico/saves/" + slug + "/"}, {"{states}", sd + "/tico/states/" + slug + "/"}, {"{system}", sd + "/tico/system/" + m.id + "/"}};
        for (size_t i = 0; i < m.launch.size();) { bool hit = false; for (auto& p : k) if (!m.launch.compare(i, strlen(p.first), p.first)) { out += p.second; i += strlen(p.first); hit = true; break; } if (!hit) out += m.launch[i++]; } return out; }
    return "\"sdmc:" + nro + "\" \"sdmc:" + rom + "\"";
}
// ---- downloads, from GitHub only ----
std::string latest(const std::string& repo, bool launcher, Release& r, Job* j) {
    const char* t = getenv("SWU_GITHUB"); std::vector<uint8_t> b; r = Release(); std::string e = net::get(std::string(t ? t : "https://api.github.com") + "/repos/" + repo + "/releases?per_page=6", b, "Accept: application/vnd.github+json", j); if (e.find("not accepted") != std::string::npos) return "GitHub answers 60 questions an hour. Try again later."; if (!e.empty()) return e;
    for (auto& d : Json::parse(std::string(b.begin(), b.end())).a) { if (d["prerelease"].s == "true" || d["draft"].s == "true") continue; for (auto& a : d["assets"].a) { std::string n = a["name"].s, l = low(n), u = a["browser_download_url"].s; if (u.rfind("https://github.com/", 0) != 0 && !t) continue; bool fits = launcher ? l == "tico.nro" : l.rfind("tico-", 0) == 0 && l.size() > 11 && l.compare(l.size() - 11, 11, "-module.zip") == 0; if (!fits) continue; r.tag = d["tag_name"].s; r.file = n; r.url = u; r.size = atoll(a["size"].s.c_str()); std::string g = a["digest"].s; r.sha = g.rfind("sha256:", 0) == 0 ? low(g.substr(7)) : ""; return ""; } }
    return "This project has no file for SwitchU to install right now.";
}
static std::string list() { return plat::sd() + "/config/switchu/tico.txt"; }
static std::vector<std::string> lines() { std::vector<uint8_t> b; std::vector<std::string> v; if (!readFile(list(), b)) return v; std::string s(b.begin(), b.end()); for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)); if (e > p) v.push_back(s.substr(p, e - p)); p = e + 1; } return v; }
static void record(const std::string& id, const std::string& tag) { std::string t; for (auto& l : lines()) if (l.rfind(id + "\t", 0) != 0) t += l + "\n"; if (!tag.empty()) t += id + "\t" + tag + "\n"; makeDirs(plat::sd() + "/config/switchu"); writeSafe(list(), t); }
std::string version(const std::string& id) { std::string k = id.empty() ? "tico" : id; for (auto& l : lines()) if (l.rfind(k + "\t", 0) == 0) return l.substr(k.size() + 1); return ""; }
std::string install(const std::string& id, const Release& r, Job* j) {
    if (id.empty()) { std::string to = app(); if (to.empty()) to = "/switch/tico/tico.nro"; std::string fresh = plat::sd() + to + ".new"; j->note("TICO " + r.tag); std::string e = net::save(r.url, fresh, r.size, r.sha, j); if (!e.empty()) return e; FILE* f = fopen(fresh.c_str(), "rb"); char h[20] = {}; bool ok = f && fread(h, 1, 20, f) == 20 && !memcmp(h + 16, "NRO0", 4); if (f) fclose(f); if (!ok) { ::remove(fresh.c_str()); return "The download isn't a Switch app. Nothing was changed."; } ::remove((plat::sd() + to).c_str()); if (rename(fresh.c_str(), (plat::sd() + to).c_str())) return "The file could not be put in place."; record("tico", r.tag); return ""; }
    std::string zip = plat::sd() + "/config/switchu/cache/tico.zip", name = id; for (auto& p : kPacks) if (id == p.id) name = p.name; j->note(name + " " + r.tag); std::string e = net::save(r.url, zip, r.size, r.sha, j); if (!e.empty()) return e;
    std::string top; bool whole = false, odd = false; unzip::run(zip, [&](const std::string& n, uint32_t) { size_t s = n.find('/'); if (s == std::string::npos) { odd = true; return std::string(); } std::string t = n.substr(0, s); if (top.empty()) top = t; odd |= t != top; whole |= n == t + "/module.json"; return std::string(); }, nullptr); if (odd || !whole || top.empty()) { ::remove(zip.c_str()); return "This package is laid out in a way that isn't known. Nothing was changed."; }
    e = unzip::run(zip, [&](const std::string& n, uint32_t) { return plat::sd() + kRoot + "/" + n; }, j); ::remove(zip.c_str()); if (e.empty()) record(id, r.tag); return e;
}
#ifdef _WIN32
static bool rmdir_(const std::string& d) { return _rmdir(d.c_str()) == 0; }
#else
static bool rmdir_(const std::string& d) { return ::rmdir(d.c_str()) == 0; }
#endif
static bool wipe(const std::string& d) { bool ok = true; for (auto& i : listDir(d)) ok &= i.dir ? wipe(d + "/" + i.name) : ::remove((d + "/" + i.name).c_str()) == 0; return rmdir_(d) && ok; }
bool removePack(const std::string& id) { for (auto& m : modules(true)) if (m.id == id) { bool ok = wipe(plat::sd() + m.nro.substr(0, m.nro.rfind('/'))); record(id, ""); modules(true); return ok; } return false; }
}
