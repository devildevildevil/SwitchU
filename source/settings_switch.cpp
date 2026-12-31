#ifdef __SWITCH__
#include "settings.hpp"
#include "library.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <switch.h>
extern "C" { extern TimeServiceType __nx_time_service_type; void __libnx_init_time(void); }
namespace plat {
std::string err(const char* what, Result r);
namespace {
struct Tongue { const char *code, *name; };
const Tongue kTongues[] = {{"en-US", "English (US)"}, {"en-GB", "English (UK)"}, {"pt-BR", "Portuguese (Brazil)"}, {"pt", "Portuguese"}, {"es-419", "Spanish (Latin America)"}, {"es", "Spanish"}, {"fr", "French"}, {"fr-CA", "French (Canada)"}, {"de", "German"}, {"it", "Italian"}, {"nl", "Dutch"}, {"ru", "Russian"}, {"ja", "Japanese"}, {"ko", "Korean"}, {"zh-Hans", "Chinese (Simplified)"}, {"zh-Hant", "Chinese (Traditional)"}};
u64 codeOf(const char* s) { u64 c = 0; memcpy(&c, s, std::min<size_t>(8, strlen(s))); return c; }
struct Sys { bool ok = R_SUCCEEDED(setsysInitialize()); ~Sys() { if (ok) setsysExit(); } };
const std::vector<std::string> kOnOff = {"Off", "On"};
struct Flag { const char *id, *tab, *name, *note, *icon; Result (*get)(bool*); Result (*set)(bool); bool restart; };
const Flag kFlags[] = {
    {"lock", "Screen", "Screen lock", "Press the same button three times after sleep", "key", setsysGetLockScreenFlag, setsysSetLockScreenFlag, false},
    {"automute", "Sound", "Mute when headphones are unplugged", "Keeps the speakers quiet if the plug comes out", "speaker", setsysGetSpeakerAutoMuteFlag, setsysSetSpeakerAutoMuteFlag, false},
    {"wlan", "Internet", "Wi-Fi", "The wireless network of the console", "wifi3", setsysGetWirelessLanEnableFlag, setsysSetWirelessLanEnableFlag, true},
    {"bt", "Controllers", "Bluetooth", "Wireless controllers and headphones need it", "controllers", setsysGetBluetoothEnableFlag, setsysSetBluetoothEnableFlag, true},
    {"nfc", "Controllers", "NFC", "For amiibo", "face", setsysGetNfcEnableFlag, setsysSetNfcEnableFlag, true},
    {"wired", "Controllers", "Pro Controller over the cable", "Talks through USB while it is plugged in", "pad", setsysGetUsbFullKeyEnableFlag, setsysSetUsbFullKeyEnableFlag, true},
    {"autoclock", "System", "Set the clock over the internet", "", "refresh", setsysIsUserSystemClockAutomaticCorrectionEnabled, setsysSetUserSystemClockAutomaticCorrectionEnabled, false},
    {"autoupdate", "System", "Update games by themselves", "Needs Nintendo's servers", "download", setsysGetAutoUpdateEnableFlag, setsysSetAutoUpdateEnableFlag, false},
    {"usb3", "System", "USB 3.0 on the dock", "Can weaken 2.4 GHz Wi-Fi", "transfer", setsysGetUsb30EnableFlag, setsysSetUsb30EnableFlag, true},
    {"upload", "System", "Send console information to Nintendo", "", "info", setsysGetConsoleInformationUploadFlag, setsysSetConsoleInformationUploadFlag, false}};
Result tv(SetSysTvSettings& s, bool write) { return write ? setsysSetTvSettings(&s) : setsysGetTvSettings(&s); }
FsFileSystem fsAlbum[2]; bool mounted[2] = {false, false};
void mountAlbum() { static const char* n[] = {"albumnand", "albumsd"}; for (int i = 0; i < 2; i++) if (!mounted[i] && R_SUCCEEDED(fsOpenImageDirectoryFileSystem(&fsAlbum[i], FsImageDirectoryId(i)))) { if (fsdevMountDevice(n[i], fsAlbum[i]) >= 0) mounted[i] = true; else fsFsClose(&fsAlbum[i]); } }
std::string stampOf(const CapsAlbumFileDateTime& d) { char b[24]; snprintf(b, sizeof b, "%04u%02u%02u%02u%02u%02u%02u", d.year, d.month, d.day, d.hour, d.minute, d.second, d.id); return b; }
std::vector<CapsAlbumEntry> entries() { std::vector<CapsAlbumEntry> all; if (R_FAILED(capsaInitialize())) return all; for (int s = 0; s < 2; s++) { u64 n = 0, got = 0; if (R_FAILED(capsaGetAlbumFileCount(CapsAlbumStorage(s), &n)) || !n || n > 20000) continue; std::vector<CapsAlbumEntry> v(n); if (R_SUCCEEDED(capsaGetAlbumFileList(CapsAlbumStorage(s), &got, v.data(), n))) all.insert(all.end(), v.begin(), v.begin() + std::min(n, got)); } capsaExit(); return all; }
std::string addrText(const BtdrvAddress& a) { char b[16]; snprintf(b, sizeof b, "%02X%02X%02X%02X%02X%02X", a.address[0], a.address[1], a.address[2], a.address[3], a.address[4], a.address[5]); return b; }
bool withTime(const std::function<Result()>& f, Result& r) { timeExit(); auto was = __nx_time_service_type; __nx_time_service_type = TimeServiceType_System; r = timeInitialize(); if (R_SUCCEEDED(r)) { r = f(); timeExit(); } __nx_time_service_type = was; timeInitialize(); __libnx_init_time(); return R_SUCCEEDED(r); } // only this service may change the clock
}
std::vector<SysOpt> sysOpts() {
    std::vector<SysOpt> v; Sys s; if (!s.ok) return v; auto add = [&](const char* id, const char* tab, const char* name, const char* note, const char* icon, std::vector<std::string> c, int val, bool restart = false) { if (val >= 0 && val < (int)c.size()) v.push_back({id, tab, name, note, icon, std::move(c), val, restart}); };
    { bool on = false; if (R_SUCCEEDED(lblInitialize())) { if (R_SUCCEEDED(lblIsAutoBrightnessControlEnabled(&on))) add("autobright", "Screen", "Automatic brightness", "Follows the light around you", "sun", kOnOff, on); lblExit(); } }
    { ColorSetId c; if (R_SUCCEEDED(setsysGetColorSetId(&c))) add("nintheme", "Screen", "Nintendo's own screens", "Keyboard, controllers and other system screens", "moon", {"Light", "Dark"}, c); }
    if (hosversionAtLeast(9, 0, 0)) { SetSysTouchScreenMode m; if (R_SUCCEEDED(setsysGetTouchScreenMode(&m))) add("touch", "Screen", "Touch screen", "", "handheld", {"Stylus", "Standard"}, m, true); }
    SetSysTvSettings t = {}; if (R_SUCCEEDED(tv(t, false))) {
        add("tvres", "TV", "Resolution", "", "console", {"Automatic", "1080p", "720p", "480p"}, t.tv_resolution, true); add("tvrgb", "TV", "RGB range", "", "sliders", {"Automatic", "Full", "Limited"}, t.rgb_range, true);
        add("tvcec", "TV", "Turn the TV on with the console", "HDMI-CEC", "power", kOnOff, t.flags >> 2 & 1, true); add("tvburn", "TV", "Dim a still picture", "Protects the TV from burn-in", "moon", kOnOff, t.flags >> 3 & 1, true); }
    { if (R_SUCCEEDED(audctlInitialize())) { AudioOutputMode m; if (R_SUCCEEDED(audctlGetOutputModeSetting(&m, AudioTarget_Tv))) add("tvsound", "Sound", "TV sound", "", "speaker", {"Mono", "Stereo", "Surround", "Automatic"}, int(m) - 1); audctlExit(); } }
    { SetSysNotificationSettings n; if (R_SUCCEEDED(setsysGetNotificationSettings(&n))) add("notvol", "Sound", "Notification volume", "", "note", {"Off", "Low", "High"}, n.volume); }
    { bool on = false; if (R_SUCCEEDED(hidIsVibrationPermitted(&on))) add("rumble", "Controllers", "Controller vibration", "For games and SwitchU", "controllers", kOnOff, on); }
    for (auto& f : kFlags) { bool on = false; if (R_SUCCEEDED(f.get(&on))) add(f.id, f.tab, f.name, f.note, f.icon, kOnOff, on, f.restart); }
    { SetSysSleepSettings q; if (R_SUCCEEDED(setsysGetSleepSettings(&q))) { add("sleephand", "Sleep", "Playing on the console's screen", "Sleeps after this long without a button", "handheld", {"1 minute", "3 minutes", "5 minutes", "10 minutes", "30 minutes", "Never"}, q.handheld_sleep_plan, true); add("sleeptv", "Sleep", "Playing on the TV", "Sleeps after this long without a button", "console", {"1 hour", "2 hours", "3 hours", "6 hours", "12 hours", "Never"}, q.console_sleep_plan, true); add("sleepmedia", "Sleep", "Sleep while something plays", "Videos and music", "play", kOnOff, q.flags & 1, true); add("wakeac", "Sleep", "Wake when power comes or goes", "Shows the battery for a moment", "bolt", kOnOff, q.flags >> 1 & 1, true); } }
    { SetSysPrimaryAlbumStorage a; if (R_SUCCEEDED(setsysGetPrimaryAlbumStorage(&a))) add("albumto", "Data", "Save screenshots on", "", "album", {"The console", "The SD card"}, a); }
    if (R_SUCCEEDED(setInitialize())) { u64 l = 0; SetRegion r; if (R_SUCCEEDED(setGetSystemLanguage(&l))) { std::vector<std::string> n; int now = -1; for (auto& k : kTongues) { if (codeOf(k.code) == l) now = (int)n.size(); n.push_back(k.name); } if (now < 0) { now = (int)n.size(); n.push_back("Another one"); } add("lang", "System", "Language of the console", "Games and Nintendo's screens", "pen", n, now, true); } if (R_SUCCEEDED(setGetRegionCode(&r))) add("region", "System", "Region", "", "home", {"Japan", "The Americas", "Europe", "Australia, New Zealand", "Hong Kong, Taiwan, Korea", "China"}, r, true); setExit(); }
    { SetSysErrorReportSharePermission p; if (hosversionAtLeast(4, 0, 0) && R_SUCCEEDED(setsysGetErrorReportSharePermission(&p))) add("errshare", "System", "Share error reports", "With Nintendo", "info", kOnOff, p == SetSysErrorReportSharePermission_Granted); }
    { SetSysSerialNumber n; if (R_SUCCEEDED(setsysGetSerialNumber(&n))) { std::string x(n.number, strnlen(n.number, sizeof n.number)); if (!x.empty()) v.push_back({"serial", "System", "Serial number", x.size() > 6 ? x.substr(0, 4) + "…" + x.substr(x.size() - 2) : x, "info", {}, 0, false}); } } // never whole on screen: screenshots get shared
    return v;
}
std::string setSysOpt(const std::string& id, int v) {
    Sys s; if (!s.ok) return "The console's settings did not answer."; Result r = MAKERESULT(444, 9); bool on = v != 0;
    for (auto& f : kFlags) if (id == f.id) { r = f.set(on); return R_SUCCEEDED(r) ? "" : err("This setting could not be changed", r); }
    if (id == "autobright") { if (R_SUCCEEDED(r = lblInitialize())) { r = on ? lblEnableAutoBrightnessControl() : lblDisableAutoBrightnessControl(); if (R_SUCCEEDED(r)) r = lblSaveCurrentSetting(); lblExit(); } }
    else if (id == "nintheme") r = setsysSetColorSetId(ColorSetId(v)); else if (id == "touch") r = setsysSetTouchScreenMode(SetSysTouchScreenMode(v));
    else if (id.rfind("tv", 0) == 0 && id != "tvsound") { SetSysTvSettings t = {}; r = tv(t, false); if (R_SUCCEEDED(r)) { auto bit = [&](int b) { t.flags = on ? t.flags | 1u << b : t.flags & ~(1u << b); }; if (id == "tvres") t.tv_resolution = v; else if (id == "tvrgb") t.rgb_range = v; else if (id == "tvcec") bit(2); else bit(3); r = tv(t, true); } }
    else if (id == "tvsound") { if (R_SUCCEEDED(r = audctlInitialize())) { r = audctlSetOutputModeSetting(AudioTarget_Tv, AudioOutputMode(v + 1)); if (R_SUCCEEDED(r)) audctlSetAudioOutputMode(AudioTarget_Tv, AudioOutputMode(v + 1)); audctlExit(); } }
    else if (id == "notvol") { SetSysNotificationSettings n; r = setsysGetNotificationSettings(&n); if (R_SUCCEEDED(r)) { n.volume = v; r = setsysSetNotificationSettings(&n); } }
    else if (id == "rumble") r = hidPermitVibration(on);
    else if (id.rfind("sleep", 0) == 0 || id == "wakeac") { SetSysSleepSettings q; r = setsysGetSleepSettings(&q); if (R_SUCCEEDED(r)) { if (id == "sleephand") q.handheld_sleep_plan = v; else if (id == "sleeptv") q.console_sleep_plan = v; else { u32 b = id == "wakeac" ? 2 : 1; q.flags = on ? q.flags | b : q.flags & ~b; } r = setsysSetSleepSettings(&q); } }
    else if (id == "albumto") r = setsysSetPrimaryAlbumStorage(SetSysPrimaryAlbumStorage(v)); else if (id == "region") r = setsysSetRegionCode(SetRegion(v));
    else if (id == "lang") { if (v < 0 || v >= int(std::size(kTongues))) return "Choose one of the listed languages."; r = setsysSetLanguageCode(codeOf(kTongues[v].code)); }
    else if (id == "errshare") r = setsysSetErrorReportSharePermission(on ? SetSysErrorReportSharePermission_Granted : SetSysErrorReportSharePermission_Denied);
    return R_SUCCEEDED(r) ? "" : err("This setting could not be changed", r);
}
std::string nickname() { Sys s; SetSysDeviceNickName n = {}; return s.ok && R_SUCCEEDED(setsysGetDeviceNickname(&n)) ? std::string(n.nickname, strnlen(n.nickname, sizeof n.nickname)) : ""; }
std::string setNickname(const std::string& t) { Sys s; SetSysDeviceNickName n = {}; memcpy(n.nickname, t.data(), std::min<size_t>(t.size(), 31)); Result r = s.ok ? setsysSetDeviceNickname(&n) : MAKERESULT(444, 9); return R_SUCCEEDED(r) ? "" : err("The name could not be changed", r); }
std::vector<std::string> timeZones() { std::vector<std::string> v; s32 n = 0; if (R_FAILED(timeGetTotalLocationNameCount(&n)) || n < 1 || n > 2000) return v; std::vector<TimeLocationName> l(n); s32 at = 0; while (at < n) { s32 got = 0; if (R_FAILED(timeLoadLocationNameList(at, &l[at], n - at, &got)) || got < 1) break; at += got; } for (s32 i = 0; i < at; i++) v.push_back(std::string(l[i].name, strnlen(l[i].name, sizeof l[i].name))); std::sort(v.begin(), v.end()); return v; }
std::string timeZone() { TimeLocationName n = {}; return R_SUCCEEDED(timeGetDeviceLocationName(&n)) ? std::string(n.name, strnlen(n.name, sizeof n.name)) : ""; }
std::string setTimeZone(const std::string& z) { TimeLocationName n = {}; if (z.size() >= sizeof n.name) return "This time zone is not known."; memcpy(n.name, z.data(), z.size()); Result r; if (!withTime([&] { return timeSetDeviceLocationName(&n); }, r)) return err("The time zone could not be changed", r); tzset(); return ""; }
std::string setClock(int y, int mo, int d, int h, int mi) {
    TimeCalendarTime c = {}; c.year = u16(y); c.month = u8(mo); c.day = u8(d); c.hour = u8(h); c.minute = u8(mi); u64 t = 0; s32 n = 0; Result r = timeToPosixTimeWithMyRule(&c, &t, 1, &n); if (R_FAILED(r) || n < 1) return "This date does not exist."; return withTime([&] { return timeSetCurrentTime(TimeType_UserSystemClock, t); }, r) ? "" : err("The clock could not be changed", r);
}
std::vector<BtDevice> btAudio() {
    std::vector<BtDevice> v; if (hosversionBefore(13, 0, 0) || R_FAILED(btmsysInitialize())) return v; BtmAudioDevice d[16]; s32 n = 0; auto put = [&](bool paired, bool on) { for (s32 i = 0; i < n && i < 16; i++) { std::string id = addrText(d[i].addr); BtDevice* o = nullptr; for (auto& x : v) if (x.id == id) o = &x; if (!o) { v.push_back({id, std::string(d[i].name, strnlen(d[i].name, sizeof d[i].name)), false, false}); o = &v.back(); } o->paired |= paired; o->connected |= on; if (o->name.empty()) o->name = id; } };
    if (R_SUCCEEDED(btmsysGetConnectedAudioDevices(d, 16, &n))) put(true, true); n = 0; if (R_SUCCEEDED(btmsysGetPairedAudioDevices(d, 10, &n))) put(true, false); n = 0; if (R_SUCCEEDED(btmsysGetDiscoveredAudioDevice(d, 15, &n))) put(false, false); btmsysExit(); return v;
}
void btSearch(bool on) { if (hosversionBefore(13, 0, 0) || R_FAILED(btmsysInitialize())) return; if (on) btmsysStartAudioDeviceDiscovery(); else btmsysStopAudioDeviceDiscovery(); btmsysExit(); }
std::string btDo(const std::string& id, int what) { BtdrvAddress a = {}; for (int i = 0; i < 6 && i * 2 + 1 < (int)id.size(); i++) a.address[i] = u8(strtoul(id.substr(i * 2, 2).c_str(), nullptr, 16)); Result r = btmsysInitialize(); if (R_SUCCEEDED(r)) { r = what == 0 ? btmsysConnectAudioDevice(a) : what == 1 ? btmsysDisconnectAudioDevice(a) : btmsysRemoveAudioDevicePairing(a); btmsysExit(); } return R_SUCCEEDED(r) ? "" : err("The headphones did not answer", r); }
int64_t appSize(uint64_t id) { NsApplicationOccupiedSize o; if (R_FAILED(nsCalculateApplicationOccupiedSize(id, &o))) return -1; int64_t n = 0; for (int i = 0; i < 4; i++) for (int k = 1; k < 4; k++) { u64 x; memcpy(&x, o.unk_x0 + i * 0x20 + k * 8, 8); if (x < 1ull << 42) n += int64_t(x); } return n; } // per storage: which one, then app, update and extra content
std::string removeApp(uint64_t id, bool keepIcon) { Result r = keepIcon ? nsDeleteApplicationEntity(id) : nsDeleteApplicationCompletely(id); return R_SUCCEEDED(r) ? "" : err("It could not be removed", r); }
bool sysScreen(const std::string& w) {
    if (w == "remap") { HidLaControllerKeyRemappingArg a; hidLaCreateControllerKeyRemappingArg(&a); return R_SUCCEEDED(hidLaShowControllerKeyRemappingForSystem(&a, HidLaControllerSupportCaller_System)); }
    if (w == "padupdate") { HidLaControllerFirmwareUpdateArg a; hidLaCreateControllerFirmwareUpdateArg(&a); return R_SUCCEEDED(hidLaShowControllerFirmwareUpdateForSystem(&a, HidLaControllerSupportCaller_System)); }
    NfpLaAmiiboSettingsStartParam p = {}; NfpTagInfo t = {}; NfcDeviceHandle h = {}; bool has = false; NfpRegisterInfo g = {}; Result r = w == "amiibo-name" ? nfpLaStartNicknameAndOwnerSettings(&p, nullptr, nullptr, &t, &h, &has, &g) : w == "amiibo-restore" ? nfpLaStartRestorer(&p, nullptr, &t, &h) : nfpLaStartGameDataEraser(&p, nullptr, &t, &h); return R_SUCCEEDED(r);
}
std::vector<AlbumItem> albumItems() {
    mountAlbum(); std::vector<AlbumItem> v; auto e = entries(); std::map<std::string, const CapsAlbumEntry*> by; for (auto& x : e) by[stampOf(x.file_id.datetime) + char('0' + x.file_id.storage)] = &x; auto digits = [](const std::string& s) { return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos; };
    for (int i = 0; i < 2; i++) { if (!mounted[i]) continue; std::string root = i ? "albumsd:" : "albumnand:"; for (auto& y : listDir(root + "/")) if (y.dir && digits(y.name)) for (auto& m : listDir(root + "/" + y.name)) if (m.dir) for (auto& d : listDir(root + "/" + y.name + "/" + m.name)) if (d.dir) for (auto& f : listDir(root + "/" + y.name + "/" + m.name + "/" + d.name)) { size_t p = f.name.rfind('.'); std::string x = p == std::string::npos ? "" : f.name.substr(p); if (f.dir || p < 16 || (x != ".jpg" && x != ".mp4") || !digits(f.name.substr(0, 16))) continue; AlbumItem a; a.path = root + "/" + y.name + "/" + m.name + "/" + d.name + "/" + f.name; a.video = x == ".mp4"; a.stamp = f.name.substr(0, 16); auto k = by.find(a.stamp + char('0' + i)); if (k != by.end()) { a.tid = k->second->file_id.application_id; a.bytes = int64_t(k->second->size); } v.push_back(a); } }
    std::sort(v.begin(), v.end(), [](const AlbumItem& a, const AlbumItem& b) { return a.stamp > b.stamp; }); return v;
}
bool videoThumb(const std::string& path, std::vector<uint8_t>& o) { std::string n = path.substr(path.rfind('/') + 1); int st = path.rfind("albumsd:", 0) == 0; for (auto& e : entries()) if (e.file_id.storage == st && stampOf(e.file_id.datetime) == n.substr(0, 16)) { if (R_FAILED(capsaInitialize())) return false; o.resize(0x10000); u64 got = 0; bool ok = R_SUCCEEDED(capsaLoadAlbumFileThumbnail(&e.file_id, &got, o.data(), o.size())) && got; o.resize(ok ? got : 0); capsaExit(); return ok; } return false; }
bool albumRemove(const std::string& p) { mountAlbum(); int i = p.rfind("albumsd:", 0) == 0; bool ok = remove(p.c_str()) == 0; if (mounted[i]) fsdevCommitDevice(i ? "albumsd" : "albumnand"); return ok; }
}
#endif
