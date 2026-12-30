// Plays each file for longer than it lasts. The last one is damaged and must be silent.
#include "../source/clip.hpp"
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#undef main
int main(int c, char** v) {
    clip::start(); music::start(); music::level(.5f); bool good = true;
    for (int f = 1; f < c; f++) {
        music::play(v[f]); long gaps = 0; double e = 0; std::vector<short> b(2048);
        for (int i = 0; i < 5600; i++) { std::fill(b.begin(), b.end(), 0); music::mix(b.data(), 1024); SDL_Delay(i < 60 ? 20 : 1); int m = 0; for (short s : b) m = std::max(m, abs(s)); gaps += i > 60 && !m; if (i > 200) e += m; }
        bool bad = f == c - 1, ok = bad ? music::state() == 2 && e == 0 : music::state() == 1 && gaps < 3 && e > 1000; if (!ok) printf("%s: state %d, %ld gaps, level %.0f\n", v[f], music::state(), gaps, e); good &= ok;
    }
    if (c > 2) { std::vector<short> b(2048); auto run = [&](int n) { for (int i = 0; i < n && music::state() != 3; i++) { music::mix(b.data(), 1024); SDL_Delay(i < 40 ? 20 : 1); } }; music::play(v[1], false); run(60000); if (music::state() != 3) { printf("a song without a loop is never played to its end\n"); good = false; } music::play(v[1], true); run(6000); if (music::state() != 1) { printf("the loop ended\n"); good = false; } } // once, then the same song again and again
    music::play(""); SDL_Delay(600); good &= music::state() == 0; music::stop(); clip::stop(); return good ? 0 : 1;
}
