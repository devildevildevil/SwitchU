#pragma once
#include "library.hpp"
// What was opened, when, and for how long. The console keeps this for Switch games; for everything else SwitchU writes one line per start and per stop.
namespace activity {
struct Play { std::string id; uint64_t at; int secs; bool start; };              // start: something was opened; secs: time spent, once known
struct Zero { uint64_t at = 0; int minutes = 0, opens = 0; };                     // the numbers at the moment they were set back; everything after counts from there
struct Stats { int minutes = 0, opens = 0; uint64_t first = 0, last = 0; };
const std::map<std::string, Zero>& zeros(bool again = false); bool reset(const Entry& e, uint64_t now); // e: with its numbers as shown right now
void opened(const std::string& id, uint64_t now); void spent(const std::string& id, uint64_t from, int secs);
std::vector<Play> own(); std::map<std::string, Stats> totals(const std::vector<Play>& v);
void apply(Entry& e, const std::map<std::string, Stats>& mine);                   // fills in the counts, minus what was set back
int dayOf(uint64_t t); std::string date(uint64_t t); // local days since 1970; "12 of March, 2026"
}
