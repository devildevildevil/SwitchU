#pragma once
#include "library.hpp"
#include <SDL2/SDL.h>
// Loads pictures on a worker thread. Small ready-made copies are kept on the SD card, so the second time is quick.
struct Art { SDL_Texture *tile = nullptr, *blur = nullptr; float age = 0; uint32_t used = 0; size_t bytes = 0; bool missing = false, asked = true, clear = false; /* see-through somewhere */ uint32_t retry = 0; };
namespace art {
extern float faceRound; // corners of the users' pictures, as a part of their size: .5 is a circle
enum Size { Square, Wide, Screen, Large };        // 288 square; whole picture up to 512; up to the full screen; up to 840, for big tiles
void start(size_t limitBytes); void stop();
Art* get(const Entry& e, int size = Square);      // null until ready
Art* peek(const Entry& e, int size);             // only if it is already loaded
bool roomy();                                     // enough memory for large pictures
void prepare(std::vector<std::pair<Entry, int>> v); // makes the copies on the SD card while nothing else is going on, so every picture is ready before it is needed
void soon(const Entry& e, int size = Square);     // likely needed next: loaded when nothing visible is waiting
void upload(float dt);         // call once per frame
void clear(); void clearDisk();
void forget(const std::string& id); // its picture changed
bool busy(); size_t used();
extern bool off; // safe mode: no pictures at all
}
