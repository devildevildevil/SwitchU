// Boost's background part: a small program without a screen. It sets the speeds while a game runs and watches over the console all the time.
// It only runs while Boost is on. SwitchU starts it, and it leaves by itself, so with Boost off nothing of it is in memory.
// When anything looks wrong it puts Nintendo's normal speeds back first, writes down why, and keeps them until the game closes. SwitchU then explains it.
#include "../source/boost_hw.hpp"
#include <atomic>
using namespace boost;
extern "C" {
u32 __nx_applet_type = AppletType_None; u32 __nx_fs_num_sessions = 1; TimeServiceType __nx_time_service_type = TimeServiceType_System;
static char heap[0x20000];
void __libnx_initheap(void) { extern char *fake_heap_start, *fake_heap_end; fake_heap_start = heap; fake_heap_end = heap + sizeof heap; }
void __appInit(void) { // nothing in here may stop the console: without a service the program simply leaves
    if (R_FAILED(smInitialize())) svcExitProcess(); if (R_SUCCEEDED(setsysInitialize())) { SetSysFirmwareVersion fw; if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw))) hosversionSet(MAKEHOSVERSION(fw.major, fw.minor, fw.micro)); setsysExit(); }
    if (R_FAILED(fsInitialize())) svcExitProcess();
}
void __appExit(void) { fsExit(); smExit(); }
}
static FsFileSystem card; static const char *kDir = "/config/switchu/boost", *kWants = "/config/switchu/boost/wants.txt", *kState = "/config/switchu/boost/state.txt";
static bool load(const char* p, char* o, size_t n) { FsFile f; if (R_FAILED(fsFsOpenFile(&card, p, FsOpenMode_Read, &f))) return false; u64 got = 0; bool ok = R_SUCCEEDED(fsFileRead(&f, 0, o, n - 1, FsReadOption_None, &got)); fsFileClose(&f); o[ok ? got : 0] = 0; return ok; }
static void store(const State& s) { char b[256]; memset(b, '\n', sizeof b); char t[256]; int n = print(s, t, sizeof t); memcpy(b, t, size_t(n)); fsFsCreateFile(&card, kState, sizeof b, 0); FsFile f; if (R_FAILED(fsFsOpenFile(&card, kState, FsOpenMode_Write, &f))) return; fsFileWrite(&f, 0, b, sizeof b, FsWriteOption_Flush); fsFileClose(&f); }
static int entries(const char* p) { FsDir d; s64 n = 0; if (R_FAILED(fsFsOpenDirectory(&card, p, FsDirOpenMode_ReadFiles, &d))) return 0; fsDirGetEntryCount(&d, &n); fsDirClose(&d); return int(n); }
static int reports() { return entries("/atmosphere/crash_reports") + entries("/atmosphere/fatal_errors"); } // Atmosphere writes one for everything that crashes
static u64 playing() { u64 pid = 0, tid = 0; if (R_FAILED(pmdmntGetApplicationProcessId(&pid)) || R_FAILED(pminfoGetProgramId(&tid, pid))) return 0; return tid; }

static std::atomic<int> beat{0}; static std::atomic<bool> over{false}; static State st; static Thread second; alignas(0x1000) static u8 stack2[0x4000];
static void watchdog(void*) { // if the main part ever stops moving, this one puts the speeds back and ends the program
    int last = -1, same = 0; while (!over) { svcSleepThread(1000000000); if (over) return; int b = beat; same = b == last ? same + 1 : 0; last = b; if (same < 12) continue; hw::normal(); State s = st; if (s.phase == Running) { s.why = Stuck; s.seq++; } s.phase = Stopped; store(s); svcExitProcess(); }
}
int main() {
    if (R_FAILED(fsOpenSdCardFileSystem(&card))) return 0; if (R_FAILED(pmdmntInitialize())) return 0; if (R_FAILED(pminfoInitialize())) { pmdmntExit(); return 0; }
    char b[512]; Config c, got; fsFsCreateDirectory(&card, "/config"); fsFsCreateDirectory(&card, "/config/switchu"); fsFsCreateDirectory(&card, kDir); if (load(kState, b, sizeof b)) parse(b, st);
    if (Why w = leftover(st, reports())) { st.phase = Stopped; st.why = w; st.seq++; store(st); return 0; } // the last time ended in the middle: stay out until the user turns Boost on again
    for (u64 p = 0; R_FAILED(pmdmntGetProcessId(&p, 0x0100000000001000ULL)) || !p;) svcSleepThread(500000000); // right after the console starts: the HOME Menu first
    hw::open(); bool usable = hw::usable(); if (R_SUCCEEDED(threadCreate(&second, watchdog, nullptr, stack2, sizeof stack2, 0x2C, -2))) threadStart(&second);
    Guard g; u64 tid = 0; int turn = 0, held = -1, alone = 0, seen = reports(); Power pw = hw::power(); bool refused = false, first = true, had = false; Mode now = Off; Sample s;
    auto stop = [&](Why w) { hw::normal(); st.phase = Holding; st.why = w; st.seq++; st.soc = int(s.soc); st.tid = tid; store(st); held = c.serial; };
    st.phase = Idle; st.why = None; st.newer = hw::newer; st.reports = seen; st.mode = Off; store(st);
    for (;; turn++, beat++) {
        if (turn % 2 == 0) { s.readable = load(kWants, b, sizeof b) && parse(b, got); if (s.readable) c = got; }
        if (!first && c.mode == Off && c.now <= Off) break; if (held >= 0 && c.serial != held) { held = -1; now = Off; }
        u64 t = playing(); Power p = hw::power(); if (t) { had = true; alone = 0; } else if (++alone > (had ? 10 : 180) && c.mode == Off) break; // only this one game was to run faster, and it has closed
        Mode want = t ? active(c, t) : Off; if (t != tid || p != pw || want != now || first) { // a new game, a new place, a new wish: start from the normal speeds
            if (!first && now != Watch) hw::normal(); tid = t; pw = p; now = want; first = false; refused = false; if (held < 0) { int n = want == Off ? Idle : Running; if (n == Running) { seen = reports(); g.begin(seen); } if (n != st.phase || want != st.mode || t != st.tid) { st.phase = n; st.mode = want; st.tid = t; st.why = None; st.reports = seen; store(st); } } svcSleepThread(300000000); }
        if (had && !t && alone <= 10 && held < 0 && turn % 2 == 0 && reports() > g.base) { stop(Crash); continue; } // the crash itself closed the game
        if (turn % 2 == 0 && st.phase == Running) { hw::sample(s); if (turn % 10 == 0) seen = reports(); s.reports = seen; s.refused = refused || !usable; if (Why w = g.feed(s)) { stop(w); continue; } }
        if (st.phase == Holding) { if (!loading(hw::setup()) && hw::above()) hw::normal(); } // an emulator may try to raise the speed again
        else if (st.phase == Running && now != Watch && usable) { u32 id = hw::setup(); if (!loading(id)) { Clock k = wanted(now, pw, hw::newer), base; if (now == Saver && stockOf(id, base)) { if (base.cpu < k.cpu) k.cpu = base.cpu; if (base.gpu < k.gpu) k.gpu = base.gpu; if (base.mem < k.mem) k.mem = base.mem; } refused = !hw::apply(k); } }
        svcSleepThread(500000000);
    }
    hw::normal(); over = true; threadWaitForExit(&second); threadClose(&second); st.phase = Stopped; st.mode = Off; st.tid = 0; if (held < 0) st.why = None; store(st); hw::close(); pminfoExit(); pmdmntExit(); fsFsClose(&card); return 0;
}
