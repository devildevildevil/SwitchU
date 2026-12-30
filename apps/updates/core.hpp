#pragma once
// Finds new versions at each project's own GitHub page, checks what was downloaded, and can always put the old files back.
#include "job.hpp"
#include <cstdint>
#include <string>
#include <vector>
struct Project { const char *id, *name, *what, *repo, *check, *starts, *ends, *into; }; // check: file that shows it is installed; starts/ends: the right download; into: where a single file goes, "" for a zip
extern const std::vector<Project> kItems;
struct Release { std::string tag, date, owner, file, url, sha; int64_t size = 0; std::string error; };
enum State { Unknown, Fresh, Outdated, Missing };
namespace up {
std::string where(const Project& i);                              // the installed file, "" when it isn't there
std::string installed(const Project& i);                          // its version, "" when it doesn't say
State state(const Project& i, const Release& r);
bool parse(const std::string& json, const Project& i, Release& r); std::string latest(const Project& i, Release& r, Job* j);
void remember(const std::vector<Release>& v); bool recall(std::vector<Release>& v); // for an hour: GitHub allows 60 questions an hour
bool trusted(const Project& i, const Release& r); void trust(const Release& r, const Project& i); // the project has a new owner: the user decides
std::string install(const Project& i, const Release& r, Job& j, bool& restart); std::string apply(const Project& i, const Release& r, const std::vector<uint8_t>& b, Job* j, bool& restart);
bool canUndo(const Project& i); std::string undo(const Project& i);
std::string sha256(const std::vector<uint8_t>& b); std::string atmosphere();
}
