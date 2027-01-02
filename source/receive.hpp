#pragma once
#include "job.hpp"
#include <string>
// Takes one song from a PC on the same network: a small page opens in the PC's browser, and the chosen MP3 arrives here. Only while the window on the console is open,
// only at the address shown there, and nothing but music is accepted.
namespace receive { std::string song(const std::string& ip, const std::string& folder, std::string& file, Job& j); std::string key(const std::string& ip, std::string& out, Job& j); // the same way, a key for GitHub pasted on the PC
std::string text(const std::string& ip, const std::string& page, std::string& out, Job& j); // the same way, with a page of the app's own that sends one short text
} // "" on success; `file` is where it was stored
