#pragma once
// Which buttons a controller really has. The console calls everything that is not from Nintendo a Pro Controller, so its maker decides.
#include <algorithm>
#include <cstdint>
#include <string>
// 5: DualSense, 4: other PlayStation, 0: anything else, -1: these facts are not enough
inline int padKind(uint16_t vid, uint16_t pid, std::string name) {
    if (vid == 0x054C) return pid == 0x0CE6 || pid == 0x0DF2 || pid == 0x0E5F ? 5 : 4;
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return char(c >= 'A' && c <= 'Z' ? c + 32 : c); }); auto has = [&](const char* s) { return name.find(s) != std::string::npos; };
    if (has("dualsense") || has("ps5")) return 5; if (name == "wireless controller" || has("dualshock") || has("playstation") || has("ps4") || has("ps3")) return 4; // copies use other makers, but keep the name
    return vid ? 0 : -1;
}
