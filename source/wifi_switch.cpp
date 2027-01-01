#ifdef __SWITCH__
// Wi-Fi without Nintendo's screen: search, connect, change a password and forget, over the console's network service.
#include "library.hpp"
#include "settings.hpp"
#include "wifi.hpp"
#include <algorithm>
#include <cstring>
#include <mutex>
#include <switch.h>
namespace plat {
std::string err(const char* what, Result r);
namespace {
enum { Open = 1, Psk2 = 6, Plain = 1, Aes = 4, User = 1 }; struct Saved { Uuid uuid; char name[0x40]; u8 type, link, len; char ssid[0x20]; u8 auth, enc; }; static_assert(sizeof(Saved) == 0x75); // ours: the released library does not have these yet
std::mutex mx; Service scan = {}; bool scanning = false; u64 since = 0; std::vector<wifi::Seen> seen; NifmRequest live = {}; bool held = false; std::string told;
bool open() { static bool ok = R_SUCCEEDED(nifmInitialize(NifmServiceType_Admin)); return ok; } // stays open as long as SwitchU runs
void say1(const std::string& s) { if (s != told) note(told = s); }
std::string hex(const Uuid& u) { char b[33]; for (int i = 0; i < 16; i++) snprintf(b + i * 2, 3, "%02x", u.uuid[i]); return b; }
Uuid uuid(const std::string& s) { Uuid u = {}; for (size_t i = 0; i < 16 && i * 2 + 1 < s.size(); i++) u.uuid[i] = u8(strtoul(s.substr(i * 2, 2).c_str(), nullptr, 16)); return u; }
void drop() { if (serviceIsActive(&scan)) { serviceAssumeDomain(&scan); serviceClose(&scan); } scan = {}; scanning = false; }
bool current(NifmNetworkProfileData& p) { NifmInternetConnectionType t; u32 w; NifmInternetConnectionStatus q; return R_SUCCEEDED(nifmGetInternetConnectionStatus(&t, &w, &q)) && q == NifmInternetConnectionStatus_Connected && t == NifmInternetConnectionType_WiFi && R_SUCCEEDED(nifmGetCurrentNetworkProfile(&p)); }
std::string nameOf(const NifmWirelessSettingData& w) { return std::string(w.ssid, std::min<size_t>(w.ssid_len, 32)); }
void collect() {
    std::vector<u8> d(0x4000); s32 n = 0; Result r = MAKERESULT(444, 9); u32 used = 0; Service* g = nifmGetServiceSession_GeneralService(); auto ask = [&](u32 cmd) { used = cmd; n = 0; std::fill(d.begin(), d.end(), 0); serviceAssumeDomain(g); return serviceDispatchOut(g, cmd, n, .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_Out }, .buffers = { { d.data(), d.size() } }); };
    if (hosversionAtLeast(19, 0, 0)) r = ask(47); if (R_FAILED(r)) r = ask(hosversionAtLeast(4, 0, 0) ? 35 : 11); if (R_FAILED(r)) { say1(err("wifi: the list could not be read", r)); return; }
    n = std::clamp<s32>(n, 0, 64); NifmNetworkProfileData p = {}; bool on = current(p); std::string k = on ? nameOf(p.wireless_setting_data) : ""; wifi::Shape s = wifi::shape(d, n, k, on ? int(p.wireless_setting_data.unk_x24) : 0, on ? int(p.wireless_setting_data.unk_x28) : 0); auto got = wifi::read(d, n, s); if (n && got.empty() && n > 1) { for (int m = n - 1; m > 0 && got.empty(); m--) got = wifi::read(d, m, wifi::shape(d, m)); }
    seen = got; char b[160]; snprintf(b, sizeof b, "wifi: command %u gave %d entries, %d names, start %d, size %d, lock at %d, signal at %d", used, int(n), int(seen.size()), s.base, s.step, s.sec, s.rssi); say1(b); // no names and no passwords in the log
}
std::string why(Result r) { if (R_MODULE(r) != 110) return err("It could not connect", r); return err("It could not connect. Check the password and try again", r); }
Result wait(NifmRequest& q, const std::atomic<bool>& stop, bool& late) { u64 t = armGetSystemTick(); late = false; while (true) { NifmRequestState s = NifmRequestState_Invalid; Result r = nifmGetRequestState(&q, &s); if (R_FAILED(r)) return r; if (s == NifmRequestState_Available) return 0; double sec = armTicksToNs(armGetSystemTick() - t) / 1e9; if ((s == NifmRequestState_Unknown1 || s == NifmRequestState_Invalid) && sec > 1) { r = nifmGetResult(&q); return R_FAILED(r) ? r : MAKERESULT(110, 0); } if (stop || sec > 45) { late = true; nifmRequestCancel(&q); return MAKERESULT(110, 1); } svcSleepThread(200000000); } }
}
bool wifiSearch() {
    std::lock_guard<std::mutex> l(mx); if (!open()) return false; drop(); Service* g = nifmGetServiceSession_GeneralService(); serviceAssumeDomain(g); Result r = serviceDispatch(g, 2, .out_num_objects = 1, .out_objects = &scan); if (R_SUCCEEDED(r)) { serviceAssumeDomain(&scan); r = serviceDispatch(&scan, 0); }
    if (R_FAILED(r)) { say1(err("wifi: the search could not start", r)); drop(); collect(); return false; } scanning = true; since = armGetSystemTick(); return true;
}
bool wifiBusy() {
    std::lock_guard<std::mutex> l(mx); if (!scanning) return false; u8 b = 0; serviceAssumeDomain(&scan); Result r = serviceDispatchOut(&scan, 1, b); double sec = armTicksToNs(armGetSystemTick() - since) / 1e9; if (R_SUCCEEDED(r) && (b & 1) && sec < 15) return true; if (sec < .5) return true; collect(); drop(); return false;
}
std::vector<Network> networks() {
    std::lock_guard<std::mutex> l(mx); std::vector<Network> v; if (!open()) return v; for (auto& s : seen) { Network n; n.ssid = s.ssid; n.bars = s.bars; n.auth = s.auth; n.enc = s.enc; n.lock = s.auth ? s.auth != 1 || s.enc > 1 : -1; n.near_ = true; v.push_back(n); }
    std::vector<Saved> p(32); s32 n = 0; u8 type = User; Service* g = nifmGetServiceSession_GeneralService(); serviceAssumeDomain(g); if (R_SUCCEEDED(serviceDispatchInOut(g, 7, type, n, .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_Out }, .buffers = { { p.data(), p.size() * sizeof(Saved) } }))) for (s32 i = 0; i < n && i < 32; i++) { auto& q = p[i]; std::string s(q.ssid, std::min<size_t>(q.len, 32)); if (s.empty() || q.link != NifmInternetConnectionType_WiFi) continue; Network* o = nullptr; for (auto& x : v) if (x.ssid == s) o = &x; if (!o) { v.push_back({}); o = &v.back(); o->ssid = s; } if (!o->id.empty()) continue; o->id = hex(q.uuid); if (!o->auth) { o->auth = q.auth; o->enc = q.enc; o->lock = q.auth != Open || q.enc > Plain; } }
    NifmNetworkProfileData c = {}; if (current(c)) { std::string s = nameOf(c.wireless_setting_data); Network* o = nullptr; for (auto& x : v) if (x.ssid == s) o = &x; if (!o && !s.empty()) { v.push_back({}); o = &v.back(); o->ssid = s; } if (o) { o->now = o->near_ = true; NifmInternetConnectionType t; u32 w = 0; NifmInternetConnectionStatus q; if (R_SUCCEEDED(nifmGetInternetConnectionStatus(&t, &w, &q))) o->bars = std::min<int>(int(w), 3); } }
    std::stable_sort(v.begin(), v.end(), [](const Network& a, const Network& b) { auto k = [](const Network& n) { return n.now ? 0 : !n.near_ ? 3 : !n.id.empty() ? 1 : 2; }; return k(a) != k(b) ? k(a) < k(b) : a.bars > b.bars; }); return v;
}
std::string wifiJoin(const Network& n, const std::string& pass, bool hidden, const std::atomic<bool>& stop) {
    if (!open()) return "The console's network service did not answer."; Uuid id = uuid(n.id); bool saved = !n.id.empty(), wrote = false; NifmNetworkProfileData was = {}, p = {}; Result r = 0;
    if (saved && R_FAILED(r = nifmGetNetworkProfile(id, &was))) return err("The saved network could not be read", r);
    if (!saved || !pass.empty()) {
        if (saved) p = was; else { snprintf(p.network_name, sizeof p.network_name, "%s", wifi::shown(n.ssid).c_str()); p.unk_x50 = User; p.unk_x54 = NifmInternetConnectionType_WiFi; p.unk_x58 = 1; p.unk_x59 = 1; auto& w = p.wireless_setting_data; w.ssid_len = u8(std::min<size_t>(n.ssid.size(), 32)); memcpy(w.ssid, n.ssid.data(), w.ssid_len); w.unk_x22 = hidden; p.ip_setting_data.ip_address_setting.is_automatic = 1; p.ip_setting_data.dns_setting.is_automatic = 1; p.ip_setting_data.mtu = 1400; } // connects by itself later, like networks added in Nintendo's settings
        auto& w = p.wireless_setting_data; if (pass.empty()) { w.unk_x24 = Open; w.unk_x28 = Plain; } else if (n.auth > 1 && n.enc > 1) { w.unk_x24 = u32(n.auth); w.unk_x28 = u32(n.enc); } else { w.unk_x24 = Psk2; w.unk_x28 = Aes; }
        memset(w.passphrase, 0, sizeof w.passphrase); memcpy(w.passphrase, pass.data(), std::min<size_t>(pass.size(), 64)); Uuid out = {}; r = nifmSetNetworkProfile(&p, &out); memset(w.passphrase, 0, sizeof w.passphrase); if (R_FAILED(r)) return err("The network could not be saved", r); id = out; wrote = true;
    }
    { std::lock_guard<std::mutex> l(mx); drop(); } if (held) { nifmRequestClose(&live); held = false; } NifmRequest q; // the lock is not kept while waiting: the screen goes on asking for the list
    bool late = false; r = nifmCreateRequest(&q, true); if (R_SUCCEEDED(r)) { serviceAssumeDomain(&q.s); r = serviceDispatchIn(&q.s, 9, id); if (R_SUCCEEDED(r)) r = nifmRequestSubmit(&q); if (R_SUCCEEDED(r)) r = wait(q, stop, late); if (R_SUCCEEDED(r)) { live = q; held = true; } else nifmRequestClose(&q); }
    if (R_SUCCEEDED(r)) { note("wifi: connected"); memset(&was, 0, sizeof was); return ""; } note(err("wifi: no connection", r));
    if (wrote) { Uuid out; if (saved) nifmSetNetworkProfile(&was, &out); else { Service* g = nifmGetServiceSession_GeneralService(); serviceAssumeDomain(g); serviceDispatchIn(g, 10, id); } } memset(&was, 0, sizeof was); // a wrong password is not kept
    return stop ? "Stopped" : late ? "The network did not answer. Is it still in reach?" : why(r);
}
std::string wifiForget(const std::string& s) { std::lock_guard<std::mutex> l(mx); if (!open()) return "The console's network service did not answer."; if (held) { nifmRequestClose(&live); held = false; } Uuid id = uuid(s); Service* g = nifmGetServiceSession_GeneralService(); serviceAssumeDomain(g); Result r = serviceDispatchIn(g, 10, id); return R_SUCCEEDED(r) ? "" : err("The network could not be removed", r); }
}
#endif
