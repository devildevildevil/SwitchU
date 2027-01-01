#ifdef __SWITCH__
// Controllers and amiibo without Nintendo's screens: who made them, pairing, order, button layout.
#include "library.hpp"
#include "padkind.hpp"
#include "settings.hpp"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <map>
#include <mutex>
#include <switch.h>
#include <sys/stat.h>
namespace plat {
std::string err(const char* what, Result r); void listen(bool all);
void diag(const std::string& part, const std::string& text) { // one file with the last answer of every part, so a restart doesn't lose it
#ifndef SWU_TOOL
    static std::mutex m; std::lock_guard<std::mutex> l(m); static std::map<std::string, std::string> all; static bool got = false; std::string f = sd() + "/config/switchu/diagnostics.txt"; if (!got) { got = true; std::vector<uint8_t> b; readFile(f, b); std::string s(b.begin(), b.end()), k; for (size_t i = 0; i < s.size();) { size_t e = std::min(s.find('\n', i), s.size()); std::string t = s.substr(i, e - i); i = e + 1; if (t.size() > 2 && t[0] == '[') k = t.substr(1, t.size() - 2); else if (!k.empty() && !t.empty()) all[k] += t + "\n"; } }
    std::string v = text; if (v.empty() || v.back() != '\n') v += '\n'; if (all[part] == v) return; all[part] = v; std::string o; for (auto& a : all) o += "[" + a.first + "]\n" + a.second + "\n"; writeFile(f, std::vector<uint8_t>(o.begin(), o.end()));
#endif
}
namespace {
struct Linked { BtdrvAddress address; u8 pad[2]; u32 profile, sniff, slot; u8 burst, zero[0x11]; u16 vid, pid; u8 rest[0x22]; char name[0xF9]; u8 pad2[3]; }; static_assert(offsetof(Linked, vid) == 0x26 && offsetof(Linked, name) == 0x4C && sizeof(Linked) == 0x148); // our own names for it: they changed between versions of the library
template <class T> Result linked(Result (*ask)(BtmProfile, T*, size_t, s32*), Linked* l, s32* n) { static_assert(sizeof(T) == sizeof(Linked)); return ask(BtmProfile_Hid, reinterpret_cast<T*>(l), 8, n); }
std::string codes(Result r) { char b[24]; if (R_SUCCEEDED(r)) return "ok"; snprintf(b, sizeof b, "%04d-%04d", 2000 + R_MODULE(r), R_DESCRIPTION(r)); return b; }
bool sysUp() { static int ready = 0; if (!ready) ready = R_SUCCEEDED(hidsysInitialize()) ? 1 : -1; return ready > 0; }
std::string folder(const BtdrvAddress& a) { char f[96]; snprintf(f, sizeof f, "sdmc:/config/MissionControl/controllers/%02x%02x%02x%02x%02x%02x", a.address[0], a.address[1], a.address[2], a.address[3], a.address[4], a.address[5]); return f; }
std::mutex mine; std::string found = "Nothing found out yet";
// Who made the controller of this player? The console shows every other maker's as a Pro Controller, so each place that may know is asked, and every answer is kept for the diagnostics.
int who(HidNpadIdType id, std::string& by, std::string& all) {
    static std::mutex busy; std::lock_guard<std::mutex> g(busy); char t[200]; auto add = [&](const char* k, const std::string& v) { all += std::string(k) + ": " + v + "\n"; }; u32 style = hidGetNpadStyleSet(id); HidsysUniquePadId p[2] = {}; s32 n = 0; Result r = hidsysGetUniquePadsFromNpad(id, p, 2, &n); if (R_FAILED(r)) n = 0; HidNpadInterfaceType how = HidNpadInterfaceType(0); Result ri = n ? hidsysGetUniquePadInterface(p[0], &how) : 1; if (R_FAILED(ri)) { u8 h = 0; if (R_SUCCEEDED(hidsysGetNpadInterfaceType(id, &h))) how = HidNpadInterfaceType(h); }
    snprintf(t, sizeof t, "%d, style %x, %d parts (%s), link %d (%s)", int(id), style, int(n), codes(r).c_str(), int(how), codes(ri).c_str()); add("player", t); if (!(style & HidNpadStyleTag_NpadFullKey) || how == HidNpadInterfaceType_Rail) { by = "the console: Joy-Con"; return 0; }
    HidsysUniquePadSerialNumber sn = {}; r = n ? hidsysGetUniquePadSerialNumber(p[0], &sn) : 1; int letters = 0; for (char c : sn.serial_number) letters += (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'); bool blank = letters < 6; add("serial", codes(r) + (blank ? ", none, so not from Nintendo" : ", has one")); // the number itself stays out
    BtdrvAddress a = {}; r = n ? hidsysGetUniquePadBluetoothAddress(p[0], &a) : 1; bool know = R_SUCCEEDED(r); add("address", codes(r)); auto same = [&](const BtdrvAddress& x) { bool f = true, b = true; for (int i = 0; i < 6; i++) { f &= x.address[i] == a.address[i]; b &= x.address[i] == a.address[5 - i]; } return know && (f || b); };
    int kind = -1, sony = 0, spare = 0; bool nintendo = false; auto fact = [&](int k, bool exact, u16 vid, const char* w) { if (k > 0) { sony++; spare = std::max(spare, k); } if (!exact) return; if (vid == 0x057E) nintendo = true; if (k > kind) { kind = k; by = w; } };
    if (R_SUCCEEDED(r = btmInitialize())) { static Linked c[8]; memset(c, 0, sizeof c); s32 got = 0; r = linked(btmGetDeviceCondition, c, &got); got = R_SUCCEEDED(r) ? std::clamp<s32>(got, 0, 8) : 0; std::string l = codes(r); for (int i = 0; i < got; i++) { std::string nm(c[i].name, strnlen(c[i].name, sizeof c[i].name)); snprintf(t, sizeof t, ", %04x:%04x \"%s\"%s", c[i].vid, c[i].pid, nm.c_str(), same(c[i].address) ? " this one" : ""); l += t; fact(padKind(c[i].vid, c[i].pid, nm), same(c[i].address), c[i].vid, "the connected devices"); } add("connected", l); btmExit(); } else add("connected", codes(r));
    static SetSysBluetoothDevicesSettings d[10]; if (R_SUCCEEDED(r = setsysInitialize())) { memset(d, 0, sizeof d); s32 got = 0; r = setsysGetBluetoothDevicesSettings(&got, d, 10); got = R_SUCCEEDED(r) ? std::clamp<s32>(got, 0, 10) : 0; std::string l = codes(r); for (s32 i = 0; i < got; i++) { std::string nm(d[i].name2, strnlen(d[i].name2, sizeof d[i].name2)); snprintf(t, sizeof t, ", %04x:%04x \"%s\"%s", d[i].vid, d[i].pid, nm.c_str(), same(d[i].addr) ? " this one" : ""); l += t; fact(padKind(d[i].vid, d[i].pid, nm), same(d[i].addr), d[i].vid, "the paired devices"); } add("paired", l); setsysExit(); } else add("paired", codes(r));
    if (kind < 1 && know) { if (R_SUCCEEDED(r = btdrvInitialize())) { memset(&d[0], 0, sizeof d[0]); r = btdrvGetPairedDeviceInfo(a, &d[0]); if (R_SUCCEEDED(r)) { std::string nm(d[0].name2, strnlen(d[0].name2, sizeof d[0].name2)); snprintf(t, sizeof t, "ok, %04x:%04x \"%s\"", d[0].vid, d[0].pid, nm.c_str()); add("driver", t); fact(padKind(d[0].vid, d[0].pid, nm), true, d[0].vid, "the Bluetooth driver"); } else add("driver", codes(r)); btdrvExit(); } else add("driver", codes(r)); }
    int made = 0; for (auto& x : listDir(sd() + "/config/MissionControl/controllers")) made += x.dir; struct stat q; bool own = know && stat(folder(a).c_str(), &q) == 0; if (!own && know) { BtdrvAddress b; for (int i = 0; i < 6; i++) b.address[i] = a.address[5 - i]; own = stat(folder(b).c_str(), &q) == 0; } snprintf(t, sizeof t, "%d translated, this one %s", made, own ? "too" : "not found"); add("MissionControl", t);
    if (kind < 1 && !nintendo && (own || (blank && made))) { kind = spare ? spare : 5; by = spare ? "MissionControl and the paired devices" : "MissionControl"; } // it keeps a folder only for controllers it translates
    if (kind < 1 && !nintendo && blank && sony) { kind = spare; by = "the paired devices"; }
    if (kind < 1 && !nintendo && R_SUCCEEDED(r = usbHsInitialize())) { UsbHsInterfaceFilter f = {}; f.Flags = UsbHsInterfaceFilterFlags_idVendor; f.idVendor = 0x054C; static UsbHsInterface u[4]; s32 got = 0; r = usbHsQueryAllInterfaces(&f, u, sizeof u, &got); if (R_SUCCEEDED(r) && got > 0) { kind = padKind(0x054C, u[0].device_desc.idProduct, ""); by = "the cable"; } add("cable", codes(r) + ", " + std::to_string(got)); usbHsExit(); }
    if (kind < 0) by = blank ? "nobody" : "its serial number"; return std::max(kind, 0);
}
const char* maker(int k) { return k == 5 ? "PlayStation 5" : k == 4 ? "PlayStation 4" : "Nintendo"; }
bool eight = false;
HidNpadIdType idOf(int no) { return no < 1 ? HidNpadIdType_Handheld : HidNpadIdType(no - 1); }
}
std::string padFound() { std::lock_guard<std::mutex> l(mine); return found; }
int family() { // for the controller that was touched last
    static std::mutex one; std::lock_guard<std::mutex> l(one); static u64 last = ~0ull; static int was = 0, age = 0; if (!sysUp()) return padIcons > 1 ? padIcons + 2 : 0; u32 act = 0; HidNpadIdType id = HidNpadIdType_No1; if (R_SUCCEEDED(hidsysGetLastActiveNpad(&act)) && (act < 8 || act == HidNpadIdType_Handheld)) id = HidNpadIdType(act);
    if (!hidGetNpadStyleSet(id)) id = hidGetNpadStyleSet(HidNpadIdType_No1) ? HidNpadIdType_No1 : HidNpadIdType_Handheld; HidsysUniquePadId p[2] = {}; s32 n = 0; if (R_FAILED(hidsysGetUniquePadsFromNpad(id, p, 2, &n)) || n < 1) p[0] = {}; u64 now = p[0].id ^ (u64(id) << 56) ^ (u64(hidGetNpadStyleSet(id) & 3) << 50);
    if (now != last || (!was && ++age % 8 == 0)) { last = now; std::string by, all; was = who(id, by, all); std::string f = std::string(maker(was)) + ", told by " + by; { std::lock_guard<std::mutex> g(mine); if (found != f) note("controller: " + f); found = f; } diag("controller", "answer: " + f + "\n" + all); } return padIcons ? padIcons == 1 ? 0 : padIcons + 2 : was;
}
// ---- the page of controllers ----
void padsOpen(bool on) { if (on == eight) return; eight = on; HidNpadIdType ids[9] = {HidNpadIdType_No1, HidNpadIdType_Handheld, HidNpadIdType_No2, HidNpadIdType_No3, HidNpadIdType_No4, HidNpadIdType_No5, HidNpadIdType_No6, HidNpadIdType_No7, HidNpadIdType_No8}; hidSetSupportedNpadIdType(ids, on ? 9 : 2); listen(on); } // the rest of SwitchU listens to the first player only
std::vector<Pad> pads() {
    std::vector<Pad> v; static std::map<u64, int> made; for (int no : {1, 2, 3, 4, 5, 6, 7, 8, 0}) { HidNpadIdType id = idOf(no); u32 st = hidGetNpadStyleSet(id); if (!st) continue; Pad p; p.no = no; HidPowerInfo w = {};
        if (st & HidNpadStyleTag_NpadFullKey) { HidsysUniquePadId u[2] = {}; s32 n = 0; if (sysUp()) hidsysGetUniquePadsFromNpad(id, u, 2, &n); int k = 0; if (sysUp()) { auto i = made.find(u[0].id); if (i == made.end()) { std::string a, b; i = made.emplace(u[0].id, who(id, a, b)).first; } k = i->second; } p.name = k == 5 ? "DualSense" : k == 4 ? "PlayStation controller" : "Pro Controller"; hidGetNpadPowerInfoSingle(id, &w); p.battery = int(w.battery_level); p.charging = w.is_charging; }
        else if (st & HidNpadStyleTag_NpadHandheld) { p.name = "Joy-Con on the console"; HidPowerInfo a = {}, b = {}; hidGetNpadPowerInfoSplit(id, &a, &b); p.battery = int(std::min(a.battery_level, b.battery_level)); p.charging = a.is_charging || b.is_charging; } else if (st & HidNpadStyleTag_NpadJoyDual) { p.name = "Joy-Con pair"; HidPowerInfo a = {}, b = {}; hidGetNpadPowerInfoSplit(id, &a, &b); p.battery = int(std::min(a.battery_level, b.battery_level)); p.charging = a.is_charging || b.is_charging; } else if (st & (HidNpadStyleTag_NpadJoyLeft | HidNpadStyleTag_NpadJoyRight)) { p.name = st & HidNpadStyleTag_NpadJoyLeft ? "Joy-Con (L)" : "Joy-Con (R)"; hidGetNpadPowerInfoSingle(id, &w); p.battery = int(w.battery_level); p.charging = w.is_charging; } else p.name = "Controller";
        u8 h = 0; if (sysUp() && R_SUCCEEDED(hidsysGetNpadInterfaceType(id, &h))) p.how = h == HidNpadInterfaceType_Bluetooth ? "Bluetooth" : h == HidNpadInterfaceType_USB ? "Cable" : h == HidNpadInterfaceType_Rail ? "On the console" : ""; v.push_back(p); } return v;
}
std::string padDo(int no, int what) {
    HidNpadIdType id = idOf(no); if (what == 1) { Result r = hidDisconnectNpad(id); return R_SUCCEEDED(r) ? "" : err("It could not be disconnected", r); } u32 st = hidGetNpadStyleSet(id); if (!st) return "It is not connected any more";
    HidNpadStyleTag t = st & HidNpadStyleTag_NpadFullKey ? HidNpadStyleTag_NpadFullKey : st & HidNpadStyleTag_NpadHandheld ? HidNpadStyleTag_NpadHandheld : st & HidNpadStyleTag_NpadJoyDual ? HidNpadStyleTag_NpadJoyDual : st & HidNpadStyleTag_NpadJoyLeft ? HidNpadStyleTag_NpadJoyLeft : HidNpadStyleTag_NpadJoyRight; int n = t == HidNpadStyleTag_NpadJoyLeft || t == HidNpadStyleTag_NpadJoyRight ? 1 : 2; HidVibrationDeviceHandle h[2]; Result r = hidInitializeVibrationDevices(h, n, id, t); if (R_FAILED(r)) return err("It did not shake", r);
    HidVibrationValue v[2]; for (int k = 0; k < 4; k++) { for (auto& x : v) { x.amp_low = k % 2 ? 0 : .5f; x.freq_low = 160; x.amp_high = k % 2 ? 0 : .6f; x.freq_high = 320; } hidSendVibrationValues(h, v, n); svcSleepThread(160000000); } return "";
}
std::string padSwap(int a, int b) { Result r = hidSwapNpadAssignment(idOf(a), idOf(b)); return R_SUCCEEDED(r) ? "" : err("The order could not be changed", r); }
std::string padPair(bool on) { Result r = btmsysInitialize(); if (R_SUCCEEDED(r)) { r = on ? btmsysStartGamepadPairing() : btmsysCancelGamepadPairing(); btmsysExit(); } if (on) diag("pairing", codes(r)); return R_SUCCEEDED(r) ? "" : err("The search for controllers could not start", r); }
namespace { bool full(int no, HidsysUniquePadId& u) { HidsysUniquePadId p[2] = {}; s32 n = 0; if (!sysUp() || !(hidGetNpadStyleSet(idOf(no)) & HidNpadStyleTag_NpadFullKey) || R_FAILED(hidsysGetUniquePadsFromNpad(idOf(no), p, 2, &n)) || n < 1) return false; u = p[0]; return true; } }
std::vector<int> padMap(int no) { HidsysUniquePadId u; if (!full(no, u)) return {}; static_assert(offsetof(HidcfgButtonConfigFull, hardware_stick_l) == 17 * 4); HidcfgButtonConfigFull c = {}; Result r = hidsysGetHidButtonConfigFull(u, &c); diag("button layout", "read " + codes(r)); if (R_FAILED(r)) return {}; const u32* b = &c.hardware_button_left; return std::vector<int>(b, b + 17); }
std::string setPadMap(int no, const std::vector<int>& m) { HidsysUniquePadId u; if (m.size() != 17 || !full(no, u)) return "This controller's buttons can't be changed"; HidcfgButtonConfigFull c = {}; Result r = hidsysGetHidButtonConfigFull(u, &c); if (R_SUCCEEDED(r)) { u32* b = &c.hardware_button_left; for (int i = 0; i < 17; i++) b[i] = u32(std::clamp(m[i], 0, 22)); r = hidsysSetHidButtonConfigFull(u, &c); } diag("button layout", "write " + codes(r)); return R_SUCCEEDED(r) ? "" : err("The buttons could not be changed", r); } // the sticks stay as they are
// ---- amiibo ----
static std::string day(const u8* p) { int y = p[0] | p[1] << 8; char b[32]; snprintf(b, sizeof b, "%04d-%02d-%02d", y, p[2], p[3]); return y > 2000 && y < 2200 ? b : ""; } // year, month, day
std::string amiibo(int what, const std::string& name, Figure& f, const std::atomic<bool>& stop) {
    Result r = nfpInitialize(NfpServiceType_System); if (R_FAILED(r)) return err("The amiibo reader did not start", r); NfcDeviceHandle h[9]; s32 n = 0; r = nfpListDevices(&n, h, 9); if (R_FAILED(r) || n < 1) { nfpExit(); return "No reader was found. It is in the right Joy-Con and in the Pro Controller, and NFC must be on."; }
    int on = 0; for (s32 i = 0; i < n; i++) on += R_SUCCEEDED(r = nfpStartDetection(&h[i])); std::string e = on ? "" : err("The reader did not start", r); int at = -1; u64 t = armGetSystemTick(); while (e.empty() && at < 0) { for (s32 i = 0; i < n; i++) { NfpDeviceState s; if (R_SUCCEEDED(nfpGetDeviceState(&h[i], &s)) && s == NfpDeviceState_TagFound) at = i; } if (at >= 0) break; if (stop) e = "Stopped"; else if (armTicksToNs(armGetSystemTick() - t) / 1e9 > 40) e = "No amiibo was found"; svcSleepThread(100000000); }
    if (at >= 0) { auto& d = h[at]; if (what == 4) { r = nfpRestore(&d); if (R_FAILED(r)) e = err("It could not be restored", r); } if (e.empty()) { r = nfpMount(&d, NfpDeviceType_Amiibo, NfpMountTarget_All); if (R_FAILED(r)) e = err(R_MODULE(r) == 115 ? "This amiibo is damaged or not readable. Try Restore" : "It could not be read", r); }
        if (e.empty()) { bool area = false; if (what == 1) { NfpRegisterInfoPrivate p = {}; r = nfpGetRegisterInfoPrivate(&d, &p); if (R_FAILED(r)) e = err("It has no owner yet. Set the owner once on Nintendo's screen, then the name can be changed here", r); else { memset(p.amiibo_name, 0, sizeof p.amiibo_name); memcpy(p.amiibo_name, name.data(), std::min(name.size(), sizeof p.amiibo_name - 1)); r = nfpSetRegisterInfoPrivate(&d, &p); if (R_SUCCEEDED(r)) r = nfpFlush(&d); if (R_FAILED(r)) e = err("The name could not be written", r); } }
            if (what == 2) { r = nfpDeleteApplicationArea(&d); if (R_FAILED(r)) e = err("The data could not be erased", r); } if (what == 3) { r = nfpDeleteRegisterInfo(&d); if (R_FAILED(r)) e = err("Name and owner could not be erased", r); }
            NfpRegisterInfo g = {}; if (R_SUCCEEDED(nfpGetRegisterInfo(&d, &g))) { f.named = true; f.name = std::string(g.amiibo_name, strnlen(g.amiibo_name, sizeof g.amiibo_name)); f.since = day((const u8*)&g + sizeof(MiiCharInfo)); } NfpCommonInfo c = {}; if (R_SUCCEEDED(nfpGetCommonInfo(&d, &c))) f.written = day((const u8*)&c); if (R_SUCCEEDED(nfpExistsApplicationArea(&d, &area))) f.data = area; nfpUnmount(&d); } }
    for (s32 i = 0; i < n; i++) nfpStopDetection(&h[i]); nfpExit(); if (!stop) diag("amiibo", "step " + std::to_string(what) + ": " + (e.empty() ? "ok" : e)); return e;
}
}
#endif
