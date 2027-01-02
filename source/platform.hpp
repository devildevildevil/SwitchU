#pragma once
// Everything that differs between a PC and the console lives behind this interface.
// Replacing the HOME menu later means swapping this layer, not the interface code.
#include <cstdint>
#include <string>
#include <vector>

enum Btn : uint32_t {
    B_A = 1 << 0, B_B = 1 << 1, B_X = 1 << 2, B_Y = 1 << 3, B_L = 1 << 4, B_R = 1 << 5,
    B_PLUS = 1 << 6, B_MINUS = 1 << 7, B_UP = 1 << 8, B_DOWN = 1 << 9, B_LEFT = 1 << 10, B_RIGHT = 1 << 11,
    B_ZL = 1 << 12, B_ZR = 1 << 13, B_LS = 1 << 14, B_RS = 1 << 15
};
struct Input { uint32_t held = 0; bool touching = false; float tx = 0, ty = 0, lx = 0, ly = 0; uint32_t pad = 0; bool two = false; float tx2 = 0, ty2 = 0; }; // lx, ly: left stick, -1 to 1, down is positive; pad: the direction buttons alone
// // touch in 1280x720 units
struct Title { uint64_t id; std::string name, author; int minutes = 0; uint64_t last = 0, first = 0; int opens = 0; };
struct Session { uint64_t tid, start; int secs; }; // one stretch of play, from the console's own record
struct Status { int battery = 100; bool charging = false; int wifi = -1; bool airplane = false; float bright = .7f, volume = .5f; int pad = 0; }; // pad: 0 Nintendo, 4 or 5 a PlayStation controller

// A save of one game in the system that is running now. uid is empty for saves shared by all users.
struct SaveInfo { std::string tid, title, uid, user; bool device = false; int64_t size = 0; };

namespace plat {
std::vector<Session> sessions(); // slow with years of play: never on the drawing thread
bool netStart(); void netStop();      // closed before leaving: the loader starts the next app in the same process
std::string firmware();
void holdHome(bool on);               // keeps the HOME button from interrupting a save being written
std::string nandId();                 // "sys", or "emu-..." naming which emuMMC
std::string nandName();
bool canSwapNand(); void swapNand();  // PC preview only: pretend to restart into the other system
std::vector<std::pair<std::string, std::string>> saveUsers(); // uid, name
std::vector<SaveInfo> saveList();
bool saveExists(const SaveInfo& s);
std::string savePrepare(const SaveInfo& s, int64_t bytes);     // creates the save, or enlarges it if needed
std::string saveOpen(const SaveInfo& s, bool write, std::string& root, int64_t& journal);
bool saveCommit(); void saveClose();
bool init();
void quit(); void closing(); // everything is saved: from here on nothing may keep the console waiting
bool pump(Input& in);                 // false when the app should close
std::string sd();                     // "sdmc:" on console, demo_sd on PC
std::string res();                    // bundled resources
std::string saveDir();
std::vector<Title> titles();
bool titleIcon(uint64_t id, std::vector<uint8_t>& out);
bool userIcon(std::vector<uint8_t>& out);
std::string userName();
Status status();
void setBrightness(float v);
void setVolume(float v);
void setAirplane(bool on);
bool sleep(); void keepAwake(bool on); // no dimming and no automatic sleep while something is downloading or being copied
void power(bool reboot);
bool album();
bool controllers();
// The console's users, managed right here instead of on Nintendo's screens. "" on success, or what went wrong.
bool iconOf(const std::string& uid, std::vector<uint8_t>& jpg); std::string renameUser(const std::string& uid, const std::string& name), pictureUser(const std::string& uid, const std::vector<uint8_t>& jpg), addUser(const std::string& name, const std::vector<uint8_t>& jpg), removeUser(const std::string& uid);
std::string address(); // this console on the home network, such as 192.168.0.12; "" when offline
std::string padFound(); /* what the console said about the controller in use */ void diag(const std::string& part, const std::string& text); /* kept in diagnostics.txt until the next answer */ inline int padIcons = 0; /* 0 finds the controller out, 1 Nintendo, 2 PlayStation 4, 3 PlayStation 5 */ inline int buzzLevel = 1; void buzz(bool on); // a short vibration for keys and presses; level 0 is silent, 3 is like a phone
bool miiEditor();
std::vector<std::pair<std::string, std::string>> sysinfo();
bool limitedMemory();                 // started from the album instead of over a game
// Both return "" on success or a message to show. On success the caller leaves the main loop.
std::string launchTitle(uint64_t id);
std::string launchNro(const std::string& path, const std::string& arg); // arg: one file, or a whole command line when it starts with a quotation mark
bool leavesAfterLaunch();
int outputWidth();                    // 1280 in handheld, up to 1920 on the dock
void backgroundThread();              // called by loader threads: stay off the interface's core
std::string runningFrom();            // path of this app on the SD card
std::string relaunch(const std::string& path, const std::string& flag);
void leaveToHome();                   // exit to the HOME Menu rather than to the Homebrew Menu
bool escapeHeld();                    // L held while starting: open the original menu
void started(const char* argv0);
// ---- when swiiSU is the HOME Menu itself (home_menu.cpp) ----
enum News { NoNews, HomeButton, CardOut, GameCardBad, LaunchFailed, AppList };
bool isHome();
int bootStage();                      // 1 or 2: the console just started; 3: back from a game; 4: back from internet settings
std::string running();                // id of the suspended game, or the path of the suspended app; "" when there is none
std::string resume(); std::string closeRunning(); // "" on success
bool gameShot(std::vector<uint8_t>& rgba); // the last picture of the suspended game, 1280 x 720
News news();                          // what the system part has to say, one at a time
bool screen(const std::string& what); // album, mii, page, adduser, net: opens as soon as this menu has closed
bool panicHeld();                     // L and R held while the console starts
std::string userId(); void pickUser(const std::string& uid);
uint64_t donor(); bool setDonor(uint64_t id); // the game whose memory apps may use; 0: apps open with limited memory
bool ownAudio(void (*cb)(void*, uint8_t*, int)); void audioOff(); // sound without SDL
std::string fallbackFont();
}
