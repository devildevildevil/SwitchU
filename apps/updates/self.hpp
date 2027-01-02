#pragma once
// swiiSU's own updates. Every version is a release on its GitHub page with a list of files (update.json): path, size and SHA-256.
// Only files that differ are fetched. All of them are checked first, then they change places together, and the old ones are kept.
#include "job.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace self {
struct File { std::string path, asset, sha, url; int64_t size = 0; };
struct Edition { std::string name, tag, date, notes; int build = 0; std::vector<File> files; bool known() const { return !files.empty(); } };
extern const char* kRepo; extern const char* kNoKey;      // kNoKey: the page is private and no key, or a wrong one, was given
std::string key(); bool setKey(const std::string& k); bool looksRight(const std::string& k); // a key that may only read this one project; kept on the SD card
std::string latest(Edition& e, Job* j);                   // "" or a message
bool parse(const std::string& list, Edition& e);
std::vector<size_t> differing(const Edition& e, Job* j);  // files that are missing or not the same
std::string install(const Edition& e, const std::vector<size_t>& which, Job& j, bool& restart);
bool canUndo(); std::string undo(bool* off); // off: the HOME Menu had to be turned off for it
void recover();                                           // the console went off while files changed places: finish it
void finish(const std::string& own);                      // a running app can't replace itself: done after it has closed
}
