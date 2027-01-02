#pragma once
// Looks through the memory of the game that is open, on the console itself. No lists and no internet.
#include "job.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace ce {
struct Region { uint64_t base, size; int kind; };                  // 0: the program's own data, 1: heap
struct Game { uint64_t tid = 0, pid = 0, main = 0, mainSize = 0; std::string build; };
enum Kind : uint8_t { I32, F32, F64, I16, I8 }; const char* kindName(Kind k); int width(Kind k);
struct Hit { uint64_t at; uint64_t val; Kind kind; };
enum Cmp { Equal, Changed, Same, More, Less };
struct Chain { uint64_t base = 0; std::vector<uint32_t> off; };   // main + base -> + off[0] -> ... the last one is added, not followed
struct Cheat { std::string name; std::vector<uint32_t> ops; bool master = false; };
struct Live { uint32_t id; std::string name; bool on; };
std::string attach(Game& g); void detach();                        // "" or what to tell the user
std::vector<Region> regions();
bool rd(uint64_t at, void* to, size_t n); bool wr(uint64_t at, const void* from, size_t n);
std::string text(const Hit& h); std::string shown(uint64_t bits, Kind k); uint64_t bits(double v, Kind k); double number(uint64_t bits, Kind k);
bool write(const Hit& h, double v); bool freeze(const Hit& h, bool on); bool frozen(uint64_t at); // stays until the game is closed
std::vector<Live> live(); bool toggle(uint32_t id); bool add(const Cheat& c, bool on, uint32_t* id = nullptr);
// The search survives closing this app: you go back to the game between the steps.
struct Search {
    std::vector<Hit> hits; uint64_t count = 0; bool unknown = false, active = false; int steps = 0; std::string label; std::vector<int> test; std::vector<uint64_t> before; // test: which results are being tried right now
    std::string first(double v, bool small, Job& j); std::string firstUnknown(Job& j); std::string next(Cmp c, double v, Job& j);
    void save(const Game& g) const; bool load(const Game& g); void clear();
};
std::vector<Chain> pointers(uint64_t at, Job& j); bool follow(const Chain& c, uint64_t& at); // ways to find a value again after a restart
Cheat make(const std::string& name, const Chain& c, Kind k, uint64_t bits);
std::string filePath(const Game& g, const std::string& build = ""); std::vector<Cheat> parse(const std::string& s); std::string keep(const Game& g, const Cheat& c); std::string print(const Cheat& c);
struct Old { std::string build; std::vector<Cheat> cheats; }; std::vector<Old> others(const Game& g);
struct Moved { Cheat cheat; int64_t shift; }; std::string adapt(const std::vector<Cheat>& in, std::vector<Moved>& out, int& code, Job& j); // cheats of another version, moved to where this version keeps the same data
std::string adaptCode(const std::vector<Cheat>& build, std::vector<Moved>& out, Job& j); // cheats that change the program: moved only when the original instructions are known and stand in exactly one place here
std::vector<Old> database(const std::string& json);                // the online list of one game: every version somebody made cheats for
int store(const Game& g, const std::vector<Cheat>& v); void remember(const Game& g); // saves them switched off, within the limits of Atmosphere's reader; keeps what is on and off
#ifndef __SWITCH__
struct Fake { std::vector<uint8_t> data, heap, code; uint64_t main = 0x7100000000, dataAt = 0x7100200000, heapAt = 0x4000000000; }; Fake& fake();
#endif
}
