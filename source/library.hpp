#pragma once
#include "platform.hpp"
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

enum class Kind { Title, Homebrew, Rom, System, Collection, Action };
struct Entry {
    Kind kind = Kind::Action;
    std::string id, name, sub, path, art, desc, sys, icon;
    std::string cover, hero, logo, clip; // the user's own media, if any
    std::string packIcon, packTitle;     // consoles: pictures from the Starter Pack, if installed
    uint64_t tid = 0, last = 0, first = 0; int minutes = 0, opens = 0; bool bare = false; // bare: a homebrew app without a picture of its own
};
struct SystemDef { const char *id, *name, *tag, *icon; uint32_t c0, c1; const char *dirs, *exts, *cores; };
extern const std::vector<SystemDef> kSystems;
const SystemDef* sysDef(const std::string& id);

struct Slot { std::string ref; int x, y, w, h; std::string art; int zoom = 100, px = 50, py = -1, look = 0; std::string opt; int turn = 0, flip = 0, filter = 0, amount = 5; /* 0 none, 1 blur, 2 pixels; amount 1 to 10 */ void plain() { zoom = 100; px = 50; py = -1; turn = flip = 0; } }; // turn: degrees, -90 to 90; flip: 1 left and right, 2 top and bottom
// // opt: choices of a widget, such as the clock's style // look: 0 automatic, 1 fill with the cover, 2 whole cover, 3 wide picture // picture zoom %, position % (-1: automatic)
struct Group { std::string name; std::vector<std::string> ids; };
struct Media { std::string f[4]; }; // cover, hero, logo, clip
// // art: a picture chosen for this tile, if any
const int HOME_COLS = 7, HOME_ROWS = 3; // per page; x keeps counting across pages, so page = x / HOME_COLS
struct Store { // what the user has chosen; saved as a small text file
    std::vector<Slot> slots; // Home: anything, anywhere, in several sizes
    std::vector<std::pair<std::string, uint64_t>> recent;
    std::map<std::string, std::string> emu, frame; // frame: "plain" for items without a console-colored frame
    std::map<std::string, int> minutes; std::string openId; uint64_t openAt = 0; // play time of apps swiiSU started
    std::map<std::string, std::string> desc; std::set<std::string> bare; std::vector<std::string> added; int fxVol = 7, look = 0; std::string bio, handle; int face = 0, social = -1, groupView = 0, haptic = 1, padIcons = 0; std::vector<std::string> order; std::set<std::string> loose; std::map<std::string, std::string> gifFace; /* order: the last tab; loose: collections that leave their last row as it is; gifFace: users with a moving picture */ /* face: 0 round, 1 soft corners, 2 square; social and handle: one profile elsewhere; groupView: 0 as the library, 1 grid, 2 carousel, 3 list */ // look: 0 as light says, 2 the 3dee theme // desc: written by the user; bare: collections without a plate behind the name; added: songs from the PC, oldest first
    std::set<std::string> later; /* Switch titles the user sorts behind the games */ std::vector<Group> groups; bool fresh = true, frames = true, carousel = true, clips = true;
    std::string music; int musicVol = 5; bool hd = true; // music: "" automatic, "off", "@Name" built in, or a file
    bool light = true, sound = true, homePanel = false, slow = false; int bg = 1, fx = 0, accent = 0, cols = 6;
    void load(); void save() const;
    bool pinned(const std::string& id) const;
    int at(int x, int y) const; bool isFree(int x, int y, int w, int h, int skip = -1) const;
    void add(const std::string& ref, int w, int h); void remove(const std::string& ref); void place(int i, int x, int y, int w, int h);
    void played(const std::string& id, uint64_t now);
};
struct Library {
    std::vector<Entry> titles, homebrew, roms, actions, groups;
    std::unordered_map<std::string, Media> media;       // by media folder name
    std::unordered_map<std::string, std::string> face; // console or collection id -> game whose picture it borrows
    std::unordered_map<std::string, Entry> byId;
    bool dark = false;
    void index(const Store& st);
    std::vector<Entry> groupOf(const Store& st, const std::string& id) const;
    std::vector<Entry> systems() const;
    std::vector<Entry> romsOf(const std::string& sys) const;
    std::vector<Entry> search(const std::string& q) const;
    const Entry* find(const std::string& id) const;
};
struct Emu { std::string label, path; };
std::vector<Emu> emulatorsFor(const SystemDef& s, const Library& l);
std::vector<std::string> pictures(), drawings(); // drawings: moving pictures shared from flipSU
extern const char* kCustom; std::vector<std::string> customFiles(bool sound); std::string kindOf(const std::string& file); // the user's own folder on the SD card
std::vector<std::string> songs(); std::string songFile(const std::string& choice), songName(const std::string& choice); // background music: built in, then the user's own files
bool scanAll(Library& l); // false: the SD card stopped answering, keep the old library
void scanFixed(Library& l);
void scanRoms(Library& l);
void startSaves(); void putLater(const std::string& path, const std::string& text); void flushSaves(); void stopSaves(); bool saveFailed();
void adoptOldName(), oldNameAgain(); bool wentBack(); extern const char* kDrawings; void moveDrawings(), drawingsBack(); /* what flipSU makes lives in the user's own folder */ void modern(std::string& s); std::string formerly(const std::string& path); /* the same file under its old name, if that is on the card */ extern const char* kAdded; std::string addSong(Store& st, const std::string& file);
void note(const std::string& s); int runJob(void* job); /* the thread of a Job: whatever goes wrong inside becomes a message */ double startedAt(); // log.txt
extern char lastStep[64]; void step(const char* s); // what the picture worker is doing, written to the log if the app crashes
int crashes(); void healthy(); // starts in a row that ended in a crash; healthy() resets the count
void frameColors(const std::string& sys, uint32_t& a, uint32_t& b); // "" for Switch games, "homebrew", or a console
bool loadRomCache(Library& l);
void saveRomCache(const Library& l); void loadNames(Library& l); void saveNames(const Library& l);
// swiiSU in the place of the Homebrew Menu. Reversible: the original is kept and put back.
extern const char *kSelf, *kMenu, *kKept;
bool isMain(); bool menuLost();
std::string setMain(bool on); // "" on success, otherwise what to tell the user (nothing was changed)
bool homeReady(); bool homeTool(const std::string& path); bool homeOn(); void renewHome(); bool homeTooNewForOld(); enum class Lost { No, Back, Ask }; Lost homeLost(); void homeGiveUp(); std::string setHome(bool on); // swiiSU as the real HOME Menu; takes effect after a restart
bool copyChecked(const std::string& from, const std::string& to);
void refreshMain();           // after an update, brings the installed copy up to date
struct Item { std::string name; bool dir; };
std::vector<Item> listDir(const std::string& p); // everything except names starting with a dot
bool makeDirs(const std::string& p); bool mkdirOne(const std::string& p);
bool writeFile(const std::string& p, const std::vector<uint8_t>& b);
bool writeSafe(const std::string& p, const std::string& s);
std::string mediaKey(const std::string& id);
bool setMedia(const std::string& id, int slot, const std::vector<uint8_t>& b, const std::string& ext); // empty data removes it
void scanMedia(Library& l); Media mediaOf(const std::string& id);
std::vector<std::string> soundFiles();
std::vector<std::string> backups(); std::string makeBackup(); bool restoreBackup(const std::string& name); void autoBackup();
bool nroIcon(const std::string& path, std::vector<uint8_t>& out);
bool readFile(const std::string& path, std::vector<uint8_t>& out);
bool exists(const std::string& path);
