#pragma once
#include "job.hpp"
#include <functional>
#include <string>
// Unpacks a zip that lies on the SD card straight to other files on it. Memory use stays under 200 KB however large the files are.
namespace unzip {
// want() answers where a file goes, or "" to leave it out. Returns "" or a message. Every file is checked and only then gets its real name.
std::string run(const std::string& zip, const std::function<std::string(const std::string& name, uint32_t size)>& want, Job* j, int* files = nullptr);
struct Sha { uint32_t h[8]; uint8_t b[64]; uint64_t n = 0; Sha(); void add(const uint8_t* p, size_t k); std::string end(); private: void block(const uint8_t* p); };
}
