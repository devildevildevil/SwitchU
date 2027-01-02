#pragma once
// What belongs to the system on the SD card. Apps of ours that change files of the user ask here first. Paths start at the root of the card: "/custom/a.png".
#include <string>
namespace guard {
std::string owner(const std::string& path);   // whose it is, for the user: "Atmosphère", "the console". "" when the file belongs to the user
std::string holds(const std::string& path);   // the folder is the user's, but something of the system lies in it: it can't be deleted, moved or renamed as a whole
inline bool change(const std::string& path) { return owner(path).empty() && holds(path).empty(); } // delete, rename, move away
inline bool put(const std::string& dir) { return dir == "/" || dir.empty() || owner(dir).empty(); } // put something new into this folder
std::string tidy(const std::string& path);    // one slash between names, none at the end, no "." and ".."; "" for what climbs out of the card
long long room(const std::string& root);      // free bytes of the card, -1 when it does not say
}
