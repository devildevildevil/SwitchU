#pragma once
// Wi-Fi, battery and clock at the top right. All three are as tall as the clock, with the same space between them.
#include "gfx.hpp"
#include "platform.hpp"
#include <algorithm>
#include <ctime>
namespace top {
static constexpr float RIGHT = 1256, SIZE = 21, GAP = 18, BODY = 32, TALL = 18, ICON = 30; // the Wi-Fi picture fills 80 x 60 of its 96
inline std::string clock() { if (getenv("SWU_SCRIPT")) return "20:21"; char b[16]; time_t n = ::time(nullptr); strftime(b, sizeof b, "%H:%M", localtime(&n)); return b; }
inline float width(const Status& s, int show = 7) { float w = 0; if (show & 1) w += gfx::textW(clock(), SIZE, true) + GAP; if (show & 2) w += BODY + 4 + 8 + gfx::textW(std::to_string(s.battery) + "%", SIZE, true) + GAP; if (show & 4) w += ICON * 80 / 96 + GAP; return w - GAP; } // show: 1 clock, 2 battery, 4 Wi-Fi
inline void draw(const Status& s, Col text, int show = 7) {
    float r = RIGHT; if (show & 1) r -= gfx::text(clock(), r, 45, SIZE, text, true, gfx::R) + GAP; if (show & 2) { Rect b{r - 4 - BODY, 45 - TALL / 2, BODY, TALL}; gfx::ring(b, 5.5f, 2, text); gfx::rr({r - 3, 45 - 3.5f, 3, 7}, 1.5f, text);
    gfx::rr({b.x + 4, b.y + 4, std::max(3.f, (BODY - 8) * s.battery / 100.f), TALL - 8}, 2.2f, s.battery <= 15 && !s.charging ? rgb(0xE5484D) : s.charging ? rgb(0x35B36B) : text); r = b.x - 8; r -= gfx::text(std::to_string(s.battery) + "%", r, 45, SIZE, text, true, gfx::R) + GAP; }
    if (show & 4) gfx::icon(s.airplane ? "plane" : "wifi" + std::to_string(std::clamp(s.wifi, 0, 3)), r - ICON * 40 / 96, s.airplane ? 45 : 44, ICON, fade(text, s.airplane || s.wifi >= 0 ? 1 : .35f)); }
}
