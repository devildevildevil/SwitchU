// Small checks of single parts. Each line printed is "<id> ok" or "<id> FAIL <why>".
#include "../source/art.hpp"
#include "../source/gfx.hpp"
#include "../source/library.hpp"
#include "../source/pack.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#undef main
static void say(const char* id, bool ok, const std::string& why = "") { printf("%s %s %s\n", id, ok ? "ok" : "FAIL", ok ? "" : why.c_str()); }
static std::vector<uint8_t> grab() { std::vector<uint8_t> p(1280 * 720 * 4); SDL_RenderReadPixels(gfx::ren, nullptr, SDL_PIXELFORMAT_ABGR8888, p.data(), 1280 * 4); return p; }
static void wipe() { SDL_SetRenderDrawColor(gfx::ren, 0, 0, 0, 255); SDL_RenderClear(gfx::ren); }
int main(int c, char** v) {
    std::string root = v[1]; SDL_Init(SDL_INIT_VIDEO); SDL_Window* w = SDL_CreateWindow("t", 0, 0, 1280, 720, SDL_WINDOW_HIDDEN); if (!gfx::init(w, 1280, root + "/romfs", "")) return 1;
    { // rounding in the picture coordinates must never make a tile disappear
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_ABGR8888); SDL_FillRect(s, nullptr, 0xFFFFFFFF); SDL_Texture* t = SDL_CreateTextureFromSurface(gfx::ren, s); bool all = true;
        for (int i = 0; i < 40; i++) { wipe(); float e = (i % 5 - 2) * .00001f; Rect r{100 + i * 7.31f, 90 + i * 3.17f, 304.7f - i, 303.9f}; gfx::texRound(t, r, 18, 1, 0 - e, 0 - e, 1 + e, 1 + e); auto p = grab(); size_t at = (size_t(r.y + r.h / 2) * 1280 + size_t(r.x + r.w / 2)) * 4; all &= p[at] > 200; } say("E01", all, "a rounded picture was not drawn");
    }
    { // the dot of a small "i" must stay apart from its stem
        std::string bad; for (int size : {14, 15, 16, 17, 19, 21, 22}) for (bool b : {false, true}) { wipe(); gfx::text("i", 200, 200, size, {255, 255, 255, 255}, b); auto p = grab(); int state = 0; for (int y = 170; y < 230; y++) { int m = 0; for (int x = 195; x < 225; x++) m = std::max(m, (int)p[(y * 1280 + x) * 4]); if (state == 0 && m > 110) state = 1; else if (state == 1 && m < 110) state = 2; else if (state == 2 && m > 110) state = 3; } if (state != 3) bad += " " + std::to_string(size) + (b ? "b" : ""); } say("E07", bad.empty(), "dot merged at sizes" + bad);
    }
    { // names on System tiles fit in two lines
        std::string bad; for (int i = 3; i < c; i++) for (float t : {130.f, 146.f, 173.f}) { float k = (t - 6) / 136; for (auto& l : gfx::wrap(v[i], std::round(15 * k), true, t - 14, 2)) if (l.find("…") != std::string::npos) bad += std::string(" [") + v[i] + "]"; } say("E08", bad.empty(), "cut off:" + bad);
    }
    { // a damaged Starter Pack is always refused, a good one is unpacked exactly
        std::vector<uint8_t> z, b; int n = 0; readFile(v[2], z); bool good = pack::install(z, nullptr, n).empty() && n == 3; int slipped = 0; srand(4);
        for (int i = 0; i < 200; i++) { b = z; if (i % 4 == 0) b.resize(rand() % z.size()); else if (i % 4 == 1) for (int k = 0; k < 40; k++) b[rand() % b.size()] ^= 1 << rand() % 8; else if (i % 4 == 2) for (int k = 0; k < 30; k++) b[b.size() - 1 - rand() % 300] = uint8_t(rand()); else b.assign(500 + i, uint8_t(rand())); if (b != z && pack::install(b, nullptr, n).empty()) slipped++; }
        good = good && pack::install(z, nullptr, n).empty(); say("E11", good && slipped == 0, good ? std::to_string(slipped) + " damaged files accepted" : "a good file was refused");
    }
    gfx::quit(); return 0;
}
