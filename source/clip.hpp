#pragma once
#include <string>
// A short sound for the selected game. Decoded away from the interface; mp3, ogg and wav.
namespace clip { void start(); void stop(); void play(const std::string& file); void hush(); void mix(short* stereo48k, int frames); bool active(); }
// Background music: loops one track, read little by little so long songs need little memory. mp3, ogg and wav.
namespace music { void start(); void stop(); void play(const std::string& file, bool again = true); void loop(bool on); void level(float v); void leave(bool away = true); void mix(short* stereo48k, int frames); int state(); } // play(""): silence. state: 0 off, 1 playing, 2 the file could not be read, 3 played to its end
