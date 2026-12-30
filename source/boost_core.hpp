#pragma once
// The rules of Boost, shared by the background part on the console, by SwitchU and by the tests on a PC.
// Nothing here talks to the console: speeds, limits, when to stop, and the two small files both sides read.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace boost {
constexpr uint64_t kProgram = 0x00FF0000B0057C10ULL; // the background part, in /atmosphere/contents
enum Mode { Off, Fast, Saver, Watch, MODES };        // Watch: changes no speed, only looks after an emulator that raises it by itself
enum Power { Handheld, Usb, Charger, Docked };
enum Why { None, Hot, Battery, Refused, Crash, Sensor, Settings, Stuck, Unclean, WHYS };
enum Phase { Stopped, Idle, Running, Holding };      // Holding: switched off by itself, and keeping the normal speed until the game closes
struct Clock { uint32_t cpu = 0, gpu = 0, mem = 0; }; // Hz

// ---- speeds ----
struct Stock { uint32_t id; Clock c; };
// What Nintendo's system itself uses in each of its configurations. From sys-clk's table (RetroNX team, "beer-ware" license).
inline const Stock* stocks(int& n) {
    static const Stock t[] = {{0x00010000, {1020000000, 384000000, 1600000000}}, {0x00010001, {1020000000, 768000000, 1600000000}}, {0x00010002, {1224000000, 691200000, 1600000000}}, {0x00020000, {1020000000, 230400000, 1600000000}}, {0x00020001, {1020000000, 307200000, 1600000000}}, {0x00020002, {1224000000, 230400000, 1600000000}}, {0x00020003, {1020000000, 307200000, 1331200000}}, {0x00020004, {1020000000, 384000000, 1331200000}},
        {0x00020005, {1020000000, 307200000, 1065600000}}, {0x00020006, {1020000000, 384000000, 1065600000}}, {0x92220007, {1020000000, 460800000, 1600000000}}, {0x92220008, {1020000000, 460800000, 1331200000}}, {0x92220009, {1785000000, 76800000, 1600000000}}, {0x9222000A, {1785000000, 76800000, 1331200000}}, {0x9222000B, {1020000000, 76800000, 1600000000}}, {0x9222000C, {1020000000, 76800000, 1331200000}}};
    n = sizeof t / sizeof *t; return t;
}
inline bool stockOf(uint32_t id, Clock& c) { int n; auto* t = stocks(n); for (int i = 0; i < n; i++) if (t[i].id == id) { c = t[i].c; return true; } return false; }
inline bool loading(uint32_t id) { return id >= 0x92220009 && id <= 0x9222000C; } // the system speeds up loading, or rests, by itself: hands off
inline uint32_t gpuCap(Power p, bool newer) { return p == Handheld ? newer ? 614400000 : 460800000 : p == Docked ? 921600000 : 768000000; } // sys-clk's own limits
inline Clock wanted(Mode m, Power p, bool newer) {
    if (m == Fast) return p == Handheld ? Clock{1581000000, gpuCap(p, newer), 1600000000} : Clock{1785000000, gpuCap(p, newer), 1600000000};
    if (m == Saver) return p == Docked ? Clock{816000000, 384000000, 1331200000} : Clock{816000000, 230400000, 1065600000};
    return {};
}
inline uint32_t nearest(const uint32_t* v, int n, uint32_t want, uint32_t most) { uint32_t b = 0; for (int i = 0; i < n; i++) if (v[i] <= want && v[i] <= most && v[i] > b) b = v[i]; return b; } // never above what was asked

// ---- when to stop ----
struct Sample { bool ok = true; float soc = 0, pcb = 0, skin = 0; int battery = 100; bool plugged = false; bool weak = false; bool refused = false; bool readable = true; int reports = 0; }; // weak: the system itself forbids faster modes
constexpr float SOC_MAX = 78, SOC_NOW = 84, PCB_MAX = 70, SKIN_MAX = 56, SOC_AGAIN = 62; constexpr int BATTERY_MIN = 15;
struct Guard { // one sample a second; a single odd reading never stops anything, a clear danger does at once
    int hot = 0, blind = 0, no = 0, low = 0, unread = 0, base = -1;
    void begin(int reports) { *this = Guard(); base = reports; }
    Why feed(const Sample& s) {
        if (s.reports >= 0) { if (base < 0) base = s.reports; if (s.reports > base) return Crash; }
        blind = s.ok && s.soc > 1 && s.soc < 130 ? 0 : blind + 1; if (blind >= 3) return Sensor; if (!blind) { if (s.soc >= SOC_NOW) return Hot; hot = s.soc >= SOC_MAX || s.pcb >= PCB_MAX || s.skin >= SKIN_MAX ? hot + 1 : 0; if (hot >= 5) return Hot; }
        low = !s.plugged && (s.weak || s.battery <= BATTERY_MIN) ? low + 1 : 0; if (low >= 3) return Battery;
        no = s.refused ? no + 1 : 0; if (no >= 5) return Refused; unread = s.readable ? 0 : unread + 1; if (unread >= 10) return Settings; return None;
    }
};
inline const char* title(Why w) { static const char* t[] = {"", "It got too hot", "The battery is low", "The speed could not be set", "Something crashed", "The temperature could not be read", "The settings could not be read", "The guard stopped answering", "The console restarted while Boost was on"}; return t[w]; }
inline const char* text(Why w) {
    static const char* t[] = {"",
        "The console went above the safe temperature, so Boost turned itself off and Nintendo's normal speeds came back. Nothing is broken. Let it cool down for a few minutes, keep the air openings free, and prefer the dock for long sessions.",
        "The battery ran low, or the console reported that it can't supply enough power. Boost turned itself off so the console doesn't shut down in the middle of the game. Charge it before using Boost again.",
        "The console didn't accept the faster speed several times in a row. Boost turned itself off and the normal speeds came back. If this happens every time, Boost doesn't work with this firmware yet.",
        "A game or app closed because of an error while Boost was on. That may not be Boost's fault, but the normal speeds are back to be safe. If the same game crashes only with Boost, leave it off for that game.",
        "Without a temperature, Boost can't keep the console safe. It turned itself off and the normal speeds came back. A restart usually helps.",
        "The SD card didn't answer, so Boost turned itself off and the normal speeds came back. Turn the console off and check that the card sits well.",
        "The part that watches over Boost stopped answering. The normal speeds are back, and Boost stays off until you turn it on again.",
        "The console went off or restarted without Boost being turned off first. If you turned it off yourself, all is well. If it froze, leave Boost off for that game. The console starts with its normal speeds either way."};
    return t[w];
}

// ---- the two files: what the user wants, and what is happening ----
struct Config { int mode = Off, now = -1, keep = 0, serial = 0; uint64_t tid = 0; }; // now: what the game being opened gets, -1 the general mode; tid: that game, or the one lending its memory; serial: counts every time it is turned on
inline long long num(const char* s, const char* key, long long none, int base = 10) { size_t k = strlen(key); for (const char* p = s; p && *p;) { if (!strncmp(p, key, k) && p[k] == '=') return base == 16 ? (long long)strtoull(p + k + 1, nullptr, 16) : strtoll(p + k + 1, nullptr, 10); p = strchr(p, '\n'); if (p) p++; } return none; }
inline bool parse(const char* s, Config& c) { if (strncmp(s, "boost 1\n", 8) || !strstr(s, "\nend\n")) return false; auto r = [](long long v, int lo, int hi) { return int(v < lo || v >= hi ? lo : v); }; c.mode = r(num(s, "mode", 0), Off, MODES); c.now = r(num(s, "now", -1), -1, MODES); c.keep = num(s, "keep", 0) == 1; c.serial = int(num(s, "serial", 0)); c.tid = (uint64_t)num(s, "tid", 0, 16); return true; }
inline int print(const Config& c, char* o, size_t n) { return snprintf(o, n, "boost 1\nmode=%d\nnow=%d\ntid=%016llX\nkeep=%d\nserial=%d\nend\n", c.mode, c.now, (unsigned long long)c.tid, c.keep, c.serial); }
inline Mode active(const Config& c, uint64_t tid) { return Mode(c.now >= 0 && (!c.tid || c.tid == tid) ? c.now : c.mode); }
struct State { int phase = Stopped, mode = Off, why = None, seq = 0, soc = 0, reports = 0, newer = 0; uint64_t tid = 0; }; // seq: counts every automatic stop, so each is explained once; soc: degrees at that moment
inline bool parse(const char* s, State& c) { if (strncmp(s, "state 1\n", 8) || !strstr(s, "\nend\n")) return false; c.phase = int(num(s, "phase", 0)) & 3; c.mode = int(num(s, "mode", 0)) & 3; c.why = int(num(s, "why", 0)); if (c.why < 0 || c.why >= WHYS) c.why = None; c.seq = int(num(s, "seq", 0)); c.soc = int(num(s, "soc", 0)); c.reports = int(num(s, "reports", 0)); c.newer = int(num(s, "newer", 0)); c.tid = (uint64_t)num(s, "tid", 0, 16); return true; }
inline int print(const State& c, char* o, size_t n) { return snprintf(o, n, "state 1\nphase=%d\nmode=%d\nwhy=%d\nseq=%d\nsoc=%d\nreports=%d\nnewer=%d\ntid=%016llX\nend\n", c.phase, c.mode, c.why, c.seq, c.soc, c.reports, c.newer, (unsigned long long)c.tid); }
// The console started and the last note still says "running": it went off in the middle.
inline Why leftover(const State& s, int reports) { return s.phase != Running ? None : reports > s.reports ? Crash : Unclean; }
}
