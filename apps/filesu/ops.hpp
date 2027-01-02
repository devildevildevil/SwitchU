#pragma once
// What fileSU does to files. Paths are full ones, and every change asks guard first, for every single file.
#include "job.hpp"
#include <string>
#include <vector>
namespace ops {
struct File { std::string name; bool dir = false; long long size = -1, time = 0; };
struct Sum { long long bytes = 0; int files = 0, dirs = 0; bool all = true; };
bool list(const std::string& dir, std::vector<File>& v);                 // everything, also hidden names; folders first. false: it can't be read
void look(const std::string& path, File& f);                             // size and time of one
Sum sum(const std::string& path, Job* j = nullptr);
std::string erase(const std::string& card, const std::string& path, Job& j);                          // path starts at the root of the card
std::string move(const std::string& card, const std::string& path, const std::string& dir, std::string* to = nullptr);
std::string rename(const std::string& card, const std::string& path, const std::string& name);
std::string copy(const std::string& from, const std::string& card, const std::string& dir, Job& j);   // from: a full path, also from the console's own memory
std::string newFolder(const std::string& card, const std::string& dir, const std::string& name);
std::string wrongName(const std::string& n);                             // "" or why the card can't keep such a name
std::string human(long long bytes);
std::string free(const std::string& dir, const std::string& name);       // the name, or the name with a number when it is taken
}
