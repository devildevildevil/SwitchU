#include "sound.hpp"
#include "clip.hpp"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
namespace snd {
const char* kindName[KINDS] = {"Pop", "Drum", "Clap", "Bell", "Jump", "Fall", "Laser", "Splash", "Coin", "Boing", "Whistle", "Knock"};
static float noise() { static uint32_t s = 7; s = s * 1664525 + 1013904223; return float(s >> 16) / 32768 - 1; }
const fn::Pcm& kind(int k) {
    static fn::Pcm all[KINDS]; k = std::clamp(k, 0, KINDS - 1); auto& o = all[k]; if (!o.empty()) return o; static const float len[KINDS] = {.12f, .35f, .22f, .9f, .28f, .55f, .3f, .6f, .4f, .5f, .5f, .14f}; int n = int(len[k] * RATE); o.resize(n); double ph = 0, ph2 = 0; float low = 0;
    for (int i = 0; i < n; i++) { float t = float(i) / RATE, u = float(i) / n, f = 440, v = 0; auto turn = [&](double& p, float hz) { p += hz / RATE; return float(std::sin(p * 2 * M_PI)); };
        switch (k) { case 0: v = turn(ph, 380 + 900 * u) * std::exp(-t * 26); break; case 1: v = turn(ph, 52 + 150 * std::exp(-t * 30)) * std::exp(-t * 9) + noise() * .25f * std::exp(-t * 60); break; case 2: { float e = std::exp(-t * 26) + (t > .02f ? .8f * std::exp(-(t - .02f) * 40) : 0); low += (noise() - low) * .55f; v = low * e; break; } case 3: v = (turn(ph, 1046.5f) + .5f * turn(ph2, 2793)) * .6f * std::exp(-t * 5); break;
            case 4: f = 260 + 620 * u; v = (std::fmod(ph += f / RATE, 1.) < .5 ? .45f : -.45f) * (1 - u); break; case 5: f = 900 * std::pow(.12f, u); v = turn(ph, f + 14 * std::sin(t * 60)) * (1 - u * .7f); break; case 6: f = 1900 * std::pow(.09f, u); v = (std::fmod(ph += f / RATE, 1.) < .5 ? .4f : -.4f) * (1 - u); break; case 7: low += (noise() - low) * (.10f + .4f * std::exp(-t * 7)); v = low * 1.6f * std::exp(-t * 5); break;
            case 8: f = t < .07f ? 988 : 1319; v = (std::fmod(ph += f / RATE, 1.) < .5 ? .35f : -.35f) * std::exp(-std::max(0.f, t - .07f) * 8); break; case 9: v = turn(ph, 190 + 90 * std::sin(t * 48) * (1 - u)) * std::exp(-t * 5); break; case 10: v = turn(ph, 1500 + 350 * std::sin(u * 3.1f) + 25 * std::sin(t * 50)) * std::min(1.f, t * 40) * std::min(1.f, (1 - u) * 6) * .7f; break; default: v = turn(ph, 210) * std::exp(-t * 55) + noise() * .3f * std::exp(-t * 160); }
        o[i] = int16_t(std::clamp(v * std::min(1.f, (n - i) / 60.f), -1.f, 1.f) * 24000); } return o;
}
struct Voice { const fn::Pcm* p = nullptr; double at = 0, by = 0; float vol = 0; }; static Voice voice[8], song; static int turnAt = 0; static SDL_AudioDeviceID dev = 0; static bool file = false;
static void fill(void*, Uint8* out, int bytes) {
    auto* o = (int16_t*)out; int n = bytes / 4; std::fill(o, o + n * 2, int16_t(0)); if (file) music::mix(o, n); auto add = [&](Voice& v) { if (!v.p) return; for (int i = 0; i < n; i++) { size_t k = size_t(v.at); if (k + 1 >= v.p->size()) { v.p = nullptr; return; } float f = float(v.at - k), s = ((*v.p)[k] * (1 - f) + (*v.p)[k + 1] * f) * v.vol; for (int c = 0; c < 2; c++) o[i * 2 + c] = int16_t(std::clamp(o[i * 2 + c] + s, -32768.f, 32767.f)); v.at += v.by; } }; add(song); for (auto& v : voice) add(v);
}
bool start() { if (SDL_InitSubSystem(SDL_INIT_AUDIO)) return false; SDL_AudioSpec w = {}; w.freq = 48000; w.format = AUDIO_S16SYS; w.channels = 2; w.samples = 1024; w.callback = fill; dev = SDL_OpenAudioDevice(nullptr, 0, &w, nullptr, 0); if (!dev) return false; music::start(); music::level(.7f); SDL_PauseAudioDevice(dev, 0); return true; }
void stop() { quiet(); if (dev) SDL_CloseAudioDevice(dev); if (dev) music::stop(); dev = 0; }
void hit(const fn::Pcm* p, float rate, float vol) { if (!dev || !p || p->empty()) return; SDL_LockAudioDevice(dev); voice[turnAt] = {p, 0, rate / 48000., vol}; turnAt = (turnAt + 1) % 8; SDL_UnlockAudioDevice(dev); }
void tune(const fn::Pcm* p, float rate, const std::string& f, float sec) { if (!dev) return; if (!f.empty()) { file = true; music::play(f); return; } if (!p || p->empty()) return; SDL_LockAudioDevice(dev); song = {p, double(sec) * rate, rate / 48000., .8f}; if (song.at >= p->size()) song.p = nullptr; SDL_UnlockAudioDevice(dev); }
void quiet() { if (!dev) return; if (file) music::play(""); file = false; SDL_LockAudioDevice(dev); song.p = nullptr; for (auto& v : voice) v.p = nullptr; SDL_UnlockAudioDevice(dev); }
}
