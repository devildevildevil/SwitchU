#pragma once
#include <SDL2/SDL.h>
#include <atomic>
#include <functional>
#include <mutex>
#include <string>
// One long task at a time, off the interface thread, with a progress window. The task returns "" or an error.
struct Job {
    std::atomic<int> done{0}, total{0}; std::atomic<int> bytes{0}; /* expected download size, to show progress */ std::atomic<bool> cancel{false}, finished{false}, canCancel{true};
    std::string title, result; std::function<std::string(Job&)> run; std::function<void(const std::string&)> then; SDL_Thread* th = nullptr;
    void note(const std::string& s) { std::lock_guard<std::mutex> g(m); text = s; }
    std::string note() { std::lock_guard<std::mutex> g(m); return text; }
private: std::mutex m; std::string text;
};
