#pragma once
#include "note.hpp"
// Built-in sound effects, made by arithmetic, and a small mixer: one tune and a few effects at a time.
namespace snd {
const int KINDS = 12; extern const char* kindName[KINDS]; const fn::Pcm& kind(int k); const int RATE = 16000;
bool start(); void stop(); void hit(const fn::Pcm* p, float rate, float vol = .8f); void tune(const fn::Pcm* p, float rate, const std::string& file, float seconds); void quiet(); // nothing given to hit() or tune() may be freed before quiet()
}
