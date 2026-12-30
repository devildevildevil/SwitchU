#include <sys/wait.h>
#include <unistd.h>
#include "library.hpp"
#include "saves.hpp"
#include <cassert>
#include <sys/stat.h>
static std::string sh(const std::string& c) { std::string o; FILE* p = popen(c.c_str(), "r"); char b[256]; while (fgets(b, sizeof b, p)) o += b; pclose(p); return o; }
#define T(x) do { bool ok = (x); printf("%s  %s\n", ok ? "pass" : "FAIL", #x); if (!ok) bad++; } while (0)
int main() {
    int bad = 0; std::string N = getenv("SWU_NANDS"), g = "0100D0000000A000"; auto H = [&](const std::string& s) { return sh("cd " + N + "/" + s + " && find . -type f -print0 | sort -z | xargs -0 md5sum; find . -type d | sort"); };
    std::string ana = "sys/" + g + "/AAAA000000000000AAAA000000000001", emu = "emuRAW1/" + g + "/BBBB000000000000BBBB000000000001"; std::string a0 = H(ana), e0 = H(emu); Job j; SaveCopy c;
    SaveInfo s; for (auto& x : plat::saveList()) if (x.tid == g && x.user == "Ana") s = x; T(s.tid == g); T(saves::backup(s, j, false, &c).empty()); T(H(ana) == a0); T(c.nand == "sys" && c.files.size() > 4 && c.bytes > 600000); T(saves::matches(c, s));
    plat::swapNand(); SaveInfo t; for (auto& x : plat::saveList()) if (x.tid == g) t = x; T(!saves::matches(c, t)); T(saves::restore(c, t, j).empty()); T(H(emu) == a0); T(H(ana) == a0); T(saves::matches(c, t));
    auto v = saves::copies(); int safe = 0; SaveCopy old; for (auto& x : v) if (x.safety) { safe++; old = x; } T(v.size() == 2 && safe == 1); T(saves::restore(old, t, j).empty()); T(H(emu) == e0); // undo by hand
    // a write failure at any commit must put the previous save back
    int undone = 0, tried = 0; for (int k = 1; k <= 14; k++) { if (fork() == 0) { setenv("SWU_FAIL_COMMIT", std::to_string(k).c_str(), 1); Job q; std::string e = saves::restore(c, t, q); _exit(e.empty() ? 0 : e.find("put back") != std::string::npos ? 1 : 2); } int st; wait(&st); int r = WEXITSTATUS(st); if (r) { tried++; if (r == 1 && H(emu) == e0) undone++; else printf("commit %d: result %d\n", k, r); } else saves::restore(old, t, j); }
    printf("failures injected %d, previous save intact %d\n", tried, undone); T(tried > 8 && tried == undone);
    // damaged copy is refused before touching anything
    sh("printf X | dd of='" + c.dir + "/data/slot1/world.bin' bs=1 seek=1000 conv=notrunc 2>/dev/null"); std::string e = saves::restore(c, t, j); T(e.find("damaged") != std::string::npos); T(H(emu) == e0);
    // game with no save on this side; wrong game; interrupted copy is ignored
    SaveInfo n = t; n.tid = "0100D0000000C000"; T(!saves::restore(old, n, j).empty()); plat::swapNand(); SaveInfo o; for (auto& x : plat::saveList()) if (x.tid == n.tid) o = x; SaveCopy oc; T(saves::backup(o, j, false, &oc).empty()); plat::swapNand(); n.uid = t.uid; T(!plat::saveExists(n)); T(saves::restore(oc, n, j).empty()); T(saves::matches(oc, n));
    size_t before = saves::copies().size(); sh("mkdir -p '" + plat::sd() + "/config/switchu/saves/" + g + "/sys-x.part/data'; mkdir -p '" + plat::sd() + "/config/switchu/saves/" + g + "/broken'; echo tid=" + g + " > '" + plat::sd() + "/config/switchu/saves/" + g + "/broken/info.txt'"); T(saves::copies().size() == before);
    saves::remove(oc); T(saves::copies().size() == before - 1); SaveCopy evil; evil.dir = "/tmp/important"; sh("mkdir -p /tmp/important; touch /tmp/important/x"); saves::remove(evil); T(exists("/tmp/important/x"));
    // two copies in the same second keep separate folders
    Job k; SaveCopy c1, c2; T(saves::backup(t, k, false, &c1).empty() && saves::backup(t, k, false, &c2).empty() && c1.dir != c2.dir); printf(bad ? "%d FAILED\n" : "all passed\n", bad); return bad;
}
