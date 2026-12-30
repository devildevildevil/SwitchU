#pragma once
#include "job.hpp"
#include <string>
#include <vector>
// iiSU's Starter Pack of console icons. It is never bundled: the user downloads it (or puts the zip on the SD card)
// and only the pictures for consoles SwitchU knows are unpacked to /config/switchu/platforms.
namespace pack {
extern const char* kUrl;
void look();                                             // notes which pictures are there
bool ready();
std::string icon(const std::string& sys, bool dark);     // path on the SD card, or ""
std::string title(const std::string& sys);
std::string zipOnCard();                                 // a Starter Pack zip the user put on the SD card
std::string install(const std::vector<uint8_t>& zip, Job* j, int& added); // "" or a message
std::string installFile(const std::string& zip, Job* j, int& added); // the same from a file, with little memory
void remove();
// Any zip: want() chooses entries, take() gets their contents and may stop with a message.
std::string unzip(const std::vector<uint8_t>& zip, const std::function<bool(const std::string&, size_t)>& want, const std::function<std::string(const std::string&, std::vector<uint8_t>&)>& take, Job* j);
}
