// fileSU - looks through the SD card and what can be read of the console's memory: read, rename, move, copy and delete. Parts of the system can only be read.
#include "kit.hpp"
#include "guard.hpp"
#include "ops.hpp"
#include <cstring>
#include <set>
#ifdef __SWITCH__
#include <switch.h>
#endif
class Files : public Kit {
    struct Place { std::string root, name; bool card; }; std::vector<Place> places; // root: what stands before the path
    struct Where { int place; std::string path; }; std::vector<Where> at; // one for every open folder sheet
    std::set<std::string> chosen; struct { std::vector<std::string> what; bool copy = false; } carry; bool agreed = false; std::vector<ops::File> here;
    const char* home() override { return "folder"; }
    static std::string leaf(const std::string& p) { return p.substr(p.rfind('/') + 1); } static std::string join(const std::string& d, const std::string& n) { return (d == "/" ? "" : d) + "/" + n; }
    static std::string many(size_t n) { return std::to_string(n) + (n == 1 ? " item" : " items"); }
    std::string full(const Where& w, const std::string& n = "") const { return places[w.place].root + (w.path == "/" ? "" : w.path) + (n.empty() ? "" : "/" + n); }
    bool card(const Where& w) const { return places[w.place].card; }
    std::string agreedFile() const { return plat::saveDir() + "/filesu.txt"; }
    void begin() override {
        places.push_back({plat::sd(), "SD card", true}); mount(); std::vector<uint8_t> b; agreed = readFile(agreedFile(), b) && std::string(b.begin(), b.end()).rfind("accepted 1", 0) == 0; if (agreed) start_(); else push([this] { return notice(); });
    }
    void start_() { stack.clear(); push([this] { return front(); }); if (toolArg.rfind("/@", 0) == 0 && toolArg.size() > 2) { std::string p = guard::tidy(toolArg.substr(2)); if (!p.empty() && p != "/" && exists(plat::sd() + p)) enter({0, p}); } }
    void end() override { shut(); unmount(); }
    void mount() { // the console's own memory, as far as it can be read. Nothing is ever written there
#ifdef __SWITCH__
        static const struct { FsBisPartitionId id; const char *dev, *name; } k[] = {{FsBisPartitionId_User, "cuser", "Console memory: user part"}, {FsBisPartitionId_System, "csystem", "Console memory: system part"}, {FsBisPartitionId_SafeMode, "csafe", "Console memory: safe mode"}};
        for (auto& i : k) { FsFileSystem f; if (R_FAILED(fsOpenBisFileSystem(&f, i.id, ""))) { note(std::string(i.dev) + " can't be read"); continue; } if (fsdevMountDevice(i.dev, f) < 0) { fsFsClose(&f); continue; } places.push_back({std::string(i.dev) + ":", i.name, false}); }
#else
        if (const char* e = getenv("SWU_NAND")) places.push_back({e, "Console memory: user part", false});
#endif
    }
    void unmount() {
#ifdef __SWITCH__
        for (auto& p : places) if (!p.card) fsdevUnmountDevice(p.root.substr(0, p.root.size() - 1).c_str());
#endif
    }
    // ---- before the first use ----
    Sheet notice() {
        Sheet p; p.title = "Before you start"; p.sub = "Please read this once"; p.note = "Anything you change with this app is your own decision and at your own risk. Nobody else is responsible for files that are lost, or for games, apps or a console that no longer work because of a change made here.";
        p.rows.push_back({"Deleted files are gone", "There is no trash. Every deletion asks twice", "", "trash", nullptr}); p.rows.push_back({"System files can only be read", "Atmosphère, the emuMMC, Nintendo's folders and swiiSU itself are protected here", "", "key", nullptr}); p.rows.push_back({"Moving and renaming counts too", "An app may not find its files afterwards", "", "swap", nullptr});
        p.rows.push_back({"I have read this and accept", "The app opens, and does not ask again", "", "right", [this] { agreed = true; if (!writeSafe(agreedFile(), "accepted 1\n")) say("The SD card can't be written"); keep::one("filesu.txt"); note("the notice was accepted"); start_(); }}); p.rows.back().mark = true; p.rows.push_back({"Close", "Nothing is opened", "", "exit", [this] { closing = true; }}); return p;
    }
    Sheet front() {
        Sheet p; p.title = "fileSU"; long long r = guard::room(plat::sd()); p.sub = r >= 0 ? ops::human(r) + " free on the SD card" : ""; for (size_t i = 0; i < places.size(); i++) p.rows.push_back({places[i].name, i ? "Can only be read" : "Everything on it", "", i ? "console" : "folder", [this, i] { enter({(int)i, "/"}); }});
        struct { const char *path, *name, *sub, *icon; } k[] = {{"/custom", "Your pictures and songs", "/custom", "album"}, {kDrawings, "What you drew in flipSU", kDrawings, "pen"}, {"/roms", "Games for the emulators", "/roms", "cart"}, {"/switch", "Homebrew apps", "/switch", "apps"}, {"/backup/swiisu/saves", "Copies of your saves", "/backup/swiisu/saves", "copy"}}; for (auto& x : k) if (exists(plat::sd() + x.path)) { std::string t = x.path; p.rows.push_back({x.name, x.sub, "", x.icon, [this, t] { enter({0, t}); }}); } return p;
    }
    // ---- a folder ----
    void enter(const Where& w) { std::vector<ops::File> v; if (!ops::list(full(w), v)) { say("This folder can't be read"); return; } at.push_back(w); size_t deep = at.size(); push([this, deep] { at.resize(deep); return folder(); }); }
    static std::string kind(const std::string& n) { size_t d = n.rfind('.'); std::string e = d == std::string::npos ? "" : n.substr(d + 1); for (auto& c : e) c = char(tolower((unsigned char)c)); return e; }
    static bool in(const std::string& e, const char* l) { return !e.empty() && (std::string(" ") + l + " ").find(" " + e + " ") != std::string::npos; }
    static bool image(const std::string& n) { return in(kind(n), "png jpg jpeg webp bmp gif"); } static bool words(const std::string& n) { return in(kind(n), "txt ini cfg log json md xml csv html htm js css lua py sh yml yaml toml srt vtt m3u cue conf pchtxt ips.txt hosts"); }
    static const char* iconOf(const ops::File& f) { std::string e = kind(f.name); return f.dir ? "folder" : image(f.name) ? "album" : in(e, "mp3 ogg wav flac m4a") ? "note" : in(e, "nro nsp xci nsz xcz") ? "apps" : in(e, "gba gb gbc nes sfc smc md gen n64 z64 nds iso cso chd cue bin ifn") ? "cart" : in(e, "zip 7z rar") ? "disc" : "paper"; }
    Sheet folder() {
        Sheet p; Where w = at.back(); p.title = w.path == "/" ? places[w.place].name : leaf(w.path); if (!ops::list(full(w), here)) { p.note = "This folder can't be read any more."; return p; } int dirs = 0; for (auto& f : here) dirs += f.dir; bool some = here.size() <= 400;
        std::string who = card(w) ? guard::owner(w.path) : "the console"; p.sub = !carry.what.empty() ? std::string(carry.copy ? "Copying " : "Moving ") + many(carry.what.size()) + ": go to the folder and press {X}" : !chosen.empty() ? many(chosen.size()) + " selected" : w.path + "  ·  " + std::to_string(dirs) + (dirs == 1 ? " folder, " : " folders, ") + std::to_string(here.size() - dirs) + (here.size() - dirs == 1 ? " file" : " files"); if (!who.empty() && w.path != "/") p.note = "This belongs to " + who + ". It can be looked at and copied, not changed."; if (here.empty()) p.note += p.note.empty() ? "Nothing in here." : " Nothing in here.";
        for (size_t i = 0; i < here.size(); i++) {
            auto& f = here[i]; if (some) ops::look(full(w, f.name), f); std::string path = join(w.path, f.name), key = full(w, f.name); bool lock = !card(w) || !guard::change(path); KRow r{f.name, "", f.dir ? "" : f.size >= 0 ? ops::human(f.size) : "", iconOf(f), [this, i] { openAt(i); }}; r.sub = lock ? (card(w) && guard::owner(path).empty() ? "Holds parts of the system" : "System, can only be read") : f.dir ? "Folder" : f.time > 0 ? day(f.time) : ""; r.mark = chosen.count(key) > 0; r.more = [this, i] { options(i); }; p.rows.push_back(r);
        }
        if (!carry.what.empty()) { p.keys.push_back({"X", B_X, "Put here", [this] { putHere(); }}); p.keys.push_back({"Y", B_Y, "Cancel", [this] { carry = {}; say("Nothing was changed"); redo(); }}); }
        else { p.keys.push_back({"X", B_X, "Options", [this] { options(stack.back().rows.empty() ? size_t(-1) : (size_t)stack.back().focus); }}); if (!here.empty()) p.keys.push_back({"Y", B_Y, "Choose", [this] { toggle(); }}); } return p;
    }
    static std::string day(long long t) { time_t x = (time_t)t; char b[40]; tm* l = localtime(&x); if (!l) return ""; strftime(b, sizeof b, "%d %b %Y, %H:%M", l); return b; }
    void toggle() { size_t i = stack.back().focus; if (i >= here.size()) return; std::string k = full(at.back(), here[i].name); if (!chosen.erase(k)) chosen.insert(k); if (stack.back().focus + 1 < (int)stack.back().rows.size()) stack.back().focus++; redo(); }
    void openAt(size_t i) { if (i >= here.size()) return; ops::File f = here[i]; Where w = at.back(); if (f.dir) { if (carry.what.empty()) chosen.clear(); enter({w.place, join(w.path, f.name)}); return; } if (!carry.what.empty()) { say("Go to a folder and press {X}"); return; } std::string e = kind(f.name); if (image(f.name)) showImage(i); else if (e == "nro" && card(w)) run(full(w, f.name)); else if (words(f.name)) showText(full(w, f.name), false); else options(i); }
    void run(const std::string& f) { confirm("Open “" + leaf(f) + "”?", "fileSU closes, and the app starts.", "Open", [this, f] { std::string e = plat::launchNro(f, ""); if (e.empty()) closing = true; else say(e); }, false); }
    std::vector<std::string> targets(size_t i) const { if (!chosen.empty()) return {chosen.begin(), chosen.end()}; if (i >= here.size()) return {}; return {full(at.back(), here[i].name)}; }
    std::string onCard(const std::string& f) const { std::string r = plat::sd(); return f.rfind(r + "/", 0) == 0 ? f.substr(r.size()) : ""; } // "" for what is not on the SD card
    bool free_(const std::vector<std::string>& v) const { for (auto& f : v) { std::string p = onCard(f); if (p.empty() || !guard::change(p)) return false; } return !v.empty(); }
    void options(size_t i) {
        Where w = at.back(); auto v = targets(i); bool one = chosen.empty() && v.size() == 1, ours = card(w) && guard::put(w.path), can = free_(v); std::vector<KRow> r; auto close = [this](std::function<void()> f) { return [this, f] { asks.pop_back(); f(); }; }; if (one) { stack.back().focus = (int)i; }
        ops::File f = one ? here[i] : ops::File(); if (one && f.dir) r.push_back({"Open", "", "", "", close([this, i] { openAt(i); })}); if (one && !f.dir) { if (image(f.name)) r.push_back({"Look at it", "", "", "", close([this, i] { showImage(i); })}); r.push_back({"Read as text", "", "", "", close([this, v] { showText(v[0], false); })}); r.push_back({"Show its bytes", "", "", "", close([this, v] { showText(v[0], true); })}); }
        if (one && can) r.push_back({"Rename", "", "", "", close([this, v] { rename(v[0]); })}); if (can) r.push_back({one ? "Move" : "Move " + many(v.size()), "", "", "", close([this, v] { take(v, false); })}); if (!v.empty()) r.push_back({one ? "Copy" : "Copy " + many(v.size()), "", "", "", close([this, v] { take(v, true); })}); if (one) r.push_back({"Details", "", "", "", close([this, v] { details(v[0]); })});
        if (can) r.push_back({one ? "Delete" : "Delete " + many(v.size()), "", "", "", close([this, v] { erase(v); }), true}); if (!chosen.empty()) r.push_back({"Choose nothing", "", "", "", close([this] { chosen.clear(); redo(); })}); if (!here.empty() && chosen.size() < here.size()) r.push_back({"Choose everything here", "", "", "", close([this] { for (auto& x : here) chosen.insert(full(at.back(), x.name)); redo(); })}); if (ours) r.push_back({"New folder here", "", "", "", close([this] { fresh(); })});
        std::string why; if (one && !can) { std::string p = onCard(v[0]), o = p.empty() ? "the console" : guard::owner(p); why = o.empty() ? "It holds parts of " + guard::holds(p) + ", so it can't be moved, renamed or deleted as a whole." : "It belongs to " + o + ". It can only be looked at and copied."; } else if (!chosen.empty() && !can) why = "Something you chose belongs to the system, so all of it can only be copied."; r.push_back({"Close", "", "", "", [this] { asks.pop_back(); }}); ask(one ? f.name : v.empty() ? "This folder" : many(v.size()), why, r);
    }
    void fresh() { std::string n; if (!typeIn("Name of the new folder", n, 100) || n.empty()) return; std::string e = ops::newFolder(plat::sd(), at.back().path, n); redo(); if (e.empty()) { say("Made"); find(n); } else info("That didn't work", e); }
    void find(const std::string& n) { for (size_t i = 0; i < here.size(); i++) if (here[i].name == n) stack.back().focus = (int)i; }
    void rename(const std::string& f) { std::string n = leaf(f); if (!typeIn("New name for “" + n + "”", n, 200) || n == leaf(f) || n.empty()) return; std::string e = ops::rename(plat::sd(), onCard(f), n); note("rename " + onCard(f) + " to " + n + (e.empty() ? "" : ": " + e)); redo(); if (e.empty()) find(n); else info("The name stays as it is", e); }
    void take(const std::vector<std::string>& v, bool copy) { carry.what = v; carry.copy = copy; chosen.clear(); redo(); say("Go to the folder and press {X}"); }
    void putHere() {
        Where w = at.back(); if (!card(w)) { say("The console's memory can only be read"); return; } if (!guard::put(w.path)) { info("Not here", "This folder belongs to " + guard::owner(w.path) + ". Nothing can be put here."); return; } auto v = carry.what; bool copy = carry.copy; std::string dir = w.path; auto n = std::make_shared<int>(0);
        start(copy ? "Copying" : "Moving", [=](Job& j) { for (auto& f : v) { std::string e = copy ? ops::copy(f, plat::sd(), dir, j) : ops::move(plat::sd(), onCard(f), dir); note((copy ? "copy " : "move ") + f + " to " + dir + (e.empty() ? "" : ": " + e)); if (!e.empty()) return e; ++*n; } return std::string(); }, [this, v, n](const std::string& e) { if (e.empty()) { carry = {}; say("Done"); } else { carry.what.erase(carry.what.begin(), carry.what.begin() + std::min<size_t>(*n, carry.what.size())); if (e == "Stopped.") say("Stopped"); else info(*n ? "Only a part was done" : "That didn't work", e); if (e == "Stopped.") carry = {}; } redo(); if (!v.empty() && e.empty()) find(leaf(v[0])); });
    }
    void details(const std::string& f) { auto s = std::make_shared<ops::Sum>(); start("Counting", [f, s](Job& j) { *s = ops::sum(f, &j); return std::string(); }, [this, f, s](const std::string&) { ops::File x; ops::look(f, x); std::string p = onCard(f); info(leaf(f), (p.empty() ? f : p) + "\n" + (x.dir ? std::to_string(s->files) + (s->files == 1 ? " file, " : " files, ") + std::to_string(s->dirs - 1) + (s->dirs == 2 ? " folder inside, " : " folders inside, ") : "") + ops::human(s->bytes) + (s->all ? "" : " or more") + (x.time > 0 ? "\nChanged " + day(x.time) : "")); }); }
    // ---- deleting asks twice ----
    void erase(const std::vector<std::string>& v) {
        auto s = std::make_shared<ops::Sum>(); start("Looking", [v, s](Job& j) { j.canCancel = false; for (auto& f : v) { ops::Sum x = ops::sum(f, &j); s->bytes += x.bytes; s->files += x.files; s->dirs += x.dirs; } return std::string(); }, [this, v, s](const std::string&) {
            std::string what = v.size() == 1 ? "“" + leaf(v[0]) + "”" : many(v.size()), size = std::to_string(s->files) + (s->files == 1 ? " file" : " files") + (s->dirs ? " and " + std::to_string(s->dirs) + (s->dirs == 1 ? " folder" : " folders") : "") + ", " + ops::human(s->bytes);
            confirm("Delete " + what + "?", size + ".", "Delete", [this, v, what, size] { ask("Really delete " + what + "?", "This is the last question. " + size + " will be gone for good: there is no trash, and nothing can bring them back.", {{"No, keep everything", "", "", "", [this] { asks.pop_back(); say("Nothing was deleted"); }}, {"Yes, delete for good", "", "", "", [this, v] { asks.pop_back(); wipe(v); }, true}}); }); });
    }
    void wipe(const std::vector<std::string>& v) { auto t = std::make_shared<int>(0); start("Deleting", [=](Job& j) { for (auto& f : v) *t += ops::sum(f).files; j.total = *t; for (auto& f : v) { std::string p = onCard(f); if (p.empty()) return std::string("The console's memory can only be read."); std::string e = ops::erase(plat::sd(), p, j); note("delete " + p + (e.empty() ? "" : ": " + e)); if (!e.empty()) return e; } return std::string(); }, [this](const std::string& e) { chosen.clear(); redo(); if (e.empty()) say("Deleted"); else if (e == "Stopped.") info("Stopped", "What was already deleted stays deleted. The rest is still there."); else info("Not everything was deleted", e); }); }
    // ---- looking inside ----
    enum { None, Text, Hex, Picture }; int view = None; std::string vName, vSub; std::vector<std::string> lines; std::vector<uint8_t> raw; float vy = 0, ty1 = 0, vs = 0, again = 0; bool was = false, drag = false; SDL_Texture* pic = nullptr; int pw = 0, ph = 0; size_t pAt = 0; static constexpr float LH = 25; static constexpr Rect BOX{40, 84, 1200, 550};
    bool canvas() override { return view != None; } std::vector<std::pair<Rect, int>> spots; /* what a finger can press below: 0 back, 1 forward, -1 backward */
    void shut() { if (pic) SDL_DestroyTexture(pic); pic = nullptr; view = None; lines.clear(); raw.clear(); raw.shrink_to_fit(); vy = 0; }
    float vMost() const { size_t n = view == Hex ? (raw.size() + 15) / 16 : lines.size(); return std::max(0.f, n * LH + 30 - BOX.h); }
    void showText(const std::string& f, bool hex) {
        shut(); const size_t MOST = hex ? 256 << 10 : 1 << 20; ops::File x; ops::look(f, x); FILE* i = fopen(f.c_str(), "rb"); if (!i) { say("This file can't be read"); return; } raw.resize((size_t)std::min<long long>(MOST, std::max<long long>(0, x.size))); size_t n = raw.empty() ? 0 : fread(raw.data(), 1, raw.size(), i); raw.resize(n); fclose(i); vName = leaf(f); bool cut = x.size > (long long)n; vSub = ops::human(x.size) + (cut ? ", the first " + ops::human((long long)n) + " are shown" : ""); if (hex) { view = Hex; return; }
        size_t odd = 0; for (size_t k = 0; k < n && k < 4096; k++) odd += raw[k] < 9 || (raw[k] > 13 && raw[k] < 32); if (n > 1 && ((raw[0] == 0xFF && raw[1] == 0xFE) || (raw[0] == 0xFE && raw[1] == 0xFF))) { bool le = raw[0] == 0xFF; std::vector<uint8_t> o; for (size_t k = 2; k + 1 < n; k += 2) { uint32_t c = le ? raw[k] | raw[k + 1] << 8 : raw[k] << 8 | raw[k + 1]; for (char z : typing::text(c)) o.push_back((uint8_t)z); } raw.swap(o); n = raw.size(); odd = 0; } if (odd > std::min<size_t>(n, 4096) / 20) { view = Hex; raw.resize(std::min<size_t>(n, 256 << 10)); vSub = ops::human(x.size) + ", not a text"; return; }
        std::string l; size_t wide = 0; auto flush = [&] { lines.push_back(l); l.clear(); wide = 0; }; for (size_t k = raw.size() > 2 && raw[0] == 0xEF && raw[1] == 0xBB ? 3 : 0; k < raw.size();) { // whole characters only; long lines go on below
            unsigned char c = raw[k]; if (c == '\n') { flush(); k++; continue; } if (c == '\r') { k++; continue; } if (c == '\t') { l += "    "; wide += 4; k++; } else if (c < 32 || c == 127) { l += "·"; wide++; k++; } else { size_t m = c < 0x80 ? 1 : c < 0xC2 ? 0 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : c < 0xF5 ? 4 : 0; bool good = m && k + m <= raw.size(); for (size_t q = 1; good && q < m; q++) good = (raw[k + q] & 0xC0) == 0x80; if (good) { l.append((const char*)&raw[k], m); k += m; wide += m == 3 ? 2 : 1; } else { l += "?"; k++; wide++; } }
            if (wide >= 118) { size_t s = l.rfind(' '); if (s != std::string::npos && s > l.size() * 2 / 3) { std::string rest = l.substr(s + 1); l.resize(s); flush(); l = rest; wide = typing::split(l).size(); } else flush(); } } if (!l.empty() || lines.empty()) flush(); raw.clear(); view = Text;
    }
    void showImage(size_t i) {
        shut(); ops::File f = here[i]; std::string p = full(at.back(), f.name); ops::look(p, f); std::vector<uint8_t> b; if (f.size > 40 << 20 || !readFile(p, b)) { say(f.size > 40 << 20 ? "This picture is too large to show" : "This file can't be read"); return; } SDL_Surface* s = IMG_Load_RW(SDL_RWFromConstMem(b.data(), (int)b.size()), 1); if (!s) { showText(p, true); vSub = "This is not a picture that can be shown"; return; } pw = s->w; ph = s->h; const int MAX = 2048; if (s->w > MAX || s->h > MAX) { float k = std::min(MAX / float(s->w), MAX / float(s->h)); SDL_Surface* c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0); SDL_FreeSurface(s); if (!c) { say("There is not enough memory for this"); return; } SDL_SetSurfaceBlendMode(c, SDL_BLENDMODE_NONE); s = SDL_CreateRGBSurfaceWithFormat(0, std::max(1, int(c->w * k)), std::max(1, int(c->h * k)), 32, SDL_PIXELFORMAT_RGBA32); if (s) SDL_BlitScaled(c, nullptr, s, nullptr); SDL_FreeSurface(c); if (!s) { say("There is not enough memory for this"); return; } }
        pic = SDL_CreateTextureFromSurface(gfx::ren, s); SDL_FreeSurface(s); if (!pic) { say("There is not enough memory for this"); return; } SDL_SetTextureBlendMode(pic, SDL_BLENDMODE_BLEND); pAt = i; stack.back().focus = (int)i; vName = f.name; vSub = std::to_string(pw) + " x " + std::to_string(ph) + ", " + ops::human(f.size); view = Picture;
    }
    void nextImage(int d) { for (size_t k = 1; k <= here.size(); k++) { size_t i = (pAt + here.size() + (d > 0 ? k : here.size() - k)) % here.size(); if (!here[i].dir && image(here[i].name)) { if (i != pAt) { showImage(i); if (view == None) view = None; } return; } } }
    void canvasInput(const Input& in, uint32_t down, float dt) override {
        if (in.touching && !was) { x0_ = in.tx; y0_ = in.ty; } if (!in.touching && was && y0_ > 640 && std::fabs(x0_ - lastX) < 30) for (auto& q : spots) if (q.first.has(x0_, y0_)) { was = false; down |= q.second == 0 ? B_B : q.second > 0 ? B_R : B_L; break; } if (in.touching) lastX = in.tx; if (down & B_B) { shut(); redo(); return; } if (view == Picture) { if (down & (B_LEFT | B_L)) nextImage(-1); else if (down & (B_RIGHT | B_R)) nextImage(1); if (!in.touching && was && std::fabs(x0_ - lastX) > 80) nextImage(lastX < x0_ ? 1 : -1); was = in.touching; return; }
        uint32_t d = down, rep_ = B_UP | B_DOWN | B_L | B_R | B_ZL | B_ZR; if ((in.held & rep_) && !down) { if ((again -= dt) <= 0) { again = .05f; d |= in.held & rep_; } } else if (down) again = .3f; if (d & B_UP) vy -= LH * 2; if (d & B_DOWN) vy += LH * 2; if (d & (B_L | B_LEFT)) vy -= BOX.h - LH * 2; if (d & (B_R | B_RIGHT)) vy += BOX.h - LH * 2; if (d & B_ZL) vy = 0; if (d & B_ZR) vy = vMost(); vy += in.ly * 900 * dt;
        if (in.touching) { if (!was) { ty1 = in.ty; vs = vy; } vy = vs + ty1 - in.ty; } was = in.touching; vy = std::clamp(vy, 0.f, vMost());
    }
    float lastX = 0, x0_ = 0, y0_ = 0;
    void canvasDraw(float) override {
        Rect t{340, 14, 600, 62}; pearl(t, 31); gfx::text(vName, 640, 36, 22, th.text, true, gfx::C, 550); gfx::text(vSub, 640, 60, 14.5f, th.dim, false, gfx::C, 550); pearl(BOX, 30); Rect c = grow(BOX, -8);
        if (view == Picture && pic) { int tw, th_; SDL_QueryTexture(pic, nullptr, nullptr, &tw, &th_); float k = std::min({(BOX.w - 40) / pw, (BOX.h - 40) / ph, std::max(1.f, std::min(8.f, 256.f / std::max(pw, ph)))}), w = pw * k, h = ph * k; gfx::tex(pic, {640 - w / 2, BOX.y + BOX.h / 2 - h / 2, w, h}); }
        else { gfx::Cut cut(c); int a = std::max(0, int(vy / LH) - 1), n = int(BOX.h / LH) + 3; for (int i = a; i < a + n; i++) { float y = BOX.y + 28 + i * LH - vy; if (view == Text) { if (i >= (int)lines.size()) break; if (!lines[i].empty()) { float w = gfx::textW(lines[i], 16.5f); gfx::text(lines[i], BOX.x + 28, y, w > BOX.w - 56 ? 16.5f * (BOX.w - 56) / w : 16.5f, th.text); } }
            else { size_t o = size_t(i) * 16; if (o >= raw.size()) break; char b[16]; snprintf(b, sizeof b, "%06X", (unsigned)o); gfx::text(b, BOX.x + 28, y, 16, th.dim); for (size_t k = 0; k < 16 && o + k < raw.size(); k++) { snprintf(b, sizeof b, "%02X", raw[o + k]); gfx::text(b, BOX.x + 150 + k * 40 + (k > 7 ? 14 : 0), y, 16, th.text, false, gfx::C); char z[2] = {raw[o + k] > 32 && raw[o + k] < 127 ? char(raw[o + k]) : ' ', 0}; if (z[0] != ' ') gfx::text(z, BOX.x + 860 + k * 19, y, 16, th.accent, false, gfx::C); } } } }
        float m = view == Picture ? 0 : vMost(); if (m > 0) { float H = BOX.h - 60, h = std::max(30.f, H * BOX.h / (BOX.h + m)); gfx::rr({BOX.x + BOX.w - 16, BOX.y + 30 + (H - h) * vy / m, 5, h}, 2.5f, fade(th.text, .28f)); }
        taps.clear(); float x = 1256, w = 40; std::vector<std::pair<const char*, std::string>> v{{"B", "Back"}}; if (view == Picture) v.push_back({"R", "Next"}), v.push_back({"L", "Before"}); else v.push_back({"R", "Page"}), v.push_back({"L", "Page back"}); for (auto& k : v) w += gfx::textW(k.second, 17, true) + 48; pearl({1280 - w - 8, 645, w + 40, 54}, 24); spots.clear(); for (auto& k : v) { float e = x; hint(x, k.first, k.second); spots.push_back({{x, 640, e - x + 12, 80}, k.first[0] == 'B' ? 0 : k.first[0] == 'R' ? 1 : -1}); x -= 18; } taps.clear();
    }
};
int main(int argc, char** argv) { return runTool<Files>(argc, argv, "fileSU", "1.0.0"); }
