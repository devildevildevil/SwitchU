// swiiSU - a home for the whole console: Switch games, homebrew, emulated games and system controls.
#include <sys/stat.h>
#include "version.hpp"
#include "boost.hpp"
#include "gif.hpp"
#include "jpeg.hpp"
#include "receive.hpp"
#include "keep.hpp"
#include "keys.hpp"
#include "activity.hpp"
#include "art.hpp"
#include "dee.hpp"
#include "clip.hpp"
#include "gfx.hpp"
#include "library.hpp"
#include "net.hpp"
#include "unzip.hpp"
#include "online.hpp"
#include "pack.hpp"
#include "saves.hpp"
#include "settings.hpp"
#include "wifi.hpp"
#include "status.hpp"
#include "tico.hpp"
#include "ui.hpp"
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <ctime>
#include <functional>
#include <memory>
#include <set>
#ifdef main
#undef main
#endif

struct Theme { Col base, base2, panelA, panelB, card, line, text, dim, accent, a, b, onAccent, shade; };
static const uint32_t kAccents[6][3] = {{0x55C8F2, 0xC77CF0, 0x5F6FD6}, {0x4FD8C0, 0x4B9BF0, 0x1E8796}, {0xFFC35A, 0xFF7E8A, 0xC2553F}, {0xFF8FB6, 0xB48CFF, 0xB34C8B}, {0x9BE36B, 0x3CC7B4, 0x2F8560}, {0xB9BDCB, 0x7C829A, 0x5B6078}}; // ring start, ring end, solid
static const char* kAccentNames[6] = {"Iris", "Lagoon", "Sunrise", "Blossom", "Meadow", "Graphite"};
struct View { std::string title, key; std::vector<Entry> items; int focus = 0; float scroll = 0; };
struct Row { std::string label; std::function<void()> go; std::string value; bool danger = false; std::function<void(int)> adjust; std::function<float()> level; std::string icon; std::string file; }; // file: what the preview beside the list shows
struct Popup { std::string title, text; std::vector<Row> rows; int focus = 0; float open = 0, scroll = 0; bool side = false, left = false, clear = false, loose = false, preview = false; std::function<Popup()> rebuild; std::function<void()> closed; }; // closed: runs when the user leaves it // loose: a finger scrolled it, so the list no longer follows the focus
struct Beep { float f = 0, vol = 0, t = 0; } static gBeep;

static void audioCb(void*, uint8_t* out, int len) { // short soft tones, synthesised so no sound files are needed
    auto* s = (int16_t*)out;
    for (int i = 0; i < len / 4; i++) {
        float v = gBeep.vol > .001f ? (std::sin(gBeep.t * gBeep.f * 6.2832f) + .3f * std::sin(gBeep.t * gBeep.f * 12.566f)) * gBeep.vol * 5200 : 0;
        gBeep.t += 1 / 48000.f; gBeep.vol *= .9996f; s[2 * i] = s[2 * i + 1] = int16_t(v);
    }
    clip::mix(s, len / 4); music::mix(s, len / 4);
}

class App {
    Library lib; Store st; Theme th; Status stat; float statT = 9, time = 0;
    View tabs[6]; std::vector<View> stack; int tab = 0; std::vector<Popup> pops;
    float focusT = 1, tabX = -1, viewT = 0, squish = 0; std::string toast; float toastT = 0;
    Rect ringR{0, 0, 0, 0}, ringV{0, 0, 0, 0}, zoomR{0, 0, 0, 0}; bool ringSnap = true; Entry zoomE; std::string later, lastTitle; struct Pace { int n = 0, slow = 0, bad = 0; double sum = 0; } paces[7]; float slowFor = 0, still = 0, nap = 0; int skip = 0; float titleT = 1;
    int hx = 0, hy = 0; float homeScroll = 0, pageX = 0, pageDrag = 0;
    std::string bgId, bgPrev; float bgT = 1; std::string details; float detT = 0;
    uint32_t prevHeld = 0; float rep = 0; int repN = 0; int flowX = 0, flowY = 1; struct Ghost { Entry e; Rect r; Slot s; bool slot, recent; float at; }; std::vector<Ghost> ghosts; float ghostT = 9; struct Stage { std::string id; Entry e; int mode = 0; Col a{}, b{}; } stNow, stOld, stNext; float stT = 1, stWait = 0; bool scanOk = true, asked = false; int scanTries = 0; float scanWait = 0; bool leaving = false, quitNow = false; float leaveT = 0; int moving = -1; std::vector<Slot> before; bool holdMove = false, stepped = false, fingerMove = false; float aHold = -1, touchHold = 0, edgeT = 0;
    bool wasTouch = false, dragged = false; float t0x = 0, t0y = 0, lx = 0, ly = 0, fling = 0;
    SDL_Thread* scan = nullptr; SDL_atomic_t scanDone{0}; Library fresh; SDL_AudioDeviceID aud = 0; Entry userE; std::string user;
    std::vector<std::pair<Rect, uint32_t>> hot; // touchable hints

    std::vector<Page> pages_; Page raP; std::unique_ptr<Job> job; std::set<std::string> have; Accounts acc; std::vector<RaGame> raGames; std::map<std::string, int> raIds; bool raAsked = false;
    std::vector<SaveInfo> svHere; std::vector<SaveCopy> svCopies; std::string clipId, clipOn; float clipT = 0; float cropZ = 1, cropX = .5f, cropY = -1, cropT = 0; int cropF = 0; int cropL = 0; float picTa = 1; plat::News heard = plat::NoNews; std::string runEnt; bool sound = false;
    struct Hd { std::vector<std::pair<Entry, int>> todo; Job job; SDL_Thread* th = nullptr; SDL_mutex* mx = nullptr; std::vector<std::string> got, bad; std::atomic<int> news{0}; std::atomic<bool> done{false}; bool tried = false; } hd; std::set<std::string> hdBad;
    SDL_Texture* shot = nullptr; float back = -1, backWait = 0, soft = 0, keptFor = 9, artLate = 9; size_t keptPops = 0; bool resuming = false; int stalls = 0; // the suspended game's last picture and its way to the tile
    static constexpr float PX = 85, PY = 88, PW = 1110, PH = 544, GX = 119, GW = 1042, GAP = 26, PAD = 18;
    static constexpr float HX = 83, HY = 121, HC = 142, HG = 20, STRIDE = 1174; // Home: 7 x 3 cells, the next page peeks in at the edge
    bool onHome() const { return tab == 0 && stack.empty() && pages_.empty(); }
    static const int RA = 4, SYS = 5, TABS = 6;
    Page* card() { return !pages_.empty() ? &pages_.back() : tab == RA && stack.empty() ? &raP : nullptr; }
    bool inGroups() const { return tab == 3 || (!stack.empty() && stack.back().key.rfind("c:", 0) == 0); } // the tab, or a collection opened from Home: both look and work the same
    int groupLook() const { return inGroups() ? st.groupView ? st.groupView : st.carousel ? 2 : 1 : 0; } // this tab may look different from the others: 1 grid, 2 carousel, 3 list
    bool rows() { return groupLook() == 3 && !card() && !onHome(); }
    bool car() { return (groupLook() ? groupLook() == 2 : st.carousel) && !card() && !onHome() && ((tab >= 1 && tab <= 3) || inGroups()); }
    static bool isGame(const Entry& e) { return e.kind == Kind::Title || e.kind == Kind::Homebrew || e.kind == Kind::Rom; }
    void enter(int fy = 1, int fx = 0) { flowY = fy; flowX = fx; viewT = ghosts.empty() || ghostT > .3f ? 0 : -.10f; focusT = 0; ringSnap = true; } // fy: 1 going deeper, -1 coming back; fx: side the tab lies on
    View& view() { return stack.empty() ? tabs[tab] : stack.back(); }
    void beep(float f, float v) { if (!sound || !st.sound || !st.fxVol) return; if (aud) SDL_LockAudioDevice(aud); gBeep = {dee::on ? f * 1.34f : f, v * st.fxVol / 7.f, 0}; if (aud) SDL_UnlockAudioDevice(aud); }
    void say(const std::string& s) { toast = s; toastT = 3.2f; }

    void theme() {
        auto& k = kAccents[st.accent]; dee::on = st.look == 2; if (dee::on) { st.light = true; dee::colors(th, st.accent, k); th.line = rgb(0x8E9CA8, .30f); th.onAccent = rgb(0xFFFFFF); return; }
        if (st.light) th = {rgb(0xF7F6FA), rgb(0xECEDF3), rgb(0xF3F0FA), rgb(0xE3EAF1), rgb(0xFFFFFF), rgb(0x3E3650, .12f), rgb(0x3F3848), rgb(0x6C6478), rgb(k[2]), rgb(k[0]), rgb(k[1]), rgb(0xFFFFFF), rgb(0x5A4C86)};
        else th = {rgb(0x1B1924), rgb(0x12111A), rgb(0x343145), rgb(0x252535), rgb(0x45425A), rgb(0xFFFFFF, .14f), rgb(0xF6F4FB), rgb(0xBAB4C9), rgb(k[2]), rgb(k[0]), rgb(k[1]), rgb(0xFFFFFF), rgb(0x05040A)};
    }
    int themeNo() const { return st.look == 2 ? 2 : !st.light; } static const char* themeName(int i) { static const char* n[] = {"Light", "Dark", "3dee"}; return n[i]; } void setTheme(int i) { i = (i + 3) % 3; st.look = i == 2 ? 2 : 0; st.light = i != 1; theme(); st.save(); rebuild(); }
    static Entry act(const char* id, const char* n, const char* ic, const char* sub) { Entry e; e.id = std::string("a:") + id; e.name = n; e.icon = ic; e.sub = sub; return e; }
    static std::string toolPath(const std::string& a) { std::string n = a == "cheats" ? "cheatsu" : a == "logbook" ? "logbook" : a == "tico" ? "tico-nect" : a == "boost" ? "boostsu" : a == "files" ? "filesu" : a == "sync" ? "syncsu" : "swiisu-updater"; return "/switch/" + n + "/" + n + ".nro"; } // the apps that come with swiiSU
    void tool(const std::string& a) { std::string p = toolPath(a); for (auto& h : lib.homebrew) if (h.path == p) { launch(Entry(h)); return; } say("It is not on the SD card. Refresh the library if you just added it"); }
    void actions() {
        lib.actions = {act("settings", "Settings", "gear", "Everything the console can be set to"), act("album", "Album", "album", "Your screenshots and videos"), act("controllers", "Controllers", "controllers", "Pair any controller, DualSense and Xbox included"), act("mii", "Mii Editor", "face", "Create and edit Miis"),
            act("quick", "Quick settings", "sliders", "Brightness, volume and airplane mode"), act("look", "Appearance", "sun", "Light or dark theme, background and colors"), act("saves", "Save transfer", "transfer", "Copy game saves between the original system and emuMMC"), act("drawer", "All apps", "apps", "Everything on the console in one place"), act("art", "Download artwork", "download", "Fill in missing pictures for your library"), act("icons", "Console icons", "cart", "iiSU's own console icons, for your consoles"), act("accounts", "Online accounts", "key", "iiDB, SteamGridDB and RetroAchievements"), act("backup", "Backup and restore", "folder", "Keep your Home and settings safe"), act("setup", "Setup guide", "info", "Go through the first steps again"),
            act("main", "Homebrew Menu", "home", "Open swiiSU in place of the Homebrew Menu, or go back"), act("logbook", "Activity Logbook", "pen", "When you played, how often and for how long"), act("cheats", "cheatSU", "bolt", "Cheats for the game that is open"), act("tico", "tico-nect", "pad", "Connects TICO's emulators to swiiSU"), act("updates", "swiiSU UPDATER", "download", "New versions of swiiSU and your homebrew"), act("boost", "boostSU", "bolt", "Overclock on and off, with a guard that looks after the console"), act("files", "fileSU", "folder", "Look through the SD card, move, rename and delete"), act("sync", "syncSU", "transfer", "Folders that stay the same here, on your PC and your server"), act("info", "System information", "info", "Firmware, Atmosphère and storage"),
            act("rescan", "Refresh library", "refresh", "Look for new games and apps"), act("search", "Search", "search", "Find anything on the console"), act("sleep", "Sleep", "moon", "Put the console to sleep"),
            act("restart", "Restart", "bolt", "Restart the console"), act("off", "Power off", "power", "Turn the console off"), act("exit", "Exit swiiSU", "exit", "Return to the HOME Menu")};
        auto& v = lib.actions; auto at = [&](const char* id) { return std::find_if(v.begin(), v.end(), [&](const Entry& e) { return e.id == std::string("a:") + id; }); }; for (auto t : {"cheats", "updates", "logbook", "tico", "boost", "files", "sync"}) if (!exists(plat::sd() + toolPath(t))) v.erase(at(t)); v.insert(at("saves"), act("music", "Music", "note", "Background music, its volume, or no music at all"));
        if (plat::isHome()) { for (auto id : {"main", "exit"}) v.erase(at(id)); v.insert(at("quick"), {act("user", "Users", "face", "Switch, add, rename and more"), act("page", "My profile", "pin", "What you played, and for how long"), act("net", "Internet settings", "wifi3", "Choose a network")}); v.insert(at("info"), {act("hbmenu", "Homebrew Menu", "apps", "The original one"), act("memory", "App memory", "bolt", "Give emulators more memory")}); }
        if (plat::isHome() || homeReady()) v.insert(at("info"), act("home", "HOME Menu", "home", plat::isHome() ? "Go back to Nintendo's menu" : "Start the console with swiiSU"));
    }
    void setItems(View& v, std::vector<Entry> n) { // keep the same item focused when the list changes
        std::string id = v.focus < (int)v.items.size() ? v.items[v.focus].id : ""; v.items = std::move(n); int f = -1;
        for (size_t i = 0; i < v.items.size(); i++) if (v.items[i].id == id) f = (int)i;
        v.focus = f >= 0 ? f : std::clamp(v.focus, 0, std::max(0, (int)v.items.size() - 1));
    }
    // Home widgets start with "w:"; pictures with "p:". Everything else is a library id.
    decltype(Store::recent) wasRecent; // while something opens, the tiles behind it stay as they were
    std::vector<const Entry*> recents(bool list = false) const { std::vector<const Entry*> v; for (auto& r : leaving ? wasRecent : st.recent) if (auto* e = lib.find(r.first)) if (e->kind == Kind::Title || e->kind == Kind::Rom || (list && plays(*e))) v.push_back(e); return v; } // games only, also emulated ones: no apps. The list has flipSU too
    std::vector<const Entry*> topPlayed() const { std::vector<const Entry*> v; for (auto* l : {&lib.titles, &lib.roms}) for (auto& e : *l) if (auto* q = lib.find(e.id)) if (q->minutes > 0) v.push_back(q); std::stable_sort(v.begin(), v.end(), [](const Entry* a, const Entry* b) { return a->minutes > b->minutes; }); return v; }
    bool homemade(const Entry& e) const { return e.kind == Kind::Homebrew || (e.kind == Kind::Title && ((e.tid >> 48 != 0x0100) != (st.later.count(e.id) > 0))); } // numbers of real Switch games start with 0100; the user can correct a guess
    std::vector<Entry> games() const { auto v = lib.titles; for (auto& e : lib.homebrew) if (plays(e)) v.push_back(e); auto low = [](std::string s) { for (auto& c : s) c = char(tolower((unsigned char)c)); return s; }; std::stable_sort(v.begin(), v.end(), [&](const Entry& a, const Entry& b) { bool x = homemade(a), y = homemade(b); return x != y ? y : low(a.name) < low(b.name); }); return v; } // games from A to Z, then everything homemade from A to Z
    std::vector<Entry> tools() const { std::vector<Entry> v; for (auto& e : lib.homebrew) if (!plays(e)) v.push_back(e); return v; } // ...and not with the apps
    static bool plays(const Entry& e) { return e.path == "/switch/flipsu/flipsu.nro"; }
    Entry resolve(int i) const {
        const Slot& s = st.slots[i]; Entry e; e.id = s.ref;
        if (s.ref == "w:recent") { // several of these show the last, second to last, and so on, in reading order
            int k = 0; for (auto& o : st.slots) if (o.ref == s.ref && (o.x / HOME_COLS != s.x / HOME_COLS ? o.x < s.x : o.y != s.y ? o.y < s.y : o.x < s.x)) k++;
            auto v = recents(); if (k < (int)v.size()) return *v[k]; e.id = "w:none"; e.name = "Recently played"; e.sub = "Fills in after you play something"; e.icon = "play"; return e;
        }
        if (s.ref == "w:recentlist") { e.name = "Recent games"; e.icon = "play"; return e; } if (s.ref == "w:top") { e.name = "Top played"; e.icon = "trophy"; return e; } if (s.ref == "w:wifi") { e.name = "Wi-Fi"; e.icon = "wifi3"; return e; } if (s.ref == "w:ra") { e.name = "Achievements"; e.icon = "trophy"; return e; }
        if (s.ref == "w:text") { e.name = "Text"; e.icon = "pen"; return e; } if (s.ref == "w:song") { e.name = stem(s.art); e.icon = "note"; return e; } if (s.ref == "w:clock") { e.name = "Clock"; e.icon = "refresh"; return e; } if (s.ref == "w:boost") { e.name = "Boost"; e.icon = "bolt"; return e; } if (s.ref == "w:battery") { e.name = "Battery"; e.icon = "bolt"; return e; }
        if (s.ref.rfind("p:", 0) == 0) { e.art = s.ref.substr(2); e.name = "Picture"; e.icon = "album"; return e; }
        if (auto* f = lib.find(s.ref)) return *f; e.id = "w:none"; e.name = scan ? "Loading" : "Not found"; e.sub = scan ? "" : "This item is no longer on the SD card"; e.icon = "info"; return e;
    }
    bool cur(Entry& e) { if (onHome()) { int i = st.at(hx, hy); if (i < 0) return false; e = resolve(i); return true; } View& v = view(); if (v.items.empty()) return false; e = v.items[v.focus]; return true; }
    std::vector<Entry> inGroup(const std::string& id) const { auto v = lib.groupOf(st, id); v.push_back(act("editgroup", "Edit the games in this collection", "pen", "Add games or take them out")); return v; } // its games, then the way to change them
    static bool real(const Entry& e) { return e.id.rfind("w:", 0) && e.id.rfind("p:", 0); }
    int pages() const { // one empty page at the end, and only when something stays on the page before it: what is being held doesn't count
        int last = -1; for (int i = 0; i < (int)st.slots.size(); i++) if (i != moving) last = std::max(last, st.slots[i].x / HOME_COLS); int n = last + 2; if (moving >= 0) n = std::max(n, grab.x / HOME_COLS + 1); return std::max(n, 1); }
    void tidy() { // no empty pages in between
        for (int p = 0;; p++) { bool here = false, later = false; for (auto& s : st.slots) { here |= s.x / HOME_COLS == p; later |= s.x / HOME_COLS > p; } if (!later) break; if (here) continue; for (auto& s : st.slots) if (s.x / HOME_COLS > p) s.x -= HOME_COLS; if (hx / HOME_COLS > p) { hx -= HOME_COLS; pageX -= 1; } p--; }
        hx = std::min(hx, pages() * HOME_COLS - 1); }
    // ---- undo and redo: up to three steps, offered for five seconds ----
    std::vector<std::vector<Slot>> undone, redone; std::vector<Slot> seen; bool seenOk = false; float undoT = 0;
    static bool alike(const std::vector<Slot>& a, const std::vector<Slot>& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); i++) { auto &p = a[i], &q = b[i]; if (p.ref != q.ref || p.x != q.x || p.y != q.y || p.w != q.w || p.h != q.h || p.art != q.art || p.zoom != q.zoom || p.px != q.px || p.py != q.py || p.look != q.look || p.opt != q.opt || p.turn != q.turn || p.flip != q.flip) return false; } return true; }
    static void keep3(std::vector<std::vector<Slot>>& v, const std::vector<Slot>& s) { v.push_back(s); if (v.size() > 3) v.erase(v.begin()); }
    void watch(float dt) { if (!seenOk || st.fresh) { seen = st.slots; seenOk = true; } if (undoT > 0) undoT -= dt; if (moving < 0 && pops.empty() && pages_.empty() && !alike(seen, st.slots)) { keep3(undone, seen); redone.clear(); seen = st.slots; undoT = 5; } }
    bool canUndo() const { return onHome() && undoT > 0 && moving < 0 && !undone.empty(); } bool canRedo() const { return onHome() && undoT > 0 && moving < 0 && !redone.empty(); }
    void stepBack(bool back) { if (back ? !canUndo() : !canRedo()) return; auto &from = back ? undone : redone, &to = back ? redone : undone; keep3(to, st.slots); st.slots = from.back(); from.pop_back(); seen = st.slots; undoT = 5; hx = std::min(hx, pages() * HOME_COLS - 1); st.save(); focusT = 0; beep(back ? 520 : 640, .6f); }
    int page() const { return hx / HOME_COLS; } Slot grab;
    Rect slotRect(int x, int y, int w, int h) const { return {HX + (x % HOME_COLS) * (HC + HG) + (x / HOME_COLS - pageX) * STRIDE + pageDrag, HY + y * (HC + HG), w * (HC + HG) - HG, h * (HC + HG) - HG}; }
    void homeTo(int x, int y) { if (x < 0 || x >= pages() * HOME_COLS || y < 0 || y >= HOME_ROWS) return; int a = st.at(hx, hy), b = st.at(x, y), p = page(); hx = x; hy = y; if (a < 0 || a != b) { focusT = 0; beep(p != page() ? 520 : 620, .5f); } }
    void toPage(int p) { p = std::clamp(p, 0, pages() - 1); if (p != page()) homeTo(p * HOME_COLS + (p > page() ? 0 : HOME_COLS - 1), hy); }
    void pickUp(int i) { thump(); before = st.slots; grab = st.slots[i]; moving = i; stepped = false; hx = grab.x; hy = grab.y; squish = 1; beep(760, .5f); }
    void drop(bool keep) { if (moving < 0) return; if (!keep) { st.slots = before; hx = grab.x; hy = grab.y; } moving = -1; holdMove = fingerMove = false; before.clear(); tidy(); st.save(); squish = 1; beep(560, .6f); thump(); }
    void homeMove(int dx, int dy) {
        int i = st.at(hx, hy);
        if (moving >= 0) {
            Slot s = st.slots[moving]; int pg = s.x / HOME_COLS, x = s.x + dx, y = std::clamp(s.y + dy, 0, HOME_ROWS - s.h);
            if (dx > 0 && x + s.w > (pg + 1) * HOME_COLS) x = (pg + 1) * HOME_COLS; if (dx < 0 && x < pg * HOME_COLS) x = pg * HOME_COLS - s.w; // on to the next page
            if (x < 0 || x + s.w > pages() * HOME_COLS || (x == s.x && y == s.y)) return; stepped = true; { int o = -1; for (size_t k = 0; k < before.size(); k++) if (before[k].x == grab.x && before[k].y == grab.y) o = (int)k; if (o < 0) return; st.slots = before; st.place(o, x, y, s.w, s.h); }
            for (size_t k = 0; k < st.slots.size(); k++) if (st.slots[k].x == x && st.slots[k].y == y) moving = (int)k; hx = x; hy = y; beep(700, .4f); return;
        }
        int x = hx, y = hy; if (i >= 0) { auto& s = st.slots[i]; if (dx) x = dx > 0 ? s.x + s.w : s.x - 1; if (dy) y = dy > 0 ? s.y + s.h : s.y - 1; } else { x += dx; y += dy; } homeTo(x, y);
    }
    static std::string called(const std::string& f) { std::string n = f.substr(f.rfind('/') + 1); n = n.substr(0, n.rfind('.')); std::replace(n.begin(), n.end(), '_', ' '); return n; }
    bool typeIn(const std::string& p, std::string& o, size_t most = 100) { // our own keyboard; the screen behind it is painted once
        bool kept = false; auto paint = [&] { SDL_SetRenderDrawColor(gfx::ren, th.base.r, th.base.g, th.base.b, 255); SDL_RenderClear(gfx::ren); backdrop(0); if (details.empty()) grid(0); header(); }; bool ok = keys::ask(p, o, {st.light, false, th.panelA, th.panelB, th.card, th.text, th.dim, th.accent, th.a, th.b, th.shade, [this] { beep(1180, .32f); }, most}, [&] { if (kept) { gfx::held(); return; } if (gfx::hold(true)) { paint(); gfx::hold(false); kept = true; gfx::held(); } else paint(); }, [this] { if (heard == plat::NoNews) heard = plat::news(); return heard != plat::NoNews; }); keptPops = 0; zoomKept = false; typed = true; return ok;
    }
    void putAt(const std::string& ref, int w, int h) { while (w > 1 && !st.isFree(hx, hy, w, h)) w--; while (h > 1 && !st.isFree(hx, hy, w, h)) h--; if (st.isFree(hx, hy, w, h)) { Slot q; q.ref = ref; q.x = hx; q.y = hy; q.w = w; q.h = h; st.slots.push_back(q); } st.save(); pops.clear(); focusT = 0; squish = 1; beep(880, .7f); }
    void pick(const std::string& title, const std::vector<Entry>& v) {
        Popup p; p.title = title; if (v.empty()) p.text = "Nothing found here yet."; for (auto& e : v) { std::string id = e.id; p.rows.push_back({e.name, [this, id] { putAt(id, 1, 1); }, st.pinned(e.id) ? "On Home" : e.kind == Kind::Rom ? sysDef(e.sys)->tag : ""}); } show(p);
    }
    void addMenu() {
        Popup p; p.title = "Add to this space"; auto row = [&](const char* l, const char* ic, std::function<void()> f) { p.rows.push_back({l, f, "", false, nullptr, nullptr, ic}); };
        row("Recently played", "play", [this] { putAt("w:recent", 3, 2); }); row("Recent games list", "play", [this] { putAt("w:recentlist", 2, 2); }); row("Top played", "trophy", [this] { putAt("w:top", 2, 2); }); row("Achievements", "trophy", [this] { putAt("w:ra", 2, 1); }); row("Switch game", "console", [this] { pick("Switch games", games()); }); row("Homebrew", "apps", [this] { pick("Homebrew", lib.homebrew); });
        row("Emulated game", "pad", [this] { pick("Emulated games", lib.roms); }); row("Console", "cart", [this] { pick("Consoles", lib.systems()); }); row("Collection", "folder", [this] { if (lib.groups.empty()) say("Make one first: press {X} on a game and choose Add to collection."); else pick("Collections", lib.groups); }); row("System tool", "gear", [this] { pick("System tools", lib.actions); });
        row("Picture", "album", [this] { Popup q; q.title = "Pictures"; auto v = pictures(); q.text = drawings().empty() ? "Share a drawing as a GIF in flipSU and it appears here, moving. Your own .jpg, .png and .gif files go in /config/swiisu/pictures on the SD card." : ""; for (auto& f : drawings()) q.rows.push_back({called(f), [this, f] { putAt("p:" + f, 2, 2); }, "flipSU"}); for (auto& f : v) q.rows.push_back({f.substr(f.rfind('/') + 1), [this, f] { putAt("p:" + f, 3, 1); }}); show(q); });
        row("Custom", "folder", [this] { customMenu(); }); row("Text", "pen", [this] { int n = (int)st.slots.size(); putAt("w:text", 2, 1); int i = st.at(hx, hy); if ((int)st.slots.size() > n && i >= 0) { writeLine(0); show(textMenu()); } });
        row("Clock", "refresh", [this] { putAt("w:clock", 2, 1); }); row("Battery", "bolt", [this] { putAt("w:battery", 1, 1); }); if (exists(plat::sd() + toolPath("boost"))) row("Boost", "bolt", [this] { putAt("w:boost", 2, 1); }); row("Wi-Fi", "wifi3", [this] { putAt("w:wifi", 1, 1); }); show(p); beep(560, .5f);
    }
    void toggle(const Entry& e) { bool on = st.pinned(e.id); if (on) st.remove(e.id); else st.add(e.id, 1, 1); say(on ? "Removed from Home" : "Added to Home"); beep(700, .5f); }
    void rebuild() {
        strips.clear(); needs.clear(); lib.index(st); emuKey.clear(); { std::string r = plat::running(); runEnt = r.empty() || r[0] != '/' ? r : lib.find(st.openId) ? st.openId : "h:" + r; }
        setItems(tabs[1], games()); { std::vector<Entry> v; for (auto e : lib.systems()) { if (auto* q = lib.find(e.id)) e = *q; v.push_back(e); } auto t = tools(); v.insert(v.end(), t.begin(), t.end()); setItems(tabs[2], v); } { auto v = lib.groups; Entry n = act("newgroup", "New collection", "plus", "Choose a name, then pick the games"); v.push_back(n); setItems(tabs[3], v); } if (sysMove < 0) setItems(tabs[SYS], sysTiles()); // emulated consoles stand first among the homebrew they run on
        for (auto& v : stack) if (v.key.rfind("c:", 0) == 0) setItems(v, inGroup(v.key));
        for (auto& v : stack) if (v.key.rfind("s:", 0) == 0) setItems(v, lib.romsOf(v.key.substr(2)));
    }
    static int scanTh(void* p) { plat::backgroundThread(); auto* a = (App*)p; a->scanOk = scanAll(a->fresh); if (a->scanOk) { saveRomCache(a->fresh); if (!a->fresh.titles.empty()) saveNames(a->fresh); } SDL_AtomicSet(&a->scanDone, 1); return 0; }
    void prepareAll() { // every picture gets its ready-made copy now, quietly, so nothing has to be decoded the moment it is needed
        std::vector<std::pair<Entry, int>> v; auto add = [&](const Entry& e) { v.push_back({e, art::Square}); if (!e.hero.empty()) { v.push_back({fileEntry(e.hero, "x:"), art::Screen}); v.push_back({fileEntry(e.hero, "p:"), art::Wide}); } }; for (auto& s : st.slots) if (auto* e = lib.find(s.ref)) if (isGame(*e)) add(*e); for (auto& t : lib.titles) if (auto* e = lib.find(t.id)) add(*e); art::prepare(std::move(v));
    }
    void rescan(bool user = false) { asked = asked || user; if (scan) return; fresh = {}; SDL_AtomicSet(&scanDone, 0); scan = SDL_CreateThreadWithStackSize(scanTh, "scan", 512 * 1024, this); }
    void scanPoll(float dt) {
        if (!scan && scanWait > 0 && (scanWait -= dt) <= 0) rescan(); if (!scan || !SDL_AtomicGet(&scanDone)) return; SDL_WaitThread(scan, nullptr); scan = nullptr;
        note(scanOk ? "scan done: " + std::to_string(fresh.titles.size()) + " Switch, " + std::to_string(fresh.homebrew.size()) + " apps, " + std::to_string(fresh.roms.size()) + " emulated" : "scan failed: the SD card did not answer");
        if (!scanOk) { if (scanTries++ < 3) scanWait = 4; if (asked || scanTries > 3) say("The SD card didn't answer. Your library was kept."); asked = false; return; } // a half-read card must never replace a good library
        scanTries = 0; asked = false; if (!fresh.titles.empty() || lib.titles.empty()) lib.titles = std::move(fresh.titles); lib.homebrew = std::move(fresh.homebrew); lib.roms = std::move(fresh.roms); lib.media = std::move(fresh.media); pack::look(); tico::modules(true); rebuild(); prepareAll(); greenRead = false;
    }

    // ---- grid ----
    int cols() const { return groupLook() == 3 ? 1 : st.cols; } static constexpr float RH = 92, RG = 14; float stepY() const { return groupLook() == 3 ? RH + RG : tile() + GAP; }
    float tile() const { return (GW - GAP * (st.cols - 1)) / st.cols; }
    bool filled(const View& v) const { return v.key.rfind("c:", 0) == 0 && groupLook() != 3 && !v.items.empty() && v.items.back().id == "a:editgroup"; } // a collection: its last row fills the width, and the button to edit it lies below
    Rect tileRect(const View& v, int i) const { if (filled(v)) { int n = (int)v.items.size() - 1, c = cols(), row = i / c, last = (n - 1) / c, in = n % c; float t = tile(); if (i == n) return {GX, PY + PAD + (n ? (last + 1) * (t + GAP) : 0) - v.scroll, GW, 66}; if (in && row == last && !st.loose.count(v.key)) { float w = (GW - GAP * (in - 1)) / in; return {GX + (i % c) * (w + GAP), PY + PAD + row * (t + GAP) - v.scroll, w, t}; } } if (groupLook() == 3) return {GX, PY + PAD + i * (RH + RG) - v.scroll, GW, RH}; float t = tile(); return {GX + (i % cols()) * (t + GAP), PY + PAD + (i / cols()) * (t + GAP) - v.scroll, t, t}; }
    float maxScroll(const View& v) const { if (onHome() || v.items.empty()) return 0; if (filled(v)) { Rect r = tileRect(v, (int)v.items.size() - 1); return std::max(0.f, r.y + v.scroll + r.h + PAD - PY - PH); } int rows = ((int)v.items.size() - 1) / cols() + 1; return std::max(0.f, rows * stepY() - (groupLook() == 3 ? RG : GAP) + 2 * PAD - PH); }
    float& scrollPos() { return onHome() ? homeScroll : view().scroll; }
    void setFocus(int i) { View& v = view(); if (i == v.focus || i < 0 || i >= (int)v.items.size()) return; v.focus = i; focusT = 0; beep(620, .5f); }
    void move(int dx, int dy) {
        if (onHome()) { homeMove(dx, dy); return; }
        View& v = view(); int n = (int)v.items.size(); if (!n) return; if (car()) { if (dx) setFocus(v.focus + dx); return; } if (filled(v)) { if (dx) setFocus(v.focus + dx); if (dy) setFocus(beside(v, v.focus, dy)); return; } int t = v.focus + dx + dy * cols();
        if (dy > 0 && t >= n) { if (v.focus / cols() == (n - 1) / cols()) return; t = n - 1; } setFocus(t);
    }
    int beside(const View& v, int i, int dy) const { Rect a = tileRect(v, i); float cx = a.x + a.w / 2, near = 1e9f; int best = i; for (int k = 0; k < (int)v.items.size(); k++) { Rect r = tileRect(v, k); float d = (r.y - a.y) * dy; if (d < 4) continue; float w = d * 10 + std::fabs(r.x + r.w / 2 - cx); if (w < near) { near = w; best = k; } } return best; } // the closest one in the next row, whatever their widths
    void setTab(int t) { int side = t > tab ? 1 : -1; ghosts.clear(); tab = (t + TABS) % TABS; stack.clear(); pages_.clear(); if (tab == RA) raOpen(); else net::forget(); enter(0, side); beep(480, .6f); }

    // ---- actions ----
    void leave(const Entry& e) { if (wasRecent.empty()) wasRecent = st.recent; leaving = quitNow = true; leaveT = 0; later.clear(); zoomE = e; zoomR = ringV; pops.clear(); details.clear(); pages_.clear(); clip::hush(); music::leave(); hd.job.cancel = true; }
    int runSlot() const { int k = -1; if (runEnt.empty()) return k; for (int i = 0; i < (int)st.slots.size(); i++) if (resolve(i).id == runEnt) { if (st.slots[i].ref == "w:recent") return i; if (k < 0 || st.slots[i].x / HOME_COLS == page()) k = i; } return k; }
    Rect home4(float& rad) { int i = onHome() ? runSlot() : -1; if (i < 0 || st.slots[i].x / HOME_COLS != page()) { rad = 40; return {480, 250, 320, 180}; } auto& s = st.slots[i]; Rect r = slotRect(s.x, s.y, s.w, s.h); rad = radOf(r); return r; } // where the game lives on this screen
    void drawShot(float k, float al) { // k: 0 the whole screen, 1 the tile
        float rad; Rect t = home4(rad); auto mixf = [k](float a, float b) { return a + (b - a) * k; }; Rect r{mixf(0, t.x), mixf(0, t.y), mixf(1280, t.w), mixf(720, t.h)}; float ra = r.w / r.h, ta = 16 / 9.f, u = ta > ra ? (1 - ra / ta) / 2 : 0, v = ta > ra ? 0 : (1 - ta / ra) / 2; float dim = (1 - k) * .45f; if (dim > .01f) gfx::rect({0, 0, 1280, 720}, rgb(0x1B1924, dim * al), rgb(0x1B1924, dim * al));
        if (!gfx::lite && k > .04f) gfx::glow({r.x + 4, r.y + 8, r.w - 8, r.h - 6}, std::max(8.f, rad), 18, rgb(0, .30f * al)); if (k < .03f) gfx::tex(shot, {0, 0, 1280, 720}, al); else if (k < .12f) gfx::tex(shot, r, al); else gfx::texRound(shot, r, std::max(4.f, rad * std::min(1.f, k * 1.6f)), al, u, v, 1 - u, 1 - v);
    }
    // Opening something, like the console's own menu: a ring runs out of the tile, the menu comes a little closer and fades into the color of the theme, then into the black every game starts with.
    void fadeAway(float t) {
        float a = std::clamp(t / .24f, 0.f, 1.f), e = ease(a), k = 1 + .075f * e, cx = zoomR.w > 1 ? zoomR.x + zoomR.w / 2 : 640, cy = zoomR.w > 1 ? zoomR.y + zoomR.h / 2 : 360; if (zoomKept) gfx::heldIn({cx - cx * k, cy - cy * k, 1280 * k, 720 * k});
        if (zoomR.w > 1 && a < 1) { Rect q = grow(zoomR, 6 + 40 * e); gfx::ringG(q, radOf(zoomR) + 6 + 40 * e, 6 * (1 - a) + 1, fade(th.a, 1 - a), fade(th.b, 1 - a), 0); }
        float w = a * a * (3 - 2 * a), d = std::clamp((t - .24f) / .14f, 0.f, 1.f); gfx::rect({0, 0, 1280, 720}, fade(th.base, w), fade(th.base, w)); if (d > 0) gfx::rect({0, 0, 1280, 720}, rgb(0, d), rgb(0, d));
    }
    bool zoomKept = false;
    void goBack() { const Entry* q = lib.find(runEnt); Entry e = q ? *q : Entry(); if (plat::running()[0] == '/' && !st.openId.empty()) st.openAt = ::time(nullptr); wasRecent = st.recent; if (q) st.played(q->id, ::time(nullptr)); flushSaves(); healthy(); beep(880, .8f); leave(e); resuming = true; quitNow = false; back = -1; } // the game comes forward when the picture fills the screen
    void closeRun(std::function<void()> then = nullptr) { auto w = std::make_shared<std::string>(); start("Closing " + runName(), [w](Job& j) { j.canCancel = false; *w = plat::closeRunning(); return std::string(); }, [this, w, then](const std::string&) { if (!w->empty()) { say(*w); return; } note("closed the suspended game"); st.openId.clear(); st.save(); rebuild(); if (then) then(); else { say("Closed"); rescan(); } }); } // never on the drawing thread: a slow game would freeze the menu
    std::string runName() const { auto* q = lib.find(runEnt); return q ? "“" + q->name + "”" : "Another game"; }
    static bool heavy(const std::string& s) { for (const char* h : {"psp", "n64", "dreamcast", "saturn", "gc", "3ds", "nds", "wii", "ps2", "naomi"}) if (s == h) return true; return false; } // their emulators end the moment they start when they only get what a small app gets
    void needMemory(const Entry& e) {
        Popup p; p.title = std::string(sysDef(e.sys)->name) + " needs more memory"; p.text = "This emulator can't start in the small space apps get by default. Lend it the memory of one of your games: the game isn't changed, but its play time counts up while an app runs. You choose this once, and all your apps use it."; const Entry* g = nullptr; auto fit = [](const Entry& t) { return t.kind == Kind::Title && t.tid >> 48 == 0x0100; }; for (auto& r : st.recent) if (auto* t = lib.find(r.first)) if (fit(*t)) { g = t; break; } if (!g) for (auto& t : lib.titles) if (fit(t)) { g = &t; break; }
        if (g) { uint64_t id = g->tid; p.rows.push_back({"Use “" + g->name + "”", [this, id, e] { bool ok = plat::setDonor(id); pops.clear(); if (ok) launch(e); else say("The change could not be saved"); }}); } p.rows.push_back({"Choose another game", [this] { pops.clear(); show(memoryMenu()); }}); p.rows.push_back({"Cancel", [this] { close(); }}); show(p);
    }
    void launch(const Entry& e) {
        if (!runEnt.empty()) {
            if (e.id == runEnt) { goBack(); return; }
            if (e.kind == Kind::Title || e.kind == Kind::Rom || plays(e) || (plat::donor() && !(e.kind == Kind::Homebrew && homeTool(e.path)))) { Popup p; p.title = runName() + " is still open"; p.text = "It has to close first. Anything you haven't saved in it will be lost."; p.rows = {{"Cancel", [this] { close(); }}, {"Close it and open “" + e.name + "”", [this, e] { pops.clear(); closeRun([this, e] { launch(e); }); }, "", true}, {"Go back to it", [this] { pops.clear(); goBack(); }}}; show(p); return; }
        }
        std::string arg, path = e.path;
        if (e.kind == Kind::Rom) {
            auto* s = sysDef(e.sys); auto em = emulatorsFor(*s, lib); path.clear(); auto it = st.emu.find(e.sys);
            if (it != st.emu.end() && exists(plat::sd() + it->second)) path = it->second;
            else if (!em.empty() && (em[0].path.rfind("/retroarch/", 0) == 0 || tico::owns(em[0].path))) path = em[0].path;
            if (path.empty()) { chooseEmu(e.sys, "No RetroArch core was found for this system. Pick an app to open these games with."); return; }
            arg = tico::owns(path) ? tico::args(path, e.sys, e.path, e.name) : e.path; if (plat::isHome() && !plat::donor() && (heavy(e.sys) || tico::owns(path))) { needMemory(e); return; }
        }
        if (askBoost(e, path)) return; bool ours = e.kind == Kind::Homebrew && homeTool(e.path); if (!ours) boost::prepare(e, e.kind == Kind::Title ? e.tid : plat::donor(), boostOnce); boostOnce = -1; boostAsked.clear();
        auto old = st.recent; wasRecent = old; if (plat::leavesAfterLaunch() && e.kind != Kind::Title) { st.openId = e.id; st.openAt = ::time(nullptr); } st.played(e.id, ::time(nullptr)); flushSaves(); healthy(); if (e.kind != Kind::Title) activity::opened(e.id, ::time(nullptr)); // saved first: launching ends this app
        report(); std::string err = e.kind == Kind::Title ? plat::launchTitle(e.tid) : plat::launchNro(path, arg); note(err.empty() ? std::string("opened a ") + (e.kind == Kind::Title ? "Switch game" : e.kind == Kind::Rom ? "emulated game" : "homebrew app") : "could not open: " + err);
        if (!err.empty() && plat::leavesAfterLaunch()) { st.recent = old; st.openId.clear(); st.save(); say(err); return; }
        beep(880, .8f); later = err; leaving = true; leaveT = 0; quitNow = err.empty() && (e.kind != Kind::Title || plat::isHome()); music::leave(); hd.job.cancel = true; zoomE = e; zoomR = ringV; if (!details.empty()) zoomR = {PX, 150, 400, 400}; details.clear(); pages_.clear(); clip::hush();
    }
    void open(const Entry e) {
        if (e.kind == Kind::Collection) { View v; v.title = e.name; v.key = e.id; v.items = inGroup(e.id); snap(); pages_.clear(); stack.push_back(v); enter(); beep(760, .6f); return; }
        if (e.kind == Kind::System) { snap(); pages_.clear(); View v; v.title = e.name; v.key = e.id; v.items = lib.romsOf(e.sys); stack.push_back(v); enter(); beep(760, .6f); return; }
        if (!real(e)) { if (e.id == "w:battery") show(quick()); else if (e.id == "w:boost") nextBoost(); else if (e.id == "w:clock") show(clockMenu()); else if (e.id == "w:wifi") toNetwork(); else if (e.id == "w:ra") setTab(RA); else if (e.id == "w:top") push(topPage()); else if (e.id == "w:text") { int i = st.at(hx, hy); if (i >= 0 && words(st.slots[i].opt).l.empty()) writeLine(0); show(textMenu()); } else if (e.id == "w:song") { int i = st.at(hx, hy); if (i >= 0) playTile(Slot(st.slots[i])); } else if (e.id == "w:recentlist") { Popup p; p.title = "Recent games"; for (auto* r : recents(true)) { if (p.rows.size() == 8) break; Entry g = *r; p.rows.push_back({g.name, [this, g] { pops.clear(); open(g); }, g.minutes ? hm(g.minutes) : ""}); } if (p.rows.empty()) say("Fills in after you play something"); else show(p); } return; }
        if (e.kind != Kind::Action) { launch(e); return; }
        std::string a = e.id.substr(2); beep(760, .6f); const char* na = "That screen could not be opened here.";
        auto went = [&](bool ok) { if (!ok) say(na); else if (plat::isHome()) { flushSaves(); healthy(); leave(Entry()); } }; if (a == "album") album(); else if (a == "settings") push(settingsPage()); else if (a == "net") toNetwork(); else if (a == "page") push(profilePage()); else if (a == "user") push(usersPage()); else if (a == "music") show(musicMenu()); else if (a == "memory") show(memoryMenu()); else if (a == "home") show(homePage());
        else if (a == "hbmenu") { std::string r = plat::launchNro("/hbmenu.nro", ""); if (r.empty()) { flushSaves(); healthy(); leave(Entry()); } else say(r); } else if (a == "cheats" || a == "updates" || a == "files" || a == "sync") tool(a); else if (a == "tico") openTico(""); else if (a == "boost") openBoost(); else if (a == "editgroup") { if (!stack.empty()) push(fillGroup(stack.back().title)); } else if (a == "logbook") logbook(""); else if (a == "newgroup") newGroup(); else if (a == "controllers") openPads(); else if (a == "mii") went(plat::miiEditor());
        else if (a == "quick") show(quick()); else if (a == "look") show(look());
        else if (a == "info") { Popup p; p.title = "System information"; for (auto& i : plat::sysinfo()) p.rows.push_back({i.first, nullptr, i.second}); p.rows.push_back({"Library", nullptr, std::to_string(lib.titles.size()) + " Switch, " + std::to_string(lib.homebrew.size()) + " apps, " + std::to_string(lib.roms.size()) + " emulated"}); p.rows.push_back({"swiiSU", nullptr, SWU_VERSION}); show(p); }
        else if (a == "saves") openSaves(); else if (a == "drawer") drawer(); else if (a == "art") fillArt(); else if (a == "icons") show(iconsMenu()); else if (a == "accounts") show(accounts()); else if (a == "backup") show(backupMenu()); else if (a == "setup") setup(0); else if (a == "main") show(mainPage()); else if (a == "rescan") { rescan(true); say("Looking for new games…"); } else if (a == "search") search();
        else if (a == "sleep") { if (!plat::sleep()) say("Sleep isn't available here. Press the power button."); }
        else if (a == "restart") confirm("Restart the console?", "Restart", [] { flushSaves(); healthy(); boost::leaving(); plat::power(true); }); else if (a == "off") confirm("Turn the console off?", "Power off", [] { flushSaves(); healthy(); boost::leaving(); plat::power(false); });
        else if (a == "exit") { plat::leaveToHome(); leaving = quitNow = true; leaveT = 0; zoomE = {}; }
    }
    void toNetwork() { wifiSearch(); push(wifiPage()); }
    void search() { std::string q; if (!typeIn("Search your library", q)) return; pages_.clear(); View v; v.title = "“" + q + "”"; v.key = "search"; v.items = lib.search(q); stack.push_back(v); enter(); }
    void show(Popup p) { pops.push_back(std::move(p)); }
    void close() { std::function<void()> f; if (!pops.empty()) { f = pops.back().closed; pops.pop_back(); } beep(420, .5f); if (f) f(); }
    void confirm(const std::string& t, const std::string& yes, std::function<void()> f) { Popup p; p.title = t; p.rows = {{"Cancel", [this] { close(); }}, {yes, [this, f] { close(); f(); }, "", true}}; show(p); }
    void chooseEmu(const std::string& sys, const std::string& why = "") {
        auto* s = sysDef(sys); Popup p; p.title = std::string("Open ") + s->tag + " games with"; p.text = why; auto cur = st.emu.find(sys); auto v = emulatorsFor(*s, lib);
        for (auto& e : v) { bool on = cur != st.emu.end() ? cur->second == e.path : &e == &v[0] && (e.path.rfind("/retroarch/", 0) == 0 || tico::owns(e.path)); if (on) p.focus = (int)p.rows.size(); p.rows.push_back({e.label, [this, sys, e] { st.emu[sys] = e.path; st.save(); close(); say("Games will open with " + e.label); }, on ? "Selected" : ""}); }
        if (v.empty()) p.text = "No emulators were found. Install RetroArch or another emulator on the SD card, then refresh the library."; if (exists(plat::sd() + toolPath("tico"))) p.rows.push_back({"Get emulators from TICO…", [this] { pops.clear(); openTico(""); }, "", false, nullptr, nullptr, "download"}); show(p);
    }
    static size_t letters(const std::string& s) { size_t n = 0; for (char c : s) n += (c & 0xC0) != 0x80; return n; }
    void menu() { // short names first; only "Close it" stands above that
        Entry e; if (!cur(e)) { if (onHome()) addMenu(); return; } if (e.id == "a:newgroup") { newGroup(); return; } if (e.id == "a:editgroup") { open(e); return; } if (sysGrid()) { Popup p; p.title = e.name; p.rows.push_back({"Open", [this, e] { pops.pop_back(); open(e); }}); p.rows.push_back({"Move", [this] { pops.pop_back(); sysPick(); say("Move it with the directions, then press {A}"); }}); bool on = st.pinned(e.id); p.rows.push_back({on ? "Remove from Home" : "Add to Home", [this, e] { close(); toggle(e); }}); if (!st.order.empty()) p.rows.push_back({"Original order", [this] { pops.pop_back(); st.order.clear(); st.save(); rebuild(); }}); show(p); return; } if (e.id == "w:clock") { show(clockMenu()); return; } if (e.id == "w:text") { show(textMenu()); return; } Popup p; p.title = e.name; bool home = onHome(), on = st.pinned(e.id), game = isGame(e), live = e.id == runEnt; int i = home ? st.at(hx, hy) : -1;
        if (real(e)) p.rows.push_back({live ? "Resume" : game ? "Play" : "Open", [this, e] { pops.pop_back(); open(e); }});
        if (live && e.kind == Kind::Title && exists(plat::sd() + toolPath("cheats"))) p.rows.push_back({"Cheats", [this] { pops.pop_back(); tool("cheats"); }});
        if (home && (e.id == "w:song" || e.id.rfind("p:", 0) == 0)) p.rows.push_back({e.id == "w:song" ? "Replace the song" : "Replace the picture", [this, i] { pops.pop_back(); show(swapMenu(i)); }});
        if (home) p.rows.push_back({"Resize and adjust", [this] { pops.pop_back(); show(resize()); }}); else if (game || e.kind == Kind::System || e.kind == Kind::Collection) p.rows.push_back({"Adjust", [this, e] { pops.pop_back(); show(adjust(e.id)); }});
        if (!home && game) p.rows.push_back({"Edit description", [this, e] { pops.pop_back(); describe(e); }});
        if (game) { p.rows.push_back({"Details", [this, e] { pops.pop_back(); details = e.id; detT = 0; }}); if (e.cover.empty() && (e.kind != Kind::Rom || e.art.empty())) p.rows.push_back({"Find a cover", [this, e] { pops.pop_back(); findNamed(e.id, 0); }}); p.rows.push_back({"Add to collection", [this, e] { pops.pop_back(); groupMenu(e); }}); }
        if (game && e.path != toolPath("boost") && exists(plat::sd() + toolPath("boost"))) p.rows.push_back({"Boost", [this, e] { pops.pop_back(); show(boostMenu(e)); }, boost::choice(e.id) < 0 ? "" : boostWord(boost::choice(e.id))});
        if (e.kind == Kind::Rom) p.rows.push_back({"Achievements", [this, e] { pops.pop_back(); raFor(e); }});
        if (e.kind == Kind::Title) p.rows.push_back({"Save data", [this, e] { pops.pop_back(); std::string t = e.id.substr(2); loadSaves([this, t] { show(gameSaves(t)); }); }});
        if (e.kind == Kind::Title && !home) p.rows.push_back({"Sorted as", [this, e] { if (!st.later.erase(e.id)) st.later.insert(e.id); st.save(); pops.clear(); rebuild(); }, homemade(e) ? "Homebrew" : "Game"});
        if (!home && real(e)) p.rows.push_back({on ? "Remove from Home" : "Add to Home", [this, e] { close(); toggle(e); }});
        if (e.kind == Kind::Collection) {
            p.rows.push_back({"Edit the games", [this, e] { pops.pop_back(); push(fillGroup(e.name)); }});
            p.rows.push_back({"Rename", [this, e] { std::string n = e.name; pops.pop_back(); if (!typeIn("Collection name", n)) return; n = clean1(n); if (n.empty() || n == e.name) return; for (auto& g : st.groups) if (g.name == n) { say("There is already a collection with that name"); return; } for (auto& g : st.groups) if ("c:" + g.name == e.id) g.name = n; if (st.bare.erase(e.id)) st.bare.insert("c:" + n); for (auto& s : st.slots) if (s.ref == e.id) s.ref = "c:" + n; st.save(); rebuild(); }});
            p.rows.push_back({"Delete collection", [this, e] { pops.pop_back(); confirm("Delete “" + e.name + "”? The games stay.", "Delete", [this, e] { st.groups.erase(std::remove_if(st.groups.begin(), st.groups.end(), [&](const Group& g) { return "c:" + g.name == e.id; }), st.groups.end()); st.bare.erase(e.id); st.remove(e.id); while (!stack.empty()) stack.pop_back(); rebuild(); }); }, "", true});
        }
        if (!stack.empty() && stack.back().key.rfind("c:", 0) == 0) { std::string c = stack.back().key; { bool full = !st.loose.count(c); p.rows.push_back({"Fill the last row", [this, c] { if (!st.loose.erase(c)) st.loose.insert(c); st.save(); pops.pop_back(); ringSnap = true; }, full ? "On" : "Off"}); } p.rows.push_back({"Edit this collection", [this] { pops.pop_back(); if (!stack.empty()) push(fillGroup(stack.back().title)); }}); p.rows.push_back({"Remove from this collection", [this, e, c] { close(); for (auto& g : st.groups) if ("c:" + g.name == c) g.ids.erase(std::remove(g.ids.begin(), g.ids.end(), e.id), g.ids.end()); st.save(); rebuild(); }, "", true}); }
        if (!e.sys.empty()) p.rows.push_back({"Choose emulator", [this, e] { pops.pop_back(); chooseEmu(e.sys); }});
        if (home) p.rows.push_back({"Remove from Home", [this, i] { close(); st.slots.erase(st.slots.begin() + i); tidy(); st.save(); focusT = 0; }, "", true});
        std::stable_sort(p.rows.begin(), p.rows.end(), [](const Row& a, const Row& b) { return letters(a.label) < letters(b.label); }); if (live) p.rows.insert(p.rows.begin(), {"Close it", [this] { pops.pop_back(); closeRun(); }, "", true}); else for (int i = 0; i < (int)p.rows.size(); i++) if (!p.rows[i].danger) { p.focus = i; break; } // never start on something that takes a tile away
        show(p);
    }
    void describe(const Entry& e) { // the line under the big name in the carousel
        std::string t = e.desc.empty() ? "" : e.desc; if (!typeIn("Description of " + e.name, t, 140)) return; t = clean1(t); if (t.empty()) st.desc.erase(e.id); else st.desc[e.id] = t; st.save(); rebuild(); say("Description saved");
    }
#include "screens.inl"
#include "tiles.inl"
#include "milestones.inl"
    // ---- music ----
    void setMusic(const std::string& c) { st.music = c; st.save(); music::play(songFile(c)); music::leave(false); }
    void musicStep(int d) { auto v = songs(); v.insert(v.end(), st.added.begin(), st.added.end()); v.insert(v.begin(), "off"); std::string now = st.music.empty() ? songFile("") : st.music; int k = 1; for (int i = 0; i < (int)v.size(); i++) if (v[i] == now || (st.music.empty() && songFile(v[i]) == now)) k = i; setMusic(v[(k + d + v.size()) % v.size()]); }
    void customSong() { // music the user put in /custom
        Popup p; p.title = "From the custom folder"; p.side = true; for (auto& f : customFiles(true)) { bool on = st.music == f; if (on) p.focus = (int)p.rows.size(); p.rows.push_back({stem(f), [this, f] { setMusic(f); if (!pops.empty()) pops.pop_back(); refresh(); say("Playing “" + songName(f) + "”"); }, on ? "Selected" : "", false, nullptr, nullptr, "note"}); }
        if (p.rows.empty()) { p.text = "There is no music in it yet. Put MP3, OGG or WAV files in the folder custom on the SD card."; p.rows.push_back({"OK", [this] { close(); }}); } show(p);
    }
    void fromPc() {
        std::string ip = plat::address(); if (ip.empty()) { say("Connect the console to Wi-Fi first"); return; } auto f = std::make_shared<std::string>(); std::string to = plat::sd() + kAdded;
        start("Open this address on your PC, in any browser", [ip, to, f](Job& j) { return receive::song(ip, to, *f, j); }, [this, f](const std::string& e) { if (!e.empty()) { if (e != "Stopped.") say(e); return; } std::string rel = f->substr(plat::sd().size()), gone = addSong(st, rel); if (!gone.empty() && st.music == gone) st.music.clear(); setMusic(rel); say("Playing “" + songName(rel) + "”"); refresh(); });
    }
    Popup musicMenu() {
        Popup p; p.title = "Background music"; p.side = true; p.text = "Send an MP3 from your PC over the home network. The five newest stay in this list; a sixth takes the place of the oldest."; std::string now = songName(st.music); auto row = [&](const std::string& c, const char* ic) { std::string n = songName(c); p.rows.push_back({n, [this, c] { setMusic(c); }, n == now ? "Selected" : "", false, nullptr, nullptr, ic}); if (n == now) p.focus = (int)p.rows.size() - 1; };
        p.rows.push_back({"Volume", nullptr, "", false, [this](int d) { st.musicVol = std::clamp(st.musicVol + d, 1, 10); music::level(st.musicVol / 10.f); st.save(); }, [this] { return st.musicVol / 10.f; }, "speaker"}); p.rows.push_back({"Choose a file on the PC…", [this] { fromPc(); }, "", false, nullptr, nullptr, "download"}); p.rows.push_back({"Choose from the custom folder…", [this] { customSong(); }, st.music.rfind(std::string(kCustom) + "/", 0) == 0 ? songName(st.music) : "", false, nullptr, nullptr, "folder"}); row("off", "moon"); for (auto& c : songs()) row(c, "play"); for (size_t i = st.added.size(); i-- > 0;) if (exists(plat::sd() + st.added[i])) { row(st.added[i], "note"); if (p.rows.back().value.empty()) p.rows.back().value = "From the PC"; } p.rebuild = [this] { return musicMenu(); }; return p;
    }
    // ---- as the HOME Menu ----
    bool atUser = false; // the name at the top left is selected
#include "boost.inl"
#include "users.inl"
#include "system.inl"
#include "console.inl"
    Popup memoryMenu() {
        Popup p; p.title = "App memory"; p.text = "Emulators and large apps run better with the memory of a real game. Choose one of your games to lend it. The game isn't changed, but its play time counts up while an app runs."; uint64_t d = plat::donor(); auto set = [this](uint64_t id) { bool ok = plat::setDonor(id); pops.clear(); say(ok ? id ? "Apps now open with full memory" : "Apps now open with limited memory" : "The change could not be saved"); };
        p.rows.push_back({"Limited", [set] { set(0); }, d ? "" : "Selected"}); for (auto& e : lib.titles) { uint64_t id = e.tid; if (id == d) p.focus = (int)p.rows.size(); p.rows.push_back({e.name, [set, id] { set(id); }, id == d ? "Selected" : ""}); } return p;
    }
    Popup homePage() {
        Popup p; bool on = homeOn(); p.title = on ? "swiiSU is the HOME Menu" : "Start the console with swiiSU?"; p.text = on ? "The console restarts with Nintendo's own menu. Your Home, games and saves stay as they are, and you can turn swiiSU on again at any time." : "The console restarts and swiiSU takes the place of the HOME Menu. If it fails to open three times in a row, Nintendo's menu comes back by itself.";
        p.rows = {{on ? "Keep swiiSU" : "Cancel", [this] { close(); }}, {on ? "Turn off and restart" : "Turn on and restart", [this, on] { std::string r = setHome(!on); pops.clear(); if (!r.empty()) { say(r); return; } st.save(); flushSaves(); healthy(); note(on ? "HOME Menu turned off" : "HOME Menu turned on"); boost::leaving(); plat::power(true); }, "", on}}; return p;
    }
    void homeKey() {
        if (leaving || job || (plat::isHome() && plat::userId().empty())) return; if (moving >= 0) drop(false); if (!pops.empty() || !details.empty() || !pages_.empty() || !stack.empty() || tab) { pops.clear(); details.clear(); bool far = tab || !stack.empty() || !pages_.empty(); if (far) setTab(0); return; } if (!runEnt.empty()) goBack(); else if (page()) toPage(0);
    }
    void listen() {
        plat::News n = heard == plat::NoNews ? plat::news() : heard; heard = plat::NoNews; if (n == plat::HomeButton) homeKey(); else if (n == plat::CardOut) say("The SD card was removed. Turn the console off before putting it back."); else if (n == plat::GameCardBad) say("The game card could not be read. Take it out and try again."); else if (n == plat::LaunchFailed) say("It didn't start, or it closed unexpectedly."); else if (n == plat::AppList) rescan();
        if (plat::isHome() && plat::userId().empty() && pops.empty() && pages_.empty() && !job && !leaving) users();
    }
    // ---- sharp pictures for Switch games, fetched quietly while the menu is in use ----
    static std::string hdFile() { return online::cacheDir() + "/missing-covers.txt"; }
    void hdStart() {
        if (hd.th || hd.tried || !st.hd || leaving || scan || job || lib.titles.empty() || stat.wifi < 0 || time < 4) return; hd.tried = true; hd.job.cancel = false; std::vector<uint8_t> b; if (readFile(hdFile(), b)) { std::string s(b.begin(), b.end()); for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)); hdBad.insert(s.substr(p, e - p)); p = e + 1; } }
        std::vector<const Entry*> v = recents(); for (auto& s : st.slots) if (auto* e = lib.find(s.ref)) v.push_back(e); for (auto& e : lib.titles) if (auto* q = lib.find(e.id)) v.push_back(q); std::set<std::string> seen; hd.todo.clear(); for (auto* e : v) if (e->kind == Kind::Title && seen.insert(e->id).second) for (int k = 0; k < 2; k++) if ((k ? e->hero : e->cover).empty() && !hdBad.count(e->id + "#" + std::to_string(k))) hd.todo.push_back({*e, k});
        for (auto* l : {&lib.roms, &lib.homebrew}) for (auto& e : *l) { auto* q = lib.find(e.id); if (q && q->cover.empty() && (q->kind == Kind::Rom ? q->art.empty() : q->bare) && !hdBad.count(q->id + "#0") && hd.todo.size() < 400) hd.todo.push_back({*q, 0}); }
        if (hd.todo.empty()) return; if (!hd.mx) hd.mx = SDL_CreateMutex(); hd.done = false; hd.th = SDL_CreateThreadWithStackSize([](void* p) {
            plat::backgroundThread(); auto& h = *(Hd*)p; for (auto& t : h.todo) { if (h.job.cancel) break; std::string e = t.second ? online::fetchInto(t.first.id, t.second, online::hdUrl(t.first, t.second), &h.job) : online::autoCover(t.first, &h.job); if (e == "Stopped." || e.rfind("No connection", 0) == 0 || e.find("secure") != std::string::npos || e.find("SD card") != std::string::npos) break; SDL_LockMutex(h.mx); (e.empty() ? h.got : h.bad).push_back(e.empty() ? t.first.id : t.first.id + "#" + std::to_string(t.second)); SDL_UnlockMutex(h.mx); h.news++; for (int i = 0; i < 5 && !h.job.cancel; i++) SDL_Delay(50); } // leaves room for everything else
            h.done = true; h.news++; return 0; }, "pictures", 512 * 1024, &hd); if (!hd.th) hd.tried = true;
    }
    void hdPoll() {
        hdStart(); if (!hd.th || !hd.news || scan) return; hd.news = 0; std::vector<std::string> g, b; SDL_LockMutex(hd.mx); g.swap(hd.got); b.swap(hd.bad); SDL_UnlockMutex(hd.mx); for (auto& i : b) hdBad.insert(i);
        for (auto& id : g) { refreshMedia(id, mediaOf(id)); art::forget(id); }
        if (hd.done) { SDL_WaitThread(hd.th, nullptr); hd.th = nullptr; note("sharp pictures: finished, " + std::to_string(hdBad.size()) + " not available"); std::string s; for (auto& i : hdBad) s += i + "\n"; if (!hdBad.empty()) writeSafe(hdFile(), s); }
    }
    Popup mainPage() {
        Popup p; bool on = isMain(); p.title = on ? "swiiSU opens as the Homebrew Menu" : "Use swiiSU as the Homebrew Menu?";
        p.text = on ? "The Homebrew Menu opens swiiSU, and closing an app or emulator returns here. The HOME button still opens Nintendo's menu." : "swiiSU will open in place of the Homebrew Menu, and apps and emulators will return here. Your current menu is kept safe.";
        if (!on) p.rows.push_back({"Turn on", [this] { std::string e = setMain(true); pops.clear(); say(e.empty() ? "swiiSU now opens in place of the Homebrew Menu" : e); }});
        else {
            p.rows.push_back({"Keep swiiSU", [this] { close(); }});
            p.rows.push_back({"Turn off and go back to normal", [this] {
                pops.clear(); if (plat::runningFrom() == kMenu) { std::string e = exists(plat::sd() + kSelf) ? plat::relaunch(kSelf, "--restore-menu") : "Copy swiisu.nro to /switch/swiisu first."; if (e.empty()) { leaving = quitNow = true; leaveT = 0; zoomE = {}; } else say(e); return; } // a running file can't replace itself
                std::string e = setMain(false); say(e.empty() ? "Back to normal. The original Homebrew Menu is in place." : e); }, "", true});
            if (exists(plat::sd() + kKept)) p.rows.push_back({"Open the original menu once", [this] { pops.clear(); std::string e = plat::launchNro(kKept, ""); if (e.empty()) { leaving = quitNow = true; leaveT = 0; zoomE = {}; } else say(e); }});
        }
        return p;
    }
    Popup quick() {
        Popup p; p.title = "Quick settings"; p.side = true; auto step = [](float v, int d) { return std::clamp(std::round(v * 20 + d) / 20, 0.f, 1.f); };
        p.rows.push_back({"Brightness", nullptr, "", false, [this, step](int d) { stat.bright = step(stat.bright, d); plat::setBrightness(stat.bright); }, [this] { return stat.bright; }, "sun"});
        p.rows.push_back({"Volume", nullptr, "", false, [this, step](int d) { stat.volume = step(stat.volume, d); plat::setVolume(stat.volume); }, [this] { return stat.volume; }, "speaker"});
        p.rows.push_back({"Menu sounds", nullptr, "", false, [this](int d) { st.fxVol = std::clamp(st.fxVol + d, 0, 10); st.save(); beep(760, .6f); }, [this] { return st.fxVol / 10.f; }, "bolt"});
        p.rows.push_back({"Music", [this] { show(musicMenu()); }, songName(st.music), false, [this](int d) { musicStep(d); }, nullptr, "note"});
        p.rows.push_back({"Airplane mode", [this] { plat::setAirplane(!stat.airplane); stat = plat::status(); }, stat.airplane ? "On" : "Off", false, nullptr, nullptr, "plane"});
        p.rows.push_back({"Theme", [this] { setTheme(themeNo() + 1); }, themeName(themeNo()), false, [this](int d) { setTheme(themeNo() + d); }, nullptr, "sun"});
        p.rows.push_back({"Background", [this] { st.bg = (st.bg + 1) % 3; st.save(); }, st.bg == 0 ? "Color only" : st.bg == 1 ? "Shapes" : "Game art", false, nullptr, nullptr, "album"});
        p.rows.push_back({"Appearance", [this] { show(look()); }, "", false, nullptr, nullptr, "sliders"});
        p.rows.push_back({"Haptic feedback", [this] { haptic(1); }, hapticName(st.haptic), false, [this](int d) { haptic(d); }, nullptr, "controllers"});
        p.rows.push_back({"Sleep", [this] { close(); open(act("sleep", "", "", "")); }, "", false, nullptr, nullptr, "moon"});
        p.rows.push_back({"Restart", [this] { open(act("restart", "", "", "")); }, "", false, nullptr, nullptr, "bolt"});
        p.rows.push_back({"Power off", [this] { open(act("off", "", "", "")); }, "", false, nullptr, nullptr, "power"});
        p.rebuild = [this] { return quick(); }; return p;
    }
    Popup look() {
        Popup p; p.title = "Appearance"; p.side = true; auto done = [this] { theme(); st.save(); };
        auto cyc = [&](const char* l, std::string v, std::function<void(int)> f) { p.rows.push_back({l, [f] { f(1); }, v, false, f}); };
        cyc("Theme", themeName(themeNo()), [this](int d) { setTheme(themeNo() + d); });
        cyc("Highlight color", kAccentNames[st.accent], [this, done](int d) { st.accent = (st.accent + d + 6) % 6; done(); });
        cyc("Background", st.bg == 0 ? "Color only" : st.bg == 1 ? "Floating shapes" : "Game art", [this, done](int d) { st.bg = (st.bg + d + 3) % 3; done(); });
        cyc("Effects", st.fx == 0 ? (st.slow ? "Automatic: light" : "Automatic: full") : st.fx == 1 ? "Full" : "Light", [this, done](int d) { st.fx = (st.fx + d + 3) % 3; st.slow = false; slowFor = 0; done(); });
        cyc("Panel behind Home", st.homePanel ? "On" : "Off", [this, done](int) { st.homePanel = !st.homePanel; done(); });
        cyc("Library layout", st.carousel ? "Carousel" : "Grid", [this, done](int) { st.carousel = !st.carousel; done(); });
        cyc("Collections layout", viewName(st.groupView), [this, done](int d) { st.groupView = (st.groupView + d + 4) % 4; done(); }); cyc("Console-colored frames", st.frames ? "On" : "Off", [this, done](int) { st.frames = !st.frames; done(); });
        cyc("Grid tiles", st.cols == 5 ? "Large" : st.cols == 6 ? "Medium" : "Small", [this, done](int d) { st.cols = 5 + (st.cols - 5 - d + 3) % 3; done(); });
        cyc("Game sound clips", st.clips ? "On" : "Off", [this, done](int) { st.clips = !st.clips; done(); });
        cyc("Background music", songName(st.music), [this](int d) { musicStep(d); });
        cyc("Find covers by itself", st.hd ? "On" : "Off", [this, done](int) { st.hd = !st.hd; hd.tried = false; if (!st.hd) hd.job.cancel = true; done(); });
        cyc("Interface sounds", st.sound ? "On" : "Off", [this, done](int) { st.sound = !st.sound; done(); });
        p.rebuild = [this] { return look(); }; return p;
    }
    void refresh() { if (pops.empty() || !pops.back().rebuild) return; auto make = pops.back().rebuild; Popup n = make(); // a copy, since building may grow the list it lives in
        n.focus = std::min(pops.back().focus, (int)n.rows.size() - 1); n.scroll = pops.back().scroll; n.open = 1; pops.back() = n; }
    void choose(int i) { auto g = pops.back().rows[i].go; if (g) { thump(); beep(760, .6f); g(); refresh(); } }

    // ---- input ----
    void press(uint32_t b) {
        if (!details.empty()) {
            const Entry* e = lib.find(details); if (b & B_B) { details.clear(); beep(420, .5f); }
            else if (e && (b & B_A)) { Entry c = *e; details.clear(); launch(c); } else if (e && (b & B_Y)) toggle(*e); return;
        }
        if (!pops.empty()) {
            Popup& p = pops.back(); int n = (int)p.rows.size(); p.loose = false;
            if (b & (B_B | (p.side ? B_PLUS : 0))) { close(); refresh(); return; }
            if (!n) return;
            if (b & B_UP) { p.focus = (p.focus + n - 1) % n; beep(620, .4f); } if (b & B_DOWN) { p.focus = (p.focus + 1) % n; beep(620, .4f); }
            if ((b & (B_LEFT | B_RIGHT)) && p.rows[p.focus].adjust) { auto f = p.rows[p.focus].adjust; f(b & B_LEFT ? -1 : 1); beep(660, .3f); refresh(); }
            if (b & B_A) choose(p.focus); return;
        }
        if (moving >= 0) { if (b & (B_A | B_B)) { drop(b & B_A); return; } }
        if (sysMove >= 0) { sysKeys(b); return; }
        if (Page* c = card()) { pressCard(*c, b); return; }
        if (atUser) { if (b & B_A) userMenu(); else if (b & (B_DOWN | B_B | B_LEFT | B_RIGHT)) { atUser = false; ringSnap = true; beep(520, .5f); if (b & B_RIGHT) return; } if (b & (B_A | B_DOWN | B_B | B_LEFT | B_UP)) return; atUser = false; }
        if (onHome() && moving < 0 && (b & B_UP)) { int i = st.at(hx, hy); if ((i >= 0 ? st.slots[i].y : hy) == 0) { atUser = true; beep(620, .5f); return; } }
        if ((b & B_RS) && inGroups()) { nextView(); return; } if (b & B_LS) { stepBack(true); return; } if (b & B_RS) { stepBack(false); return; }
        if (b & B_LEFT) move(-1, 0); if (b & B_RIGHT) move(1, 0); if (b & B_UP) move(0, -1); if (b & B_DOWN) move(0, 1);
        if (moving >= 0) return;
        if (onHome() && (b & (B_ZL | B_ZR))) { toPage(page() + (b & B_ZR ? 1 : -1)); return; }
        if (!onHome() && (b & (B_ZL | B_ZR))) { letter(b & B_ZR ? 1 : -1); return; }
        if (b & B_L) setTab(tab - 1); if (b & B_R) setTab(tab + 1);
        if (b & B_PLUS) { show(quick()); beep(560, .5f); return; } if (b & B_MINUS) { search(); return; }
        if (b & B_X) { menu(); beep(560, .5f); return; }
        if (b & B_B) { if (!stack.empty()) { snap(); stack.pop_back(); enter(-1); beep(420, .5f); } else if (tab) setTab(0); else drawer(); return; }
        Entry e; if (!cur(e)) { if (onHome() && (b & B_A)) { squish = 1; addMenu(); } return; }
        if ((b & B_Y) && onHome() && e.id == "w:song") { loopTile(st.at(hx, hy)); return; } if ((b & B_Y) && !onHome() && e.id != "a:newgroup" && e.id != "a:editgroup") toggle(e);
        if (b & B_A) { squish = 1; thump(); open(e); }
    }
    static float textH(const Popup& p) { return p.text.empty() ? 0 : 14 + 22.f * gfx::wrap(p.text, 16, false, p.side ? 376 : 456, 7).size(); }
    Rect sheet(const Popup& p) const { // panel area of a popup
        if (p.preview) return {110, 62, 1060, 596}; if (p.side) return {p.left ? 0.f : 840.f, 0, 440, 720}; float th = textH(p), h = std::min(560.f, 84 + th + std::max<size_t>(p.rows.size(), 0) * 56.f + 18); return {380, 360 - h / 2, 520, h};
    }
    Rect rowRect(const Popup& p, int i) const { Rect s = sheet(p); float top = s.y + (p.side ? 104 : 74) + textH(p), rh = p.side ? 62 : 56; if (p.preview) return {s.x + 484, top + i * rh - p.scroll, s.w - 500, rh - 6}; return {s.x + 16, top + i * rh - p.scroll, s.w - 32, rh - 6}; }
    void tap(float x, float y) {
        for (auto& h : hot) if (h.first.has(x, y)) { press(h.second); return; }
        if (!details.empty()) return;
        if (!pops.empty()) {
            Popup& p = pops.back(); if (!sheet(p).has(x, y)) { close(); return; }
            for (int i = 0; i < (int)p.rows.size(); i++) { Rect r = rowRect(p, i); if (r.has(x, y)) { p.focus = i; if (p.rows[i].level) return; choose(i); return; } } return;
        }
        for (int i = 0; i < TABS; i++) if (Rect{dockX(i) - 38, 640, 76, 72}.has(x, y)) { setTab(i); return; }
        if (y < 84 && x < 300 && stack.empty() && pages_.empty()) { userMenu(); return; } if (y < 84 && x > 960) { show(quick()); return; } if (y < PY || y > PY + PH) return;
        if (Page* c = card()) { for (int i = 0; i < (int)c->cards.size(); i++) if (cardRect(*c, i).has(x, y)) { if (ordMove >= 0 && c->key == "order") { ordTo(i); ordDrop(true); return; } if (c->focus == i || !c->tiles) { c->focus = i; pressCard(*c, B_A); } else { c->focus = i; beep(620, .5f); } return; } for (int i = 0; i < (int)c->tabs.size(); i++) if (chipRect(*c, i).has(x, y)) { c->onTab(i); return; } return; }
        if (car()) { View& v = view(); for (int i = 0; i < (int)v.items.size(); i++) if (std::fabs(i - v.scroll) < 6 && carRect(i - v.scroll).has(x, y)) { if (i == v.focus) { squish = 1; open(v.items[i]); } else setFocus(i); return; } return; }
        if (onHome()) {
            if (x < 46) { toPage(page() - 1); return; } if (x > 1234) { toPage(page() + 1); return; }
            int cx = (int)std::floor((x - HX) / (HC + HG)), cy = (int)std::floor((y - HY) / (HC + HG)); if (cx < 0 || cx >= HOME_COLS || cy < 0 || cy >= HOME_ROWS) return; cx += page() * HOME_COLS;
            if (moving >= 0) { homeMove(cx - st.slots[moving].x, cy - st.slots[moving].y); return; } int a = st.at(hx, hy), b = st.at(cx, cy); bool same = a >= 0 ? a == b : (hx == cx && hy == cy); if (same) press(B_A); else homeTo(cx, cy); return;
        }
        View& v = view(); if (sysMove >= 0) { sysDrop(true); return; } for (int i = 0; i < (int)v.items.size(); i++) if (tileRect(v, i).has(x, y)) { if (i == v.focus) { squish = 1; open(v.items[i]); } else setFocus(i); return; }
    }
    void touch(const Input& in, float dt) {
        if (in.touching) {
            if (!wasTouch) { t0x = lx = in.tx; t0y = ly = in.ty; dragged = false; fling = 0; touchHold = 0; }
            if (std::hypot(in.tx - t0x, in.ty - t0y) > 14) dragged = true;
            if (dragged && !pops.empty()) { Popup& p = pops.back(); for (int i = 0; i < (int)p.rows.size(); i++) if (p.rows[i].level && rowRect(p, i).has(t0x, t0y)) { Rect r = rowRect(p, i); float want = std::clamp((in.tx - r.x - 58) / (r.w - 76), 0.f, 1.f); float unit = p.rows[i].label == "Menu sounds" || p.rows[i].label == "Amount" ? 10.f : 20.f; int d = int(std::round((want - p.rows[i].level()) * unit)); if (d) p.rows[i].adjust(d); goto done; } if (sheet(p).has(t0x, t0y)) { p.loose = true; p.scroll = std::clamp(p.scroll + ly - in.ty, 0.f, popMax(p)); popFling = (ly - in.ty) / std::max(dt, .001f); } done:; }
            else if (sysFinger) { View& v = view(); for (int i = 0; i < (int)v.items.size(); i++) if (tileRect(v, i).has(in.tx, in.ty)) { sysTo(i); break; } if (in.ty > PY + PH - 40) v.scroll = std::min(maxScroll(v), v.scroll + 420 * dt); if (in.ty < PY + 40) v.scroll = std::max(0.f, v.scroll - 420 * dt); }
            else if (!dragged && sysGrid() && pops.empty() && sysMove < 0) { if ((touchHold += dt) > .5f) { touchHold = -9; View& v = view(); for (int i = 0; i < (int)v.items.size(); i++) if (tileRect(v, i).has(in.tx, in.ty)) { v.focus = i; focusT = 1; sysPick(); sysFinger = true; break; } } }
            else if (ordFinger) { Page* c = card(); if (c) for (int i = 0; i < (int)c->cards.size(); i++) if (cardRect(*c, i).has(in.tx, in.ty)) { ordTo(i); break; } }
            else if (!dragged && pops.empty() && card() && card()->key == "order" && ordMove < 0 && !job) { if ((touchHold += dt) > .5f) { touchHold = -9; Page& c = *card(); for (int i = 0; i < (int)c.cards.size(); i++) if (cardRect(c, i).has(in.tx, in.ty)) { c.focus = i; ordPick(); ordFinger = true; break; } } }
            else if (fingerMove) fingerDrag(in, dt);
            else if (dragged && details.empty() && onHome()) pageDrag = in.tx - t0x;
            else if (dragged && details.empty() && card()) { Page& c = *card(); c.scroll = std::clamp(c.scroll + ly - in.ty, 0.f, cardMax(c)); }
            else if (dragged && details.empty() && car()) { View& v = view(); v.scroll = std::clamp(v.scroll + (lx - in.tx) / 142, 0.f, std::max(0.f, v.items.size() - 1.f)); v.focus = (int)std::lround(v.scroll); }
            else if (!dragged && onHome() && details.empty() && pops.empty() && moving < 0) { if ((touchHold += dt) > .5f) { touchHold = -9; int c = cellAt(in.tx, in.ty), i = c < 0 ? -1 : st.at(c % 10000, c / 10000); if (i >= 0) { pickUp(i); fingerMove = true; } } }
            else if (dragged && details.empty()) { float d = ly - in.ty; scrollPos() = std::clamp(scrollPos() + d, 0.f, maxScroll(view())); fling = d / std::max(dt, .001f); }
            lx = in.tx; ly = in.ty;
        } else if (wasTouch && ordFinger) ordDrop(true); else if (wasTouch && sysFinger) sysDrop(true); else if (wasTouch && fingerMove) { drop(true); }
        else if (wasTouch && !dragged) tap(lx, ly);
        if (!in.touching && wasTouch && pageDrag != 0) { float d = pageDrag; pageX -= d / STRIDE; pageDrag = 0; if (std::fabs(d) > 110 && moving < 0) toPage(page() + (d < 0 ? 1 : -1)); }
        if (!in.touching && std::fabs(fling) > 20 && pops.empty() && !card() && !car()) { scrollPos() = std::clamp(scrollPos() + fling * dt, 0.f, maxScroll(view())); fling *= std::exp(-dt * 4); keepFocusVisible(view()); }
        else if (!in.touching && wasTouch && dragged && !card() && !car()) keepFocusVisible(view());
        if (!in.touching && !pops.empty() && pops.back().loose && std::fabs(popFling) > 20) { Popup& p = pops.back(); p.scroll = std::clamp(p.scroll + popFling * dt, 0.f, popMax(p)); popFling *= std::exp(-dt * 5); } else if (!in.touching) popFling = 0;
        wasTouch = in.touching;
    }
    float popFling = 0; float popMax(const Popup& p) const { Rect s = sheet(p); float top = s.y + (p.side ? 104 : 74) + textH(p); return std::max(0.f, p.rows.size() * (p.side ? 62.f : 56.f) - (s.y + s.h - top - (p.side ? 56 : 6))); }
    void keepFocusVisible(View& v) { // after a swipe, focus follows what is on screen
        if (onHome()) return;
        if (v.items.empty()) return; if (filled(v)) { for (int k = 0; k < 99; k++) { Rect r = tileRect(v, v.focus); int d = r.y + r.h / 2 < PY ? 1 : r.y + r.h / 2 > PY + PH ? -1 : 0, n = d ? beside(v, v.focus, d) : v.focus; if (n == v.focus) break; v.focus = n; } return; } Rect r = tileRect(v, v.focus); int c = cols();
        while (r.y + r.h / 2 < PY && v.focus + c < (int)v.items.size()) { v.focus += c; r = tileRect(v, v.focus); } while (r.y + r.h / 2 > PY + PH && v.focus - c >= 0) { v.focus -= c; r = tileRect(v, v.focus); }
    }

    // ---- drawing ----
    static const char* tabName(int i) { static const char* n[] = {"Home", "Switch", "Homebrew", "Collections", "Achievements", "System"}; return n[i]; }
    static float dockX(int i) { return 640 + (i - 2.5f) * 84; }
    static float ease(float t) { t = std::clamp(t, 0.f, 1.f); return 1 - std::pow(1 - t, 3.f); }
    static float pop(float t) { t = std::clamp(t, 0.f, 1.f); float u = t - 1; return 1 + 2.4f * u * u * u + 1.4f * u * u; } // overshoots a little, then settles
    static std::string mins(int m) { return m >= 60 ? std::to_string(m / 60) + (m / 60 == 1 ? " hour" : " hours") + " played" : std::to_string(m) + " min played"; }
    static void hash(const std::string& s, Col& a, Col& b) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; static const uint32_t p[][2] = {{0x2A6F97, 0x173A5E}, {0xB56576, 0x5B2A46}, {0x588157, 0x263F2C}, {0xBC6C25, 0x5E3210}, {0x6D597A, 0x322A44}, {0x3D8F8A, 0x174A4A}}; h %= 6; a = rgb(p[h][0]); b = rgb(p[h][1]); }
    static std::string hm(int m) { return m >= 60 ? std::to_string(m / 60) + "h " + std::to_string(m % 60) + "m" : std::to_string(m) + "m"; }
    int sharp(Rect r) const { float w = std::max(r.w, r.h * picTa), px = std::max(w, w / picTa) * gfx::S * cropZ; return px <= 540 || !art::roomy() ? art::Wide : px <= 880 ? art::Large : art::Screen; } // as many pixels as this place really shows
    static Art* best(const Entry& e, int size) { if (Art* a = art::get(e, size)) return a; if (size != art::Square) for (int s : {(int)art::Large, (int)art::Screen, (int)art::Wide}) if (s != size) if (Art* a = art::peek(e, s)) return a; return nullptr; } // until the right size is ready, any other one
    // ---- pictures that move ----
    struct Moving { Gif g; SDL_Texture* t = nullptr; float left = 0, seen = 0; bool bad = false; }; std::map<std::string, Moving> gifs; float alive = -9; std::map<std::string, std::vector<Entry>> strips;
    SDL_Texture* moving_(const Entry& e) { // a GIF on a tile; the pictures follow each other at the drawing's own speed
        const std::string& f = e.cover.empty() ? e.art : e.cover; if (f.size() < 5 || f[0] != '/' || f.compare(f.size() - 4, 4, ".gif")) return nullptr; auto i = gifs.find(f);
        if (i == gifs.end()) { if (gifs.size() >= 7) { auto o = gifs.begin(); for (auto k = gifs.begin(); k != gifs.end(); ++k) if (k->second.seen < o->second.seen) o = k; if (time - o->second.seen < .5f) return nullptr; SDL_DestroyTexture(o->second.t); gifs.erase(o); } i = gifs.emplace(f, Moving()).first; Moving& m = i->second; std::vector<uint8_t> b; struct ::stat s; m.bad = ::stat((plat::sd() + f).c_str(), &s) || s.st_size > 4 << 20 ; if (!m.bad) try { m.bad = !readFile(plat::sd() + f, b) || !m.g.open(std::move(b)); } catch (const std::exception&) { m.bad = true; m.g = Gif(); } if (!m.bad) { m.t = SDL_CreateTexture(gfx::ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, m.g.w, m.g.h); m.bad = !m.t; } if (!m.bad) { SDL_SetTextureBlendMode(m.t, SDL_BLENDMODE_BLEND); SDL_UpdateTexture(m.t, nullptr, m.g.px.data(), m.g.w * 4); m.left = m.g.wait; } m.seen = time; }
        Moving& m = i->second; if (m.bad) return nullptr; if (time > m.seen) { m.left -= std::min(time - m.seen, .25f); if (m.left <= 0) { if (m.g.next()) SDL_UpdateTexture(m.t, nullptr, m.g.px.data(), m.g.w * 4); m.left = std::max(0.f, m.left + m.g.wait); } } m.seen = alive = time; return m.t;
    }
    std::string ownIcon(const Entry& e) const { // our own apps, as logos without a background
        static const std::map<std::string, std::string> m = {{"/switch/cheatsu/cheatsu.nro", "cheatsu"}, {"/switch/flipsu/flipsu.nro", "flipsu"}, {"/switch/logbook/logbook.nro", "logbook"}, {"/switch/tico-nect/tico-nect.nro", "tico"}, {"/switch/swiisu-updater/swiisu-updater.nro", "updates"}, {"/switch/boostsu/boostsu.nro", "boost"}, {"/switch/filesu/filesu.nro", "filesu"}, {"/switch/syncsu/syncsu.nro", "syncsu"}}; if (e.kind != Kind::Homebrew || !e.cover.empty()) return ""; auto i = m.find(e.path); return i == m.end() ? "" : plat::res() + "/icons/apps/" + i->second + (st.light ? ".png" : "-dark.png"); }
    bool logoArt(const Entry& e, Rect r, float al, float part = 1) { std::string f = ownIcon(e); if (f.empty()) return false; Art* a = art::get(fileEntry("@" + f, "k:")); if (a) { float s = std::min(r.w, r.h) * part; gfx::tex(a->tile, {r.x + (r.w - s) / 2, r.y + (r.h - s) / 2, s, s}, al * ease(a->age / .2f)); } return true; }
    void portrait(const Entry& e, Rect r, float rad, float al) { if (SDL_Texture* m = moving_(e)) { int w, h; SDL_QueryTexture(m, nullptr, nullptr, &w, &h); float cx = .5f, cy = .3f, cz = 1; gifCrop(e.id == "user" ? plat::userId() : e.id.substr(std::min<size_t>(5, e.id.size())), cx, cy, cz); float s = float(std::min(w, h)) / cz, u = (w - s) * cx / w, v = (h - s) * cy / h; gfx::texRound(m, r, rad, al, u, v, u + s / w, v + s / h); return; } Art* a = art::get(e); if (a) gfx::tex(a->tile, r, al * ease(a->age / .2f)); else gfx::icon("face", r.x + r.w / 2, r.y + r.h / 2, r.w * .6f, fade(th.accent, al)); }
    int picFx = 0, fxHow = 5; std::string fxKey; // the filter of the tile that is being drawn
    Col paperOf(const Entry& e) { auto i = gifs.find(e.cover.empty() ? e.art : e.cover); if (i == gifs.end() || i->second.g.px.empty()) return th.card; uint32_t c = i->second.g.px[0]; if (c >> 24 < 128) return th.base; return {uint8_t(c), uint8_t(c >> 8), uint8_t(c >> 16), 255}; }
    void dropMoving() { for (auto& g : gifs) SDL_DestroyTexture(g.second.t); gifs.clear(); }
    struct Slides { int now = 0, next = 0; float t = 0, at = -1; uint32_t seed = 1; }; std::map<std::string, Slides> slides; static constexpr float SHOW = 4.4f, FADE = 1.1f; // every cover stays and fades for the same time
    bool strip(const Entry& e, Rect r, float rad, float al, bool label, float base) { // a collection shows one cover after the other, in random order: each drifts a little and fades into the next
        auto f = strips.find(e.id); if (f == strips.end()) { std::vector<Entry> v; for (auto& g : lib.groupOf(st, e.id)) if (g.kind == Kind::Title || g.kind == Kind::Homebrew || !g.cover.empty() || !g.art.empty()) { v.push_back(g); if (v.size() >= 40) break; } f = strips.emplace(e.id, std::move(v)).first; } auto& v = f->second; if (v.empty()) return false;
        Col c0, c1; hash(e.name, c0, c1); gfx::rr(r, rad, fade(c0, al), fade(c1, al)); int n = (int)v.size(); auto& s = slides[e.id]; if (s.at < 0 || s.now >= n || s.next >= n) { s = Slides(); s.seed = uint32_t(std::hash<std::string>()(e.id)) | 1; s.now = int(s.seed / 7 % n); s.t = n > 1 ? s.seed % 97 / 97.f * (SHOW - FADE) : 0; s.next = n > 1 ? (s.now + 1 + int(s.seed / 11 % (n - 1))) % n : s.now; s.at = time; }
        auto cover = [&](int i, float life, float a2) { Art* a = art::get(v[i], art::Wide); if (!a) return; int tw, h; SDL_QueryTexture(a->tile, nullptr, nullptr, &tw, &h); float ta = float(tw) / h, ra = r.w / r.h, z = n > 1 ? 1.14f : 1, uw = (ta > ra ? ra / ta : 1) / z, vh = (ta > ra ? 1 : ta / ra) / z, x = (1 - uw) * (ta > ra ? .5f : 0) + (n > 1 ? (ta > ra ? (life - .5f) * std::min(.12f, 1 - uw) : (1 - uw) * life) : 0), y = (1 - vh) * .28f; x = std::clamp(x, 0.f, 1 - uw); gfx::texRound(a->tile, r, rad, al * a2 * ease(a->age / .25f), x, y, x + uw, y + vh); };
        if (n > 1 && !gfx::lite) { if (time > s.at) { s.t += std::min(time - s.at, .1f); s.at = time; } bool ready = art::get(v[s.next], art::Wide) != nullptr; if (!ready) s.t = std::min(s.t, SHOW - FADE); if (s.t >= SHOW) { s.t -= SHOW - FADE; s.now = s.next; s.seed = s.seed * 1664525u + 1013904223u; s.next = (s.now + 1 + int((s.seed >> 9) % uint32_t(n - 1))) % n; } alive = time; }
        cover(s.now, s.t / SHOW, 1); if (n > 1 && s.t > SHOW - FADE) { float k = (s.t - SHOW + FADE) / FADE; cover(s.next, (s.t - SHOW + FADE) / SHOW, k * k * (3 - 2 * k)); }
        Col veil = st.light ? rgb(0xFFFFFF) : rgb(0x232031); gfx::rr(r, rad, fade(veil, .39f * al), fade(veil, .51f * al)); if (!label) return true; bool plate = !st.bare.count(e.id); float fs = std::clamp(std::round(16 * base / 130), 14.f, 26.f), lh = fs * 1.14f; auto l = gfx::wrap(e.name, fs, true, r.w - 24, 2); bool two = r.h > 170; float hh = l.size() * lh + (two ? 22 : 0) + 8, y = r.y + r.h - hh - 6; if (plate) gfx::rr({r.x + 6, y, r.w - 12, hh}, std::max(6.f, rad - 5), fade(veil, .88f * al)); y += 4 + lh / 2;
        auto write = [&](const std::string& t, float ty, float size, Col c) { if (!plate) for (int k = 0; k < 8; k++) gfx::text(t, r.x + r.w / 2 + std::cos(k * .785f) * 2, ty + std::sin(k * .785f) * 2, size, fade(veil, .8f * al), true, gfx::C, r.w - 10); gfx::text(t, r.x + r.w / 2, ty, size, fade(c, al), true, gfx::C, r.w - 10); }; // without a plate the letters get a thin outline, so they can still be read
        for (auto& t : l) { write(t, y, fs, th.text); y += lh; } if (two) write(e.sub, y + 1, 15, plate ? th.dim : th.text); return true;
    }
    void cardArt(const Entry& e, Rect r, float alpha, bool label = true, float rad = -1, float base = 0, bool fit = false) { // picture, or a generated card when there is none
        if (logoArt(e, r, alpha)) return; if (e.id.rfind("user", 0) == 0 && moving_(e)) { gfx::rr(r, faceRad(r.h), fade(th.card, alpha)); portrait(e, r, faceRad(r.h), alpha); return; }
        if (e.kind == Kind::System && e.cover.empty() && !e.packIcon.empty()) { if (Art* p = art::get(fileEntry(e.packIcon, "k:"))) { float s = std::min(r.w, r.h); gfx::tex(p->tile, {r.x + (r.w - s) / 2, r.y + (r.h - s) / 2, s, s}, alpha * ease(p->age / .2f)); return; } } if (rad < 0) rad = r.h * .10f; if (!base) base = std::min(r.w, r.h); bool wide = r.w > r.h * 1.3f; bool crop = cropZ > 1.001f || cropY >= 0 || cropX != .5f || cropT != 0 || cropF, full = wide || r.h > 200 || r.h > r.w * 1.3f || crop || cropL; if (cropL == 2) { crop = false; fit = true; } if (crop || cropL == 1) fit = false; Art* a = best(e, full ? sharp(r) : (int)art::Square); // big tiles use the sharper, uncropped picture
        Art live; if (SDL_Texture* m = moving_(e)) { live.tile = m; live.age = 9; a = &live; full = true; int w, h; SDL_QueryTexture(m, nullptr, nullptr, &w, &h); float s = std::min(r.w / w, r.h / h), k = r.w / r.h * h / w; if (!crop && cropL != 1 && (k < .9f || k > 1.1f)) { gfx::rr(r, rad, fade(paperOf(e), alpha)); if (picFx) m = gfx::filtered(fxKey, m, picFx, fxHow, true); gfx::tex(m, {r.x + (r.w - w * s) / 2, r.y + (r.h - h * s) / 2, w * s, h * s}, alpha); return; } } // the whole drawing, on more of its own paper
        const bool bare = a && (a->clear || a == &live) && e.id.rfind("p:", 0) == 0; if (bare) gfx::rr(r, rad, fade(th.base, alpha)); if (bare && a->clear && a != &live) fit = false; // behind see-through parts lies the color of the screen
        Art soft; if (a && picFx) { soft = *a; soft.tile = gfx::filtered(fxKey, a->tile, picFx, fxHow, a == &live); a = &soft; }
        if (e.kind == Kind::Collection && !a && strip(e, r, rad, alpha, label, base)) return;
        float in = a ? ease(a->age / .25f) : 0; bool group = e.kind == Kind::System || e.kind == Kind::Collection;
        if (in < 1) {
            Col c0, c1; bool plain = e.kind == Kind::Action; float al = alpha * (1 - in);
            if (e.kind == Kind::System) { auto* s = sysDef(e.sys); c0 = mix(rgb(s->c0), rgb(0xFFFFFF), .12f); c1 = mix(rgb(s->c0), rgb(s->c1), .55f); } else if (e.kind == Kind::Collection) { hash(e.name, c0, c1); } else if (plain) { c0 = th.panelA; c1 = th.panelB; } else hash(e.name, c0, c1);
            gfx::rr(r, rad, fade(c0, al), fade(c1, al));
            if (group) { auto f = lib.face.find(e.id); const Entry* g = f == lib.face.end() ? nullptr : lib.find(f->second); Art* p = g ? art::get(*g, art::Wide) : nullptr; if (p) { int pw, ph; SDL_QueryTexture(p->tile, nullptr, nullptr, &pw, &ph); float ta = float(pw) / ph, ra = r.w / r.h, u = ta > ra ? (1 - ra / ta) / 2 : 0, v = ta > ra ? 0 : (1 - ta / ra) / 2; gfx::texRound(p->tile, r, rad, al, u, v * .6f, 1 - u, v * .6f + 1 - 2 * v); gfx::rr(r, rad, fade(c0, al * .72f), fade(c1, al * .95f)); } } // consoles and collections borrow a picture from one of their games
            Col w = rgb(0xFFFFFF, al); float cx = r.x + r.w / 2, k = base / 136;
            std::string big = e.kind == Kind::System ? sysDef(e.sys)->tag : e.name;
            if (group || plain) {
                Col ic = plain ? fade(th.accent, al) : w, tc = plain ? fade(th.text, al) : w;
                if (!st.light && plain) ic = fade(th.a, al);
                if (wide) { gfx::icon(e.icon, r.x + 58 * k, r.y + r.h / 2, 64 * k, ic); float x = r.x + 106 * k; bool two = !e.sub.empty() && !plain; gfx::text(plain ? e.name : e.name, x, r.y + r.h / 2 - (two ? 13 : 0), 22, tc, true, gfx::L, r.x + r.w - x - 12); if (two) gfx::text(e.sub, x, r.y + r.h / 2 + 15, 16, fade(tc, .85f), false, gfx::L, r.x + r.w - x - 12); }
                else { gfx::icon(e.icon, cx, r.y + r.h * .41f, (plain ? 58 : 62) * k, ic); if (label) { float fs = std::round((plain ? 15 : e.kind == Kind::Collection ? 17 : 21) * k); auto l = plain ? gfx::wrap(big, fs, true, r.w - 14, 2) : std::vector<std::string>{big}; float y = r.y + r.h * (l.size() > 1 ? .76f : .80f); for (auto& s : l) { gfx::text(s, cx, y, fs, tc, true, gfx::C, r.w - 12); y += fs * 1.15f; } } }
            } else if (label) { float fs = std::round(19 * k); auto l = gfx::wrap(e.name, fs, true, r.w - 20 * k, 4); float y = r.y + r.h / 2 - (l.size() - 1) * fs * .6f; for (auto& s : l) { gfx::text(s, cx, y, fs, w, true, gfx::C); y += fs * 1.2f; } }
        }
        if (!a) return;
        if (!full) { gfx::tex(a->tile, r, alpha * in); return; }
        int tw, thh; SDL_QueryTexture(a->tile, nullptr, nullptr, &tw, &thh); float ta = float(tw) / thh, ra = r.w / r.h, u = 0, v = 0;
        if (fit && std::min(ta / ra, ra / ta) < (cropL == 2 ? .97f : .72f)) { // the shapes differ too much to crop: show the whole picture on a soft copy of itself
            Art* s = art::get(e); if (s && s->blur) gfx::texRound(s->blur, r, rad, alpha * in, .25f, .1f, .75f, .9f); float m = 12, bw = r.w - 2 * m, bh = r.h - 2 * m; if (bw / bh > ta) bw = bh * ta; else bh = bw / ta;
            Rect q{r.x + (r.w - bw) / 2, r.y + (r.h - bh) / 2, bw, bh}; gfx::glow({q.x + 2, q.y + 5, q.w - 4, q.h - 4}, 14, 12, rgb(0, .35f * alpha * in)); gfx::texRound(a->tile, q, 14, alpha * in); return;
        }
        if (crop) { gfx::texFit(a->tile, r, rad, alpha * in, gfx::fit(ta, 1, r, cropZ, cropX, cropY < 0 ? .28f : cropY, cropT), cropF); return; }
        if (ta > ra) u = (1 - ra / ta) / 2; else v = (1 - ta / ra) / 2;
        float up = v * .55f; gfx::texRound(a->tile, r, rad, alpha * in, u, up, 1 - u, up + 1 - 2 * v); // favour the top: titles tend to sit at the bottom
    }
    bool tint(const Entry& e, Col& a, Col& b) const { // console-colored frame, upper left to lower right
        if (!st.frames || st.frame.count(e.id) || !(isGame(e) || e.kind == Kind::System)) return false; uint32_t x, y; frameColors(e.kind == Kind::Title ? "" : e.kind == Kind::Homebrew ? "homebrew" : e.sys, x, y); a = rgb(x); b = rgb(y); return true;
    }
    static Col ink(Col c) { return c.r * .299f + c.g * .587f + c.b * .114f > 165 ? rgb(0x2C2638) : rgb(0xFFFFFF); } // readable text on any color
    static float radOf(Rect r) { float m = std::min(r.w, r.h); return m <= 200 && r.w < r.h * 1.3f && r.h < r.w * 1.3f ? m * .113f : 18; }
    void shade(Rect r, float rad, float al) { gfx::glow({r.x + 3, r.y + 6, r.w - 6, r.h - 5}, rad, 13, fade(th.shade, al * (st.light ? .26f : .55f))); }
    void edge(Rect r, float rad, float w, float al, const Entry* e) { Col a, b; if (e && tint(*e, a, b)) gfx::ringG(r, rad, w, fade(a, al), fade(b, al), -float(M_PI) / 2); else if (dee::on) dee::rim(r, rad, w, al); else gfx::ring(r, rad, w, fade(st.light ? th.card : mix(th.card, rgb(0xFFFFFF), .22f), al)); } // thin rim over the picture, nothing painted underneath it
    void aPill(float right, float bottom, const std::string& s, float al) {
        float w = gfx::textW(s, 17, true) + 52; Rect b{right - w, bottom - 34, w, 34}; Col bg = st.light ? rgb(0xFBFAFE) : rgb(0x3A374C); gfx::glow({b.x, b.y + 3, b.w, b.h}, 17, 8, rgb(0, .22f * al)); gfx::rr(b, 17, fade(bg, al * .97f)); gfx::button("A", b.x + 20, b.y + 17, 22, fade(th.text, al)); gfx::text(s, b.x + 38, b.y + 17, 17, fade(th.text, al), true);
    }
    void packTile(const Entry& e, Rect r, float rad, float ed, float al) { // a console, drawn with the Starter Pack's pictures
        bool sq = r.w < r.h * 1.3f && r.h < r.w * 1.3f; Entry ic = fileEntry(e.packIcon, "k:"); Art* a = art::get(ic); float in = a ? ease(a->age / .2f) : 0; if (!sq || in < 1) gfx::rr(grow(r, -1), rad, fade(th.card, al), fade(mix(th.card, th.panelB, .6f), al));
        if (sq) { if (a) gfx::tex(a->tile, r, al * in); else gfx::text(sysDef(e.sys)->tag, r.x + r.w / 2, r.y + r.h / 2, 20, fade(th.dim, al), true, gfx::C); return; }
        Art* t = r.w > r.h && !e.packTitle.empty() ? art::get(fileEntry(e.packTitle), r.h > 200 ? art::Screen : art::Wide) : nullptr;
        if (t) { float ra = r.w / r.h, ta = 1280 / 737.f * .94f / .92f, u = .03f, v = .04f; if (ra > ta) { float k = .92f * ta / ra; v = .5f - k / 2; } else { float k = .94f * ra / ta; u = .5f - k / 2; } gfx::texRound(t->tile, grow(r, -2), rad - 2, al * ease(t->age / .2f), u, v, 1 - u, 1 - v); edge(r, rad, ed, al, &e); return; }
        bool wide = r.w > r.h; float s = std::min(wide ? r.h : r.w, wide ? r.w * .5f : r.h * .62f) - 28; Rect q = wide ? Rect{r.x + 14, r.y + (r.h - s) / 2, s, s} : Rect{r.x + (r.w - s) / 2, r.y + r.h * .42f - s / 2, s, s}; if (a) gfx::tex(a->tile, q, al * in);
        if (wide) { float x = q.x + s + 16, w = r.x + r.w - x - 12; auto l = gfx::wrap(e.name, 21, true, w, 2); float y = r.y + r.h / 2 - l.size() * 12.f; for (auto& k : l) { gfx::text(k, x, y, 21, fade(th.text, al), true); y += 25; } gfx::text(e.sub, x, y + 2, 16, fade(th.dim, al), false, gfx::L, w); }
        else { gfx::text(e.name, r.x + r.w / 2, q.y + s + 30, 17, fade(th.text, al), true, gfx::C, r.w - 16); gfx::text(e.sub, r.x + r.w / 2, q.y + s + 54, 14, fade(th.dim, al), false, gfx::C, r.w - 16); } edge(r, rad, ed, al, &e);
    }
    // One tile of any size. t: 0..1 arrival, z: 0..1 selected.
    void drawTile(const Entry& e, Rect base, float t, float z, bool recent, bool badge, float dim = 1, const Slot* sl = nullptr) {
        if (t <= 0) return; float s = t >= 1 ? 1 : .80f + .20f * pop(t), al = ease(t * 1.6f) * dim; if (z > 0) s *= 1 - .06f * squish;
        Rect r{base.x + base.w * (1 - s) / 2, base.y + base.h * (1 - s) / 2, base.w * s, base.h * s}; if (dee::on && z > 0 && !gfx::lite && !atUser) r.y -= z * (4 + 2.5f * std::sin(time * 2.6f)); struct Glass { Rect r; float rad, al; ~Glass() { if (dee::on && al > 0) dee::gloss(r, rad, al); } } glass{grow(r, -3), radOf(base) * s - 2, al * .62f}; float m = std::min(base.w, base.h), ed = std::clamp(m * .028f, 3.f, 4.4f), rad = radOf(base) * s; std::string own = sl ? sl->art : ""; if (own.empty() && !ownIcon(e).empty()) { glass.al = 0; logoArt(e, r, al); if (!runEnt.empty() && e.id == runEnt) { float w = gfx::textW("Open", 13, true) + 34; Rect b{r.x + r.w - w - 8, r.y + 8, w, 24}; gfx::rr(b, 12, rgb(0x1B1924, .85f * al)); gfx::rr({b.x + 10, b.y + 8, 8, 8}, 4, rgb(0x3FCB5B, al)); gfx::text("Open", b.x + 24, b.y + 12, 13, rgb(0xFFFFFF, al), true); } boltBadge(e, r, al); if (!onHome() && st.pinned(e.id)) { Rect b{r.x + r.w - 32, r.y + 8, 24, 24}; gfx::rr(b, 12, fade(th.card, al)); gfx::icon("home", b.x + 12, b.y + 12, 15, fade(th.accent, al)); } return; } bool bareText = sl && e.id == "w:text" && words(sl->opt).bg == 1 && !words(sl->opt).l.empty(); if (bareText) glass.al = 0; else shade(r, rad, al); Rect in = grow(r, -ed * .6f); float ir = rad - ed * .6f; bool wide = in.w > in.h * 1.3f; float bh = m - 6; auto pin = [&] { if (!onHome() && st.pinned(e.id)) { Rect b{in.x + in.w - 32, in.y + 8, 24, 24}; gfx::rr(b, 12, fade(th.card, al)); gfx::icon("home", b.x + 12, b.y + 12, 15, fade(th.accent, al)); } };
        if (e.id == "w:text") { textTile(sl ? sl->opt : "", in, ir, al); if (!sl || words(sl->opt).bg != 1) edge(r, rad, ed, al, nullptr); return; } if (e.id == "w:song") { songTile(sl ? *sl : Slot(), in, ir, al); edge(r, rad, ed, al, nullptr); return; }
        if (e.id == "w:clock") { clockTile(sl ? sl->opt : "", in, ir, al); edge(r, rad, ed, al, nullptr); return; }
        if (e.id == "w:wifi") {
            gfx::rr(in, ir, fade(th.panelA, al), fade(th.panelB, al)); float cx = in.x + in.w / 2, cy = in.y + in.h / 2; bool on = stat.wifi >= 0 && !stat.airplane; gfx::icon(stat.airplane ? "plane" : "wifi" + std::to_string(std::clamp(stat.wifi, 0, 3)), cx, cy - 16, 62, fade(on ? (st.light ? th.accent : th.a) : th.text, on || stat.airplane ? al : al * .4f)); gfx::text(stat.airplane ? "Airplane" : !on ? "Offline" : stat.wifi >= 3 ? "Strong" : stat.wifi == 2 ? "Good" : "Weak", cx, cy + 36, 18, fade(th.text, al), true, gfx::C); edge(r, rad, ed, al, nullptr); return;
        }
        if (e.id == "w:battery") {
            gfx::rr(in, ir, fade(th.panelA, al), fade(th.panelB, al)); float cx = in.x + in.w / 2, cy = in.y + in.h / 2; Rect b{cx - 36, cy - 38, 66, 36}; gfx::ring(b, 9, 3.4f, fade(th.text, al)); gfx::rr({b.x + b.w + 2, b.y + 11, 5, 14}, 2.5f, fade(th.text, al)); gfx::rrG({b.x + 7, b.y + 7, std::max(6.f, (b.w - 14) * stat.battery / 100), 22}, 4, fade(th.a, al), fade(th.b, al)); gfx::text(std::to_string(stat.battery) + "%", cx, cy + 30, 28, fade(th.text, al), true, gfx::C); edge(r, rad, ed, al, nullptr); return;
        }
        if (e.id == "w:boost") { boostTile(in, ir, al); edge(r, rad, ed, al, nullptr); return; }
        if (e.id == "w:recentlist" || e.id == "w:ra" || e.id == "w:top") { listTile(e, in, ir, al); edge(r, rad, ed, al, nullptr); return; }
        if (own.empty() && e.kind == Kind::System && e.cover.empty() && e.hero.empty() && !e.packIcon.empty()) { packTile(e, r, rad, ed, al); boltBadge(e, in, al); pin(); return; } if (own.empty() && e.kind == Kind::System && e.cover.empty() && !e.packIcon.empty() && !wide) { packTile(e, r, rad, ed, al); boltBadge(e, in, al); pin(); return; }
        if (sl) { cropZ = sl->zoom / 100.f; cropX = sl->px / 100.f; cropY = sl->py < 0 ? -1 : sl->py / 100.f; cropL = own.empty() ? sl->look : sl->look == 3 ? 0 : sl->look; cropT = float(sl->turn); cropF = sl->flip; picFx = sl->filter; fxHow = sl->amount; fxKey = std::to_string(sl->x) + "," + std::to_string(sl->y) + "," + sl->ref; } bool art16 = own.empty() && !e.hero.empty() && (cropL == 3 || (wide && !cropL)); if (art16) own = e.hero; if (cropL == 3) cropL = 0; picTa = art16 || (!own.empty() && wide) ? 16 / 9.f : 1;
        if (!own.empty()) { Entry p; p.id = "p:" + own; p.art = own; p.name = e.name; p.icon = e.icon; cardArt(p, in, al, true, ir, bh); } else cardArt(e, in, al, true, ir, bh, !recent && e.id.rfind("p:", 0)); cropZ = 1; cropX = .5f; cropY = -1; cropT = 0; cropF = 0; cropL = 0; picTa = 1; picFx = 0; bool game = isGame(e); std::string pt = recent && game && e.minutes ? hm(e.minutes) : "";
        if ((wide || (in.h > 200 && recent)) && game && recent) { gfx::rr({in.x, in.y + in.h * .28f, in.w, in.h * .72f}, ir, rgb(0, 0), rgb(0, (pt.empty() ? .34f : .72f) * al)); aPill(in.x + in.w - 12, in.y + in.h - 12, e.id == runEnt ? "Resume" : "Continue", al);
            if (!pt.empty()) { float x = in.x + 18, y = in.y + in.h - 30; bool room = in.w > 260; if (!room) y -= 36; gfx::text(pt, x, y, 25, rgb(0xFFFFFF, al), true); gfx::text("Total play time", x, y - 23, 14, rgb(0xFFFFFF, .92f * al), true); } float g = std::fmod(time, 9.f); if (z >= 0 && t >= 1 && !gfx::lite && g < .95f) { gfx::shine(in, ir, ease(g / .95f) * .35f + g / .95f * .65f, al); alive = time; } } // light runs over the glass once every nine seconds
        else if (!pt.empty()) { float w = gfx::textW(pt, 14, true) + 20; Rect b{in.x + (in.w - w) / 2, in.y + in.h - 34, w, 25}; gfx::rr(b, 12.5f, rgb(0x1B1924, .82f * al)); gfx::text(pt, b.x + w / 2, b.y + 12.5f, 14, rgb(0xFFFFFF, al), true, gfx::C); }
        if (!runEnt.empty() && e.id == runEnt) { float w = gfx::textW("Open", 13, true) + 34; Rect b{in.x + in.w - w - 8, in.y + 8, w, 24}; gfx::rr(b, 12, rgb(0x1B1924, .85f * al)); gfx::rr({b.x + 10, b.y + 8, 8, 8}, 4, rgb(0x3FCB5B, al)); gfx::text("Open", b.x + 24, b.y + 12, 13, rgb(0xFFFFFF, al), true); }
        edge(r, rad, ed, al, &e); if (!onHome()) boltBadge(e, in, al); if (badge && e.kind == Kind::Rom) { auto* d = sysDef(e.sys); float w = gfx::textW(d->tag, 12, true) + 16; Rect b{in.x + 7, in.y + 7, w, 21}; gfx::rr(b, 10.5f, fade(mix(rgb(d->c0), rgb(d->c1), .5f), al)); gfx::text(d->tag, b.x + w / 2, b.y + 10.5f, 12, rgb(0xFFFFFF, al), true, gfx::C); } pin();
    }
    void backdrop(float dt) {
        if (dee::on && st.bg == 1) { dee::backdrop(time, gfx::lite); return; }
        if (st.bg == 0) return; // colour only: clearing the screen already painted it
        gfx::paper(th.base, th.base2, st.light ? rgb(0xDCD8E6, .55f) : rgb(0xFFFFFF, .045f)); float time = gfx::lite ? 0 : this->time;
        if (st.bg == 1) { // loose shapes that bob in place
            static const float p[][5] = {{36, 250, 150, -14, 0}, {424, 48, 84, 16, 3}, {842, 52, 88, 0, 0}, {1244, 330, 156, 12, 2}, {1150, 118, 84, 24, 1}, {310, 618, 112, -18, 4}, {700, 330, 128, 30, 5}, {950, 612, 120, -28, 1}, {520, 470, 110, 8, 3}, {1185, 586, 96, 20, 4}, {205, 110, 76, -25, 5}};
            for (int i = 0; i < 11; i++) gfx::sprite("f" + std::to_string(int(p[i][4])), p[i][0] + 5 * std::sin(time * .31f + i * 1.7f), p[i][1] + 9 * std::sin(time * .52f + i * 2.1f), p[i][2], p[i][3] + 5 * std::sin(time * .37f + i), st.light ? .62f : .5f);
        }
        if (st.bg != 2) return; Entry e; std::string id; if (!details.empty()) id = details; else if (cur(e)) id = e.id;
        if (id != bgId) { bgPrev = bgId; bgId = id; bgT = 0; } bgT = std::min(1.f, bgT + dt * 2.6f);
        auto draw = [&](const std::string& k, float al) { const Entry* q = lib.find(k); if (!q || al <= 0) return; Art* a = art::get(*q); if (a && a->blur) { float d = 40 + 16 * std::sin(time * .22f); gfx::tex(a->blur, {-d, -d * .6f, 1280 + 2 * d, 720 + d * 1.2f}, al * ease(a->age / .3f)); } };
        draw(bgPrev, 1 - ease(bgT)); draw(bgId, ease(bgT)); gfx::rect({0, 0, 1280, 720}, fade(th.base, st.light ? .45f : .35f), fade(th.base2, st.light ? .6f : .55f));
    }
    void pearl(Rect r, float rad, float al = 1) { // the shared surface: soft shadow, lavender to ice sheen, bright rim
        if (dee::on) { dee::slab(r, rad, al); return; }
        gfx::glow({r.x + 2, r.y + 6, r.w - 4, r.h - 4}, rad, 16, fade(th.shade, (st.light ? .17f : .5f) * al)); gfx::rrG(r, rad, fade(th.panelA, al * .97f), fade(th.panelB, al * .97f), 3.14f); gfx::ring(r, rad, 2, rgb(0xFFFFFF, (st.light ? .85f : .13f) * al));
    }
    void key(const char* k, float cx, float cy) { std::string s = gfx::named(k); float w = gfx::textW(s, 13, true) + 16; Rect r{cx - w / 2, cy - 12, w, 24}; gfx::glow({r.x, r.y + 2, r.w, r.h}, 7, 5, fade(th.shade, .25f)); gfx::rr(r, 7, th.card); gfx::ring(r, 7, 1.8f, th.text); gfx::text(s, cx, cy, 13, th.text, true, gfx::C); }
    void header() {
        Entry e; bool has = cur(e); if (!details.empty()) if (auto* d = lib.find(details)) { e = *d; has = true; }
        std::string name = has ? e.name : onHome() ? "Empty space" : tabName(tab), sub = has ? e.sub : onHome() ? "Press {A} to add something here" : ""; if (has && e.id == "w:clock") sub = "Home widget"; if (has && (e.id == "w:top" || e.id == "w:wifi" || e.id == "w:text" || e.id == "w:song" || e.id == "w:boost")) sub = "Home widget"; if (has && e.id == "w:battery") sub = stat.charging ? "Charging" : "Home widget"; if (has && e.minutes > 0) sub += (sub.empty() ? "" : "  ·  ") + mins(e.minutes);
        if (onHome() && details.empty()) {
            int n = pages(); float w = 40 + n * 26.f; Rect p{640 - w / 2, 23, w, 44}; pearl(p, 22); for (int i = 0; i < n; i++) { float d = std::clamp(1 - std::fabs(pageX - i), 0.f, 1.f), rad = 4 + 2.5f * d, cx = p.x + 33 + i * 26; Col c = mix(fade(th.text, .35f), rgb(0x3FCB5B), d); if (d > .5f) gfx::glow({cx - rad, 45 - rad, 2 * rad, 2 * rad}, rad, 7, rgb(0x3FCB5B, .5f)); gfx::rr({cx - rad, 45 - rad, 2 * rad, 2 * rad}, rad, c); }
            key("ZL", p.x - 24, 45); key("ZR", p.x + w + 24, 45);
        } else {
        if (Page* c = card()) { name = c->title; sub = c->sub; if (c->key == "album" && !c->cards.empty()) sub = c->cards[std::clamp(c->focus, 0, (int)c->cards.size() - 1)].note; } else if (car() && details.empty()) { View& v = view(); name = v.title.empty() ? tabName(tab) : v.title; sub = v.items.empty() ? "" : std::to_string(v.focus + 1) + " of " + std::to_string(v.items.size()); }
        if (name != lastTitle) { lastTitle = name; titleT = 0; } float t = ease(titleT / .24f); Rect p{350, 14, 580, 62}; pearl(p, 31); gfx::text(name, 640, (sub.empty() ? 45 : 36) + (1 - t) * 10, 26, fade(th.text, t), true, gfx::C, 530); gfx::text(sub, 640, 60 + (1 - t) * 6, 14.5f, fade(th.dim, t), false, gfx::C, 530); }
        Art* u = art::get(userE); std::string left = stack.empty() ? (user.empty() ? "swiiSU" : user) : stack.back().title; float lw = std::min(200.f, gfx::textW(left, 18, true)) + (u ? 74 : 40); pearl({-30, 20, 30 + 24 + lw, 50}, 25); float lx0 = 24; if (u) { gfx::rr({22, 24, 42, 42}, std::max(3.f, faceRad(42)), th.card); portrait(userE, {24, 26, 38, 38}, faceRad(38), 1); lx0 = 74; } gfx::text(left, lx0, 45, 18, th.text, true, gfx::L, 200); if (atUser && stack.empty()) { Rect q{-30, 20, 30 + 24 + lw, 50}; gfx::glow(q, 25, 14, fade(mix(th.a, th.b, .5f), .34f)); gfx::ringG(grow(q, 6), 31, 5, th.a, th.b, 0); }
        { int show = 7; if (onHome() && details.empty()) for (auto& s : st.slots) { if (s.x / HOME_COLS != page()) continue; if (s.ref == "w:clock") show &= ~1; if (s.ref == "w:battery") show &= ~2; if (s.ref == "w:wifi") show &= ~4; } if (show) { float w = top::width(stat, show) + 24; pearl({top::RIGHT - w, 20, w + 60, 50}, 25); top::draw(stat, th.text, show); } } // what a tile on Home already tells is not said twice
    }
    void dock() {
        static const char* ic[] = {"home", "console", "apps", "folder", "trophy", "gear"}; static const uint32_t col[] = {0x6C7BE8, 0xE8566B, 0x2FA98C, 0x3E9BDC, 0xC9A02E, 0xD98A2B}; pearl({368, 644, 544, 64}, 32); if (tabX < 0) tabX = dockX(tab); 
        gfx::text("{L}", 350, 676, 15, th.dim, true, gfx::C); gfx::text("{R}", 930, 676, 15, th.dim, true, gfx::C); gfx::rr({tabX - 33, 650, 66, 52}, 26, th.card); gfx::ringG({tabX - 33, 650, 66, 52}, 26, 2.6f, th.a, th.b, 2.4f);
        if (dee::on) dee::gloss({tabX - 31, 652, 62, 48}, 24, .5f); for (int i = 0; i < TABS; i++) { float near = std::clamp(1 - std::fabs(tabX - dockX(i)) / 84, 0.f, 1.f), hop = i == tab ? std::sin(std::clamp(viewT / .34f, 0.f, 1.f) * float(M_PI)) * 7 : 0; gfx::icon(ic[i], dockX(i), 676 - hop, 31 + 6 * near, st.light ? rgb(col[i]) : mix(rgb(col[i]), rgb(0xFFFFFF), .35f)); }
    }
    float fdt = 1 / 60.f; bool ringMoves = false, ringBare = false; // bare: a logo without a tile lies inside, so no glow may show through
    void ring(Rect r, float scroll, float ox = 0) { // runs from the old tile to the new one: the front edge first, the back edge right after it. About a tenth of a second
        Rect t{r.x + ox, r.y, r.w, r.h}; if (ringSnap) { ringR = t; ringSnap = false; } float f = 1 - std::exp(-fdt * 46), b = 1 - std::exp(-fdt * 25); auto go = [&](float& lo, float& hi, float tl, float th_) { float d = (tl + th_) - (lo + hi); lo += (tl - lo) * (d > 0 ? b : f); hi += (th_ - hi) * (d > 0 ? f : b); };
        float x0 = ringR.x, x1 = x0 + ringR.w, y0 = ringR.y, y1 = y0 + ringR.h; go(x0, x1, t.x, t.x + t.w); go(y0, y1, t.y, t.y + t.h); ringMoves = std::fabs(x0 - t.x) + std::fabs(x1 - t.x - t.w) + std::fabs(y0 - t.y) + std::fabs(y1 - t.y - t.h) > .6f; ringR = ringMoves ? Rect{x0, y0, x1 - x0, y1 - y0} : t;
        r.y -= scroll; ringV = r; r = {ringR.x - ox, ringR.y - scroll, ringR.w, ringR.h}; if (atUser) return; float s = 1 - .05f * squish; r = {r.x + r.w * (1 - s) / 2, r.y + r.h * (1 - s) / 2, r.w * s, r.h * s}; float al = ease(viewT / .2f);
        float rad = radOf(r); if (dee::on && !ringBare) { dee::cursor(r, rad, gfx::lite ? 0 : time, al, th.a, th.b); return; } if (!ringBare) gfx::glow(r, rad + 4, 14, fade(mix(th.a, th.b, .5f), .34f * al)); gfx::ringG(grow(r, 7), rad + 7, 5.5f, fade(th.a, al), fade(th.b, al), 0);
    }
    float arrive(int col, float y) const { int c = flowY < 0 || flowX < 0 ? 6 - std::min(col, 6) : col; return std::clamp((viewT - .042f * (c + std::max(0.f, y - PY) / 178)) / .34f, 0.f, 1.f); } // one after another, like dominoes
    Rect come(Rect r, float t) const { float e = t >= 1 ? 0 : 1 - ease(t); r.x += flowX * 64 * e; r.y -= flowY * 34 * e; return r; }
    void snap() { // remembers what is on screen so it can fall away while the next screen arrives
        ghosts.clear(); ghostT = 0; if (gfx::lite || card() || !details.empty()) return; auto add = [&](const Entry& e, Rect r, float at, const Slot* s = nullptr) { if (r.x < 1280 && r.x + r.w > 0 && r.y < PY + PH && r.y + r.h > PY - 20 && ghosts.size() < 28) ghosts.push_back({e, r, s ? *s : Slot(), s != nullptr, s && s->ref == "w:recent", at}); };
        if (onHome()) { for (auto& s : st.slots) if (s.x / HOME_COLS == page()) add(resolve(st.at(s.x, s.y)), slotRect(s.x, s.y, s.w, s.h), float(s.x % HOME_COLS + s.y), &s); return; } View& v = view();
        for (int i = 0; i < (int)v.items.size(); i++) if (car()) { if (std::fabs(i - v.scroll) < 6) add(v.items[i], carRect(i - v.scroll), std::fabs(i - v.scroll)); } else { Rect q = tileRect(v, i); add(v.items[i], q, i % cols() + std::max(0.f, q.y - PY) / 178); }
    }
    void drawGhosts(float dt) {
        if (ghosts.empty()) return; ghostT += dt; bool any = false;
        for (auto& g : ghosts) { float k = std::clamp((ghostT - .016f * g.at) / .17f, 0.f, 1.f); if (k >= 1) continue; any = true; Rect r = g.r; r.y += flowY * 40 * k * k; drawTile(g.e, r, 1, 0, g.recent, true, 1 - k, g.slot ? &g.s : nullptr); } if (!any) ghosts.clear();
    }
    int levelOf(Rect r) const { return r.w > r.h * 1.3f || r.h > 200 || r.h > r.w * 1.3f ? art::Wide : art::Square; }
    void ahead(const Entry& e, Rect r) { if (e.kind == Kind::System && !e.packIcon.empty()) art::soon(fileEntry(e.packIcon, "k:")); else if (r.w > r.h * 1.3f && !e.hero.empty()) { Entry p; p.id = "p:" + e.hero; p.art = e.hero; picTa = 16 / 9.f; art::soon(p, sharp(r)); picTa = 1; } else art::soon(e, levelOf(r) ? sharp(r) : (int)art::Square); }
    void preload() { // pictures for where the user is likely to go next
        if (card() || viewT < .3f) return; if (onHome()) { for (auto& s : st.slots) if (std::abs(s.x / HOME_COLS - page()) == 1 && s.art.empty() && s.ref.rfind("w:", 0) && s.ref.rfind("p:", 0)) if (auto* e = lib.find(s.ref)) ahead(*e, {0, 0, s.w * (HC + HG) - HG, s.h * (HC + HG) - HG}); return; }
        View& v = view(); int n = (int)v.items.size(); if (car()) { for (int d : {1, -1, 5, 6, 7, 8, -5, -6}) { int i = v.focus + d; if (i < 0 || i >= n) continue; const Entry& e = v.items[i]; if (std::abs(d) > 1) ahead(e, {0, 0, 150, 150}); else if (!e.hero.empty()) art::soon(fileEntry(e.hero, "x:"), art::Screen); } return; }
        if (rows()) return; int top = std::max(0, int((v.scroll - PAD) / (tile() + GAP))) * cols(), shown = cols() * (int(PH / (tile() + GAP)) + 2); for (int i = top + shown; i < std::min(n, top + shown + cols() * 2); i++) ahead(v.items[i], {0, 0, 150, 150}); for (int i = std::max(0, top - cols()); i < top; i++) ahead(v.items[i], {0, 0, 150, 150});
    }
    void follow(float& sc, Rect f, float dt) { // f is unscrolled
        if (wasTouch || std::fabs(fling) > 20) return; float want = sc; if (f.y - sc < PY + PAD) want = f.y - PY - PAD; else if (f.y + f.h - sc > PY + PH - PAD) want = f.y + f.h - PY - PH + PAD; want = std::clamp(want, 0.f, maxScroll(view())); sc += (want - sc) * (1 - std::exp(-dt * 14)); if (std::fabs(want - sc) < .3f) sc = want;
    }
    void grid(float dt) {
        if (onHome()) { homeGrid(dt); return; } if (Page* c = card()) { drawPage(*c, dt); return; } if (car()) { carousel(dt); return; } pearl({PX, PY, PW, PH}, 40);
        View& v = view(); if (v.items.empty()) { empty(); return; } Rect f = tileRect(v, v.focus); f.y += v.scroll; follow(v.scroll, f, dt); Rect area{PX, PY + 3, PW, PH - 6}; gfx::clip(&area); ringBare = !rows() && !ownIcon(v.items[v.focus]).empty(); ring(f, v.scroll);
        for (int p = 0; p < 2; p++) for (int i = 0; i < (int)v.items.size(); i++) { if ((i == v.focus) != (p == 1)) continue; Rect r = tileRect(v, i); if (r.y > PY + PH || r.y + r.h < PY - 20) continue; if (rows()) { float t = arrive(0, r.y); drawRow(v.items[i], come(r, t), t, p); } else { float t = arrive(i % cols(), r.y); if (v.items[i].id == "a:editgroup") { wideButton(v.items[i], come(r, t), t); continue; } if (i == sysMove && sysGrid()) r.y -= 5 + 3 * std::sin(time * 5); drawTile(v.items[i], come(r, t), t, p ? ease(focusT / .2f) : 0, false, stack.empty() == false && v.key == "search"); } } gfx::clip(nullptr); bar(v.scroll); if (sysMove >= 0 && sysGrid()) { Rect r = tileRect(v, v.focus); float cx = r.x + r.w / 2, y = r.y + r.h - 24; gfx::rr({cx - 46, y - 16, 92, 32}, 16, th.accent); gfx::text("Moving", cx, y, 16, th.onAccent, true, gfx::C); }
    }
    void wideButton(const Entry& e, Rect r, float t) { float al = ease(t); if (al <= 0) return; shade(r, 20, al * .8f); gfx::rr(r, 20, fade(th.card, al), fade(mix(th.card, th.panelB, .5f), al)); if (dee::on) dee::gloss(r, 20, .35f * al); float w = gfx::textW(e.name, 21, true), x = r.x + (r.w - w - 40) / 2; gfx::icon(e.icon, x + 13, r.y + r.h / 2, 28, fade(st.light ? th.accent : th.a, al)); gfx::text(e.name, x + 40, r.y + r.h / 2, 21, fade(th.text, al), true); }
    void drawRow(const Entry& e, Rect r, float t, bool f) { // one line of the list in the collections tab
        if (t <= 0) return; float al = ease(t); if (f && squish > .01f) r = grow(r, -4 * squish); shade(r, 20, al * .8f); gfx::rr(r, 20, fade(th.card, al), fade(mix(th.card, th.panelB, .5f), al)); if (dee::on) dee::gloss(r, 20, .35f * al); Rect q{r.x + 14, r.y + 12, r.h - 24, r.h - 24}; bool tool = e.kind == Kind::Action; const Entry* up = lib.find(e.id); const Entry& x = up ? *up : e;
        if (tool) { gfx::rr(q, 16, fade(th.panelA, al), fade(th.panelB, al)); gfx::icon(e.icon, q.x + q.w / 2, q.y + q.h / 2, 32, fade(st.light ? th.accent : th.a, al)); } else if (e.kind == Kind::Collection) { if (!strip(x, q, 14, al, false, q.h)) { gfx::rr(q, 14, fade(th.panelA, al), fade(th.panelB, al)); gfx::icon("folder", q.x + q.w / 2, q.y + q.h / 2, 32, fade(st.light ? th.accent : th.a, al)); } } else cardArt(x, q, al, false, 14);
        std::string sub = x.kind == Kind::Rom ? sysDef(x.sys)->name : x.kind == Kind::Title ? homemade(x) ? "Homebrew" : "Nintendo Switch" : x.sub, val = x.minutes > 0 ? hm(x.minutes) : ""; float tx = q.x + q.w + 20, vw = val.empty() ? 0 : gfx::textW(val, 18, true) + 20, tw = r.x + r.w - 24 - vw - tx; gfx::text(x.name, tx, r.y + (sub.empty() ? r.h / 2 : r.h / 2 - 13), 23, fade(th.text, al), true, gfx::L, tw); gfx::text(sub, tx, r.y + r.h / 2 + 17, 16, fade(th.dim, al), false, gfx::L, tw); gfx::text(val, r.x + r.w - 24, r.y + r.h / 2, 18, fade(th.dim, al), true, gfx::R);
    }
    static const char* viewName(int i) { static const char* n[] = {"Like the library", "Grid", "Carousel", "List"}; return n[i]; }
    void nextView() { int k = groupLook() % 3 + 1; st.groupView = k; st.save(); ringSnap = true; focusT = 0; viewT = 0; View& v = view(); v.scroll = k == 2 ? float(v.focus) : 0; beep(700, .5f); say(viewName(k)); }
    void bar(float sc) { float m = maxScroll(view()); if (m > 0) { float H = PH - 80, h = H * PH / (PH + m); gfx::rr({PX + PW - 14, PY + 40 + (H - h) * sc / m, 5, h}, 2.5f, fade(th.text, .28f)); } }
    void homeGrid(float dt) {
        int n = pages(); hx = std::min(hx, n * HOME_COLS - 1); pageX += (page() - pageX) * (1 - std::exp(-dt * 17)); if (std::fabs(page() - pageX) < .0005f) pageX = page(); // quick start, soft landing
        int f = st.at(hx, hy); if (st.homePanel) pearl({52, 98, 1176, 512}, 40);
        auto dim = [&](int x) { float d = std::fabs(x / HOME_COLS - pageX + pageDrag / STRIDE); return x / HOME_COLS == page() ? 1.f : std::max(.32f, .32f + .68f * (1 - std::min(1.f, d * 5))); };
        for (int x = std::max(0, int(pageX - pageDrag / STRIDE) - 1) * HOME_COLS, stopAt = std::min(n, int(pageX - pageDrag / STRIDE) + 3) * HOME_COLS; x < stopAt; x++) for (int y = 0; y < HOME_ROWS; y++) { // empty spaces, only on the pages in sight
            if (st.at(x, y) >= 0 || (x == hx && y == hy)) continue; Rect r = slotRect(x, y, 1, 1); if (r.x > 1280 || r.x + r.w < 0) continue; float t = arrive(x % HOME_COLS, r.y); if (t <= 0) continue; float al = dim(x) * ease(t); r = come(r, t);
            if (dee::on) { dee::hole(grow(r, -4), 16, al); continue; } gfx::rr(r, 16, fade(th.card, .30f * al), fade(th.panelB, .34f * al)); gfx::ring(r, 16, 2, rgb(0xFFFFFF, (st.light ? .75f : .10f) * al));
            float rad = 11 + (gfx::lite ? 0 : 1.5f) * std::sin(time * 1.8f - (x % HOME_COLS + y) * .5f), cx = r.x + r.w / 2, cy = r.y + r.h / 2; Rect o{cx - rad, cy - rad, 2 * rad, 2 * rad}; gfx::glow({o.x, o.y + 3, o.w, o.h}, rad, 7, fade(th.shade, (st.light ? .20f : .5f) * al)); gfx::rrG(o, rad, fade(mix(th.card, th.b, .30f), al), fade(mix(th.card, th.a, .30f), al), 0); gfx::ring(o, rad, 2, rgb(0xFFFFFF, (st.light ? .95f : .3f) * al));
        }
        Rect fr = f >= 0 ? slotRect(st.slots[f].x, st.slots[f].y, st.slots[f].w, st.slots[f].h) : slotRect(hx, hy, 1, 1);
        for (int p = 0; p < 2; p++) {
            if (p) { ringBare = f >= 0 && st.slots[f].art.empty() && !ownIcon(resolve(f)).empty(); ring(fr, 0, pageX * STRIDE - pageDrag); if (f < 0) { Rect r = grow(fr, -6 * squish); gfx::rr(r, 16, th.card, mix(th.card, th.panelB, .8f)); float cx = r.x + r.w / 2, cy = r.y + r.h / 2; Col c = st.light ? th.accent : th.a; gfx::rr({cx - 20, cy - 3.5f, 40, 7}, 3.5f, c); gfx::rr({cx - 3.5f, cy - 20, 7, 40}, 3.5f, c); } }
            for (int i = 0; i < (int)st.slots.size(); i++) { if ((i == f) != (p == 1)) continue; auto& s = st.slots[i]; Rect r = slotRect(s.x, s.y, s.w, s.h); if (r.x > 1290 || r.x + r.w < -10) continue; if (i == moving) r.y -= 5 + 3 * std::sin(time * 5); float t = arrive(s.x % HOME_COLS, r.y); drawTile(resolve(i), come(r, t), t, p, s.ref == "w:recent", true, dim(s.x), &s); }
        }
        if (moving >= 0 && f >= 0) { float cx = fr.x + fr.w / 2, y = fr.y + fr.h - 28; gfx::rr({cx - 46, y - 16, 92, 32}, 16, th.accent); gfx::text("Moving", cx, y, 16, th.onAccent, true, gfx::C); }
        else if (f >= 0 && !atUser) nameTag(resolve(f), fr);
        auto arrow = [&](float cx, float dir) { for (int k = 0; k < 2; k++) { float w = k ? 0 : 3; for (int i = 0; i <= 9; i++) { float h = (9 - i) * 1.55f + w; gfx::rr({cx + dir * (i * 1.35f - 6) - 1.2f, 354 - h, 2.4f, 2 * h}, 1.2f, k ? th.text : fade(th.card, .9f)); } } };
        if (page() > 0) arrow(28, -1); if (page() < n - 1) arrow(1252, 1);
    }
    void nameTag(const Entry& e, Rect r) { // small icon and name, below the tile, or above it on the bottom row
        if (e.id == "w:clock" || e.id == "w:battery" || e.id == "w:boost" || e.id == "w:wifi" || e.id == "w:text" || e.id == "w:song" || e.id.rfind("p:", 0) == 0) return; auto l = gfx::wrap(e.name, 19, true, 230, 2); float tw = 0; for (auto& s : l) tw = std::max(tw, gfx::textW(s, 19, true));
        float h = 66, w = tw + 84, x = std::clamp(r.x + r.w / 2 - w / 2, 14.f, 1266 - w), y = r.y + r.h + 12; if (y + h > 634) y = r.y - h - 12; // beside full-height tiles
        if (r.h > 400) { y = r.y + r.h / 2 - h / 2; x = r.x + r.w + 12; if (x + w > 1266) x = r.x - w - 12; }
        float in = ease(focusT / .15f), al = ease(viewT / .2f) * in; y += (1 - in) * (y > r.y ? -9 : 9); Rect b{x, y, w, h}; gfx::glow({x + 3, y + 5, w - 6, h - 4}, 16, 13, fade(th.shade, (st.light ? .34f : .6f) * al)); gfx::rr(b, 16, fade(th.card, .98f * al), fade(mix(th.card, th.panelB, .6f), .98f * al)); gfx::ring(b, 16, 1.6f, fade(th.line, al)); if (dee::on && r.h <= 400) { float cx = std::clamp(r.x + r.w / 2, x + 26, x + w - 26); bool up = y > r.y; for (int i = 0; i < 10; i++) gfx::rr({cx - i * 1.25f, up ? y - 10 + i * 1.f : y + h + 10 - i * 1.f, i * 2.5f, 1.6f}, .8f, fade(th.card, .98f * al)); } cardArt(e, {x + 10, y + 10, 46, 46}, al, false);
        float ty = y + h / 2 - (l.size() - 1) * 11.f; for (auto& s : l) { gfx::text(s, x + 68, ty, 19, fade(th.text, al), true); ty += 22; }
    }
    void empty() {
        static const char* m[6][2] = {{"", ""}, {"No Switch games found", "Games you install or insert will show up here."}, {"No homebrew found", "Put .nro apps in the switch folder on your SD card."},
            {"No collections yet", "Press {X} on a game and choose Add to collection."}, {"", ""}, {"", ""}};
        std::string a = m[tab][0], b = m[tab][1]; if (!stack.empty()) { bool c = stack.back().key.rfind("c:", 0) == 0; a = c ? "This collection is empty" : "Nothing matched"; b = c ? "Press {X} on a game and choose Add to collection." : "Try a shorter word."; } if (scan) { a = "Looking through your SD card…"; b = ""; }
        gfx::text(a, 640, 350, 28, th.text, true, gfx::C); gfx::text(b, 640, 390, 18, th.dim, false, gfx::C);
    }
    void hint(float& x, const char* k, uint32_t b, const std::string& label, float y = 688) { // laid out right to left
        float w = gfx::textW(label, 16, true), kw = 24; x -= w; gfx::text(label, x, y, 16, th.text, true); x -= kw + 7; gfx::button(k, x + kw / 2, y, kw, th.text); hot.push_back({{x - 6, y - 17, w + kw + 18, 34}, b}); x -= 20;
    }
    struct Hint { const char* k; uint32_t b; std::string label; };
    void box(bool right, const std::vector<std::vector<Hint>>& rows) {
        float w = 0; for (auto& r : rows) { float q = -20; for (auto& h : r) q += 51 + gfx::textW(h.label, 16, true); w = std::max(w, q); } float x0 = right ? 1266 - w - 32 : 14; pearl({x0, rows.size() > 1 ? 639.f : 654.f, w + 32, rows.size() > 1 ? 74.f : 44.f}, 16);
        for (size_t i = 0; i < rows.size(); i++) { float x = x0 + 16; for (auto& h : rows[i]) { float e = x + 31 + gfx::textW(h.label, 16, true), k = e; hint(k, h.k, h.b, h.label, rows.size() > 1 ? 660 + 32.f * i : 676); x = e + 20; } }
    }
    void undoButtons() {
        auto one = [&](float x, const char* ic, const char* k, uint32_t b) { float al = std::min(1.f, undoT / .6f) * ease((5 - undoT) / .2f + .15f); Rect r{x, 654, 66, 44}; gfx::glow({r.x + 2, r.y + 5, r.w - 4, r.h - 3}, 16, 13, fade(th.shade, (st.light ? .16f : .5f) * al)); gfx::rrG(r, 16, fade(th.panelA, .97f * al), fade(th.panelB, .97f * al), 3.14f); gfx::ring(r, 16, 2, fade(th.line, al)); gfx::button(k, x + 19, 676, 24, fade(th.text, al)); gfx::icon(ic, x + 47, 676, 25, fade(th.accent, al)); hot.push_back({r, b}); };
        if (canUndo()) one(203, "undo", "LS", B_LS); if (canRedo()) one(273, "redo", "RS", B_RS);
    }
    void hints() {
        hot.clear(); if (onHome() && pops.empty() && details.empty()) undoButtons(); if (moving >= 0) { box(true, {{{"A", B_A, "Place here"}}, {{"B", B_B, "Put back"}}}); return; }
        if (Page* c = card(); c && details.empty() && c->key == "order") { if (ordMove >= 0) box(true, {{{"A", B_A, "Place here"}}, {{"B", B_B, "Put back"}}}); else box(true, {{{"A", B_A, "Move"}, {"B", B_B, "Back"}}}); return; }
        if (Page* c = card(); c && details.empty()) { std::vector<Hint> a, b; if (!c->cards.empty() && c->cards[std::min(c->focus, (int)c->cards.size() - 1)].go) a.push_back({"A", B_A, "Select"}); a.push_back({"B", B_B, "Back"}); for (auto& k : c->keys) if (k.b == B_MINUS) box(false, {{{k.k, k.b, k.label}}}); else b.push_back({k.k, k.b, k.label}); if (b.empty()) box(true, {a}); else box(true, {a, b}); if (pages_.empty()) box(false, {{{"+", B_PLUS, "Quick settings"}}, {{"–", B_MINUS, "Search"}}}); return; }
        if (!details.empty()) { box(true, {{{"A", B_A, "Play"}, {"B", B_B, "Back"}}, {{"Y", B_Y, st.pinned(details) ? "Remove from Home" : "Add to Home"}}}); return; }
        if (sysMove >= 0) { box(true, {{{"A", B_A, "Place here"}}, {{"B", B_B, "Put back"}}}); return; }
        Entry e; bool has = cur(e), op = has && !isGame(e); box(false, {{{"+", B_PLUS, "Quick settings"}}, {{"–", B_MINUS, "Search"}}}); const char* go = op ? "Open" : "Play";
        if (onHome()) { if (!has) box(true, {{{"A", B_A, "Add"}}}); else if (e.id == "w:song") { int i = st.at(hx, hy); bool on = i >= 0 && st.slots[i].art == tileSong; box(true, {{{"A", B_A, on ? "Stop" : "Play"}, {"B", B_B, "All apps"}}, {{"X", B_X, "Edit"}, {"Y", B_Y, i >= 0 && looped(st.slots[i]) ? "Loop off" : "Loop"}}}); } else if (real(e)) box(true, {{{"A", B_A, go}, {"B", B_B, "All apps"}}, {{"X", B_X, "Edit"}}}); else box(true, {{{"X", B_X, "Edit"}, {"B", B_B, "All apps"}}}); return; }
        if (has && (e.id == "a:newgroup" || e.id == "a:editgroup")) { box(true, {{{"A", B_A, e.id == "a:newgroup" ? "Create" : "Edit"}, {"B", B_B, "Back"}}, {{"RS", B_RS, "Layout"}}}); return; }
        if (inGroups()) { std::vector<Hint> a, b; if (has) a.push_back({"A", B_A, go}); a.push_back({"B", B_B, "Back"}); a.push_back({"RS", B_RS, "Layout"}); if (has) { b.push_back({"X", B_X, "Options"}); b.push_back({"Y", B_Y, st.pinned(e.id) ? "Unpin" : "Pin"}); } if (b.empty()) box(true, {a}); else box(true, {a, b}); return; }
        if (has) box(true, {{{"A", B_A, go}, {"B", B_B, "Back"}}, {{"X", B_X, "Options"}, {"Y", B_Y, st.pinned(e.id) ? "Unpin" : "Pin"}}}); else box(true, {{{"B", B_B, "Back"}}});
    }
    void drawDetails(float dt) {
        const Entry* e = lib.find(details); if (!e) { details.clear(); return; } detT = std::min(1.f, detT + dt * 4); float t = ease(detT), dx = (1 - t) * 40;
        pearl({PX, PY, PW, PH}, 40); { Rect c{PX + 44 - dx, 150, 420, 420}; shade(c, 24, t); cardArt(*e, grow(c, -3), t, true, 21, 0, true); edge(c, 24, 5, t, e); } float x = 586 + dx; auto l = gfx::wrap(e->name, 42, true, 560, 2); float y = 178; for (auto& s : l) { gfx::text(s, x, y, 42, fade(th.text, t), true); y += 48; }
        gfx::text(e->sub, x, y, 20, fade(th.dim, t), false, gfx::L, 560); y += 46;
        auto fact = [&](const char* k, const std::string& v) { gfx::text(k, x, y, 17, fade(th.dim, t)); gfx::text(v, x + 150, y, 17, fade(th.text, t), true, gfx::L, 410); y += 32; };
        if (e->minutes) fact("Play time", mins(e->minutes)); for (auto& r : st.recent) if (r.first == e->id) { char b[40]; time_t n = r.second; strftime(b, sizeof b, "%d %b %Y, %H:%M", localtime(&n)); fact("Last opened", b); }
        if (e->kind == Kind::Rom) { auto i = st.emu.find(e->sys); auto v = emuCache(e->sys); std::string n = v.empty() ? "Not chosen" : v[0].label; if (i != st.emu.end()) for (auto& m : v) if (m.path == i->second) n = m.label; fact("Opens with", n); }
        if (e->kind == Kind::Title) { fact("Title ID", e->id.substr(2)); } else fact("File", e->path); if (auto n = boost::need(*e, emuFor(*e)); n.level) { fact("Boost", n.level == 2 ? "Needed" : "Helps"); gfx::text(boost::steadiness(n.steady), x + 150, y - 6, 15, fade(th.dim, t), true, gfx::L, 410); y += 22; } y += 14;
        for (auto& s : gfx::wrap(e->desc, 19, false, 560, 6)) { gfx::text(s, x, y, 19, fade(th.text, t * .92f)); y += 28; }
    }
    std::string emuKey; std::vector<Emu> emuVal; const std::vector<Emu>& emuCache(const std::string& s) { if (emuKey != s) { emuKey = s; emuVal = emulatorsFor(*sysDef(s), lib); } return emuVal; }
    void drawPopup(Popup& p, float dt) {
        p.open = std::min(1.f, p.open + dt * 6); float t = ease(p.open); gfx::rect({0, 0, 1280, 720}, rgb(st.light ? 0x3A3350 : 0, (p.clear ? 0 : .40f) * t), rgb(st.light ? 0x3A3350 : 0, (p.clear ? 0 : .40f) * t)); Rect s = sheet(p); float ox = p.side ? (1 - t) * (p.left ? -120 : 120) : 0, oy = p.side ? 0 : (1 - pop(p.open)) * 46;
        Col bg = st.light ? rgb(0xF8F7FC, t) : rgb(0x2B2939, t); Rect d{s.x + ox - (p.side && p.left ? 60 : 0), s.y + oy, s.w + (p.side ? 60 : 0), s.h}; if (p.side) gfx::rect(d, bg, bg); else { gfx::glow({d.x + 6, d.y + 12, d.w - 12, d.h - 8}, 24, 26, fade(th.shade, .4f * t)); gfx::rr(d, 24, bg); }
        gfx::text(p.title, s.x + 32 + ox, s.y + (p.side ? 62 : 42) + oy, p.side ? 28 : 22, fade(th.text, t), true, gfx::L, s.w - 64);
        if (!p.text.empty()) { float y = s.y + (p.side ? 100 : 80) + oy; for (auto& l : gfx::wrap(p.text, 16, false, s.w - 64, 7)) { gfx::text(l, s.x + 32, y, 16, fade(th.dim, t)); y += 22; } }
        float top = rowRect(p, 0).y + p.scroll; Rect area{s.x, top - 2, s.w, s.y + s.h - top - (p.side ? 56 : 6)}; if (p.scroll > popMax(p) + 1) p.loose = false; if (!p.rows.empty() && !p.loose) { Rect f = rowRect(p, p.focus); float want = p.scroll; if (f.y < area.y) want -= area.y - f.y; if (f.y + f.h > area.y + area.h) want += f.y + f.h - area.y - area.h; p.scroll += (want - p.scroll) * (1 - std::exp(-dt * 18)); }
        if (p.preview) { drawPreview(p, t, ox, oy); area.x += 470; area.w -= 470; } area.x += ox; area.y += oy; gfx::clip(&area); bool info = std::none_of(p.rows.begin(), p.rows.end(), [](const Row& r) { return r.go || r.adjust; });
        for (int i = 0; i < (int)p.rows.size(); i++) {
            Row& q = p.rows[i]; Rect r = rowRect(p, i); r.x += ox; r.y += oy; if (r.y > area.y + area.h || r.y + r.h < area.y) continue; bool f = i == p.focus && !info; Col c = f ? th.onAccent : q.danger ? rgb(st.light ? 0xC22F3A : 0xFF8088) : th.text, a = q.danger && f ? rgb(0xE5484D) : th.accent; if (q.danger && f) c = rgb(0xFFFFFF);
            if (dee::on && !f && !info && !q.level) { gfx::rr(r, 14, rgb(0xFFFFFF, .95f * t), rgb(0xE1E8ED, .95f * t)); gfx::ring(r, 14, 1.3f, rgb(0x8E9CA8, .50f * t)); } if (f && !q.level) { if (q.danger) gfx::rr(r, 14, fade(a, t)); else { gfx::rrG(r, 14, fade(mix(th.a, th.accent, .72f), t), fade(mix(th.b, th.accent, .55f), t), time * .5f); } if (dee::on) dee::gloss(r, 14, t); } if (q.level) { if (f) gfx::ring(r, 14, 2.4f, fade(th.accent, t)); c = th.text; } float x = r.x + 18, cy = r.y + r.h / 2; if (!q.icon.empty()) { gfx::icon(q.icon, x + 12, cy, 26, fade(c, t)); x += 40; }
            if (q.level) { float w = r.x + r.w - 18 - x; gfx::text(q.label, x, cy - 13, 16, fade(c, t)); gfx::text(std::to_string(int(q.level() * 100 + .5f)) + "%", x + w, cy - 13, 15, fade(th.dim, t), false, gfx::R); gfx::rr({x, cy + 8, w, 8}, 4, fade(th.text, .18f * t)); gfx::rr({x, cy + 8, std::max(8.f, w * q.level()), 8}, 4, fade(th.accent, t)); continue; }
            float vw = q.value.empty() ? 0 : std::min(300.f, gfx::textW(q.value, 17)) + 16; gfx::text(q.label, x, cy, 19, fade(c, t), f, gfx::L, r.x + r.w - 18 - x - vw); if (vw) gfx::text(q.value, r.x + r.w - 18, cy, 17, fade(f ? c : th.dim, t), false, gfx::R, 300);
        }
        gfx::clip(nullptr); hot.clear();
        float x = p.side ? s.x + s.w - 32 : 1252; Theme k = th; if (!p.side) th.text = rgb(0xFFFFFF); if (&p == &pops.back()) { if (!info) hint(x, "A", B_A, "Select"); hint(x, "B", B_B, "Close"); } th = k;
    }

public:
    bool start() {
        startSaves(); st.load(); plat::buzzLevel = st.haptic; plat::padIcons = st.padIcons; findMilk(); { static const float r[] = {.5f, .24f, .03f}; art::faceRound = r[st.face]; } setLite(); theme(); actions(); static const char* key[] = {"home", "titles", "homebrew", "systems", "ra", "system"}; for (int i = 0; i < TABS; i++) tabs[i].key = key[i];
        settleTime(); autoBackup(); acc.load(); online::raCached(raGames); loadMatches(); loadRomCache(lib); loadNames(lib); scanMedia(lib); pack::look(); rebuild(); enter(); art::start(plat::limitedMemory() ? 14u << 20 : 44u << 20); net::start(); clip::start(); if (exists(plat::sd() + "/config/swiisu")) makeDirs(plat::sd() + "/config/swiisu/music"); music::start(); music::level(st.musicVol / 10.f); music::play(songFile(st.music)); raP = raPage(); makeCustom(); if (st.fresh) setup(0);
#ifndef __SWITCH__
        previewArt();
#endif
        if (!getenv("SWU_SCRIPT")) { statM = SDL_CreateMutex(); statC = SDL_CreateCond(); statThr = SDL_CreateThreadWithStackSize(statTh, "status", 128 * 1024, this); } tidy();
        userE.id = "user"; user = plat::userName(); userE.art = gifOf(plat::userId()); rescan();
        SDL_AudioSpec w = {}; w.freq = 48000; w.format = AUDIO_S16SYS; w.channels = 2; w.samples = 1024; w.callback = audioCb; if (!plat::isHome()) aud = SDL_OpenAudioDevice(nullptr, 0, &w, nullptr, 0); if (aud) SDL_PauseAudioDevice(aud, 0); sound = aud || plat::ownAudio(audioCb);
        if (plat::isHome() && !st.fresh) { if (plat::userId().empty() || (plat::bootStage() < 3 && plat::saveUsers().size() > 1)) users(); else if (plat::bootStage() == 4) setTab(SYS); }
        if (shot) { int i = runSlot(); if (i >= 0) { hx = st.slots[i].x; hy = st.slots[i].y; pageX = page(); } viewT = focusT = 1; }
        if (plat::limitedMemory()) say("Running with limited memory. Hold {R} while opening a game to start swiiSU fully."); return true;
    }
    void stop() { if (thumping) plat::buzz(false); dropMoving(); statStop(); report(); if (shot) SDL_DestroyTexture(shot); shot = nullptr; if (scan) { SDL_WaitThread(scan, nullptr); scan = nullptr; } if (job) { job->cancel = true; SDL_WaitThread(job->th, nullptr); job.reset(); } if (aud) SDL_CloseAudioDevice(aud); plat::audioOff(); music::stop(); clip::stop(); if (hd.th) { hd.job.cancel = true; SDL_WaitThread(hd.th, nullptr); hd.th = nullptr; } net::stop(); if (!st.fresh) st.save(); stopSaves(); art::stop(); if (keeper) { keep::stop(); SDL_WaitThread(keeper, nullptr); keeper = nullptr; } if (!st.fresh) keep::mirror(!getenv("SWU_SCRIPT")); }
    SDL_Thread* keeper = nullptr; void keepSoon() { if (!st.fresh && !keeper) keeper = SDL_CreateThreadWithStackSize([](void*) { plat::backgroundThread(); keep::mirror(); return 0; }, "keep", 256 * 1024, nullptr); } // what the user made gets its second copy while nothing else happens
    void returned(int files, Lost h) { // somebody else emptied the settings or took the HOME Menu away: say so, and never leave it to the user to put things back
        if (h == Lost::No && !files) return; Popup p; p.title = h == Lost::Ask ? "Put swiiSU back as the HOME Menu?" : "Everything is back"; p.text = files ? "An update of your pack had emptied the settings folder. Your Home, settings and pictures are in place again." : ""; if (h == Lost::Back) p.text += std::string(files ? " " : "") + "It also took swiiSU off the HOME Menu. From the next restart on, the console starts with swiiSU again."; if (h == Lost::Ask) p.text += std::string(files ? " " : "") + "You had turned it on, but its file is gone. If the console did not start with it, leave it off.";
        if (h == Lost::Back) { p.rows.push_back({"Restart now", [this] { pops.clear(); flushSaves(); healthy(); boost::leaving(); plat::power(true); }}); p.rows.push_back({"Later", [this] { pops.clear(); }}); }
        else if (h == Lost::Ask) { p.rows.push_back({"Put it back and restart", [this] { std::string r = setHome(true); pops.clear(); if (!r.empty()) { say(r); return; } flushSaves(); healthy(); note("HOME Menu turned on"); boost::leaving(); plat::power(true); }}); p.rows.push_back({"Not now", [this] { pops.clear(); }}); p.rows.push_back({"Leave it off", [this] { homeGiveUp(); pops.clear(); say("You can turn it on again in System"); }}); }
        else p.rows.push_back({"OK", [this] { pops.clear(); }}); show(p);
    }
    // Nothing moving? Then don't draw. Saves battery and keeps the console cool.
    bool resting(const Input& in, float dt) {
        bool busy = in.held || in.held != prevHeld || in.touching || wasTouch || scan || leaving || job || toastT > 0 || moving >= 0 || std::fabs(fling) > 20 || viewT < 1 || art::busy() || std::fabs(page() - pageX) > 0; for (auto& p : pops) busy |= p.open < 1; if (Page* c = card()) busy |= c->t < 1; if (car()) busy |= std::fabs(view().scroll - view().focus) > .001f || stT < 1 || stWait < .2f; busy |= framing() || facing() || ordMove >= 0 || (eyeing() && (eye.t < 1 || std::fabs(eye.slide) > .01f)) || thumping || btLook > 0 || wifiOn || padsOn || mapT > 0 || popFling != 0 || !ghosts.empty() || scanWait > 0;
        if (heard == plat::NoNews) heard = plat::news(); busy |= heard != plat::NoNews || hd.news > 0 || back >= 0 || soft > 0 || ringMoves || undoT > 0; if (busy) { still = nap = 0; return false; } still += dt; if (still < .8f) return false;
        if (time - alive < .1f) return ++skip & 1; bool drift = !gfx::lite && ((st.bg == 1 && !car()) || (onHome() && details.empty())); if (drift) return ++skip & 1; // slow background motion: half the frames
        if ((nap += dt) < 1) return true; nap = 0; statT = 9; return false; // once a second for the clock and battery
    }
    void report() { // how smooth each screen was
        static const char* nm[] = {"Home", "Switch", "Homebrew", "Collections", "Achievements", "System", "Lists"}; for (int i = 0; i < 7; i++) if (paces[i].n > 30) { auto& p = paces[i]; char b[160]; snprintf(b, sizeof b, "pace %-12s %6d frames, %.1f ms average, %.1f%% late, %d over 50 ms", nm[i], p.n, p.sum / p.n * 1000, 100. * p.slow / p.n, p.bad); note(b); p = Pace(); }
        note("pictures in memory " + std::to_string(art::used() >> 20) + " MB, effects " + (gfx::lite ? "light" : "full"));
    }
    // Which part of the work took longest, so a stutter on the console can be found in the log
    uint64_t markAt = 0; const char* markNow = "starting"; double markWorst = 0; const char* markWhat = ""; void mark(const char* next) { uint64_t n = SDL_GetPerformanceCounter(); if (markAt) { double d = double(n - markAt) * 1000 / SDL_GetPerformanceFrequency(); if (d > markWorst) { markWorst = d; markWhat = markNow; } } markAt = n; markNow = next; }
    static int statTh(void* p) { plat::backgroundThread(); auto* a = (App*)p; SDL_LockMutex(a->statM); while (!a->statEnd) { SDL_UnlockMutex(a->statM); Status s = plat::status(); SDL_LockMutex(a->statM); a->statNew = s; a->statHas = true; if (!a->statEnd) SDL_CondWaitTimeout(a->statC, a->statM, 2000); } SDL_UnlockMutex(a->statM); return 0; } // the network service sometimes takes its time
    SDL_mutex* statM = nullptr; SDL_cond* statC = nullptr; SDL_Thread* statThr = nullptr; Status statNew; bool statHas = false, statEnd = false;
    void statPoll() { if (statThr) { if (SDL_TryLockMutex(statM) == 0) { if (statHas) { statHas = false; gfx::ps = statNew.pad; if (pops.empty()) stat = statNew; } SDL_UnlockMutex(statM); } } else if ((statT += fdt) > 2) { statT = 0; stat = plat::status(); gfx::ps = stat.pad; } }
    void statStop() { if (!statThr) return; SDL_LockMutex(statM); statEnd = true; SDL_CondSignal(statC); SDL_UnlockMutex(statM); SDL_WaitThread(statThr, nullptr); statThr = nullptr; SDL_DestroyMutex(statM); SDL_DestroyCond(statC); }
    void slept() { rested = true; markAt = 0; }
    bool typed = false, rested = false; // rested: the time before this picture was a pause on purpose
    void pace(float dt) { if (typed) { typed = false; slowFor = 0; return; } if (rested) { rested = false; markWorst = 0; return; } if (dt > .25f && still <= 0 && time > 1 && stalls++ < 25) note("pause of " + std::to_string(int(dt * 1000)) + " ms, screen " + std::to_string(pages_.empty() ? tab : 6) + (pops.empty() ? "" : ", menu open") + (job ? ", working" : "") + (scan ? ", scanning" : "") + (art::busy() ? ", loading pictures" : "") + (hd.th ? ", finding covers" : "") + ", mostly " + markWhat + " (" + std::to_string(int(markWorst)) + " ms)"); markWorst = 0;
        if (still <= 0 && dt < .5f) { auto& p = paces[pages_.empty() ? tab : 6]; p.n++; p.sum += dt; p.slow += dt > .0215f; p.bad += dt > .05f; }
        // automatic effects: if the console can't keep up, drop shadows and drifting
        gfx::lite = st.fx == 2 || (st.fx == 0 && st.slow); if (st.fx || st.slow || scan || job || art::busy() || still > 0 || viewT < 1 || !ghosts.empty()) return;
        if (dt > .0215f && dt < .05f) { if ((slowFor += dt) > 1.2f) { st.slow = true; st.save(); say("Effects reduced to keep swiiSU smooth"); } } else slowFor = std::max(0.f, slowFor - dt * .5f);
    }
    void setLite() { gfx::lite = st.fx == 2 || (st.fx == 0 && st.slow); }
    void safe() {
        Popup p; p.title = "Safe start"; p.text = "swiiSU closed unexpectedly last time, so pictures are off for now. Everything else works. Please send log.txt from /config/swiisu."; p.rows.push_back({"Stay in safe start", [this] { pops.clear(); }}); p.rows.push_back({"Turn pictures on", [this] { art::off = false; pops.clear(); }}); if (plat::isHome()) p.rows.push_back({"Go back to Nintendo's HOME Menu", [this] { pops.clear(); show(homePage()); }}); else if (isMain()) p.rows.push_back({"Bring back the Homebrew Menu", [this] { pops.clear(); mainPage(); }}); show(p);
    }
    void veil() { // before anything else is ready, the game's picture stays on screen
        if (!plat::isHome()) return; std::vector<uint8_t> p; if (plat::gameShot(p)) shot = gfx::picture(p.data(), 1280, 720); if (!shot) { soft = .14f; return; } back = 0; SDL_SetRenderDrawColor(gfx::ren, 0, 0, 0, 255); SDL_RenderClear(gfx::ren); gfx::tex(shot, {0, 0, 1280, 720}); if (!getenv("SWU_SCRIPT")) gfx::endFrame();
    }
    void greet(const std::string& s) { if (!s.empty()) say(s); }
    int refusedBefore = 0;
    bool ready() { return !job && !scan && !art::busy(); }
    bool frame(const Input& in, float dt) {
        fdt = dt; time += dt; setLite(); mark("taking over the library"); scanPoll(dt); mark("pictures"); art::upload(dt); mark("console status"); statPoll(); btPoll(dt); wifiPoll(dt); padsPoll(dt); if (thumping && !--thumping) plat::buzz(false); mark("messages"); listen(); mark("covers"); if (gfx::refused != refusedBefore) { if (refusedBefore < 40) note("graphics memory was full, " + std::to_string(gfx::textures()) + " small pictures and " + std::to_string(art::used() >> 20) + " MB of art kept"); refusedBefore = gfx::refused; } hdPoll(); boostPoll(dt); songOver(); mark("finished jobs"); poll(dt); mark("buttons"); watch(dt);
        if (!leaving && job) { if ((in.held & ~prevHeld & B_B) && job->canCancel) job->cancel = true; }
        else if (!leaving) {
            uint32_t down = in.held & ~prevHeld; if (facing()) { faceInput(in, down, dt); wasTouch = false; prevHeld = in.held; } else if (framing()) { frameInput(in, down, dt); wasTouch = false; prevHeld = in.held; } else if (eyeing() && pops.empty()) { eyeInput(in, down); wasTouch = false; prevHeld = in.held; } else { holdA(in, down, dt); const uint32_t dirs = B_UP | B_DOWN | B_LEFT | B_RIGHT; if (down) { rep = .36f; repN = 0; press(down); } else if (in.held & dirs) { if ((rep -= dt) <= 0) { repN++; rep = pops.empty() && !onHome() ? std::max(.034f, .09f - .0035f * repN) : .085f; press(in.held & dirs); } } // long lists speed up while a direction is held
            touch(in, dt); }
        }
        prevHeld = in.held; focusT += dt; toastT -= dt; viewT += dt; titleT += dt; squish *= std::exp(-dt * 11); if (tabX >= 0) tabX += (dockX(tab) - tabX) * (1 - std::exp(-dt * 15));
        mark("drawing"); struct Showing { App* a; ~Showing() { a->mark("showing"); } } showing{this};
        auto scene = [&] {
            SDL_SetRenderDrawColor(gfx::ren, th.base.r, th.base.g, th.base.b, 255); SDL_RenderClear(gfx::ren);
            if (car() && details.empty()) stage(dt); else { stNow = stNext = stOld = Stage(); backdrop(dt); } if (details.empty()) { grid(dt); drawGhosts(dt); preload(); } else drawDetails(dt); header(); dock(); if (pops.empty() && !framing() && !eyeing() && !facing()) hints();
        };
        bool under = !leaving && back < 0 && soft <= 0 && ((!pops.empty() && !pops.back().clear) || job); keptFor += dt; artLate = art::busy() ? 0 : artLate + dt; // a menu is open: the screen behind it is painted once and kept
        if (leaving) { if (!zoomKept && leaveT <= 0 && gfx::hold(true)) { scene(); gfx::hold(false); zoomKept = true; } if (!zoomKept) scene(); keptPops = 0; }
        else if (!under) { keptPops = 0; zoomKept = false; scene(); }
        else { bool fresh = keptPops != pops.size() + 1 || (in.held & ~(B_UP | B_DOWN)) || in.touching || keptFor > 1 || (artLate < .5f && keptFor > .15f); if (fresh) { if (gfx::hold(true)) { scene(); gfx::hold(false); keptFor = 0; keptPops = pops.size() + 1; gfx::held(); } else scene(); } else gfx::held(); }
        if (framing()) drawFrame(); if (facing()) drawFacing(); if (eyeing()) drawEye(dt); for (size_t i = 0; i < pops.size(); i++) drawPopup(pops[i], dt); if (job) drawJob();
        if (toastT > 0) { float a = ease(std::min(toastT, 3.2f - toastT) / .25f), w = std::min(900.f, gfx::textW(toast, 18) + 48); Rect r{640 - w / 2, 610 + (1 - a) * 14, w, 46}; gfx::glow({r.x + 4, r.y + 6, r.w - 8, r.h - 4}, 21, 12, fade(th.shade, .35f * a)); gfx::rrG(r, 23, fade(mix(th.a, th.accent, .8f), a), fade(mix(th.b, th.accent, .65f), a), 3.14f); gfx::text(toast, 640, r.y + 23, 18, fade(th.onAccent, a), true, gfx::C, w - 30); }
        if (leaving) { // the chosen tile grows until it fills the screen
            leaveT += dt; if (resuming) {
                float t = std::min(1.f, leaveT / .20f), k = 1 + .05f * ease(t); if (zoomKept) gfx::heldIn({640 - 640 * k, 360 - 360 * k, 1280 * k, 720 * k}); if (shot) gfx::tex(shot, {0, 0, 1280, 720}, t * t * (3 - 2 * t)); else gfx::rect({0, 0, 1280, 720}, rgb(0, t), rgb(0, t)); // the game's own picture comes through, and stays until the game itself is there: nothing black in between
                if (leaveT >= .22f) { std::string r = plat::resume(); note(r.empty() ? "back to the suspended game" : r); resuming = false; if (r.empty()) return false; leaving = false; music::leave(false); enter(); say(r); } return true; }
            fadeAway(leaveT);
            if (leaveT > .40f && quitNow) return false; if (!plat::leavesAfterLaunch() && leaveT > .5f) { leaving = false; music::leave(false); enter(); say(later); } else if (leaveT > 8) { leaving = false; enter(); say("The game didn't start. Try again."); }
        }
        if (shot && back >= 0 && !leaving) { // HOME was pressed in a game: its last picture shrinks into its tile
            if (back == 0 && (backWait += dt) < .05f && art::busy()) drawShot(0, 1); else { back += dt; float t = std::min(1.f, back / .20f), u = 1 - t, k = 1 - u * u * u; drawShot(k, t < .5f ? 1 : std::max(0.f, (1 - t) / .5f)); if (t >= 1) back = -1; }
        } else if (soft > 0) { soft -= dt; float a = std::max(0.f, soft / .14f); gfx::rect({0, 0, 1280, 720}, fade(th.base, a), fade(th.base2, a)); }
        return true;
    }
};

#ifndef __SWITCH__
#include <SDL2/SDL_image.h>
// Test runs: SWU_SCRIPT="right,right,a,wait:20,shot:out.png" plays buttons at a fixed 60 fps and saves pictures.
static int script(App& app, std::string s) {
    std::map<std::string, uint32_t> k = {{"ls", B_LS}, {"rs", B_RS}, {"a", B_A}, {"b", B_B}, {"x", B_X}, {"y", B_Y}, {"l", B_L}, {"r", B_R}, {"plus", B_PLUS}, {"minus", B_MINUS}, {"up", B_UP}, {"down", B_DOWN}, {"left", B_LEFT}, {"right", B_RIGHT}, {"zl", B_ZL}, {"zr", B_ZR}};
    auto step = [&](Input in, int n) { while (n--) { if (!app.frame(in, 1 / 60.f)) return false; gfx::endFrame(); } return true; };
    auto settle = [&] { for (int i = 0; i < 600 && (i < 24 || !app.ready()); i++) { step({}, 1); SDL_Delay(app.ready() ? 0 : 4); } step({}, 30); }; if (!getenv("SWU_RAW")) settle();
    for (size_t p = 0; p < s.size();) {
        size_t e = s.find(',', p); if (e == std::string::npos) e = s.size(); std::string c = s.substr(p, e - p); p = e + 1;
        if (c.rfind("shot:", 0) == 0) { settle(); app.frame({}, 0); int w, h; SDL_GetRendererOutputSize(gfx::ren, &w, &h); SDL_Surface* f = SDL_CreateRGBSurfaceWithFormat(0, w, h, 24, SDL_PIXELFORMAT_RGB24); SDL_RenderReadPixels(gfx::ren, nullptr, f->format->format, f->pixels, f->pitch); IMG_SavePNG(f, c.c_str() + 5); SDL_FreeSurface(f); gfx::endFrame(); }
        else if (c.rfind("grab:", 0) == 0) { step({}, 1); app.frame({}, 0); int w, h; SDL_GetRendererOutputSize(gfx::ren, &w, &h); SDL_Surface* f = SDL_CreateRGBSurfaceWithFormat(0, w, h, 24, SDL_PIXELFORMAT_RGB24); SDL_RenderReadPixels(gfx::ren, nullptr, f->format->format, f->pixels, f->pitch); IMG_SavePNG(f, c.c_str() + 5); SDL_FreeSurface(f); } // mid-animation
        else if (c.rfind("bench:", 0) == 0) { // processor time and painted pixels per frame, without the graphics card
            gfx::dry = true; gfx::pixels = 0; uint64_t t = SDL_GetPerformanceCounter(); for (int i = 0; i < 300; i++) app.frame({}, 1 / 60.f); double ms = (SDL_GetPerformanceCounter() - t) * 1000. / SDL_GetPerformanceFrequency() / 300; gfx::dry = false;
            printf("%-14s cpu %.3f ms/frame, %.2f screens painted per frame\n", c.c_str() + 6, ms, gfx::pixels / 300 / (1280 * 720. * gfx::S * gfx::S)); }
        else if (c.rfind("wait:", 0) == 0) step({}, atoi(c.c_str() + 5));
        else if (c.rfind("hold:", 0) == 0) { size_t q = c.rfind(':'); Input in; in.held = k[c.substr(5, q - 5)]; step(in, atoi(c.c_str() + q + 1)); step({}, 4); }
        else if (c.rfind("drag:", 0) == 0) { float x0, y0, x1, y1; int w = 0; sscanf(c.c_str() + 5, "%f:%f:%f:%f:%d", &x0, &y0, &x1, &y1, &w); Input in; in.touching = true; in.tx = x0; in.ty = y0; step(in, 1 + w); for (int i = 1; i <= 20; i++) { in.tx = x0 + (x1 - x0) * i / 20; in.ty = y0 + (y1 - y0) * i / 20; step(in, 1); } step({}, 6); }
        else if (c.rfind("tap:", 0) == 0) { Input in; in.touching = true; sscanf(c.c_str() + 4, "%f:%f", &in.tx, &in.ty); step(in, 3); step({}, 6); }
        else if (k.count(c)) { Input in; in.held = k[c]; step(in, 2); if (!step({}, 5)) return 0; } else { SDL_Log("unknown step %s", c.c_str()); return 1; }
    }
    return 0;
}
#endif

int main(int argc, char** argv) {
    plat::started(argc > 0 ? argv[0] : nullptr); startedAt(); adoptOldName(); ::note("swiiSU " SWU_VERSION); const int back = keep::bring(); moveDrawings(); const bool home = plat::isHome(); int fell = 0;
    auto giveUp = [](const char* why) { ::note(why); std::string r = setHome(false); healthy(); if (r.empty()) plat::power(true); return r.empty(); }; // Nintendo's menu returns with the restart
    if (home) { fell = crashes(); if (fell >= 3 && giveUp("three failed starts: going back to Nintendo's HOME Menu")) return 0; } // counted before anything can fail
    if (!plat::init()) { ::note("stopped: the system services did not start"); return 1; } ::note(std::string("services ready") + (plat::limitedMemory() ? ", limited memory" : ", full memory")); std::string note;
    if (home && plat::bootStage() < 3 && plat::panicHeld() && giveUp("L and R held: going back to Nintendo's HOME Menu")) return 0;
    if (!home && plat::escapeHeld() && exists(plat::sd() + kKept) && plat::launchNro(kKept, "").empty()) { plat::quit(); return 0; } // way out if swiiSU ever misbehaves
    if (!home) fell = crashes(); if (fell) ::note("closed by a crash the last " + std::to_string(fell) + " time(s)"); // never leaves the user in a loop
    if (!home && fell >= 2 && exists(plat::sd() + kKept) && plat::launchNro(kKept, "").empty()) { ::note("opened the original Homebrew Menu instead"); healthy(); plat::quit(); return 0; } art::off = fell > 0;
    if (argc > 1 && std::string(argv[1]) == "--restore-menu") { note = setMain(false); if (note.empty()) note = "Back to normal. The original Homebrew Menu is in place."; } else if (!home && plat::runningFrom() == kSelf) refreshMain();
    renewHome(); const Lost lost = home ? Lost::No : homeLost(); if (!home && menuLost()) { std::string e = setMain(true); ::note(e.empty() ? "the Homebrew Menu had been replaced from outside and opens swiiSU again" : "the Homebrew Menu had been replaced from outside: " + e); }
    if (SDL_Init(SDL_INIT_VIDEO | (home ? 0 : SDL_INIT_AUDIO) | SDL_INIT_GAMECONTROLLER) != 0 && SDL_Init(SDL_INIT_VIDEO) != 0) { ::note(std::string("stopped: SDL, ") + SDL_GetError()); plat::quit(); return 1; }
    int w = plat::outputWidth(), h = w * 9 / 16, flags = getenv("SWU_SCRIPT") ? SDL_WINDOW_HIDDEN : 0;
    SDL_Window* win = SDL_CreateWindow("swiiSU", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags); int rc = 1;
    if (win && gfx::init(win, w, plat::res(), plat::fallbackFont())) {
        auto app = std::make_unique<App>(); if (!fell) app->veil(); // the game's picture comes before everything else
        SDL_RendererInfo ri = {}; SDL_GetRendererInfo(gfx::ren, &ri); ::note(std::string("screen ready: ") + std::to_string(w) + " wide, " + (ri.name ? ri.name : "?")); for (auto& i : plat::sysinfo()) ::note(i.first + ": " + i.second);
        { std::string me = plat::sd() + "/switch/swiisu-updater/swiisu-updater.nro"; if (exists(me + ".next")) { bool ok = remove(me.c_str()) == 0 || !exists(me); if (ok) rename((me + ".next").c_str(), me.c_str()); } } boost::settle(); app->start(); app->greet(note); if (fell) app->safe(); else app->returned(back, lost); rc = 0; ::note("interface ready");
#ifndef __SWITCH__
        if (const char* s = getenv("SWU_SCRIPT")) rc = script(*app, s); else
#endif
        {
            bool shown = false, fine = false; Input in; uint64_t last = SDL_GetPerformanceCounter(), seen = last, began = last; const float hz = SDL_GetPerformanceFrequency();
            while (plat::pump(in)) {
                uint64_t n = SDL_GetPerformanceCounter(); float gap = (n - seen) / hz; seen = n; if (app->resting(in, gap)) { app->slept(); SDL_Delay(15); continue; }
                int want = gfx::lite ? std::min(1280, plat::outputWidth()) : plat::outputWidth(); // the handheld screen is 720p: never draw more than it can show
                if (want != w) { w = want; SDL_SetWindowSize(win, w, w * 9 / 16); gfx::resize(w); }
                if (!fine && (n - began) / hz > 12) { fine = true; healthy(); app->keepSoon(); } float dt = (n - last) / hz; last = n; app->pace(dt); if (!app->frame(in, std::min(.05f, dt))) break; gfx::endFrame(); if (!shown) { shown = true; ::note("first picture shown"); }
            }
        }
        app->stop(); healthy(); ::note("closed normally"); if (home) { plat::closing(); plat::quit(); return rc; } // the console cleans up the graphics itself: with a game already in front, doing it here could wait forever
    } else ::note(std::string("stopped: no picture, ") + SDL_GetError());
    gfx::quit(); if (win) SDL_DestroyWindow(win); net::close(); plat::quit(); SDL_Quit(); return rc;
}
