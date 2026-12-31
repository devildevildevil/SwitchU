#pragma once
#include "library.hpp"
#include <functional>
// Full-screen lists made of cards or picture tiles. Saves, achievements, media, the app drawer and setup all use this.
struct Card { std::string title, sub, note, value; Entry pic; std::string url, file, icon; float prog = -1; bool mark = false, dim = false; std::function<void()> go; std::string id; std::function<void(int)> step; }; // step: left and right change it
struct Key { const char* k; uint32_t b; std::string label; std::function<void()> go; };
struct Page {
    std::string key, title, sub, none; std::vector<Card> cards; int cols = 2, focus = 0; float scroll = 0, h = 100, t = 0; bool tiles = false, wide = false;
    std::vector<Key> keys; std::vector<std::string> tabs; int at = 0; std::function<void(int)> onTab; std::function<Page()> make; std::function<void()> back;
};
