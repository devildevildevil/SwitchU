#include <ctime>
#ifndef __SWITCH__
// PC stand-in for the console: keyboard, mouse or gamepad, and a demo SD card.
#include "library.hpp"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cstdlib>
#include <map>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(p, m) _mkdir(p)
#endif
namespace plat {
static SDL_GameController* gc; static Status st; static SDL_Window* win() { return SDL_GetWindowFromID(1); }
static std::string env(const char* k, const char* d) { const char* v = getenv(k); return v ? v : d; }
bool init() {
    if (!exists(res() + "/fonts/bold.ttf")) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "swiiSU", "Some files are missing. If you opened the app from inside the zip, extract the whole folder first, then open it again.", nullptr); return false; } // better than opening with no text at all
    for (int i = 0; i < SDL_NumJoysticks() && !gc; i++) if (SDL_IsGameController(i)) gc = SDL_GameControllerOpen(i); st.battery = 82; st.wifi = 3; mkdir(saveDir().c_str(), 0755); return true; }
void closing() {} void quit() { if (gc) SDL_GameControllerClose(gc); }
bool pump(Input& in) {
    SDL_Event e; while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) return false; if (e.type == SDL_CONTROLLERDEVICEADDED && !gc) gc = SDL_GameControllerOpen(e.cdevice.which); }
    const uint8_t* k = SDL_GetKeyboardState(nullptr); in.held = 0;
    struct { int k; uint32_t b; } m[] = {{SDL_SCANCODE_RETURN, B_A}, {SDL_SCANCODE_ESCAPE, B_B}, {SDL_SCANCODE_BACKSPACE, B_B}, {SDL_SCANCODE_X, B_X}, {SDL_SCANCODE_Y, B_Y}, {SDL_SCANCODE_Q, B_L}, {SDL_SCANCODE_E, B_R},
        {SDL_SCANCODE_U, B_LS}, {SDL_SCANCODE_I, B_RS}, {SDL_SCANCODE_1, B_ZL}, {SDL_SCANCODE_2, B_ZR}, {SDL_SCANCODE_P, B_PLUS}, {SDL_SCANCODE_M, B_MINUS}, {SDL_SCANCODE_UP, B_UP}, {SDL_SCANCODE_DOWN, B_DOWN}, {SDL_SCANCODE_LEFT, B_LEFT}, {SDL_SCANCODE_RIGHT, B_RIGHT}};
    for (auto& i : m) if (k[i.k]) in.held |= i.b;
    in.pad = in.held & (B_UP | B_DOWN | B_LEFT | B_RIGHT); in.lx = float(k[SDL_SCANCODE_D]) - k[SDL_SCANCODE_A]; in.ly = float(k[SDL_SCANCODE_S]) - k[SDL_SCANCODE_W];
    if (gc) { // face buttons by position, Nintendo style
        struct { SDL_GameControllerButton k; uint32_t b; } g[] = {{SDL_CONTROLLER_BUTTON_B, B_A}, {SDL_CONTROLLER_BUTTON_A, B_B}, {SDL_CONTROLLER_BUTTON_Y, B_X}, {SDL_CONTROLLER_BUTTON_X, B_Y}, {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, B_L}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, B_R},
            {SDL_CONTROLLER_BUTTON_LEFTSTICK, B_LS}, {SDL_CONTROLLER_BUTTON_RIGHTSTICK, B_RS}, {SDL_CONTROLLER_BUTTON_START, B_PLUS}, {SDL_CONTROLLER_BUTTON_BACK, B_MINUS}, {SDL_CONTROLLER_BUTTON_DPAD_UP, B_UP}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, B_DOWN}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, B_LEFT}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, B_RIGHT}};
        for (auto& i : g) if (SDL_GameControllerGetButton(gc, i.k)) in.held |= i.b;
        if (SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000) in.held |= B_ZL;
        if (SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000) in.held |= B_ZR;
        int x = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX), y = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY);
        in.pad = in.held & (B_UP | B_DOWN | B_LEFT | B_RIGHT); if (abs(x) > 6000 || abs(y) > 6000) { in.lx = x / 32767.f; in.ly = y / 32767.f; }
        if (x < -16000) in.held |= B_LEFT; if (x > 16000) in.held |= B_RIGHT; if (y < -16000) in.held |= B_UP; if (y > 16000) in.held |= B_DOWN;
    }
    int x, y, w = 1280, h = 720; uint32_t b = SDL_GetMouseState(&x, &y); if (win()) SDL_GetWindowSize(win(), &w, &h);
    in.touching = b & SDL_BUTTON_LMASK; in.tx = x * 1280.f / w; in.ty = y * 720.f / h; return true;
}
// The folders sit beside the program, wherever it was opened from (a shortcut, another folder).
static std::string beside(const char* n) { static std::string base; static bool got = false; if (!got) { got = true; if (char* b = SDL_GetBasePath()) { base = b; SDL_free(b); for (auto& c : base) if (c == '\\') c = '/'; } } std::string p = base + n; return exists(base + "romfs/fonts/bold.ttf") ? p : n; }
std::string sd() { static std::string p = env("SWU_SD", beside("demo_sd").c_str()); return p; }
std::string res() { return env("SWU_RES", beside("romfs").c_str()); }
std::string saveDir() { return env("SWU_SAVE", beside("demo_save").c_str()); }
static uint64_t demoNow() { return getenv("SWU_SCRIPT") ? 1798600000ULL : uint64_t(::time(nullptr)); }
std::vector<Session> sessions() { // made up, but always the same
    std::vector<Session> v; for (auto& t : titles()) { uint32_t z = uint32_t(t.id >> 12) * 2654435761u | 1; int left = t.minutes; for (int d = 0; left > 0 && d < 400; d++) { z = z * 1664525u + 1013904223u; if ((z >> 16) % 3) continue; int m = std::min(left, 15 + int(z >> 20) % 110); left -= m; v.push_back({t.id, demoNow() - uint64_t(d) * 86400 - (z >> 12) % 20000, m * 60}); } } return v;
}
std::vector<Title> titles() {
    std::vector<Title> v; std::vector<uint8_t> b; if (!readFile(sd() + "/demo_titles/list.txt", b)) return v;
    std::string s(b.begin(), b.end());
    for (size_t p = 0; p < s.size();) {
        size_t e = s.find('\n', p); if (e == std::string::npos) break; std::string l = s.substr(p, e - p); p = e + 1;
        size_t a = l.find('|'), c = l.find('|', a + 1), d = l.find('|', c + 1);
        v.push_back({strtoull(l.c_str(), nullptr, 16), l.substr(a + 1, c - a - 1), l.substr(c + 1, d - c - 1), atoi(l.c_str() + d + 1), 0}); { auto& q = v.back(); q.opens = q.minutes ? q.minutes / 47 + 1 : 0; q.first = q.minutes ? 1767200000ULL + q.id % 977 * 20000 : 0; q.last = q.minutes ? demoNow() - q.id % 91 * 7000 : 0; }
    }
    return v;
}
bool titleIcon(uint64_t id, std::vector<uint8_t>& o) { char n[64]; snprintf(n, sizeof n, "/demo_titles/%016llX.jpg", (unsigned long long)id); return readFile(sd() + n, o); }
bool userIcon(std::vector<uint8_t>& o) { return readFile(sd() + "/demo_titles/user.jpg", o); }
static std::string who; std::vector<std::pair<std::string, std::string>> saveUsers(); std::string userName() { if (!who.empty()) for (auto& u : saveUsers()) if (u.first == who) return u.second; return "Player"; }
static int family() { if (padIcons) return padIcons == 1 ? 0 : padIcons + 2; if (const char* e = getenv("SWU_PAD")) return atoi(e); if (!gc) return 0; auto t = SDL_GameControllerGetType(gc); return t == SDL_CONTROLLER_TYPE_PS5 ? 5 : t == SDL_CONTROLLER_TYPE_PS3 || t == SDL_CONTROLLER_TYPE_PS4 ? 4 : 0; }
Status status() { st.pad = family(); return st; }
void setBrightness(float v) { st.bright = v; } void setVolume(float v) { st.volume = v; } void setAirplane(bool o) { st.airplane = o; st.wifi = o ? -1 : 3; }
bool sleep() { return false; } void power(bool) {} bool album() { return false; } bool controllers() { return false; } bool miiEditor() { return false; }
std::vector<std::pair<std::string, std::string>> sysinfo() { return {{"Running on", "PC preview"}, {"SD card", "demo_sd"}}; }
bool panicHeld() { return getenv("SWU_PANIC") != nullptr; } std::string userId() { return who.empty() && !getenv("SWU_NOUSER") ? "pc" : who; } void pickUser(const std::string& u) { who = u; }
bool limitedMemory() { return false; }
std::string launchTitle(uint64_t) { return "PC preview: this would start the Switch game."; }
#ifdef _WIN32
#include <process.h>
static std::string own(const std::string& p, const std::string& a) { // the programs beside swiiSU.exe stand in for our own apps
    static const char* t[][2] = {{"/switch/cheatsu/cheatsu.nro", "cheatSU.exe"}, {"/switch/flipsu/flipsu.nro", "flipSU.exe"}, {"/switch/logbook/logbook.nro", "Logbook.exe"}, {"/switch/swiisu-updater/swiisu-updater.nro", "swiiSU-UPDATER.exe"}, {"/switch/tico-nect/tico-nect.nro", "tico-nect.exe"}, {"/switch/boostsu/boostsu.nro", "boostSU.exe"}}; for (auto& i : t) if (p == i[0]) { char* b = SDL_GetBasePath(); std::string f = std::string(b ? b : "") + i[1]; SDL_free(b); if (!exists(f)) return ""; _putenv_s("SWU_ARG", a.c_str()); std::string q = "\"" + f + "\""; return _spawnl(_P_NOWAIT, f.c_str(), q.c_str(), nullptr) == -1 ? "" : "Opened in a window of its own"; } return "";
}
#endif
std::string launchNro(const std::string& p, const std::string& a) {
#ifdef _WIN32
    std::string o = own(p, a); if (!o.empty()) return o;
#endif
    return "PC preview: would start " + p.substr(p.rfind('/') + 1) + (a.empty() ? "" : " with " + a.substr(a.rfind('/') + 1)); }
bool leavesAfterLaunch() { return false; }
// Two pretend systems in demo_nands/, so the save tool can be tried: <system>/<game>/<user or device>/files
bool netStart() { return true; } void netStop() {} std::string firmware() { const char* f = getenv("SWU_FIRMWARE"); return f ? f : "PC"; } void holdHome(bool) {}
static std::string side; static std::string nands() { return env("SWU_NANDS", (sd() + "/demo_nands").c_str()); } static std::string open_; static int commits = 0;
std::string nandId() { if (side.empty()) side = env("SWU_NAND", "sys"); return side; } std::string nandName() { return nandId() == "sys" ? "Original system (sysMMC)" : "emuMMC (RAW1)"; } bool canSwapNand() { return true; } void swapNand() { side = nandId() == "sys" ? "emuRAW1" : "sys"; }
static std::map<std::string, std::string> newName; static std::map<std::string, std::vector<uint8_t>> face; static std::vector<std::pair<std::string, std::string>> joined; static std::vector<std::string> gone; // pretend users can be changed too
std::vector<std::pair<std::string, std::string>> saveUsers() { std::vector<std::pair<std::string, std::string>> v; if (nandId() == "sys") v = {{"AAAA000000000000AAAA000000000001", "Ana"}, {"AAAA000000000000AAAA000000000002", "Leo"}}; else v = {{"BBBB000000000000BBBB000000000001", "Ana"}}; v.insert(v.end(), joined.begin(), joined.end()); for (auto& g : gone) v.erase(std::remove_if(v.begin(), v.end(), [&](auto& u) { return u.first == g; }), v.end()); for (auto& u : v) if (newName.count(u.first)) u.second = newName[u.first]; return v; }
bool iconOf(const std::string& id, std::vector<uint8_t>& o) { if (face.count(id)) { o = face[id]; return true; } return userIcon(o); }
std::string renameUser(const std::string& id, const std::string& n) { newName[id] = n; return ""; } std::string pictureUser(const std::string& id, const std::vector<uint8_t>& j) { face[id] = j; if (const char* f = getenv("SWU_FACE")) writeFile(f, j); return ""; }
std::string addUser(const std::string& n, const std::vector<uint8_t>& j) { std::string id = "CCCC000000000000CCCC00000000000" + std::to_string(joined.size()); joined.push_back({id, n}); return pictureUser(id, j); } std::string removeUser(const std::string& id) { gone.push_back(id); return ""; }
static std::string where(const SaveInfo& s) { return nands() + "/" + nandId() + "/" + s.tid + "/" + (s.device ? "device" : s.uid); }
static int64_t weigh(const std::string& d) { int64_t n = 0; for (auto& i : listDir(d)) { if (i.dir) n += weigh(d + "/" + i.name); else { struct stat st; if (!stat((d + "/" + i.name).c_str(), &st)) n += st.st_size; } } return n; }
std::vector<SaveInfo> saveList() { std::vector<SaveInfo> v; auto us = saveUsers(); for (auto& t : listDir(nands() + "/" + nandId())) for (auto& u : listDir(nands() + "/" + nandId() + "/" + t.name)) { SaveInfo s; s.tid = t.name; s.device = u.name == "device"; if (!s.device) { s.uid = u.name; for (auto& x : us) if (x.first == s.uid) s.user = x.second; } s.size = weigh(where(s)); v.push_back(s); } return v; }
bool saveExists(const SaveInfo& s) { return exists(where(s)); }
std::string savePrepare(const SaveInfo& s, int64_t) { return makeDirs(where(s)) ? "" : "The save could not be created."; }
std::string saveOpen(const SaveInfo& s, bool, std::string& root, int64_t& j) { if (!exists(where(s))) return "This save could not be opened."; open_ = root = where(s); j = 256 * 1024; return ""; }
bool saveCommit() { const char* f = getenv("SWU_FAIL_COMMIT"); static std::string last; if (f && last != f) { last = f; commits = 0; } commits++; return !f || commits != atoi(f); } void saveClose() { open_.clear(); }
int outputWidth() { return getenv("SWU_1080") ? 1920 : 1280; } void backgroundThread() {} void keepAwake(bool) {} std::string runningFrom() { return env("SWU_FROM", ""); } std::string relaunch(const std::string&, const std::string&) { return "PC preview: swiiSU would restart to finish this."; } void leaveToHome() {} bool escapeHeld() { return getenv("SWU_ESCAPE"); } void started(const char*) {}
std::string fallbackFont() {
#ifdef _WIN32
    std::string all; for (const char* f : {"C:/Windows/Fonts/YuGothM.ttc", "C:/Windows/Fonts/meiryo.ttc", "C:/Windows/Fonts/msgothic.ttc", "C:/Windows/Fonts/malgun.ttf", "C:/Windows/Fonts/seguisym.ttf"}) if (exists(f)) all += (all.empty() ? "" : "|") + std::string(f); return all;
#else
    return env("SWU_FALLBACK", "");
#endif
}
std::string address() { if (const char* f = getenv("SWU_IPFILE")) { std::vector<uint8_t> b; readFile(f, b); return std::string(b.begin(), b.end()); } return getenv("SWU_OFFLINE") ? "" : env("SWU_IP", "127.0.0.1"); } void buzz(bool) {}
}
#endif
