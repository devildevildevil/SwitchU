#pragma once
// A flipnote: pages of 256 x 192 dots in two layers, sound effects per page, and music.
#include <cstdint>
#include <string>
#include <vector>
namespace fn {
const int W = 256, H = 192, N = W * H, COLORS = 9, TRACKS = 4, MAX = 999; const float FPS[9] = {0, .5f, 1, 2, 4, 6, 12, 20, 30};
typedef std::vector<uint8_t> Bytes; typedef std::vector<int16_t> Pcm;
Bytes pack(const uint8_t* dots, size_t n); bool unpack(const Bytes& b, uint8_t* dots, size_t n);
struct Page { Bytes l[2]; bool dark = false; uint8_t sounds = 0; bool operator==(const Page& o) const { return l[0] == o.l[0] && l[1] == o.l[1] && dark == o.dark && sounds == o.sounds; } }; // l[0] lies on top
Page blank(bool dark = false);
struct Note {
    std::string name = "Flipnote", author; std::vector<Page> pages; int speed = 6; bool loop = true; int kind[TRACKS] = {0, 1, 2, 3}; // kind: a built-in sound, or -1 for the one it came with
    Pcm own[TRACKS], tune; int rate = 8192; float tuneFps = 12; std::string song;                                                      // tune: music that came with an old flipnote, recorded at tuneFps
};
uint32_t color(int c, bool dark); // 0xRRGGBB; 0 is the paper
void paint(const Page& p, uint32_t* rgba, int step = 1);
Bytes write(const Note& n); bool read(const Bytes& b, Note& n); bool peek(const Bytes& b, Note& n, int& pages); // peek: the name and the first page only
bool readOld(const Bytes& ppm, Note& n);                                                                             // .ppm files of the old handheld app
Bytes gif(const Note& n, int scale);
}
