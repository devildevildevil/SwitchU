#pragma once
// Boost as the interface sees it: turning it on and off, a choice per game, what it does right now, and which games need it.
#include "boost_core.hpp"
#include "library.hpp"
namespace boost {
extern const char* kApp; extern const char* kPart; // the app Boostchu, and the background part
bool installed(); bool rival(); std::string stopRival(); // sys-clk also sets speeds: only one of the two may run
Config config();
std::string turn(Mode m);                       // Off, Fast or Saver, for everything. "" or a message
bool keeps(); std::string keep(bool on);        // still on after a restart
int choice(const std::string& id); void choose(const std::string& id, int mode); // one game's own mode, -1 follows the general one
void prepare(const Entry& e, uint64_t tid, int once = -1); // just before a game opens; tid: the title that will run, 0 when unknown; once: only for this time
State state(); bool alive();
void settle();                                  // once when SwitchU starts: notes when the console went off in the middle
void leaving();                                 // before a restart or power off from the menu
bool news(State& s);                            // it turned itself off, and the user hasn't been told yet
void told();
struct Live { bool ok = false; float soc = 0, pcb = 0, skin = 0; Clock now; Power power = Handheld; bool newer = false; int battery = 100; };
Live live();                                    // slow: a few times a second at most, not in every frame
const char* name(int mode); const char* place(Power p);
// Which games need it. level: 0 nothing to say, 1 better with Boost, 2 needs Boost. steady: how it runs even with Boost, 1 to 4
struct Need { int level = 0, steady = 0; const char* why = ""; bool itself = false; }; // itself: this emulator raises the speed on its own
Need need(const Entry& e, const std::string& emulator); const char* steadiness(int s);
}
