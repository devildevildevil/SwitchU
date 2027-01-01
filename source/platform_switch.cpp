#ifdef __SWITCH__
#include "library.hpp"
#include "padkind.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <exception>
#include <mutex>
#include <switch.h>
#include <sys/stat.h>
extern "C" u32 __nx_applet_exit_mode; extern "C" { u32 __nx_nv_transfermem_size = 0x1000000; } // the graphics service keeps its lists of pictures in here; the usual 8 MB ran out with many of them
#include <malloc.h>
namespace gfx { extern int refused; int textures(); } namespace plat { std::string graphicsLoad() { struct mallinfo m = mallinfo(); char b[96]; snprintf(b, sizeof b, "%d small pictures, %d refused, %d of %d MB in use", gfx::textures(), gfx::refused, int(m.uordblks >> 20), int(m.arena >> 20)); return b; } }
#ifdef SWU_TOOL
#define CRASHLOG "sdmc:/config/switchu/log-tool.txt"
#else
#define CRASHLOG "sdmc:/config/switchu/log.txt"
#endif
#include <cstdlib>
#include <functional>
// ---- when the app crashes, the place goes to log.txt before the system closes it ----
extern "C" {
alignas(16) u8 __nx_exception_stack[0x8000]; u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);
static void bail() { // keeps the log of this run, then leaves; the system part opens the menu again. Right after starting it would only loop, so then the console may stop
    { FILE *a = fopen(CRASHLOG, "r"), *b = fopen("sdmc:/config/switchu/log-crash.txt", "w"); char t[512]; size_t n; if (a && b) while ((n = fread(t, 1, sizeof t, a)) > 0) fwrite(t, 1, n, b); if (a) fclose(a); if (b) fclose(b); }
#ifdef SWU_HOME
    if (armTicksToNs(armGetSystemTick()) / 1e9 - startedAt() > 20) svcExitProcess();
#endif
}
void __libnx_exception_handler(ThreadExceptionDump* c) {
    static bool again = false; if (again) return; again = true; FILE* f = fopen(CRASHLOG, "a"); if (!f) return; MemoryInfo m = {}; u32 pi = 0; svcQueryMemory(&m, &pi, (u64)&__libnx_exception_handler); u64 base = m.addr, end = m.addr + m.size;
    fprintf(f, "CRASH type %x, at +%lx, called from +%lx, address %lx, picture worker: %s\n", c->error_desc, (unsigned long)(c->pc.x - base), (unsigned long)(c->lr.x - base), (unsigned long)c->far.x, lastStep); u64 fp = c->fp.x;
    for (int i = 0; i < 14 && fp && !(fp & 7); i++) { MemoryInfo s = {}; if (R_FAILED(svcQueryMemory(&s, &pi, fp)) || !(s.perm & Perm_R) || fp + 16 > s.addr + s.size) break; u64 lr = ((u64*)fp)[1]; fprintf(f, lr >= base && lr < end ? "  +%lx\n" : "  (outside)\n", (unsigned long)(lr - base)); fp = ((u64*)fp)[0]; }
    fclose(f); bail();
}
// Everything that would end in the console's error screen comes through here first: the reason is written down, and the HOME Menu simply starts again.
void __real_fatalThrow(Result r); void __wrap_fatalThrow(Result r) {
    static bool again = false; if (!again) { again = true; if (FILE* f = fopen(CRASHLOG, "a")) { MemoryInfo m = {}; u32 pi = 0; svcQueryMemory(&m, &pi, (u64)&__libnx_exception_handler); u64 base = m.addr, end = m.addr + m.size, fp = (u64)__builtin_frame_address(0); fprintf(f, "FATAL %04d-%04d, picture worker: %s, %s\n", 2000 + R_MODULE(r), R_DESCRIPTION(r), lastStep, plat::graphicsLoad().c_str());
        for (int i = 0; i < 14 && fp && !(fp & 7); i++) { MemoryInfo s = {}; if (R_FAILED(svcQueryMemory(&s, &pi, fp)) || !(s.perm & Perm_R) || fp + 16 > s.addr + s.size) break; u64 lr = ((u64*)fp)[1]; if (lr >= base && lr < end) fprintf(f, "  +%lx\n", (unsigned long)(lr - base)); fp = ((u64*)fp)[0]; } fclose(f); } bail(); }
    __real_fatalThrow(r);
}
}
namespace plat {
// ---- nothing may end in a black screen without a word ----
static std::atomic<u32> beats{0}; static std::atomic<bool> watching{false}, ending{false}; void closing() { ending = true; } static Thread dog;
static std::string whatWentWrong() { auto p = std::current_exception(); if (!p) return "stopped by a library"; try { std::rethrow_exception(p); } catch (const std::exception& e) { return e.what(); } catch (...) { return "an unexpected error"; } }
static void gaveUp() { static bool again = false; if (again) { svcExitThread(); return; } again = true; if (FILE* f = fopen(CRASHLOG, "a")) { struct mallinfo m = mallinfo(); fprintf(f, "GAVE UP: %s, %d of %d MB in use, picture worker: %s\n", whatWentWrong().c_str(), int(m.uordblks >> 20), int(m.arena >> 20), lastStep); fclose(f); } bail(); svcExitProcess(); } // the usual way out runs on whichever thread failed, and hangs there with a black screen
#ifdef SWU_HOME
static void watch(void*) { // counts its own seconds, so sleep mode doesn't look like a freeze
    u32 seen = 0; int still = 0, last = 0; while (watching) { svcSleepThread(1000000000ULL); if (ending) { if (++last >= 4) { if (FILE* f = fopen(CRASHLOG, "a")) { fprintf(f, "closing took too long and was cut short\n"); fclose(f); } svcExitProcess(); } continue; } u32 b = beats; if (b != seen || b < 60) { seen = b; still = 0; continue; } if (++still == 20) if (FILE* f = fopen(CRASHLOG, "a")) { fprintf(f, "STUCK for 20 seconds, picture worker: %s\n", lastStep); fclose(f); } if (still >= 45) { bail(); svcExitProcess(); } }
}
#endif
void keepAwake(bool on) { appletSetAutoSleepDisabled(on); appletSetMediaPlaybackState(on); if (on) appletReportUserIsActive(); }
std::string err(const char* what, Result r);
#ifdef SWU_HOME
bool homeStart(); void homeStop(); AccountUid homeUser(); Result homeSetUser(const AccountUid& u); std::string homeLaunch(uint64_t id); std::string homeNro(const std::string& p, const std::string& args); bool homeSleep(); bool homePower(bool reboot);
#endif
static PadState pad; static std::mutex nsLock; static std::string font; static AccountUid user; static bool haveUser, psmOk, lblOk, audOk, nifmOk, pdmOk, romfsOk;
bool init() {
#ifdef SWU_HOME
    romfsOk = homeStart();
#else
    romfsOk = R_SUCCEEDED(romfsInit());
#endif
    if (!romfsOk || R_FAILED(nsInitialize())) return false;
    psmOk = R_SUCCEEDED(psmInitialize()); lblOk = R_SUCCEEDED(lblInitialize()); audOk = R_SUCCEEDED(audctlInitialize());
    nifmOk = R_SUCCEEDED(nifmInitialize(NifmServiceType_Admin)); pdmOk = R_SUCCEEDED(pdmqryInitialize());
    if (R_SUCCEEDED(accountInitialize(AccountServiceType_System))) {
        s32 n = 0;
#ifdef SWU_HOME
        user = homeUser(); haveUser = accountUidIsValid(&user); if (!haveUser && R_SUCCEEDED(accountGetUserCount(&n)) && n == 1 && R_SUCCEEDED(accountListAllUsers(&user, 1, &n)) && n > 0) haveUser = R_SUCCEEDED(homeSetUser(user)); // one user: no question needed
        if (0)
#endif
        haveUser = (R_SUCCEEDED(accountGetPreselectedUser(&user)) && accountUidIsValid(&user)) || (R_SUCCEEDED(accountGetLastOpenedUser(&user)) && accountUidIsValid(&user)) || (R_SUCCEEDED(accountListAllUsers(&user, 1, &n)) && n > 0);
    }
    std::set_terminate(gaveUp);
#ifdef SWU_HOME
    watching = true; if (R_SUCCEEDED(threadCreate(&dog, watch, nullptr, nullptr, 0x4000, 0x2B, -2))) { if (R_FAILED(threadStart(&dog))) { threadClose(&dog); watching = false; } } else watching = false;
#endif
    padConfigureInput(1, HidNpadStyleSet_NpadStandard); padInitializeDefault(&pad); hidInitializeTouchScreen();
    mkdir("sdmc:/config", 0777); mkdir("sdmc:/config/switchu", 0777); return true;
}
void quit() {
#ifdef SWU_HOME
    if (watching && !ending) { watching = false; threadWaitForExit(&dog); threadClose(&dog); } homeStop(); // while closing it keeps watch until the very end
#endif
    accountExit(); if (pdmOk) pdmqryExit(); if (nifmOk) nifmExit(); if (audOk) audctlExit(); if (lblOk) lblExit(); if (psmOk) psmExit(); nsExit(); if (romfsOk) romfsExit();
}
bool pump(Input& in) {
    beats++; if (!appletMainLoop()) return false;
    padUpdate(&pad); u64 k = padGetButtons(&pad); in.held = 0;
    const struct { u64 k; uint32_t b; } m[] = {{HidNpadButton_A, B_A}, {HidNpadButton_B, B_B}, {HidNpadButton_X, B_X}, {HidNpadButton_Y, B_Y}, {HidNpadButton_L, B_L}, {HidNpadButton_R, B_R}, {HidNpadButton_ZL, B_ZL}, {HidNpadButton_ZR, B_ZR},
        {HidNpadButton_StickL, B_LS}, {HidNpadButton_StickR, B_RS}, {HidNpadButton_Plus, B_PLUS}, {HidNpadButton_Minus, B_MINUS}, {HidNpadButton_AnyUp, B_UP}, {HidNpadButton_AnyDown, B_DOWN}, {HidNpadButton_AnyLeft, B_LEFT}, {HidNpadButton_AnyRight, B_RIGHT}};
    for (auto& i : m) if (k & i.k) in.held |= i.b;
    { HidAnalogStickState s = padGetStickPos(&pad, 0); in.lx = std::clamp(s.x / 32767.f, -1.f, 1.f); in.ly = std::clamp(-s.y / 32767.f, -1.f, 1.f); in.pad = (k & HidNpadButton_Up ? B_UP : 0) | (k & HidNpadButton_Down ? B_DOWN : 0) | (k & HidNpadButton_Left ? B_LEFT : 0) | (k & HidNpadButton_Right ? B_RIGHT : 0); }
    HidTouchScreenState t = {}; in.touching = hidGetTouchScreenStates(&t, 1) && t.count > 0;
    if (in.touching) { in.tx = t.touches[0].x; in.ty = t.touches[0].y; } in.two = in.touching && t.count > 1; if (in.two) { in.tx2 = t.touches[1].x; in.ty2 = t.touches[1].y; }
    return true;
}
std::string sd() { return "sdmc:"; } std::string res() { return "romfs:"; } std::string saveDir() { return "sdmc:/config/switchu"; }
static NsApplicationControlData* control(u64 id, size_t& size) { // caller frees; about 144 KB, too big for the stack
    auto* d = (NsApplicationControlData*)malloc(sizeof(NsApplicationControlData)); u64 n = 0; if (!d) return nullptr;
    std::lock_guard<std::mutex> g(nsLock);
    if (R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, id, d, sizeof *d, &n)) || n < sizeof(d->nacp)) { free(d); return nullptr; } if (n > sizeof *d) n = sizeof *d; // newer systems can report more than they wrote
    size = n; return d;
}
std::vector<Title> titles() {
    std::vector<Title> v; NsApplicationRecord r[32]; s32 off = 0, n = 0;
    while (R_SUCCEEDED(nsListApplicationRecord(r, 32, off, &n)) && n > 0) {
        for (s32 i = 0; i < n; i++) {
            Title t{r[i].application_id, "", "", 0, 0}; size_t sz = 0;
            if (auto* d = control(t.id, sz)) { NacpLanguageEntry* e = nullptr; if (R_SUCCEEDED(nacpGetLanguageEntry(&d->nacp, &e)) && e) { t.name = e->name; t.author = e->author; } free(d); }
            if (t.name.empty()) { char b[20]; snprintf(b, sizeof b, "%016lX", (unsigned long)t.id); t.name = b; }
            PdmPlayStatistics p; if (pdmOk && haveUser && R_SUCCEEDED(pdmqryQueryPlayStatisticsByApplicationIdAndUserAccountId(t.id, user, false, &p))) { t.minutes = int(p.playtime / 60000000000ULL); t.last = p.last_timestamp_user; t.first = p.first_timestamp_user; t.opens = int(p.total_launches); }
            v.push_back(t);
        }
        off += n;
    }
    return v;
}
std::vector<Session> sessions() { // the console notes every time a game comes to the front or leaves it
    std::vector<Session> v; s32 all = 0, from = 0, to = 0, n = 0; if (!pdmOk || R_FAILED(pdmqryGetAvailablePlayEventRange(&all, &from, &to)) || all <= 0) return v; std::vector<PdmPlayEvent> e(256); u64 tid = 0, since = 0, steady = 0; auto end = [&](u64 user, u64 st) { if (!tid) return; u64 d = st >= steady && st - steady < 86400 ? st - steady : user > since && user - since < 86400 ? user - since : 0; if (d >= 20) v.push_back({tid, since, int(d)}); tid = 0; };
    for (s32 at = from; at <= to; at += n) { if (R_FAILED(pdmqryQueryPlayEvent(at, e.data(), s32(e.size()), &n)) || n <= 0) break; for (s32 i = 0; i < n; i++) { auto& p = e[i]; if (p.play_event_type != PdmPlayEventType_Applet) { if (p.play_event_type == PdmPlayEventType_PowerStateChange || p.play_event_type == PdmPlayEventType_Initialize) end(p.timestamp_user, p.timestamp_steady); continue; } auto& a = p.event_data.applet; if (a.applet_id != AppletId_application) continue; u64 id = u64(a.program_id[0]) << 32 | a.program_id[1];
        if (a.event_type == PdmAppletEventType_InFocus) { end(p.timestamp_user, p.timestamp_steady); tid = id; since = p.timestamp_user; steady = p.timestamp_steady; } else if (a.event_type != PdmAppletEventType_Launch && id == tid) end(p.timestamp_user, p.timestamp_steady); } }
    return v;
}
bool titleIcon(uint64_t id, std::vector<uint8_t>& o) {
    size_t n = 0; auto* d = control(id, n); if (!d) return false;
    bool ok = n > sizeof(d->nacp) + 4 && d->icon[0] == 0xFF && d->icon[1] == 0xD8; if (ok) o.assign(d->icon, d->icon + (n - sizeof(d->nacp))); free(d); return ok;
}
bool userIcon(std::vector<uint8_t>& o) {
    AccountProfile p; u32 n = 0; if (!haveUser || R_FAILED(accountGetProfile(&p, user))) return false;
    bool ok = R_SUCCEEDED(accountProfileGetImageSize(&p, &n)) && n; if (ok) { o.resize(n); ok = R_SUCCEEDED(accountProfileLoadImage(&p, o.data(), n, &n)); }
    accountProfileClose(&p); return ok;
}
std::string userName() {
    AccountProfile p; AccountProfileBase b; std::string s; if (!haveUser || R_FAILED(accountGetProfile(&p, user))) return s;
    if (R_SUCCEEDED(accountProfileGet(&p, nullptr, &b))) s.assign(b.nickname, strnlen(b.nickname, sizeof b.nickname)); accountProfileClose(&p); return s;
}
static AudioTarget target() { AudioTarget t = AudioTarget_Speaker; audctlGetDefaultTarget(&t); return t; }
// Which controller is in the player's hands? MissionControl shows every pad to the system as a Pro Controller, but its Bluetooth record still says who made it. A pad on the cable (sys-con) is looked up on the USB bus.
struct Linked { BtdrvAddress address; u8 pad[2]; u32 profile, sniff, slot; u8 burst, zero[0x11]; u16 vid, pid; u8 rest[0x22]; char name[0xF9]; u8 pad2[3]; }; static_assert(offsetof(Linked, vid) == 0x26 && offsetof(Linked, name) == 0x4C && sizeof(Linked) == 0x148); // our own names for it: they changed between versions of the library
template <class T> static Result linked(Result (*ask)(BtmProfile, T*, size_t, s32*), Linked* l, s32* n) { static_assert(sizeof(T) == sizeof(Linked)); return ask(BtmProfile_Hid, reinterpret_cast<T*>(l), 8, n); }
// The console shows every other maker's controller as a Pro Controller, so several places are asked who made it. Whatever they say goes to the log once.
static int family() {
    static std::mutex one; std::lock_guard<std::mutex> only1(one); static int ready = 0, was = 0, age = 0; static u64 last = ~0ull; if (padIcons) return padIcons == 1 ? 0 : padIcons + 2; if (!ready) ready = R_SUCCEEDED(hidsysInitialize()) ? 1 : -1;
    HidsysUniquePadId p[2] = {}; s32 n = 0; Result r0 = ready > 0 ? hidsysGetUniquePadsFromNpad(HidNpadIdType_No1, p, 2, &n) : 1; if (R_FAILED(r0) || n < 1) { n = 0; p[0] = {}; } if (!n && !hidGetNpadStyleSet(HidNpadIdType_No1)) { last = ~0ull; return was = 0; }
    if (p[0].id == last && (was || ++age % 5)) return was; last = p[0].id; HidNpadInterfaceType how = HidNpadInterfaceType(0); BtdrvAddress a = {}; bool know = false; if (n && R_FAILED(hidsysGetUniquePadInterface(p[0], &how))) how = HidNpadInterfaceType(0);
    if (n && how != HidNpadInterfaceType_USB && how != HidNpadInterfaceType_Rail) know = R_SUCCEEDED(hidsysGetUniquePadBluetoothAddress(p[0], &a)); u16 vid = 0, pid = 0; int kind = -1, on = -1; const char* by = "nobody";
    if (how != HidNpadInterfaceType_USB && how != HidNpadInterfaceType_Rail) {
        if (R_SUCCEEDED(btmInitialize())) { static Linked c[8]; s32 got = 0; if (R_SUCCEEDED(linked(btmGetDeviceCondition, c, &got))) { on = std::clamp<s32>(got, 0, 8); int only = -1, sony = 0; for (int i = 0; i < on; i++) { auto& h = c[i]; int k = padKind(h.vid, h.pid, std::string(c[i].name, strnlen(c[i].name, sizeof c[i].name))); if (know && !memcmp(c[i].address.address, a.address, 6)) { kind = k; vid = h.vid; pid = h.pid; by = "connected devices"; } if (k > 0) { sony++; only = i; } } if (kind < 0 && (!know || on == 1) && sony == 1) { a = c[only].address; know = true; auto& h = c[only]; kind = padKind(h.vid, h.pid, c[only].name); vid = h.vid; pid = h.pid; by = "the only match"; } } btmExit(); }
        if (kind < 1 && know) { static SetSysBluetoothDevicesSettings d[10]; s32 got = 0; auto take = [&](const SetSysBluetoothDevicesSettings& x, const char* w) { int k = padKind(x.vid, x.pid, std::string(x.name2, strnlen(x.name2, sizeof x.name2))); if (k > kind) { kind = k; vid = x.vid; pid = x.pid; by = w; } };
            if (R_SUCCEEDED(setsysInitialize())) { if (R_SUCCEEDED(setsysGetBluetoothDevicesSettings(&got, d, 10))) for (s32 i = 0; i < got && i < 10; i++) if (!memcmp(d[i].addr.address, a.address, 6)) take(d[i], "paired devices"); setsysExit(); }
            if (kind < 1 && R_SUCCEEDED(btdrvInitialize())) { memset(&d[0], 0, sizeof d[0]); if (R_SUCCEEDED(btdrvGetPairedDeviceInfo(a, &d[0]))) take(d[0], "the Bluetooth driver"); btdrvExit(); }
            if (kind < 0) { char f[96]; snprintf(f, sizeof f, "sdmc:/config/MissionControl/controllers/%02x%02x%02x%02x%02x%02x", a.address[0], a.address[1], a.address[2], a.address[3], a.address[4], a.address[5]); struct stat q; if (stat(f, &q) == 0) { kind = 4; by = "MissionControl"; } } } // it only keeps a folder for controllers it translates
    }
    if (kind < 1 && how != HidNpadInterfaceType_Rail && (how == HidNpadInterfaceType_USB || !know) && R_SUCCEEDED(usbHsInitialize())) { UsbHsInterfaceFilter f = {}; f.Flags = UsbHsInterfaceFilterFlags_idVendor; f.idVendor = 0x054C; static UsbHsInterface u[4]; s32 got = 0; if (R_SUCCEEDED(usbHsQueryAllInterfaces(&f, u, sizeof u, &got)) && got > 0) { vid = 0x054C; pid = u[0].device_desc.idProduct; kind = padKind(vid, pid, ""); by = "the cable"; } usbHsExit(); }
    was = std::max(kind, 0); static std::string told; char b[192]; snprintf(b, sizeof b, "controller: %s buttons, told by %s, maker %04x:%04x, link %d, address %s, %d connected", was == 5 ? "PlayStation 5" : was ? "PlayStation 4" : "Nintendo", by, vid, pid, int(how), know ? "known" : "unknown", on); if (told != b) note(told = b); return was;
}
Status status() {
    Status s; s.pad = family(); u32 b = 100; PsmChargerType c = PsmChargerType_Unconnected;
    if (psmOk) { psmGetBatteryChargePercentage(&b); psmGetChargerType(&c); } s.battery = b; s.charging = c != PsmChargerType_Unconnected;
    if (lblOk) lblGetCurrentBrightnessSetting(&s.bright);
    if (audOk) { s32 v = 0, hi = 15; audctlGetTargetVolumeMax(&hi); if (R_SUCCEEDED(audctlGetTargetVolume(&v, target())) && hi > 0) s.volume = float(v) / hi; }
    if (nifmOk) {
        bool on = true; if (R_SUCCEEDED(nifmIsWirelessCommunicationEnabled(&on))) s.airplane = !on;
        NifmInternetConnectionType t; NifmInternetConnectionStatus q; u32 w = 0;
        if (R_SUCCEEDED(nifmGetInternetConnectionStatus(&t, &w, &q)) && q == NifmInternetConnectionStatus_Connected) s.wifi = t == NifmInternetConnectionType_Ethernet ? 3 : std::min<int>(w, 3);
    }
    return s;
}
void setBrightness(float v) { if (lblOk) { lblSetCurrentBrightnessSetting(v); lblApplyCurrentBrightnessSettingToBacklight(); } }
void setVolume(float v) { s32 hi = 15; if (audOk) { audctlGetTargetVolumeMax(&hi); audctlSetTargetVolume(target(), s32(v * hi + .5f)); } }
void setAirplane(bool on) { if (nifmOk) nifmSetWirelessCommunicationEnabled(!on); }
#ifdef SWU_HOME
bool sleep() { return homeSleep(); }
void power(bool reboot) { if (homePower(reboot)) { svcSleepThread(4000000000LL); } if (R_SUCCEEDED(spsmInitialize())) { spsmShutdown(reboot); spsmExit(); } }
#else
bool sleep() { return R_SUCCEEDED(appletRequestToSleep()); }
void power(bool reboot) { if (R_SUCCEEDED(spsmInitialize())) { spsmShutdown(reboot); spsmExit(); } }
#endif
#ifdef SWU_HOME
bool album() { return screen("album"); }
#else
bool album() { return R_SUCCEEDED(albumLaShowAllAlbumFilesForHomeMenu()) || R_SUCCEEDED(albumLaShowAllAlbumFiles()); }
#endif
bool controllers() { HidLaControllerSupportArg a; HidLaControllerSupportResultInfo r; hidLaCreateControllerSupportArg(&a); a.hdr.player_count_min = 0; a.hdr.player_count_max = 8; return R_SUCCEEDED(hidLaShowControllerSupport(&r, &a)); }
#ifdef SWU_HOME
bool miiEditor() { return screen("mii"); }
#else
bool miiEditor() { return R_SUCCEEDED(miiLaShowMiiEdit(MiiSpecialKeyCode_Normal)); }
#endif
std::vector<std::pair<std::string, std::string>> sysinfo() {
    std::vector<std::pair<std::string, std::string>> v; char b[64]; u32 h = hosversionGet(); u64 c = 0;
    snprintf(b, sizeof b, "%u.%u.%u", HOSVER_MAJOR(h), HOSVER_MINOR(h), HOSVER_MICRO(h)); v.push_back({"Firmware", b});
    if (R_SUCCEEDED(splInitialize())) {
        if (R_SUCCEEDED(splGetConfig((SplConfigItem)65000, &c))) { snprintf(b, sizeof b, "%u.%u.%u", unsigned(c >> 56 & 255), unsigned(c >> 48 & 255), unsigned(c >> 40 & 255)); v.push_back({"Atmosphère", b}); }
        if (R_SUCCEEDED(splGetConfig((SplConfigItem)65007, &c))) v.push_back({"Running from", c ? "emuMMC" : "sysMMC"});
        splExit();
    }
    for (auto& s : {std::make_pair("SD card free", NcmStorageId_SdCard), std::make_pair("System memory free", NcmStorageId_BuiltInUser)}) {
        s64 f = 0, t = 0; if (R_FAILED(nsGetFreeSpaceSize(s.second, &f)) || R_FAILED(nsGetTotalSpaceSize(s.second, &t))) continue;
        snprintf(b, sizeof b, "%.1f of %.1f GB", f / 1073741824.0, t / 1073741824.0); v.push_back({s.first, b});
    }
    return v;
}
#ifdef SWU_HOME
bool limitedMemory() { return false; } // the HOME Menu has its own share
#else
bool limitedMemory() { AppletType t = appletGetAppletType(); return t != AppletType_Application && t != AppletType_SystemApplication; }
#endif
std::string err(const char* what, Result r) { char b[96]; snprintf(b, sizeof b, "%s (error %04d-%04d)", what, 2000 + R_MODULE(r), R_DESCRIPTION(r)); return b; }
#ifdef SWU_HOME
std::string launchTitle(uint64_t id) { return !haveUser ? "Choose a user first." : homeLaunch(id); }
std::string launchNro(const std::string& p, const std::string& a) { std::string args = "\"sdmc:" + p + "\""; if (a[0] == '"') args = a; else if (!a.empty()) args += " \"sdmc:" + a + "\""; return homeNro(p, args); }
#else
std::string launchTitle(uint64_t id) { Result r = appletRequestLaunchApplication(id, nullptr); return R_SUCCEEDED(r) ? "" : err("The game could not be started", r); }
std::string launchNro(const std::string& p, const std::string& a) {
    if (!envHasNextLoad()) return "This loader cannot start other homebrew.";
    std::string n = "sdmc:" + p, args = "\"" + n + "\""; if (a[0] == '"') args = a; else if (!a.empty()) args += " \"sdmc:" + a + "\"";
    Result r = envSetNextLoad(n.c_str(), args.c_str()); return R_SUCCEEDED(r) ? "" : err("The app could not be started", r);
}
#endif
bool leavesAfterLaunch() { return true; }
bool netStart() { return R_SUCCEEDED(socketInitializeDefault()); }
void holdHome(bool on) { if (on) appletBeginBlockingHomeButton(0); else appletEndBlockingHomeButton(); }
static bool isEmu() { u64 c = 0; if (R_FAILED(splInitialize())) return false; splGetConfig((SplConfigItem)65007, &c); splExit(); return c != 0; }
static std::string emuPath() { // which emuMMC, from its own settings file
    std::vector<uint8_t> b; if (!readFile("sdmc:/emuMMC/emummc.ini", b)) return ""; std::string s(b.begin(), b.end()), path, sector; for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p); if (e == std::string::npos) e = s.size(); std::string l = s.substr(p, e - p); p = e + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); if (l.rfind("path=", 0) == 0) path = l.substr(5); if (l.rfind("sector=", 0) == 0) sector = l.substr(7); }
    return !path.empty() ? path.substr(path.rfind('/') + 1) : sector.empty() || sector == "0x0" ? "" : "partition " + sector;
}
std::string nandId() { static std::string id; if (id.empty()) { id = "sys"; if (isEmu()) { id = "emu"; std::string p = emuPath(); for (char c : p) if (isalnum((unsigned char)c)) id += c; } } return id; }
std::string nandName() { static std::string n; if (n.empty()) { n = "Original system (sysMMC)"; if (isEmu()) { std::string p = emuPath(); n = "emuMMC" + (p.empty() ? "" : " (" + p + ")"); } } return n; }
bool canSwapNand() { return false; } void swapNand() {}
static std::string uidText(const AccountUid& u) { char b[40]; snprintf(b, sizeof b, "%016lX%016lX", (unsigned long)u.uid[1], (unsigned long)u.uid[0]); return b; }
static AccountUid uidOf(const std::string& s) { AccountUid u = {}; if (s.size() == 32) { u.uid[1] = strtoull(s.substr(0, 16).c_str(), nullptr, 16); u.uid[0] = strtoull(s.c_str() + 16, nullptr, 16); } return u; }
std::vector<std::pair<std::string, std::string>> saveUsers() {
    std::vector<std::pair<std::string, std::string>> v; AccountUid u[ACC_USER_LIST_SIZE]; s32 n = 0; if (R_FAILED(accountListAllUsers(u, ACC_USER_LIST_SIZE, &n))) return v;
    for (s32 i = 0; i < n; i++) { AccountProfile p; AccountProfileBase b; std::string s = "User"; if (R_SUCCEEDED(accountGetProfile(&p, u[i]))) { if (R_SUCCEEDED(accountProfileGet(&p, nullptr, &b))) s.assign(b.nickname, strnlen(b.nickname, sizeof b.nickname)); accountProfileClose(&p); } v.push_back({uidText(u[i]), s}); } return v;
}
// ---- changing users, with the same service calls Nintendo's settings use (acc:su). Every call answers with a result code: nothing opens on top, nothing can hang ----
bool iconOf(const std::string& id, std::vector<uint8_t>& o) { AccountProfile p; u32 n = 0; AccountUid u = uidOf(id); if (!accountUidIsValid(&u) || R_FAILED(accountGetProfile(&p, u))) return false; bool ok = R_SUCCEEDED(accountProfileGetImageSize(&p, &n)) && n && n < 0x100000; if (ok) { o.resize(n); ok = R_SUCCEEDED(accountProfileLoadImage(&p, o.data(), n, &n)); } accountProfileClose(&p); return ok; }
static Result withAdmin(const std::function<Result(Service&)>& f) { Service s; Result r = smGetService(&s, "acc:su"); if (R_FAILED(r)) return r; r = f(s); serviceClose(&s); return r; }
static Result storeUser(Service& su, const AccountUid& u, const std::string* name, const std::vector<uint8_t>* jpg, bool fresh) {
    Service e; Result r = serviceDispatchIn(&su, 205, u, .out_num_objects = 1, .out_objects = &e); if (R_FAILED(r)) return r; AccountUserData d = {}; AccountProfileBase b = {};
    if (!fresh) r = serviceDispatchOut(&e, 0, b, .buffer_attrs = {SfBufferAttr_FixedSize | SfBufferAttr_HipcPointer | SfBufferAttr_Out}, .buffers = {{&d, sizeof d}}); else { b.uid = u; d.iconID = 1; }
    if (R_SUCCEEDED(r)) { if (name) { memset(b.nickname, 0, sizeof b.nickname); memcpy(b.nickname, name->data(), std::min(name->size(), sizeof b.nickname - 1)); } u64 t = 0; if (R_SUCCEEDED(timeGetCurrentTime(TimeType_Default, &t))) b.lastEditTimestamp = t;
        if (jpg) r = serviceDispatchIn(&e, 101, b, .buffer_attrs = {SfBufferAttr_FixedSize | SfBufferAttr_HipcPointer | SfBufferAttr_In, SfBufferAttr_HipcMapAlias | SfBufferAttr_In}, .buffers = {{&d, sizeof d}, {jpg->data(), jpg->size()}}); else r = serviceDispatchIn(&e, 100, b, .buffer_attrs = {SfBufferAttr_FixedSize | SfBufferAttr_HipcPointer | SfBufferAttr_In}, .buffers = {{&d, sizeof d}}); }
    serviceClose(&e); return r;
}
static std::string told(const char* what, Result r) { return R_SUCCEEDED(r) ? "" : err(what, r); }
std::string renameUser(const std::string& id, const std::string& n) { AccountUid u = uidOf(id); return told("The name could not be changed", withAdmin([&](Service& s) { return storeUser(s, u, &n, nullptr, false); })); }
std::string pictureUser(const std::string& id, const std::vector<uint8_t>& j) { AccountUid u = uidOf(id); return told("The picture could not be changed", withAdmin([&](Service& s) { return storeUser(s, u, nullptr, &j, false); })); }
std::string addUser(const std::string& n, const std::vector<uint8_t>& j) {
    return told("The user could not be added", withAdmin([&](Service& s) { AccountUid u = {}; Result r = serviceDispatchOut(&s, 200, u); if (R_FAILED(r)) return r; r = storeUser(s, u, &n, &j, true); if (R_SUCCEEDED(r)) r = serviceDispatchIn(&s, 201, u); if (R_FAILED(r)) serviceDispatchIn(&s, 202, u); return r; })); // half a user is never left behind
}
std::string removeUser(const std::string& id) { AccountUid u = uidOf(id); s32 n = 0; if (!accountUidIsValid(&u) || uidText(user) == id) return "Switch to another user first."; if (R_FAILED(accountGetUserCount(&n)) || n < 2) return "The console needs at least one user."; return told("The user could not be removed", withAdmin([&](Service& s) { return serviceDispatchIn(&s, 203, u); })); }
std::string address() { u32 ip = 0; if (!nifmOk || R_FAILED(nifmGetCurrentIpAddress(&ip)) || !ip) return ""; char b[20]; snprintf(b, sizeof b, "%u.%u.%u.%u", ip & 255, ip >> 8 & 255, ip >> 16 & 255, ip >> 24); return b; }
void buzz(bool on) {
    static HidVibrationDeviceHandle h[6]; static bool ready = false; if (!ready) { ready = true; hidInitializeVibrationDevices(&h[0], 2, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld); hidInitializeVibrationDevices(&h[2], 2, HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual); hidInitializeVibrationDevices(&h[4], 2, HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey); }
    static const float low[] = {0, .10f, .24f, .46f}, high[] = {0, .16f, .34f, .62f}; int lv = std::clamp(buzzLevel, 0, 3); HidVibrationValue v[2]; for (auto& x : v) { x.amp_low = on ? low[lv] : 0; x.freq_low = 160; x.amp_high = on ? high[lv] : 0; x.freq_high = 320; } u32 st = padGetStyleSet(&pad); int k = hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld ? 0 : st & HidNpadStyleTag_NpadFullKey ? 4 : 2; hidSendVibrationValues(&h[k], v, 2);
}
// Only game saves: per-user and shared (device). System and BCAT saves are never listed, opened or created.
static bool eachSave(const std::function<bool(const FsSaveDataInfo&)>& f) {
    FsSaveDataInfoReader r; if (R_FAILED(fsOpenSaveDataInfoReader(&r, FsSaveDataSpaceId_User))) return false; std::vector<FsSaveDataInfo> b(64); s64 n = 0; bool found = false;
    while (!found && R_SUCCEEDED(fsSaveDataInfoReaderRead(&r, b.data(), b.size(), &n)) && n > 0) for (s64 i = 0; i < n && !found; i++) if ((b[i].save_data_type == FsSaveDataType_Account || b[i].save_data_type == FsSaveDataType_Device) && b[i].application_id) found = f(b[i]);
    fsSaveDataInfoReaderClose(&r); return found;
}
static std::string tidText(u64 t) { char b[20]; snprintf(b, sizeof b, "%016lX", (unsigned long)t); return b; }
std::string userId() { return haveUser ? uidText(user) : ""; }
void pickUser(const std::string& s) { AccountUid u = uidOf(s); if (!accountUidIsValid(&u)) return;
#ifdef SWU_HOME
    if (R_FAILED(homeSetUser(u))) return;
#endif
    user = u; haveUser = true;
}
static bool same(const FsSaveDataInfo& i, const SaveInfo& s) { return tidText(i.application_id) == s.tid && (s.device ? i.save_data_type == FsSaveDataType_Device : i.save_data_type == FsSaveDataType_Account && uidText(i.uid) == s.uid); }
std::vector<SaveInfo> saveList() {
    std::vector<SaveInfo> v; auto us = saveUsers(); eachSave([&](const FsSaveDataInfo& i) { SaveInfo s; s.tid = tidText(i.application_id); s.device = i.save_data_type == FsSaveDataType_Device; s.size = i.size; if (!s.device) { s.uid = uidText(i.uid); s.user = "Removed user"; for (auto& u : us) if (u.first == s.uid) s.user = u.second; } v.push_back(s); return false; }); return v;
}
static bool infoOf(const SaveInfo& s, FsSaveDataInfo& o) { return eachSave([&](const FsSaveDataInfo& i) { if (!same(i, s)) return false; o = i; return true; }); }
bool saveExists(const SaveInfo& s) { FsSaveDataInfo i; return infoOf(s, i); }
static bool extra(const FsSaveDataInfo& i, FsSaveDataExtraData& x) { return R_SUCCEEDED(fsReadSaveDataFileSystemExtraDataBySaveDataSpaceId(&x, sizeof x, (FsSaveDataSpaceId)i.save_data_space_id, i.save_data_id)); }
std::string savePrepare(const SaveInfo& s, int64_t bytes) {
    FsSaveDataInfo i; s64 need = bytes + bytes / 8 + 512 * 1024; const s64 M = 1024 * 1024; auto up = [&](s64 v) { return (v + M - 1) / M * M; };
    if (infoOf(s, i)) { FsSaveDataExtraData x; if (!extra(i, x) || need <= x.data_size) return ""; if (bytes <= x.data_size) return ""; Result r = fsExtendSaveDataFileSystem((FsSaveDataSpaceId)i.save_data_space_id, i.save_data_id, up(need), x.journal_size); return R_SUCCEEDED(r) ? "" : err("The save here is smaller and could not be enlarged", r); }
    size_t sz = 0; auto* d = control(strtoull(s.tid.c_str(), nullptr, 16), sz); if (!d) return "This game isn't installed here. Install it, then try again."; const NacpStruct& n = d->nacp;
    s64 size = s.device ? n.device_save_data_size : n.user_account_save_data_size, max = s.device ? n.device_save_data_size_max : n.user_account_save_data_size_max, jr = s.device ? n.device_save_data_journal_size : n.user_account_save_data_journal_size, jm = s.device ? n.device_save_data_journal_size_max : n.user_account_save_data_journal_size_max; u64 owner = n.save_data_owner_id; free(d);
    if (!size) size = max; if (!jr) jr = jm; if (!size || !jr) return "Start this game here once so it creates its save, then try again."; if (bytes > size) size = up(need);
    FsSaveDataAttribute a = {}; a.application_id = strtoull(s.tid.c_str(), nullptr, 16); if (!s.device) a.uid = uidOf(s.uid); a.save_data_type = s.device ? FsSaveDataType_Device : FsSaveDataType_Account; a.save_data_rank = FsSaveDataRank_Primary;
    FsSaveDataCreationInfo c = {}; c.save_data_size = size; c.journal_size = jr; c.available_size = 0x4000; c.owner_id = owner; c.save_data_space_id = FsSaveDataSpaceId_User; FsSaveDataMetaInfo m = {}; m.size = 0x40060; m.type = FsSaveDataMetaType_Thumbnail;
    Result r = fsCreateSaveDataFileSystem(&a, &c, &m); return R_SUCCEEDED(r) ? "" : err("The save could not be created. Start this game here once, then try again", r);
}
std::string saveOpen(const SaveInfo& s, bool write, std::string& root, int64_t& journal) {
    u64 t = strtoull(s.tid.c_str(), nullptr, 16); Result r = s.device ? fsdevMountDeviceSaveData("mrsave", t) : write ? fsdevMountSaveData("mrsave", t, uidOf(s.uid)) : fsdevMountSaveDataReadOnly("mrsave", t, uidOf(s.uid)); if (R_FAILED(r)) return err("This save could not be opened. Close the game completely and try again", r);
    root = "mrsave:"; journal = 0; FsSaveDataInfo i; FsSaveDataExtraData x; if (infoOf(s, i) && extra(i, x)) journal = x.journal_size; return "";
}
bool saveCommit() { return R_SUCCEEDED(fsdevCommitDevice("mrsave")); }
void saveClose() { fsdevUnmountDevice("mrsave"); }
int outputWidth() { return appletGetOperationMode() == AppletOperationMode_Console ? 1920 : 1280; }
void backgroundThread() { svcSetThreadCoreMask(CUR_THREAD_HANDLE, 1, 1 << 1); } // if refused, it simply shares the first core
static std::string self;
void started(const char* a) { self = a ? a : ""; if (self.rfind("sdmc:", 0) == 0) self = self.substr(5); }
std::string runningFrom() { return self; }
std::string relaunch(const std::string& p, const std::string& flag) { if (!envHasNextLoad()) return "This loader cannot restart SwitchU."; std::string n = "sdmc:" + p, a = "\"" + n + "\" " + flag; Result r = envSetNextLoad(n.c_str(), a.c_str()); return R_SUCCEEDED(r) ? "" : err("SwitchU could not restart", r); }
void leaveToHome() { __nx_applet_exit_mode = 1; }
bool escapeHeld() { for (int i = 0; i < 6; i++) { padUpdate(&pad); if (padGetButtons(&pad) & HidNpadButton_L) return true; svcSleepThread(15000000); } return false; }
bool panicHeld() { for (int i = 0; i < 6; i++) { padUpdate(&pad); u64 k = padGetButtons(&pad); if ((k & HidNpadButton_L) && (k & HidNpadButton_R)) return true; svcSleepThread(15000000); } return false; }
std::string fallbackFont() { // the console's own fonts cover Japanese, Korean and the other scripts missing from ours; drawn from in this order
    const std::pair<const char*, PlSharedFontType> f[] = {{"system-font", PlSharedFontType_Standard}, {"system-font-korean", PlSharedFontType_KO}, {"system-font-chinese", PlSharedFontType_ExtChineseSimplified}}; std::string all; bool open = false;
    for (auto& x : f) { std::string out = std::string("sdmc:/config/switchu/") + x.first + ".ttf"; PlFontData d; if (!exists(out)) { if (!open && !(open = R_SUCCEEDED(plInitialize(PlServiceType_User)))) continue; if (R_FAILED(plGetSharedFontByType(&d, x.second))) continue; std::vector<uint8_t> b((uint8_t*)d.address, (uint8_t*)d.address + d.size); if (!writeFile(out, b)) continue; } all += (all.empty() ? "" : "|") + out; }
    if (open) plExit(); return all;
}
}
#endif
