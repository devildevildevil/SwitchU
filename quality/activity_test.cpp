// The numbers of the Activity Logbook: what is counted, and what a reset takes away.
#include "activity.hpp"
#include <cstdio>
static int bad = 0;
static void need(bool ok, const char* what) { if (!ok) { bad++; printf("FAIL %s\n", what); } }
int main() {
    const uint64_t t = 1798000000; std::string r = "r:/roms/snes/Moss Knight.sfc"; activity::opened(r, t); activity::spent(r, t, 3600); activity::opened(r, t + 90000); activity::spent(r, t + 90000, 1800); activity::spent(r, t, 0); activity::opened("", t);
    auto v = activity::own(); need(v.size() == 4, "four lines"); auto m = activity::totals(v); need(m[r].opens == 2 && m[r].minutes == 90 && m[r].first == t && m[r].last == t + 91800, "totals");
    Entry e; e.id = r; e.kind = Kind::Rom; e.minutes = 90; activity::apply(e, m); need(e.opens == 2 && e.minutes == 90 && e.first == t, "an emulated game");
    Entry g; g.id = "t:0100D0000000A000"; g.kind = Kind::Title; g.minutes = 500; g.opens = 20; g.first = t - 900000; g.last = t; need(activity::reset(g, t + 100), "reset"); Entry h = g; activity::apply(h, m); need(h.minutes == 0 && h.opens == 0 && h.first == 0 && h.last == 0, "a game is at zero");
    h = g; h.minutes = 530; h.opens = 21; h.last = t + 5000; activity::apply(h, m); need(h.minutes == 30 && h.opens == 1 && h.first == t + 100 && h.last == t + 5000, "it counts on from zero"); need(activity::reset(h, t + 9000), "second reset"); h = g; h.minutes = 540; h.opens = 22; h.last = t + 9500; activity::apply(h, m); need(h.minutes == 10 && h.opens == 1, "and again");
    need(activity::reset(e, t + 200000), "reset of an emulated game"); m = activity::totals(activity::own()); need(!m.count(r) || m[r].opens == 0, "its log starts again"); need(activity::date(0) == "Not yet" && activity::date(1773327600) == "12 of March, 2026", "dates"); need(activity::dayOf(86400 * 3 + 43200) == 3, "days");
    puts(bad ? "failed" : "all passed"); return bad;
}
