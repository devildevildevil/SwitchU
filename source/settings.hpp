#pragma once
// The console's own settings, in the same list on the console and in the PC preview.
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>
struct SysOpt { std::string id, tab, name, note, icon; std::vector<std::string> choices; int value = 0; bool restart = false; }; // choices empty: only information, shown in note
struct BtDevice { std::string id, name; bool paired = false, connected = false; };
struct Network { std::string ssid, id; int bars = -1, lock = -1, auth = 0, enc = 0; bool near_ = false, now = false; }; // id: saved on the console. bars and lock are -1 while the console does not tell
struct AlbumItem { std::string path; bool video = false; uint64_t tid = 0; std::string stamp; int64_t bytes = 0; }; // path: opens directly; stamp: YYYYMMDDhhmmss
struct NetSetup { bool autoIp = true, autoDns = true, proxy = false; std::string ip, mask, gate, dns1, dns2, host; int port = 8080, mtu = 1400; std::string name, id; };
struct Pad { int no = 0; std::string name, how; int battery = -1; bool charging = false; };
struct Figure { std::string name, since, written; bool named = false, data = false; };
namespace plat {
std::vector<SysOpt> sysOpts(); // only what this console answers
std::string setSysOpt(const std::string& id, int v); // "" when it worked
std::string nickname(); std::string setNickname(const std::string& n);
std::vector<std::string> timeZones(); std::string timeZone(); std::string setTimeZone(const std::string& n);
std::string setClock(int y, int mo, int d, int h, int mi);
std::vector<BtDevice> btAudio(); void btSearch(bool on); std::string btDo(const std::string& id, int what); // what: 0 connect, 1 disconnect, 2 forget
bool wifiSearch(); bool wifiBusy(); std::vector<Network> networks(); std::string wifiJoin(const Network& n, const std::string& password, bool hidden, const std::atomic<bool>& stop); std::string wifiForget(const std::string& id); // Join waits: never on the drawing thread. Without a password it uses the saved one
std::string wifiNote(); // why a search gave nothing
bool netSetup(const std::string& id, NetSetup& s); std::string setNetSetup(const NetSetup& s); // id "": the connection in use, cable or Wi-Fi
// no: 1 to 8, or 0 for the console's own
void padsOpen(bool on); std::vector<Pad> pads(); std::string padDo(int no, int what); std::string padSwap(int a, int b); std::string padPair(bool on); // what: 0 shake to find it, 1 disconnect
std::vector<int> padMap(int no); std::string setPadMap(int no, const std::vector<int>& m); // 17 buttons, see kPadButtons; empty: this one can't be changed
std::string amiibo(int what, const std::string& name, Figure& f, const std::atomic<bool>& stop); // what: 0 read, 1 new name, 2 erase the game's data, 3 erase name and owner, 4 restore. Waits for the figure
int64_t appSize(uint64_t id); std::string removeApp(uint64_t id, bool keepIcon); // archive keeps the icon; saves always stay
bool sysScreen(const std::string& what); // remap, padupdate, amiibo-name, amiibo-restore, amiibo-erase
std::vector<AlbumItem> albumItems(); // newest first; slow with many: never on the drawing thread
bool videoThumb(const std::string& path, std::vector<uint8_t>& jpg); bool albumRemove(const std::string& path);
}
