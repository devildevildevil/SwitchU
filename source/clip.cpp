#include "clip.hpp"
#include "library.hpp"
#include <SDL2/SDL.h>
#include <atomic>
#include <cmath>
#include <memory>
#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "third_party/dr_mp3.h"
#define DR_WAV_IMPLEMENTATION
#define DR_WAV_NO_STDIO
#include "third_party/dr_wav.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "third_party/stb_vorbis.h"
#undef L
#undef C
#undef R
namespace clip {
static const int RATE = 48000, MAXS = 20; typedef std::vector<int16_t> Pcm;
static SDL_mutex* mx; static SDL_cond* cv; static SDL_Thread* th; static bool run; static std::string want; static std::shared_ptr<Pcm> cur; static size_t pos; static float vol, goal; static int serial;
static std::shared_ptr<Pcm> decode(const std::string& f) { // everything ends up 48 kHz stereo, at most 20 seconds
    std::vector<uint8_t> b; if (!readFile(f, b) || b.size() < 16) return nullptr; std::vector<int16_t> in; unsigned ch = 0, rate = 0;
    if (!memcmp(b.data(), "OggS", 4)) { int c = 0, r = 0; short* o = nullptr; int n = stb_vorbis_decode_memory(b.data(), (int)b.size(), &c, &r, &o); if (n > 0) { ch = c; rate = r; in.assign(o, o + size_t(n) * c); } free(o); }
    else if (!memcmp(b.data(), "RIFF", 4)) { drwav w; if (drwav_init_memory(&w, b.data(), b.size(), nullptr)) { ch = w.channels; rate = w.sampleRate; uint64_t n = std::min<uint64_t>(w.totalPCMFrameCount, uint64_t(rate) * MAXS); in.resize(n * ch); in.resize(drwav_read_pcm_frames_s16(&w, n, in.data()) * ch); drwav_uninit(&w); } }
    else { drmp3 m; if (drmp3_init_memory(&m, b.data(), b.size(), nullptr)) { ch = m.channels; rate = m.sampleRate; in.resize(size_t(rate) * MAXS * ch); in.resize(drmp3_read_pcm_frames_s16(&m, uint64_t(rate) * MAXS, in.data()) * ch); drmp3_uninit(&m); } }
    if (!ch || !rate || in.size() < ch) return nullptr; size_t n = in.size() / ch, out = std::min<size_t>(size_t(double(n) * RATE / rate), RATE * MAXS); auto p = std::make_shared<Pcm>(out * 2);
    for (size_t i = 0; i < out; i++) { double t = double(i) * rate / RATE; size_t k = std::min<size_t>(size_t(t), n - 1), k2 = std::min(k + 1, n - 1); float f2 = float(t - k); for (int c = 0; c < 2; c++) { int s = std::min<int>(c, ch - 1); (*p)[i * 2 + c] = int16_t(in[k * ch + s] * (1 - f2) + in[k2 * ch + s] * f2); } }
    return p;
}
static int work(void*) {
    plat::backgroundThread(); SDL_LockMutex(mx);
    while (run) { if (want.empty()) { SDL_CondWait(cv, mx); continue; } std::string f = want; int s = serial; want.clear(); SDL_UnlockMutex(mx); auto p = decode(f); SDL_LockMutex(mx); if (s == serial && p) { cur = p; pos = 0; vol = 0; goal = .7f; } }
    SDL_UnlockMutex(mx); return 0;
}
void start() { mx = SDL_CreateMutex(); cv = SDL_CreateCond(); run = true; th = SDL_CreateThreadWithStackSize(work, "clip", 512 * 1024, nullptr); }
void stop() { SDL_LockMutex(mx); run = false; SDL_CondSignal(cv); SDL_UnlockMutex(mx); SDL_WaitThread(th, nullptr); }
void play(const std::string& f) { SDL_LockMutex(mx); want = f; serial++; SDL_CondSignal(cv); SDL_UnlockMutex(mx); }
void hush() { SDL_LockMutex(mx); want.clear(); serial++; goal = 0; SDL_UnlockMutex(mx); }
bool active() { SDL_LockMutex(mx); bool a = cur && (goal > 0 || vol > .001f); SDL_UnlockMutex(mx); return a; }
void mix(short* o, int n) { // called by the audio thread
    if (!mx) return; SDL_LockMutex(mx); std::shared_ptr<Pcm> gone; // freed after unlocking
    if (cur) { for (int i = 0; i < n && pos + 1 < cur->size(); i++, pos += 2) { vol += (goal - vol) * .0003f; size_t left = (cur->size() - pos) / 2; float v = vol * std::min(1.f, left / 9600.f); for (int c = 0; c < 2; c++) o[i * 2 + c] = short(std::max(-32768.f, std::min(32767.f, o[i * 2 + c] + (*cur)[pos + c] * v))); } if (pos + 1 >= cur->size() || (goal == 0 && vol < .001f)) gone.swap(cur); }
    SDL_UnlockMutex(mx);
}
}

namespace music {
static std::atomic<bool> round{true}; // start over at the end
static const size_t RING = 1 << 16; // frames kept ready, about 1.3 seconds
struct Source {
    std::vector<uint8_t> b; stb_vorbis* v = nullptr; drmp3 m; drwav w; int kind = 0, ch = 0, rate = 0; std::vector<int16_t> in; double at = 0; int16_t last[2] = {0, 0}, next[2] = {0, 0}; size_t have = 0, used = 0;
    bool open(const std::string& f) {
        if (!readFile(f, b) || b.size() < 16) return false;
        if (!memcmp(b.data(), "OggS", 4)) { int e = 0; v = stb_vorbis_open_memory(b.data(), (int)b.size(), &e, nullptr); if (!v) return false; auto i = stb_vorbis_get_info(v); ch = i.channels; rate = i.sample_rate; kind = 1; }
        else if (!memcmp(b.data(), "RIFF", 4)) { if (!drwav_init_memory(&w, b.data(), b.size(), nullptr)) return false; ch = w.channels; rate = w.sampleRate; kind = 2; }
        else { if (!drmp3_init_memory(&m, b.data(), b.size(), nullptr)) return false; ch = m.channels; rate = m.sampleRate; kind = 3; }
        if (ch < 1 || ch > 8 || rate < 8000 || rate > 192000) return false; in.resize(2048 * ch); return true;
    }
    ~Source() { if (kind == 1) stb_vorbis_close(v); if (kind == 2) drwav_uninit(&w); if (kind == 3) drmp3_uninit(&m); }
    size_t read() { return kind == 1 ? (size_t)stb_vorbis_get_samples_short_interleaved(v, ch, in.data(), (int)in.size()) : kind == 2 ? (size_t)drwav_read_pcm_frames_s16(&w, 2048, in.data()) : (size_t)drmp3_read_pcm_frames_s16(&m, 2048, in.data()); }
    bool again() { return kind == 1 ? stb_vorbis_seek_start(v) != 0 : kind == 2 ? drwav_seek_to_pcm_frame(&w, 0) : drmp3_seek_to_pcm_frame(&m, 0); }
    bool step() { // one more source frame; starts over at the end
        if (used >= have) { used = 0; have = read(); if (!have && (!round || !again() || !(have = read()))) return false; } last[0] = next[0]; last[1] = next[1]; next[0] = in[used * ch]; next[1] = in[used * ch + (ch > 1)]; used++; return true;
    }
    size_t give(int16_t* o, size_t n) { double inc = double(rate) / 48000; for (size_t i = 0; i < n; i++) { at += inc; while (at >= 1) { if (!step()) return i; at -= 1; } for (int c = 0; c < 2; c++) o[i * 2 + c] = int16_t(last[c] + (next[c] - last[c]) * at); } return n; }
};
static SDL_mutex* mx; static SDL_cond* cv; static SDL_Thread* th; static bool run, change, ended; static std::string want; static std::vector<int16_t> ring; static size_t head, tail; static float vol, goal, user = .5f, duck = 1; static int st;
static int work(void*) {
    plat::backgroundThread(); std::unique_ptr<Source> s; std::vector<int16_t> tmp(4096 * 2); SDL_LockMutex(mx);
    while (run) {
        if (change) {
            change = ended = false; goal = 0; bool was = vol > .01f; SDL_UnlockMutex(mx); if (was) SDL_Delay(350); s.reset(); SDL_LockMutex(mx); if (change || !run) continue; std::string f = want; head = tail = 0; vol = 0; st = 0; if (f.empty()) continue; SDL_UnlockMutex(mx);
            auto n = std::make_unique<Source>(); bool ok = n->open(f); SDL_LockMutex(mx); if (change) continue; st = ok ? 1 : 2; if (ok) { s = std::move(n); goal = 1; }
        }
        if (!s && ended && head == tail) { ended = false; st = 3; } if (!s || tail - head > RING - 4096) { SDL_CondWait(cv, mx); continue; }
        SDL_UnlockMutex(mx); size_t n = s->give(tmp.data(), 4096); SDL_LockMutex(mx); if (change) continue; if (n < 4096) ended = true; if (!n) { s.reset(); continue; } for (size_t i = 0; i < n; i++) { size_t k = (tail + i) % RING * 2; ring[k] = tmp[i * 2]; ring[k + 1] = tmp[i * 2 + 1]; } tail += n;
    }
    SDL_UnlockMutex(mx); return 0;
}
void start() { ring.resize(RING * 2); mx = SDL_CreateMutex(); cv = SDL_CreateCond(); run = true; th = SDL_CreateThreadWithStackSize(work, "music", 512 * 1024, nullptr); }
void stop() { if (!mx) return; SDL_LockMutex(mx); run = false; SDL_CondSignal(cv); SDL_UnlockMutex(mx); SDL_WaitThread(th, nullptr); }
void loop(bool on) { round = on; }
void play(const std::string& f, bool again) { SDL_LockMutex(mx); round = again; if (f != want || st == 3) { st = 0; want = f; change = true; SDL_CondSignal(cv); } SDL_UnlockMutex(mx); }
void level(float v) { SDL_LockMutex(mx); user = v; SDL_UnlockMutex(mx); }
void leave(bool away) { SDL_LockMutex(mx); goal = !away && st == 1; SDL_UnlockMutex(mx); }
int state() { SDL_LockMutex(mx); int r = st; SDL_UnlockMutex(mx); return r; }
void mix(short* o, int n) { // called by the audio thread
    if (!mx) return; float quiet = clip::active() ? .12f : 1; SDL_LockMutex(mx); // a game's own sound comes first
    for (int i = 0; i < n && head < tail; i++, head++) { vol += (goal * user - vol) * .00012f; duck += (quiet - duck) * .0001f; size_t k = head % RING * 2; float v = vol * vol * duck; for (int c = 0; c < 2; c++) o[i * 2 + c] = short(std::max(-32768.f, std::min(32767.f, o[i * 2 + c] + ring[k + c] * v))); }
    if (tail - head < RING / 2) SDL_CondSignal(cv); SDL_UnlockMutex(mx);
}
}
