#pragma once
// TICO, a separate emulation launcher by ticohq. SwitchU never bundles it: everything comes from the project's own GitHub pages, at the user's request.
// Its emulators are packages in /tico/modules; SwitchU reads their module.json and can start games with them.
#include "job.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace tico {
struct Pack { const char *id, *name, *repo, *what, *systems; const char* note; }; // systems: SwitchU's ids
extern const std::vector<Pack> kPacks;  // the emulators the project publishes
struct System { std::string slug, sys; }; // TICO's name for a console, and ours
struct Module { std::string id, name, nro, launch; std::vector<System> systems; };
const std::vector<Module>& modules(bool again = false); // what is on the SD card
std::string app();                       // tico.nro, "" when it isn't installed
bool owns(const std::string& nro);       // this app is one of its emulators
std::string args(const std::string& nro, const std::string& sys, const std::string& rom, const std::string& title); // the whole command line, as module.json asks for it
struct Release { std::string tag, url, sha, file; int64_t size = 0; };
std::string latest(const std::string& repo, bool launcher, Release& r, Job* j);
std::string version(const std::string& id);              // what tico-nect installed; "" when it came another way
std::string install(const std::string& id, const Release& r, Job* j); // id "" is the launcher itself
bool removePack(const std::string& id);                  // saves, settings and games stay
}
