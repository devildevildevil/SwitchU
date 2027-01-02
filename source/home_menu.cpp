// swiiSU as the console's own HOME Menu.
// uLaunch's system part (uSystem, by XorTroll and contributors, GPL-2.0) takes the place of Nintendo's menu, owns the running game, sleep and the HOME
// button, and opens a menu of our choice as a library applet. This file is our side of that conversation. The formats below follow uLaunch 1.2.6 exactly.
#include "keep.hpp"
#include "library.hpp"
#include "unzip.hpp"
#include "version.hpp"
#include <cstring>
#ifdef __SWITCH__
#include <switch.h>
#endif
#include <sys/stat.h>
static const char* kLive = "/atmosphere/contents/0100000000001000/exefs.nsp"; static const char* kPart = "/ulaunch/bin/uSystem/exefs.nsp"; static const char* kOurs = "/ulaunch/bin/uMenu/swiisu";
static long sizeOf(const std::string& p) { struct stat s; return stat(p.c_str(), &s) ? -1 : (long)s.st_size; }
bool homeTool(const std::string& p) { return p == "/switch/cheatsu/cheatsu.nro" || p == "/switch/swiisu-updater/swiisu-updater.nro" || p == "/switch/logbook/logbook.nro" || p == "/switch/tico-nect/tico-nect.nro" || p == "/switch/boostsu/boostsu.nro" || p == "/switch/filesu/filesu.nro" || p == "/switch/syncsu/syncsu.nro"; } // our own tools work beside a suspended game
bool homeReady() { std::string d = plat::sd(); return exists(d + kPart) && exists(d + kOurs) && exists(d + "/ulaunch/bin/uMenu/main"); }
// The part in use was put there by whichever version turned it on. An update brings a new one beside it, so ours is recognized by what it is, not by being the newest.
// Otherwise the way back to Nintendo's menu would do nothing right after an update.
static const struct { long size; const char* sha; } kEarlier[] = {{599459, "2088b3affd2d8f2c609d51aad1ded5a63a8c0bf08479f6a5d1cc6248def67d0b"}}; // Beta 1 to Beta 1.5, which kept no record
static const char* kFolder = "/atmosphere/contents/0100000000001000";
struct Kept { int build = 0; long size = 0; std::string sha, firmware; };
static std::string record() { return plat::sd() + "/config/swiisu/home-part.txt"; }
static Kept kept() { Kept k; std::vector<uint8_t> b; if (!readFile(record(), b)) return k; std::string s(b.begin(), b.end()); char h[65] = "", f[16] = ""; if (sscanf(s.c_str(), "%d %ld %64s %15s", &k.build, &k.size, h, f) < 3) return Kept(); k.sha = h; k.firmware = f; return k; }
static void noted(long n, const std::string& sha) { writeSafe(record(), std::to_string(SWU_BUILD) + " " + std::to_string(n) + " " + sha + " " + plat::firmware() + "\n"); }
static std::string shaOf(const std::string& p) { std::vector<uint8_t> b; if (!readFile(p, b) || b.empty()) return ""; unzip::Sha h; h.add(b.data(), b.size()); return h.end(); }
static bool ours(const std::string& sha) { if (sha.empty()) return false; for (auto& e : kEarlier) if (sha == e.sha) return true; return sha == kept().sha || sha == shaOf(plat::sd() + kPart); }
static bool known(long n) { for (auto& e : kEarlier) if (n == e.size) return true; return n == kept().size; }
bool homeOn() { long n = sizeOf(plat::sd() + kLive); return n > 0 && (n == sizeOf(plat::sd() + kPart) || known(n)); }
void renewHome() { // after an update, or after going back: the part in use becomes the one that came with this version. It works from the next restart on
    std::string live = plat::sd() + kLive, part = plat::sd() + kPart; long n = sizeOf(live), m = sizeOf(part); if (n <= 0 || m <= 0 || (n != m && !known(n))) return; Kept k = kept(); if (k.build == SWU_BUILD && k.size == n && n == m && k.firmware == plat::firmware()) return; // looked at once per version
    std::string is = shaOf(live), now = shaOf(part); if (is.empty() || now.empty()) return;
    if (is != now) { if (!ours(is)) return; std::string fresh = live + ".new"; if (!copyChecked(part, fresh)) { remove(fresh.c_str()); note("the new HOME Menu part could not be written, the one before stays"); return; } if (remove(live.c_str()) != 0) { remove(fresh.c_str()); return; } if (rename(fresh.c_str(), live.c_str()) != 0) { note("the HOME Menu part is missing: Nintendo's menu comes with the next restart"); return; } note("the HOME Menu part of this version is in place, used from the next restart on"); }
    noted(m, now);
}
Lost homeLost() { // turned on by the user and not turned off by the user, but gone: the updater of a pack did that
    if (!exists(record()) || homeOn() || !homeReady() || sizeOf(plat::sd() + kLive) > 0) return Lost::No; if (exists(plat::sd() + kFolder) || kept().firmware != plat::firmware()) return Lost::Ask; // only the file is gone, as the guide says for a console that doesn't start, or the firmware is another one
    std::string e = setHome(true); note(e.empty() ? "the HOME Menu had been removed from outside and is in place again" : "the HOME Menu had been removed from outside: " + e); return e.empty() ? Lost::Back : Lost::Ask;
}
void homeGiveUp() { remove(record().c_str()); keep::one("home-part.txt"); }
bool homeTooNewForOld() { // the part of Beta 1.5 and before ends itself on firmware 23.6.0 and newer
#ifdef __SWITCH__
    return hosversionGet() >= MAKEHOSVERSION(23, 6, 0);
#else
    return getenv("SWU_NEWFIRMWARE") != nullptr;
#endif
}
// Only this one file decides which HOME Menu starts. Themes and everything else in that folder stay as they are.
std::string setHome(bool on) {
    std::string d = plat::sd(), live = d + kLive, other = live + ".before-swiisu"; if (on == homeOn()) return "";
    if (!on) { if (sizeOf(live) < 0) return ""; bool again = exists(other) && ours(shaOf(other)); /* an older part of our own is not the menu from before */ if (remove(live.c_str()) != 0) return "The change could not be saved. Nothing was replaced."; remove(record().c_str()); keep::one("home-part.txt"); if (again) remove(other.c_str()); else if (exists(other)) rename(other.c_str(), live.c_str()); return ""; }
    if (!homeReady()) return "The HOME Menu files are not on the SD card."; makeDirs(live.substr(0, live.rfind('/'))); std::string fresh = live + ".new"; if (!copyChecked(d + kPart, fresh)) return "The change could not be saved. Nothing was replaced.";
    if (exists(live)) { remove(other.c_str()); if (rename(live.c_str(), other.c_str()) != 0) { remove(fresh.c_str()); return "The change could not be saved. Nothing was replaced."; } }
    if (rename(fresh.c_str(), live.c_str()) != 0) { if (exists(other)) rename(other.c_str(), live.c_str()); return "The change could not be saved. Nothing was replaced."; } noted(sizeOf(live), shaOf(live)); keep::one("home-part.txt"); return "";
}

#ifdef SWU_HOME
#include <atomic>
#include <switch.h>
extern "C" { AppletType __nx_applet_type = AppletType_LibraryApplet; size_t __nx_heap_size = 296u << 20; }
namespace plat {
std::string err(const char* what, Result r);
namespace {
const u32 kMagic = 0x21494D53; const size_t kStorage = 0x8000, kPath = 0x301; // "SMI!"
enum Ask : u32 { SetUser = 1, LaunchApp, ResumeApp, CloseApp, HbApplet, HbApp, OpenAlbum = 9, ReloadConfig = 11, UserPage = 14, MiiEdit, AddUser, NetConnect };
struct Head { u32 magic, val; };
struct Target { u32 magic; bool once, recording; u8 pad[2]; char nro[512], argv[2048], caption[1024]; }; static_assert(sizeof(Target) == 8 + 512 + 2048 + 1024, "format");
struct System { AccountUid user; Target app; u64 title; char fsPath[kPath], path[kPath]; u32 index; bool themes, warned; u32 added, deleted, verify; };
struct Msg { u32 what; union { Result rc; char path[kPath]; bool changed; struct { u64 id, done, total; } v; }; };
System sys; int stage = 3; Service priv; bool told = false, inApplet = false; std::string live;

bool pop(void* out, size_t n) { AppletStorage s; if (R_FAILED(appletPopInData(&s))) return false; s64 have = 0; appletStorageGetSize(&s, &have); bool ok = have >= (s64)n && R_SUCCEEDED(appletStorageRead(&s, 0, out, n)); appletStorageClose(&s); return ok; }
Result ask(Ask what, const void* data = nullptr, size_t n = 0, int tries = 500) {
    Head h{kMagic, what}; AppletStorage s; Result r = appletCreateStorage(&s, kStorage); if (R_FAILED(r)) return r; r = appletStorageWrite(&s, 0, &h, sizeof h); if (R_SUCCEEDED(r) && n) r = appletStorageWrite(&s, sizeof h, data, n); if (R_SUCCEEDED(r)) r = appletPushOutData(&s); appletStorageClose(&s); if (R_FAILED(r)) return r;
    for (int i = 0; i < tries; i++) { AppletStorage a; if (R_FAILED(appletPopInData(&a))) { svcSleepThread(10000000); continue; } Head b = {}; r = appletStorageRead(&a, 0, &b, sizeof b); appletStorageClose(&a); return R_FAILED(r) ? r : b.magic != kMagic ? MAKERESULT(444, 1) : b.val; }
    return MAKERESULT(444, 2); // no answer within five seconds
}
Result tell(u32 general) { // sleep and power belong to the system part
    struct { u32 magic, a, msg, b; } m{0x534D4153, 1, general, 1}; AppletStorage s; Result r = appletCreateStorage(&s, sizeof m); if (R_FAILED(r)) return r; r = appletStorageWrite(&s, 0, &m, sizeof m); if (R_SUCCEEDED(r)) r = appletPushToGeneralChannel(&s); appletStorageClose(&s); return r;
}
bool hear(Msg& m) { return told && R_SUCCEEDED(serviceDispatch(&priv, 1, .buffer_attrs = {SfBufferAttr_HipcMapAlias | SfBufferAttr_Out}, .buffers = {{&m, sizeof m}})); }
std::string idOf(const System& s) { char b[24]; if (s.app.nro[0]) { std::string p = s.app.nro; if (p.rfind("sdmc:", 0) == 0) p = p.substr(5); return p; } if (!s.title) return ""; snprintf(b, sizeof b, "t:%016lX", (unsigned long)s.title); return b; }
}
bool isHome() { return true; }
bool homeStart() {
    LibAppletArgs a = {}; if (pop(&a, sizeof a) && a.LaVersion >= 1 && a.LaVersion <= 4) stage = a.LaVersion; if (!pop(&sys, sizeof sys)) { memset(&sys, 0, sizeof sys); note("the system part sent no status"); } live = idOf(sys);
    if (R_SUCCEEDED(smGetService(&priv, "ulsf:p"))) { u64 z = 0; told = R_SUCCEEDED(serviceDispatchIn(&priv, 0, z, .in_send_pid = true)); } note("HOME Menu, stage " + std::to_string(stage) + (live.empty() ? "" : ", something is suspended") + (told ? "" : ", no messages from the system part"));
    return R_SUCCEEDED(romfsMountFromFsdev("sdmc:/ulaunch/bin/uMenu/romfs.bin", 0, "romfs"));
}
void homeStop() { if (told) serviceClose(&priv); told = false; }
AccountUid homeUser() { return sys.user; }
Result homeSetUser(const AccountUid& u) { Result r = ask(SetUser, &u, sizeof u); if (R_SUCCEEDED(r)) sys.user = u; return r; }
int bootStage() { return stage; }
std::string running() { return live; }
std::string resume() { Result r = ask(ResumeApp); return R_SUCCEEDED(r) ? "" : err("The game could not be resumed", r); }
bool gameShot(std::vector<uint8_t>& o) { // the system keeps the last frame of a suspended game
    if (live.empty() || stage < 3) return false; bool any = false; o.assign(1280 * 720 * 4, 0); if (R_FAILED(appletGetLastApplicationCaptureImageEx(o.data(), o.size(), &any))) return false; appletClearCaptureBuffer(true, AppletCaptureSharedBuffer_CallerApplet, 0xFF000000); size_t lit = 0; for (size_t i = 0; i < o.size(); i += 4) { lit += o[i] | o[i + 1] | o[i + 2]; o[i + 3] = 255; } return lit > 0;
}
std::string closeRunning() { Result r = ask(CloseApp, nullptr, 0, 2500); /* a game that hangs gets time to end */ if (R_FAILED(r)) return err("The game could not be closed", r); live.clear(); svcSleepThread(300000000); return ""; }
News news() {
    Msg m; if (!hear(m)) return NoNews; switch (m.what) { case 1: return HomeButton; case 2: return CardOut; case 3: return GameCardBad; case 4: return LaunchFailed; case 7: return AppList; default: return NoNews; }
}
std::string homeLaunch(uint64_t id) { Result r = ask(LaunchApp, &id, sizeof id); return R_SUCCEEDED(r) ? "" : err("The game could not be started", r); }
// The settings file of the system part: a header, then id, type, size and value. Unknown entries are kept as they are.
static std::string confPath() { return nandId() == "sys" ? "sdmc:/ulaunch/sys-config.cfg" : "sdmc:/ulaunch/emu-config.cfg"; }
static bool conf(uint64_t* get, const uint64_t* set) {
    std::vector<uint8_t> b, o; const u32 magic = 0x47464355; u32 n = 0, count = 0; if (readFile(confPath(), b) && b.size() >= 8 && !memcmp(b.data(), &magic, 4)) memcpy(&n, &b[4], 4); size_t p = 8; o.resize(8);
    for (u32 i = 0; i < n && p + 4 <= b.size(); i++) { size_t len = 4 + b[p + 2]; if (p + len > b.size()) break; if (b[p] == 2 && b[p + 1] == 1 && b[p + 2] == 8) { if (get) memcpy(get, &b[p + 4], 8); } else { o.insert(o.end(), b.begin() + p, b.begin() + p + len); count++; } p += len; }
    if (!set) return true; uint8_t e[12] = {2, 1, 8, 0}; memcpy(e + 4, set, 8); o.insert(o.end(), e, e + 12); count++; memcpy(&o[0], &magic, 4); memcpy(&o[4], &count, 4); return writeFile(confPath(), o);
}
uint64_t donor() { uint64_t v = 0; conf(&v, nullptr); return v; }
bool setDonor(uint64_t id) { return conf(nullptr, &id) && R_SUCCEEDED(ask(ReloadConfig)); }
std::string homeNro(const std::string& p, const std::string& args) {
    static Target t; memset(&t, 0, sizeof t); t.magic = 0x49444C55; std::string n = "sdmc:" + p; if (n.size() >= sizeof t.nro || args.size() >= sizeof t.argv) return "The path of this file is too long."; memcpy(t.nro, n.c_str(), n.size()); memcpy(t.argv, args.c_str(), args.size()); snprintf(t.caption, sizeof t.caption, "Opened by swiiSU");
    bool full = donor() != 0 && !homeTool(p), chains = p == "/hbmenu.nro" || p == "/retroarch_switch.nro" || p.find("sphaira") != std::string::npos; t.once = !full && !chains; // "once" returns here when the app closes; apps that open other apps need the plain way
    Result r = ask(full ? HbApp : HbApplet, &t, sizeof t); return R_SUCCEEDED(r) ? "" : err("The app could not be started", r);
}
bool screen(const std::string& w) { Ask a = w == "album" ? OpenAlbum : w == "mii" ? MiiEdit : w == "page" ? UserPage : w == "adduser" ? AddUser : NetConnect; return R_SUCCEEDED(ask(a)); }
bool homeSleep() { return R_SUCCEEDED(tell(3)); }
bool homePower(bool reboot) { return R_SUCCEEDED(tell(reboot ? 6 : 5)); }

// Sound goes straight to the console's simple output. SDL's own path can upset the sound system while a game is suspended.
static void (*fill)(void*, uint8_t*, int); static Thread at; static std::atomic<bool> loud{false}; alignas(0x1000) static u8 pcm[3][0x1000];
static void soundWork(void*) {
    AudioOutBuffer b[3] = {}; for (int i = 0; i < 3; i++) { fill(nullptr, pcm[i], sizeof pcm[i]); armDCacheFlush(pcm[i], sizeof pcm[i]); b[i].buffer = pcm[i]; b[i].buffer_size = b[i].data_size = sizeof pcm[i]; audoutAppendAudioOutBuffer(&b[i]); }
    while (loud) { AudioOutBuffer* d = nullptr; u32 n = 0; if (R_FAILED(audoutWaitPlayFinish(&d, &n, 200000000)) || !d || !n) { svcSleepThread(5000000); continue; } fill(nullptr, (uint8_t*)d->buffer, sizeof pcm[0]); armDCacheFlush(d->buffer, sizeof pcm[0]); audoutAppendAudioOutBuffer(d); }
}
bool ownAudio(void (*cb)(void*, uint8_t*, int)) {
    if (R_FAILED(audoutInitialize())) return false; fill = cb; loud = true; if (R_SUCCEEDED(audoutStartAudioOut())) { if (R_SUCCEEDED(threadCreate(&at, soundWork, nullptr, nullptr, 0x8000, 0x2B, -2))) { if (R_SUCCEEDED(threadStart(&at))) return true; threadClose(&at); } audoutStopAudioOut(); } loud = false; audoutExit(); return false;
}
void audioOff() { if (!loud) return; loud = false; threadWaitForExit(&at); threadClose(&at); audoutStopAudioOut(); audoutExit(); }
}
// Screens we open ourselves (keyboard, controllers) must close when HOME is pressed, as they do under Nintendo's menu.
extern "C" {
Result __wrap_libappletStart(AppletHolder* h) {
    Result r = appletHolderStart(h); if (R_FAILED(r)) return r; while (!appletHolderCheckFinished(h) && serviceIsActive(&h->s)) { if (plat::news() == plat::HomeButton) { appletHolderRequestExitOrTerminate(h, 15000000000ULL); break; } svcSleepThread(10000000); }
    appletHolderJoin(h); LibAppletExitReason e = appletHolderGetExitReason(h); return e == LibAppletExitReason_Canceled || e == LibAppletExitReason_Abnormal || e == LibAppletExitReason_Unexpected ? MAKERESULT(Module_Libnx, LibnxError_LibAppletBadExit) : 0;
}
Result __wrap_libappletLaunch(AppletId id, LibAppletArgs* a, const void* arg, size_t n, void* reply, size_t rn, size_t* out) {
    AppletHolder h; Result r = appletCreateLibraryApplet(&h, id, LibAppletMode_AllForeground); if (R_FAILED(r)) return r; r = libappletArgsPush(a, &h); if (R_SUCCEEDED(r) && arg && n) r = libappletPushInData(&h, arg, n); if (R_SUCCEEDED(r)) r = __wrap_libappletStart(&h); if (R_SUCCEEDED(r) && reply && rn) r = libappletPopOutData(&h, reply, rn, out); appletHolderClose(&h); return r;
}
}
#else
#include <cstdlib>
namespace plat { // started as an app, or on a PC. The PC preview can pretend, so the screens can be tested.
#ifdef __SWITCH__
static const char* pretend(const char*) { return nullptr; }
#else
static const char* pretend(const char* k) { // the Windows preview behaves like the HOME Menu, since that is how it is used
    const char* v = getenv(k);
#ifdef _WIN32
    if (!v && !strcmp(k, "SWU_ASHOME")) return "3";
#endif
    return v;
}
#endif
static std::string live = pretend("SWU_RUNNING") ? pretend("SWU_RUNNING") : "";
bool isHome() { return pretend("SWU_ASHOME") != nullptr; } int bootStage() { const char* s = pretend("SWU_ASHOME"); return s ? atoi(s) : 3; } std::string running() { return live; }
std::string resume() { return "PC preview: this would go back to the game."; } std::string closeRunning() { live.clear(); return ""; } News news() { return NoNews; }
bool gameShot(std::vector<uint8_t>& o) { if (live.empty()) return false; o.resize(1280 * 720 * 4); for (int y = 0; y < 720; y++) for (int x = 0; x < 1280; x++) { uint8_t* p = &o[(y * 1280 + x) * 4]; bool g = ((x / 80) + (y / 80)) & 1; p[0] = g ? 40 : 60; p[1] = uint8_t(90 + y / 6); p[2] = uint8_t(g ? 150 : 190); p[3] = 255; } return true; }
bool screen(const std::string&) { return false; } uint64_t donor() { return 0; } bool setDonor(uint64_t) { return false; } bool ownAudio(void (*)(void*, uint8_t*, int)) { return false; } void audioOff() {}
}
#endif
