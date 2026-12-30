// Every picture of a GIF, then the first one again; then the same file with bytes changed or missing.
#include "gif.hpp"
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv) {
    if (argc < 3) return 2; FILE* f = fopen(argv[1], "rb"); std::vector<uint8_t> d; int c; while ((c = fgetc(f)) != EOF) d.push_back(uint8_t(c)); fclose(f); Gif g; if (!g.open(d)) { puts("not opened"); return 1; } auto first = g.px; f = fopen(argv[2], "wb"); int n = 0; do { fwrite(g.px.data(), 4, g.px.size(), f); if (!g.next() || ++n > 50) return 3; } while (n < 6 || g.px != first); fwrite(g.px.data(), 4, g.px.size(), f); fclose(f);
    srand(4); for (int i = 0; i < 3000; i++) { auto x = d; for (int k = rand() % 6; k >= 0; k--) x[size_t(rand()) % x.size()] = uint8_t(rand()); if (i % 3 == 0) x.resize(size_t(rand()) % x.size()); Gif h; if (h.open(x)) for (int k = 0; k < 12 && h.next(); k++) {} } return 0;
}
