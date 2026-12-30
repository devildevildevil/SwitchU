#pragma once
#include "job.hpp"
#include "platform.hpp"
// Save transfer between the systems on one console (sysMMC, which the original firmware also uses, and any emuMMC).
// A running system can only reach its own saves, so copies meet on the SD card: back up on one side, bring in on the other.
struct SaveFile { std::string path; uint32_t crc = 0; int64_t size = 0; bool dir = false; };
struct SaveCopy { std::string dir, tid, title, nand, nandName, uid, user; bool device = false, safety = false; uint64_t time = 0; int64_t bytes = 0; std::vector<SaveFile> files; };
namespace saves {
std::vector<SaveCopy> copies();                                   // everything stored on the SD card, newest first
std::string backup(const SaveInfo& s, Job& j, bool safety, SaveCopy* out);
std::string restore(const SaveCopy& c, const SaveInfo& target, Job& j); // makes a safety copy, writes, reads back; undoes itself on failure
bool matches(const SaveCopy& c, const SaveInfo& s);               // same contents already?
std::vector<SaveFile> look(const SaveInfo& s, std::string& err);
void remove(const SaveCopy& c);
std::string human(int64_t bytes);
}
