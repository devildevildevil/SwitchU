// The bridge to TICO: installing, what is refused, the command lines, and removing. Downloads come from files.
#include "tico.hpp"
#include "library.hpp"
#include "unzip.hpp"
#include <cstdio>
static int bad = 0; static void need(bool ok, const std::string& what) { if (!ok) { bad++; printf("FAIL %s\n", what.c_str()); } }
int main(int, char** v) {
    std::string w = std::string(v[1]) + "/"; Job j; auto rel = [&](const std::string& f, const std::string& sha = "") { tico::Release r; r.tag = "3.0.2"; r.url = w + f; r.file = f; r.sha = sha; return r; };
    need(tico::modules(true).empty() && tico::app().empty(), "nothing is there yet"); for (auto n : {"mgba", "nethersx2", "gambatte"}) { std::string e = tico::install(n, rel(std::string("tico-") + n + "-module.zip"), &j); need(e.empty(), std::string(n) + ": " + e); }
    need(!tico::install("odd", rel("tico-odd-module.zip"), &j).empty(), "a strange package was accepted"); need(!tico::install("mgba", rel("tico-mgba-module.zip", std::string(64, '0')), &j).empty(), "a wrong checksum was accepted"); need(tico::install("", rel("tico.nro"), &j).empty() && tico::app() == "/switch/tico/tico.nro", "TICO itself"); need(!tico::install("", rel("bad.nro"), &j).empty() && tico::version("") == "3.0.2", "something that is no app was accepted");
    auto& m = tico::modules(true); need(m.size() == 3, "three emulators"); std::string g = "/tico/modules/mgba/tico-mgba.nro"; need(tico::owns(g) && !tico::owns("/switch/x.nro"), "whose app it is"); std::string a = tico::args(g, "gba", "/roms/gba/A Game.gba", "The \"Best\" Game"); need(a == "\"sdmc:/tico/modules/mgba/tico-mgba.nro\" \"gba\" \"sdmc:/roms/gba/A Game.gba\" \"The 'Best' Game\"", a);
    a = tico::args("/tico/modules/nethersx2/tico-nethersx2.nro", "ps2", "/roms/ps2/a.iso", "A"); need(a.find("\"--saves=sdmc:/tico/saves/ps2/\"") != std::string::npos, a); a = tico::args("/tico/modules/gambatte/tico-gambatte.nro", "gbc", "/roms/gbc/a.gbc", "A"); need(a.find("\"gbc\"") != std::string::npos, a);
    Library l; bool found = false; for (auto& e : emulatorsFor(*sysDef("gba"), l)) found |= e.path == g; need(found, "it is not offered for the console"); makeDirs(plat::sd() + "/tico/saves/gba"); writeSafe(plat::sd() + "/tico/saves/gba/a.srm", "save"); makeDirs(plat::sd() + "/tico/roms/ps2"); writeSafe(plat::sd() + "/tico/roms/ps2/Demo.iso", "x"); scanRoms(l); need(l.roms.size() == 1 && l.roms[0].sys == "ps2", "games in TICO's folder"); need(tico::removePack("mgba") && !exists(plat::sd() + "/tico/modules/mgba") && exists(plat::sd() + "/tico/saves/gba/a.srm") && tico::version("mgba").empty() && tico::modules().size() == 2, "removing"); puts(bad ? "failed" : "all passed"); return bad;
}
