// The format of Flipnotchu: save and load, damaged files, a hand-made file in the old handheld format, and the moving picture.
#include "../apps/flipnotchu/note.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace fn; static int bad = 0; static void need(bool ok, const char* w) { if (!ok) { printf("FAIL %s\n", w); bad++; } }
int main(int argc, char** argv) {
    srand(7); Note n; n.name = "Test"; n.author = "Me"; n.speed = 8; n.loop = false; n.song = "/a.mp3"; n.kind[2] = -1; n.own[2] = {1, -2, 3}; n.tune = {5, 6};
    for (int k = 0; k < 5; k++) { Bytes d(N); int c = 0; for (auto& v : d) { if (rand() % 9 == 0) c = rand() % COLORS; v = uint8_t(c); } Page p = blank(k & 1); p.l[k % 2] = pack(d.data(), N); p.sounds = uint8_t(k); Bytes e(N); need(unpack(p.l[k % 2], e.data(), N) && e == d, "packing a page"); n.pages.push_back(p); }
    Bytes f = write(n); Note m; need(read(f, m) && m.pages == n.pages && m.name == n.name && m.author == n.author && m.speed == 8 && !m.loop && m.song == n.song && m.kind[2] == -1 && m.own[2] == n.own[2] && m.tune == n.tune, "save and load"); int c = 0; need(peek(f, m, c) && c == 5 && m.pages.size() == 1, "the first page only");
    for (size_t i = 0; i < f.size(); i += 1 + i / 50) { Bytes g(f.begin(), f.begin() + i); need(!read(g, m), "a cut file was accepted"); }
    for (int i = 0; i < 400; i++) { Bytes g = f; for (int k = 0; k < 4; k++) g[size_t(rand()) % g.size()] = uint8_t(rand()); if (read(g, m)) for (auto& p : m.pages) { static uint32_t o[N]; paint(p, o); } }
    Bytes o(0x6A0, 0); memcpy(o.data(), "PARA", 4); o[12] = 1; o[0x14 + 0x2C] = 'A'; Bytes a = {8, 0, 0, 0, 0, 0, 2, 0}, fr; // two pages, playing again and again
    auto types = [&](int kind) { for (int l = 0; l < 2; l++) for (int y = 0; y < H; y += 4) fr.push_back(!l && y == 8 ? uint8_t(kind << 4) : 0); }; fr.push_back(0x80 | 1 | 2 << 1 | 3 << 3); types(3); fr.push_back(0x0F); for (int i = 1; i < 32; i++) fr.push_back(0); size_t second = fr.size(); fr.push_back(1 | 2 << 1 | 3 << 3); types(1); for (int v : {0x80, 0, 0, 0, 0x3C}) fr.push_back(uint8_t(v));
    for (size_t v : {size_t(0), second}) for (int i = 0; i < 4; i++) a.push_back(uint8_t(v >> 8 * i)); a.insert(a.end(), fr.begin(), fr.end()); while (a.size() % 4) a.push_back(0); for (int i = 0; i < 4; i++) o[4 + i] = uint8_t(a.size() >> 8 * i); o.insert(o.end(), a.begin(), a.end()); for (int v : {1, 4, 0, 0}) o.push_back(uint8_t(v)); size_t h = o.size(); o.resize(h + 32); o[h + 16] = o[h + 17] = 2;
    Note q; need(readOld(o, q), "the old file did not open"); if (q.pages.size() == 2) { Bytes d(N); auto row = [&](int p) { unpack(q.pages[p].l[0], d.data(), N); int v = 0; for (int x = 0; x < 8; x++) v |= (d[10 * W + x] == 2) << x; return v; }; need(row(0) == 0x0F, "a whole page"); need(row(1) == 0x33, "a page that only holds the change"); need(q.author == "A" && q.speed == 6 && q.loop && q.pages[0].sounds == 1 && q.pages[1].sounds == 4 && !q.pages[0].dark, "speed, sounds or paper"); } else need(false, "pages");
    for (int i = 0; i < 600; i++) { Bytes g = o; for (int k = 0; k < 5; k++) g[size_t(rand()) % g.size()] = uint8_t(rand()); if (i & 1) g.resize(size_t(rand()) % g.size()); readOld(g, m); }
    if (argc > 1) { Bytes g = gif(n, 2); FILE* w = fopen(argv[1], "wb"); fwrite(g.data(), 1, g.size(), w); fclose(w); } if (!bad) puts("all passed"); return bad != 0;
}
