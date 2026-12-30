// Runs the real background part of Boost (boost/main.cpp) on a pretend console and plays accidents: heat, low battery, crashes, a dead sensor and more.
#define __SWITCH__
#define main module_main
#include "../boost/main.cpp"
#undef main
extern "C" { char *fake_heap_start, *fake_heap_end; }
#include <functional>
#include <set>
using sim::clk; using sim::conf; using sim::game; using sim::soc; using sim::path; static int bad = 0; static std::string what; static std::function<void()> scene; static float top[3];
static void need(bool ok, const std::string& s) { if (!ok) { bad++; printf("FAIL %s: %s (at %.1f s)\n", what.c_str(), s.c_str(), sim::now); } }
static void put(const char* p, const std::string& s) { FILE* f = fopen(path(p).c_str(), "wb"); fwrite(s.data(), 1, s.size(), f); fclose(f); }
static void wish(int mode, int nowMode = -1, u64 tid = 0, int serial = 1) { Config c; c.mode = mode; c.now = nowMode; c.tid = tid; c.serial = serial; char b[256]; print(c, b, sizeof b); put(kWants, b); }
static State seen() { State s; FILE* f = fopen(path(kState).c_str(), "rb"); char b[600] = {}; if (f) { if (fread(b, 1, 599, f)) {} fclose(f); } parse(b, s); return s; }
static void report() { put("/atmosphere/crash_reports/0001.log", "x"); }
static bool usual() { Clock c; stockOf(conf, c); return clk[0] == c.cpu && clk[1] == c.gpu && clk[2] == c.mem; } static bool fast() { return clk[0] > 1020000000; }
namespace sim { void step() { if (scene) scene(); for (int k = 0; k < 3; k++) if (clk[k] > top[k]) top[k] = clk[k]; if (now > 900) { need(false, "it never ends"); exit(1); } } }
static bool at(double t) { static std::set<double> done; return sim::now >= t && done.insert(t).second; } // true one time
static void stopped(Why w, double by) { if (!at(by)) return; State s = seen(); need(s.why == w && s.phase == Holding, "not stopped in time, why " + std::to_string(s.why)); need(usual(), "still fast"); need(s.seq == 1, "counted wrong"); }
[[noreturn]] void svcExitProcess() { if (what == "stuck") { need(usual() && seen().why == Stuck && seen().phase == Stopped, "the speeds were not put back"); puts(bad ? "failed" : "passed"); } exit(bad); }
int main(int, char** v) {
    what = v[1]; sim::root = v[2]; for (auto d : {"/atmosphere", "/atmosphere/crash_reports", "/config", "/config/switchu", "/config/switchu/boost"}) mkdir(path(d).c_str(), 0755); const u64 G = 0x0100F2C0115B6000; wish(Fast); auto handheld = [] { conf = 0x00020003; sim::mode = 0; sim::charger = 0; clk[1] = 307200000; clk[2] = 1331200000; };
    if (what == "normal") { scene = [&] { if (at(5)) { need(usual() && seen().phase == Idle, "fast without a game"); game = G; } if (at(10)) need(clk[0] == 1785000000 && clk[1] == 921600000 && clk[2] == 1600000000 && seen().phase == Running, "not fast in the game"); if (at(60)) game = 0; if (at(63)) need(usual() && seen().phase == Idle, "fast after the game"); if (at(80)) wish(Off); }; module_main(); need(usual() && seen().phase == Stopped && !seen().why && sim::now < 83, "a clean end"); }
    else if (what == "undock") { scene = [&] { if (at(3)) game = G; if (at(20)) { handheld(); clk[1] = 921600000; } if (at(23)) need(clk[1] == 460800000 && clk[0] == 1581000000, "too fast in handheld"); if (at(30)) sim::charger = 2; if (at(33)) need(clk[1] == 768000000, "small charger"); if (at(40)) wish(Off); }; module_main(); need(usual(), "a clean end"); }
    else if (what == "hot") { scene = [&] { if (at(3)) game = G; if (at(30)) soc = 79; stopped(Hot, 38); if (at(60)) { clk[0] = 1785000000; clk[1] = 921600000; } if (at(62)) need(usual(), "an emulator could raise it again"); if (at(70)) { soc = 55; wish(Fast, -1, 0, 2); } if (at(74)) need(fast() && seen().phase == Running, "turned on again by the user"); if (at(80)) wish(Off, -1, 0, 2); }; module_main(); }
    else if (what == "blaze") { scene = [&] { if (at(3)) game = G; if (at(30)) soc = 86; stopped(Hot, 32.5); if (at(50)) wish(Off); }; module_main(); need(usual() && seen().why == Hot, "the reason is kept for SwitchU"); }
    else if (what == "peak") { scene = [&] { if (at(3)) game = G; if (sim::now > 10 && sim::now < 60) soc = int(sim::now) % 6 < 3 ? 80 : 70; if (at(59)) need(fast() && !seen().seq, "a short peak stopped it"); if (at(60)) wish(Off); }; module_main(); }
    else if (what == "battery" || what == "weak") { handheld(); scene = [&] { if (at(3)) game = G; if (at(29)) need(fast(), "not fast"); if (at(30)) { if (what == "weak") sim::volt = 2; else sim::battery = 14; } stopped(Battery, 36); if (at(50)) wish(Off); }; module_main(); }
    else if (what == "plugged") { sim::battery = 10; scene = [&] { if (at(3)) game = G; if (at(40)) need(fast() && !seen().seq, "stopped although it charges"); if (at(50)) wish(Off); }; module_main(); }
    else if (what == "refused") { scene = [&] { if (at(2)) sim::refuse = true; if (at(3)) game = G; if (at(15)) need(seen().why == Refused && !fast(), "not noticed"); if (at(20)) { sim::refuse = false; wish(Off); } }; module_main(); }
    else if (what == "crash") { scene = [&] { if (at(3)) game = G; if (at(30)) report(); stopped(Crash, 38); if (at(50)) wish(Off); }; module_main(); }
    else if (what == "crash-closed") { scene = [&] { if (at(3)) game = G; if (at(30)) { report(); game = 0; } if (at(33)) need(usual() && seen().why == Crash, "the crash that closed the game was not noticed"); if (at(50)) wish(Off); }; module_main(); need(seen().why == Crash, "the reason is kept"); }
    else if (what == "sensor") { scene = [&] { if (at(3)) game = G; if (at(30)) sim::sensor = false; stopped(Sensor, 36); if (at(50)) wish(Off); }; module_main(); }
    else if (what == "card") { scene = [&] { if (at(3)) game = G; if (at(30)) sim::cardOk = false; if (at(45)) need(usual(), "still fast without a card"); if (at(60)) { sim::cardOk = true; wish(Off); } }; module_main(); }
    else if (what == "once") { wish(Off, Fast, G); scene = [&] { if (at(20)) game = G; if (at(25)) need(fast(), "this one game"); if (at(60)) game = 0; if (at(62)) need(usual(), "after it"); }; module_main(); need(sim::now < 75 && seen().phase == Stopped, "it stays in memory"); }
    else if (what == "other") { wish(Off, Fast, 0x1234); scene = [&] { if (at(5)) game = G; if (sim::now > 5) need(!fast(), "another game got it"); if (at(30)) wish(Off); }; module_main(); }
    else if (what == "never") { wish(Off, Fast, G); module_main(); need(sim::now > 60 && sim::now < 120, "it should leave when no game comes"); }
    else if (what == "watch") { wish(Off, Watch, G); scene = [&] { if (at(3)) game = G; if (at(6)) { clk[0] = 1785000000; clk[1] = 768000000; } if (at(29)) need(clk[0] == 1785000000 && clk[1] == 768000000, "the emulator's own speed was changed"); if (at(30)) soc = 90; stopped(Hot, 33); if (at(35)) clk[0] = 1785000000; if (at(37)) need(usual(), "not looked after"); if (at(60)) wish(Off); }; module_main(); }
    else if (what == "loading") { scene = [&] { if (at(3)) game = G; if (at(20)) { conf = 0x92220009; clk[0] = 1785000000; clk[1] = 76800000; } if (sim::now > 21 && sim::now < 29) need(clk[1] == 76800000, "the system's own boost was disturbed"); if (at(30)) { conf = 0x00010001; clk[0] = 1020000000; clk[1] = 768000000; } if (at(33)) need(fast(), "not back"); if (at(40)) wish(Off); }; module_main(); }
    else if (what == "saver") { wish(Saver); scene = [&] { if (at(3)) game = G; if (at(8)) need(clk[0] == 816000000 && clk[1] == 384000000, "not slower"); if (at(20)) wish(Off); }; module_main(); need(usual(), "a clean end"); }
    else if (what == "leftover") { State s; s.phase = Running; s.seq = 4; char b[256]; print(s, b, sizeof b); put(kState, b); module_main(); need(sim::now < 1 && !sim::sets && seen().why == Unclean && seen().seq == 5 && seen().phase == Stopped, "it started again after a freeze"); }
    else if (what == "leftover-crash") { State s; s.phase = Running; char b[256]; print(s, b, sizeof b); put(kState, b); report(); module_main(); need(!sim::sets && seen().why == Crash, "the crash was not seen"); }
    else if (what == "damaged") { put(kWants, "boost 1\nmode=1\n"); scene = [&] { if (at(3)) game = G; if (sim::now > 3) need(!fast(), "half a file was believed"); if (at(30)) wish(Off); }; module_main(); }
    else if (what == "stuck") { game = G; clk[0] = 1785000000; st.phase = Running; hw::open(); watchdog(nullptr); }
    else return 2;
    need(top[0] <= 1785000000.f && top[1] <= 921600000.f && top[2] <= 1600000000.f, "above the limits"); puts(bad ? "failed" : "passed"); return bad;
}
