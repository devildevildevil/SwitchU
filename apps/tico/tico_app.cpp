// tico-nect: downloads the TICO launcher and its emulators from the project's own GitHub pages, so SwitchU can start games with them.
#include "kit.hpp"
#include "tico.hpp"
#include <set>
class Connect : public Kit {
    Library lib; std::map<std::string, int> games; std::map<std::string, tico::Release> got; std::set<std::string> chosen; bool guided = false;
    const char* home() override { return "pad"; }
    static const tico::Module* have(const std::string& id) { for (auto& m : tico::modules()) if (m.id == id) return &m; return nullptr; }
    static bool newer(const std::string& a, const std::string& b) { return !a.empty() && !b.empty() && a != b; }
    int count(const tico::Pack& p) const { int n = 0; std::string s = p.systems; for (size_t i = 0; i < s.size();) { size_t e = std::min(s.size(), s.find(' ', i)); auto g = games.find(s.substr(i, e - i)); if (g != games.end()) n += g->second; i = e + 1; } return n; }
    void begin() override {
        guided = toolArg.find("/@setup") != std::string::npos; tico::modules(true); push([this] { return front(); });
        start("Looking at your games", [this](Job& j) { j.canCancel = false; scanRoms(lib); return std::string(); }, [this](const std::string&) { for (auto& r : lib.roms) games[r.sys]++; for (auto& p : tico::kPacks) if (count(p) && !have(p.id)) chosen.insert(p.id); redo(); if (guided) push([this] { return pick(); }); });
    }
    Sheet front() {
        Sheet p; p.title = "tico-nect"; int n = (int)tico::modules().size(); std::string a = tico::app(), v = tico::version(""); p.sub = a.empty() && !n ? "Not connected yet" : std::to_string(n) + (n == 1 ? " emulator ready" : " emulators ready");
        p.note = "TICO is an emulation launcher by ticohq. Its emulators can start games right from SwitchU. Everything is downloaded from the project's own GitHub pages; no games or BIOS files are included.";
        p.rows.push_back({n ? "Add emulators" : "Connect", n ? "Choose more consoles" : "Choose your consoles, the rest happens by itself", "", "download", [this] { push([this] { return pick(); }); }}); p.rows.back().mark = !n;
        if (n) p.rows.push_back({"Your emulators", "Update or remove them", std::to_string(n), "pad", [this] { push([this] { return mine(); }); }});
        p.rows.push_back({a.empty() ? "TICO itself" : "Open TICO", a.empty() ? "Its own launcher and Store. Not needed to play from SwitchU" : v.empty() ? "On the SD card" : "Version " + v, "", "play", [this, a] { if (a.empty()) { go({""}); return; } std::string e = plat::launchNro(a, ""); if (e.empty()) closing = true; else say(e); }}); if (!a.empty()) p.rows.push_back({"Update TICO", "Its Store can do this too", "", "refresh", [this] { go({""}); }});
        p.rows.push_back({"What it adds", "And what stays as it is", "", "info", [this] { push([] { return about(); }); }}); return p;
    }
    static Sheet about() {
        Sheet p; p.title = "What it adds"; auto row = [&](const char* t, const char* s, const char* ic) { p.rows.push_back({t, s, "", ic, nullptr}); }; row("Emulators", "Only for the consoles you choose, in /tico/modules", "pad"); row("New consoles in SwitchU", "3DS, Wii, PS2, Virtual Boy, WonderSwan, 32X, Atari 2600, MSX and more", "cart"); row("Games", "Found in /roms and in /tico/roms, one folder per console", "folder"); row("Covers made in TICO", "Also shown in SwitchU", "album");
        row("BIOS files", "Some emulators need yours, in /tico/system/<emulator>", "key"); row("Saves", "Shared once you have started one game from TICO itself", "copy"); row("Not touched", "SwitchU's theme, icons, sounds and Home. TICO's themes stay in TICO", "home"); return p;
    }
    Sheet pick() {
        Sheet p; p.title = "Choose your consoles"; int n = 0; int64_t mb = 0; for (auto& c : chosen) { n++; auto g = got.find(c); if (g != got.end()) mb += g->second.size; } p.sub = n ? std::to_string(n) + " selected" : "Nothing selected"; p.rows.push_back({n ? "Download and install" : "Select something below", "From GitHub. About 10 to 60 MB each", n ? std::to_string(n) : "", "download", [this] { if (chosen.empty()) say("Choose at least one console"); else go({chosen.begin(), chosen.end()}); }}); p.rows.back().mark = n > 0;
        std::vector<const tico::Pack*> v; for (auto& k : tico::kPacks) if (!have(k.id)) v.push_back(&k); std::stable_sort(v.begin(), v.end(), [this](auto* a, auto* b) { return (count(*a) > 0) > (count(*b) > 0); });
        for (auto* k : v) { std::string id = k->id; int g = count(*k); bool on = chosen.count(id); p.rows.push_back({k->what, std::string(k->name) + (g ? "  ·  " + std::to_string(g) + (g == 1 ? " game here" : " games here") : "") + (*k->note ? std::string("  ·  ") + k->note : ""), on ? "Selected" : "", "pad", [this, id] { if (!chosen.erase(id)) chosen.insert(id); redo(); }}); p.rows.back().mark = on; } if (v.empty()) p.note = "Every emulator is installed."; return p;
    }
    Sheet mine() {
        Sheet p; p.title = "Your emulators"; p.sub = std::to_string(tico::modules().size()) + " installed"; for (auto& m : tico::modules()) { std::string id = m.id, v = tico::version(id), what; for (auto& k : tico::kPacks) if (id == k.id) what = k.what; auto g = got.find(id); bool up = g != got.end() && newer(v, g->second.tag); p.rows.push_back({m.name, (what.empty() ? "From another source" : what) + (v.empty() ? "" : "  ·  " + v), up ? "Update to " + g->second.tag : g != got.end() ? "Up to date" : "", "pad", [this, id, m, what] { std::vector<KRow> r; if (!what.empty()) r.push_back({"Download the newest version", "", "", "", [this, id] { asks.pop_back(); go({id}); }}); r.push_back({"Remove", "", "", "", [this, id, m] { asks.pop_back(); confirm("Remove " + m.name + "?", "Its saves, settings and BIOS files stay on the SD card.", "Remove", [this, id] { bool ok = tico::removePack(id); redo(); say(ok ? "Removed" : "Some files could not be removed"); }); }, true}); r.push_back({"Cancel", "", "", "", [this] { asks.pop_back(); }}); ask(m.name, "", r); }}); p.rows.back().mark = up; }
        p.keys.push_back({"X", B_X, "Check for updates", [this] { check(); }}); return p;
    }
    static const tico::Pack* pack(const std::string& id) { for (auto& k : tico::kPacks) if (id == k.id) return &k; return nullptr; }
    void check() {
        std::vector<std::string> ids; for (auto& m : tico::modules()) if (pack(m.id)) ids.push_back(m.id); auto r = std::make_shared<std::map<std::string, tico::Release>>(); auto bad = std::make_shared<std::string>();
        start("Looking for updates", [=](Job& j) { j.total = (int)ids.size(); for (auto& id : ids) { if (j.cancel) break; j.note(pack(id)->name); tico::Release x; std::string e = tico::latest(pack(id)->repo, false, x, &j); if (e.empty()) (*r)[id] = x; else if (e != "Stopped.") *bad = e; j.done++; } return std::string(); }, [this, r, bad](const std::string&) { for (auto& k : *r) got[k.first] = k.second; redo(); say(bad->empty() ? "Checked" : *bad); });
    }
    void go(const std::vector<std::string>& ids) { // "" stands for TICO itself
        auto n = std::make_shared<int>(0); auto bad = std::make_shared<std::string>(); auto r = std::make_shared<std::map<std::string, tico::Release>>(); start(ids.size() == 1 ? "Downloading" : "Downloading " + std::to_string(ids.size()) + " emulators", [=](Job& j) {
            for (auto& id : ids) { if (j.cancel) break; auto* k = pack(id); std::string name = k ? k->name : "TICO"; j.total = j.done = 0; j.note("Asking GitHub about " + name); tico::Release x; std::string e = tico::latest(k ? k->repo : "ticohq/tico", !k, x, &j); if (e.empty()) { note("getting " + name + " " + x.tag); e = tico::install(id, x, &j); } if (e == "Stopped.") break; if (e.empty()) { (*n)++; (*r)[id] = x; } else { note(name + ": " + e); *bad += (bad->empty() ? "" : "  ") + name + ": " + e; if (e.find("online") != std::string::npos || e.find("60 questions") != std::string::npos || e.find("full") != std::string::npos) break; } } return std::string();
        }, [this, n, bad, r](const std::string&) { for (auto& k : *r) { got[k.first] = k.second; chosen.erase(k.first); } tico::modules(true); while (stack.size() > 1) stack.pop_back(); redo(); if (!bad->empty()) info(*n ? "Some downloads failed" : "The download failed", *bad); else if (!*n) say("Stopped"); else info("Connected", "Close this app: your games open with the new emulators. To pick another one for a console, press {X} on a game in SwitchU and choose the emulator."); });
    }
};
int main(int argc, char** argv) { return runTool<Connect>(argc, argv, "tico-nect", "1.0.0"); }
