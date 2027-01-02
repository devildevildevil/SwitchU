#include "boost.hpp"
#include "tico.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#ifdef __SWITCH__
#include "boost_hw.hpp"
#else
#include <SDL2/SDL.h>
#endif
namespace boost {
const char* kApp = "/switch/boostsu/boostsu.nro"; const char* kPart = "/atmosphere/contents/00FF0000B0057C10";
static std::string dir() { return plat::sd() + "/config/swiisu/boost"; }
static bool text(const std::string& f, std::string& o) { std::vector<uint8_t> b; if (!readFile(f, b)) return false; o.assign(b.begin(), b.end()); return true; }
static const char* kOther = "/atmosphere/contents/00FF0000636C6BFF/flags/boot2.flag"; bool rival() { return exists(plat::sd() + kOther); }
bool installed() { return exists(plat::sd() + kPart + "/exefs.nsp"); }
Config config() { Config c; std::string s; if (text(dir() + "/wants.txt", s)) parse(s.c_str(), c); return c; }
static bool save(const Config& c) { char b[256]; print(c, b, sizeof b); makeDirs(dir()); std::vector<uint8_t> v(b, b + strlen(b)); return writeFile(dir() + "/wants.txt", v); } // written in place: the background part reads it again within a second
static bool put(const State& s) { char b[256]; print(s, b, sizeof b); makeDirs(dir()); std::string t = b; t.resize(256, '\n'); std::vector<uint8_t> v(t.begin(), t.end()); return writeFile(dir() + "/state.txt", v); }
State state() { State s; std::string t; if (text(dir() + "/state.txt", t)) parse(t.c_str(), s); return s; }
static int reports() { int n = 0; for (auto d : {"/atmosphere/crash_reports", "/atmosphere/fatal_errors"}) if (exists(plat::sd() + d)) for (auto& i : listDir(plat::sd() + d)) n += !i.dir; return n; }
#ifdef __SWITCH__
bool alive() { if (R_FAILED(pmdmntInitialize())) return false; u64 p = 0; bool ok = R_SUCCEEDED(pmdmntGetProcessId(&p, kProgram)) && p; pmdmntExit(); return ok; }
std::string stopRival() { remove((plat::sd() + kOther).c_str()); if (R_SUCCEEDED(pmshellInitialize())) { pmshellTerminateProgram(0x00FF0000636C6BFFULL); pmshellExit(); } return rival() ? "sys-clk could not be turned off." : ""; }
static std::string begin() {
    for (int i = 0; i < 15 && alive(); i++) { int p = state().phase; if (p == Idle || p == Running) return ""; svcSleepThread(200000000); } if (alive()) return ""; // the last one may be on its way out
    Result r = pmshellInitialize(); if (R_FAILED(r)) return "Boost could not be started."; NcmProgramLocation l = {}; l.program_id = kProgram; l.storageID = NcmStorageId_None; u64 p = 0; r = pmshellLaunchProgram(0, &l, &p); pmshellExit(); char b[80]; snprintf(b, sizeof b, "Boost could not be started (%04d-%04d).", 2000 + R_MODULE(r), R_DESCRIPTION(r)); if (R_FAILED(r)) note(b); return R_FAILED(r) ? b : "";
}
static void normal() { hw::open(); hw::normal(); hw::close(); }
Live live() {
    static bool open = false; if (!open) { hw::open(); open = true; } Live l; Sample s; hw::sample(s); l.ok = s.ok; l.soc = s.soc; l.pcb = s.pcb; l.skin = s.skin; l.battery = s.battery; l.power = hw::power(); l.newer = hw::newer; hw::get(0, l.now.cpu); hw::get(1, l.now.gpu); hw::get(2, l.now.mem); return l;
}
#else // the PC preview pretends: the file says "running" as the background part would
bool alive() { return !getenv("SWU_BOOSTDEAD") && state().phase != Stopped; }
std::string stopRival() { remove((plat::sd() + kOther).c_str()); return rival() ? "sys-clk could not be turned off." : ""; }
static std::string begin() { State s = state(); s.phase = Running; s.why = None; s.newer = 0; s.reports = reports(); put(s); return ""; }
static void normal() {}
Live live() {
    Live l; Config c = config(); Mode m = Mode(c.mode); if (state().phase == Stopped) m = Off; float t = getenv("SWU_SCRIPT") ? 3.f : SDL_GetTicks() / 1000.f, w = std::sin(t * .4f); l.ok = true; l.power = Docked; l.soc = (m == Fast ? 63.f : m == Saver ? 41.f : 52.f) + 1.4f * w; l.pcb = l.soc - 6.2f; l.skin = l.soc - 14; l.battery = 82; Clock k = wanted(m, l.power, false); l.now = k.cpu ? k : Clock{1020000000, 768000000, 1600000000}; return l;
}
#endif
static bool flag(bool on) { std::string f = plat::sd() + kPart + "/flags"; if (!on) { remove((f + "/boot2.flag").c_str()); return !exists(f + "/boot2.flag"); } return makeDirs(f) && writeFile(f + "/boot2.flag", {}); }
bool keeps() { return config().keep; }
std::string keep(bool on) { Config c = config(); c.keep = on; if (!save(c) || !flag(on && c.mode != Off)) return "The change could not be saved."; return ""; }
std::string turn(Mode m) {
    if (!installed()) return "Boost's background part is not on the SD card. Install swiiSU again, or update it."; if (m != Off && rival()) return "sys-clk is on as well, and two programs would fight over the speed. Open boostSU to turn sys-clk off."; Config c = config(); c.mode = m; c.now = -1; c.tid = 0; if (m != Off) c.serial++; if (!save(c)) return "The change could not be saved."; flag(c.keep && m != Off); note(std::string("Boost: ") + name(m));
    if (m == Off) {
#ifndef __SWITCH__
        State s = state(); s.phase = Stopped; s.mode = Off; put(s);
#endif
        return ""; }
    std::string e = begin(); if (!e.empty()) { c.mode = Off; save(c); flag(false); } return e;
}
static std::map<std::string, int>& chosen() { static std::map<std::string, int> m; static bool read = false; if (!read) { read = true; std::string s; if (text(dir() + "/games.txt", s)) for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)), t = s.find('\t', p); if (t < e) m[s.substr(t + 1, e - t - 1)] = std::clamp(atoi(s.c_str() + p), 0, int(MODES) - 1); p = e + 1; } } return m; }
int choice(const std::string& id) { auto& m = chosen(); auto i = m.find(id); return i == m.end() ? -1 : i->second; }
void choose(const std::string& id, int mode) { auto& m = chosen(); if (mode < 0) m.erase(id); else m[id] = mode; std::string s; for (auto& i : m) s += std::to_string(i.second) + "\t" + i.first + "\n"; makeDirs(dir()); writeSafe(dir() + "/games.txt", s); }
void prepare(const Entry& e, uint64_t tid, int once) {
    if (!installed() || rival()) return; Config c = config(); int own = once >= 0 ? once : choice(e.id); if (own < 0 && c.mode == Off && c.now < 0) return; c.now = own; c.tid = own < 0 ? 0 : tid; if (own > Off) c.serial++; save(c); if (own > Off || c.mode != Off) begin();
}
void settle() {
    if (!installed()) return; { Config c = config(); if (c.keep && c.mode != Off && !alive() && !exists(plat::sd() + kPart + "/flags/boot2.flag")) { flag(true); note("Boost starts with the console again: its flag had been removed from outside"); } } State s = state(); if (s.phase == Stopped || alive()) return; Why w = leftover(s, reports()); s.phase = Stopped; s.why = w; if (w) { s.seq++; note(std::string("Boost: ") + title(w)); normal(); } put(s); Config c = config(); if (w || !c.keep) { c.mode = Off; c.now = -1; c.tid = 0; save(c); flag(false); } // its last note was never finished
}
void leaving() { if (!installed()) return; State s = state(); if (s.phase == Stopped) return; s.phase = Idle; put(s); }
static std::string seenFile() { return dir() + "/told.txt"; }
bool news(State& s) { static State none; s = state(); if (!s.why || !s.seq) return false; std::string t; int n = text(seenFile(), t) ? atoi(t.c_str()) : 0; return s.seq != n; }
void told() { State s = state(); makeDirs(dir()); std::string t = std::to_string(s.seq) + "\n"; writeSafe(seenFile(), t); Config c = config(); if (c.mode != Off || c.now >= 0) { c.mode = Off; c.now = -1; c.tid = 0; save(c); } flag(false); }
const char* name(int m) { static const char* n[] = {"Off", "Boost", "Battery saver", "Watch only"}; return m < 0 || m >= MODES ? "Automatic" : n[m]; }
const char* place(Power p) { static const char* n[] = {"Handheld, on battery", "Handheld, on a small charger", "Handheld, on the official charger", "On the dock"}; return n[p]; }

// ---- which games need it ----
// A rough guide, not a measurement: it follows what people report about these emulators and games on a Switch 1 at the speeds used here.
const char* steadiness(int s) { static const char* n[] = {"", "Even with Boost: often slow", "Even with Boost: slows down in busy scenes", "With Boost: mostly steady", "With Boost: steady"}; return n[std::clamp(s, 0, 4)]; }
Need need(const Entry& e, const std::string& emu) {
    std::string sys = e.kind == Kind::Rom || e.kind == Kind::System ? e.sys : "", l; for (unsigned char c : e.name) if (c < 128 && isalnum(c)) l += char(tolower(c)); // letters and digits only, so signs and accents don't matter
    if (e.kind == Kind::Homebrew) { static const char* a[][2] = {{"dolphin", "gc"}, {"nethersx2", "ps2"}, {"aethersx2", "ps2"}, {"citra", "3ds"}, {"azahar", "3ds"}, {"dekopon", "3ds"}, {"ppsspp", "psp"}, {"flycast", "dreamcast"}, {"yabasanshiro", "saturn"}, {"mupen64", "n64"}}; for (auto& k : a) if (l.find(k[0]) != std::string::npos) { sys = k[1]; break; } }
    if (e.kind != Kind::Title) {
        static const struct { const char* sys; Need n; } t[] = {{"ps2", {2, 1, "PlayStation 2 games are the heaviest thing this console can try."}}, {"wii", {2, 1, "Wii games need more than the console's normal speed."}}, {"gc", {2, 2, "GameCube games need more than the console's normal speed."}}, {"3ds", {2, 2, "Many Nintendo 3DS games need more than the console's normal speed."}}, {"naomi", {1, 3, "Some NAOMI games slow down at the normal speed."}}, {"dreamcast", {1, 3, "Some Dreamcast games slow down at the normal speed."}}, {"saturn", {1, 2, "Saturn games are hard to emulate and often slow down."}}, {"n64", {1, 3, "Some Nintendo 64 games slow down at the normal speed."}}, {"psp", {1, 3, "The heavier PSP games slow down at the normal speed."}}};
        for (auto& k : t) if (sys == k.sys) { Need n = k.n; n.itself = tico::owns(emu) && (sys == "gc" || sys == "wii"); return n; } return {};
    }
    static const struct { const char* key; int steady; } g[] = {{"tearsofthekingdom", 4}, {"breathofthewild", 4}, {"pokemonscarlet", 2}, {"pokmonscarlet", 2}, {"pokemonviolet", 2}, {"pokmonviolet", 2}, {"legendsarceus", 3}, {"ageofcalamity", 3}, {"bayonetta3", 3}, {"witcher3", 3}, {"witcheriii", 3}, {"hogwartslegacy", 2}, {"mortalkombat11", 4}, {"mortalkombat1", 2}, {"dragonquestbuilders2", 3}, {"xenobladechronicles", 3}, {"skyrim", 4}, {"doom3", 4}, {"doometernal", 3}, {"darksoulsremastered", 4}, {"monsterhunterrise", 4}, {"linksawakening", 4}, {"echoesofwisdom", 4}, {"arkhamknight", 1}, {"arksurvival", 1}, {"kingdomcome", 2}, {"nomanssky", 3}, {"hyrulewarriors", 3}, {"bloodstained", 3}};
    for (auto& k : g) if (l.find(k.key) != std::string::npos) return {1, k.steady, "This game drops below its usual frame rate in places at the normal speed."}; return {};
}
}
