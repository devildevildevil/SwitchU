#pragma once
// The console's own settings, in the same list on the console and in the PC preview.
#include <cstdint>
#include <string>
#include <vector>
struct SysOpt { std::string id, tab, name, note, icon; std::vector<std::string> choices; int value = 0; bool restart = false; }; // choices empty: only information, shown in note
struct BtDevice { std::string id, name; bool paired = false, connected = false; };
struct AlbumItem { std::string path; bool video = false; uint64_t tid = 0; std::string stamp; int64_t bytes = 0; }; // path: opens directly; stamp: YYYYMMDDhhmmss
namespace plat {
std::vector<SysOpt> sysOpts(); // only what this console answers
std::string setSysOpt(const std::string& id, int v); // "" when it worked
std::string nickname(); std::string setNickname(const std::string& n);
std::vector<std::string> timeZones(); std::string timeZone(); std::string setTimeZone(const std::string& n);
std::string setClock(int y, int mo, int d, int h, int mi);
std::vector<BtDevice> btAudio(); void btSearch(bool on); std::string btDo(const std::string& id, int what); // what: 0 connect, 1 disconnect, 2 forget
int64_t appSize(uint64_t id); std::string removeApp(uint64_t id, bool keepIcon); // archive keeps the icon; saves always stay
bool sysScreen(const std::string& what); // remap, padupdate, amiibo-name, amiibo-restore, amiibo-erase
std::vector<AlbumItem> albumItems(); // newest first; slow with many: never on the drawing thread
bool videoThumb(const std::string& path, std::vector<uint8_t>& jpg); bool albumRemove(const std::string& path);
}
