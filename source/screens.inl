    // Part of class App: the screens added in 0.5. Kept apart from main.cpp to keep both readable.

    // ---- helpers ----
    static std::string clean1(std::string s) { for (auto& c : s) if (c == '\t' || c == '\n' || c == '\r') c = ' '; while (!s.empty() && s.back() == ' ') s.pop_back(); while (!s.empty() && s[0] == ' ') s.erase(0, 1); return s; }
    void push(Page p) { if (p.make && !pages_.empty() && pages_.back().key == p.key) pages_.pop_back(); pages_.push_back(std::move(p)); viewT = 0; focusT = 0; beep(760, .5f); }
    void redo() { // rebuild the page on top, keeping the place
        Page* c = card(); if (!c || !c->make) return; auto mk = c->make; Page n = mk(); c = card(); n.focus = std::clamp(c->focus, 0, std::max(0, (int)n.cards.size() - 1)); n.scroll = c->scroll; n.t = 1; *c = std::move(n);
    }
    void start(const std::string& title, std::function<std::string(Job&)> run, std::function<void(const std::string&)> then) {
        if (job) return; job = std::make_unique<Job>(); job->title = title; job->run = std::move(run); job->then = std::move(then);
        job->th = SDL_CreateThreadWithStackSize(runJob, "job", 1024 * 1024, job.get()); plat::keepAwake(true); note("started: " + title);
        if (!job->th) { job.reset(); say("swiiSU is out of memory. Start it by holding R on a game."); }
    }
    void info(const std::string& title, const std::string& text) { Popup p; p.title = title; p.text = text; p.rows = {{"OK", [this] { close(); }}}; show(p); }
    void poll(float dt) {
        if (saveFailed()) say("Your settings could not be saved. Is the SD card full?");
        if (job && job->finished) { SDL_WaitThread(job->th, nullptr); plat::keepAwake(false); note(job->result.empty() ? "finished" : "ended: " + job->result); auto j = std::move(job); if (j->then) j->then(j->result); }
        std::string f; while (net::arrived(f)) { have.insert(f); art::forget("f:" + f); }
        // the selected game's sound clip, after resting on it for a moment
        Entry e; bool any = details.empty() && !card() && cur(e) && !leaving && !job; if (any) if (auto* q = lib.find(e.id)) e = *q; std::string id = any ? e.id : "", c = any && st.clips ? e.clip : "";
        if (id != clipId) { clipId = id; clipT = 0; if (!clipOn.empty()) { clip::hush(); clipOn.clear(); } } else if (clipOn.empty() && !c.empty() && (clipT += dt) > .55f) { clipOn = c; clip::play(plat::sd() + c); }
    }
    void holdA(const Input& in, uint32_t& down, float dt) { // on Home, a short A opens and a long A picks the tile up
        if (sysGrid() && pops.empty() && sysMove < 0) { if (down & B_A) { aHold = 0; down &= ~B_A; } if (aHold >= 0) { if (!(in.held & B_A)) { aHold = -1; press(B_A); } else if ((aHold += dt) > .45f) { aHold = -1; sysPick(); sysHeld = true; stepped = false; } } return; } if (sysHeld) { if (in.held & (B_UP | B_DOWN | B_LEFT | B_RIGHT)) stepped = true; if (!(in.held & B_A)) { sysHeld = false; if (stepped) sysDrop(true); } return; }
        bool free = onHome() && pops.empty() && details.empty() && moving < 0; if (free && (down & B_A)) { aHold = 0; down &= ~B_A; }
        if (aHold >= 0) { if (!free) aHold = -1; else if (!(in.held & B_A)) { aHold = -1; press(B_A); } else if ((aHold += dt) > .45f) { aHold = -1; int i = st.at(hx, hy); if (i >= 0) { pickUp(i); holdMove = true; } else press(B_A); } }
        if (holdMove && !(in.held & B_A)) { holdMove = false; if (stepped) drop(true); } // released where it was: stays picked up until A is pressed again
    }
    int cellAt(float x, float y) { int cx = (int)std::floor((x - HX) / (HC + HG)), cy = (int)std::floor((y - HY) / (HC + HG)); return cx < 0 || cx >= HOME_COLS || cy < 0 || cy >= HOME_ROWS ? -1 : cy * 10000 + cx + page() * HOME_COLS; }
    void fingerDrag(const Input& in, float dt) {
        if (moving < 0) return; Slot s = st.slots[moving]; if (in.tx < 40 || in.tx > 1240) { if ((edgeT += dt) > .7f) { edgeT = 0; homeMove(in.tx < 40 ? -HOME_COLS : HOME_COLS, 0); } return; } edgeT = 0;
        int c = cellAt(in.tx, in.ty); if (c < 0) return; int cx = c % 10000, cy = c / 10000; if (cx >= s.x && cx < s.x + s.w && cy >= s.y && cy < s.y + s.h) return; homeMove(cx - s.x, cy - s.y);
    }
    void letter(int d) { View& v = view(); int n = (int)v.items.size(); if (!n) return; auto L = [&](int i) { int c = v.items[i].name.empty() ? 0 : (unsigned char)v.items[i].name[0]; return isalpha(c) ? toupper(c) : 0; }; int i = v.focus, c = L(i); if (d > 0) { while (i < n - 1 && L(i) == c) i++; } else { while (i > 0 && L(i) == c) i--; int k = L(i); while (i > 0 && L(i - 1) == k) i--; } setFocus(i); }
    void settleTime() { bool still = !plat::running().empty() && plat::running()[0] == '/'; // a suspended app keeps counting when it is resumed
        // time in apps swiiSU started, counted when swiiSU comes back; long gaps are ignored because the console may have slept
        if (st.openId.empty()) return; int64_t d = (int64_t)::time(nullptr) - (int64_t)st.openAt; if (d >= 60 && d < 6 * 3600) st.minutes[st.openId] += int(d / 60); if (d >= 20 && d < 6 * 3600) activity::spent(st.openId, st.openAt, int(d)); if (still) st.openAt = ::time(nullptr); else st.openId.clear(); st.save();
    }

    // ---- resize a Home tile, with the picture's zoom and position ----
    void sizeRows(Popup& p, const Slot& s) {
        auto size = [this](int dw, int dh) { int j = st.at(hx, hy); if (j < 0) return; Slot q = st.slots[j]; int w = std::clamp(q.w + dw, 1, 7), h = std::clamp(q.h + dh, 1, HOME_ROWS); if (w == q.w && h == q.h) return; int pg = q.x / HOME_COLS * HOME_COLS; st.place(j, q.x, q.y, w, h); hx = pg + std::min(q.x - pg, HOME_COLS - w); hy = std::min(q.y, HOME_ROWS - h); st.save(); };
        auto num = [&](const char* l, int v, std::function<void(int)> f) { p.rows.push_back({l, [f] { f(1); }, "‹  " + std::to_string(v) + "  ›", false, f}); }; num("Width", s.w, [size](int d) { size(d, 0); }); num("Height", s.h, [size](int d) { size(0, d); });
    }
    Popup resize() {
        Popup p; p.title = "Resize and adjust"; p.side = p.clear = true; int i = st.at(hx, hy); if (i < 0) return p; Slot s = st.slots[i]; p.left = (s.x % HOME_COLS) * 2 + s.w > 5; sizeRows(p, s); if (s.ref == "w:clock") { clockRows(p, s); removeRow(p, i); }
        auto* q = lib.find(s.ref); bool pic = !s.art.empty() || s.ref == "w:recent" || s.ref.rfind("p:", 0) == 0 || (q && isGame(*q)); if (pic) {
            static const char* ways[] = {"Automatic", "Cover, filled", "Cover, whole", "Wide picture"}; Entry shown = resolve(i); bool hero = s.art.empty() && !shown.hero.empty(); int look = s.look == 3 && !hero ? 0 : s.look;
            auto way = [this, hero](int d) { int j = st.at(hx, hy); if (j < 0) return; Slot& q = st.slots[j]; int n = hero ? 4 : 3; q.look = (std::min(q.look, n - 1) + d + n) % n; q.plain(); st.save(); }; p.rows.push_back({"Picture", [way] { way(1); }, ways[look], false, way});  if (look != 2) {
            p.rows.push_back({"Fit the picture…", [this, i] { startFrame(i); }, std::to_string(s.zoom) + "%"});
            }
            p.rows.push_back({"Reset picture", [this] { int j = st.at(hx, hy); if (j >= 0) { st.slots[j].look = st.slots[j].filter = 0; st.slots[j].plain(); st.save(); } }}); { static const char* fx[] = {"None", "Blur", "Pixels"}; auto f = [this](int d) { int j = st.at(hx, hy); if (j < 0) return; st.slots[j].filter = (st.slots[j].filter + d + 3) % 3; st.save(); }; p.rows.push_back({"Filter", [f] { f(1); }, fx[s.filter], false, f}); } if (s.filter) p.rows.push_back({"Amount", nullptr, "", false, [this](int d) { int j = st.at(hx, hy); if (j >= 0) { st.slots[j].amount = std::clamp(st.slots[j].amount + d, 1, 10); st.save(); } }, [this] { int j = st.at(hx, hy); return j < 0 ? 0.f : st.slots[j].amount / 10.f; }, "sliders"});
        }
        if (s.ref.rfind("w:", 0) && s.ref.rfind("p:", 0)) p.rows.push_back({"Tile picture", [this, i] { tilePicture(i); }, s.art.empty() ? "Original" : "Custom"}); { Entry shown = resolve(i); if (real(shown)) adjustRows(p, shown); }
        p.rows.push_back({"Done", [this] { close(); }}); if (pic) p.closed = [this] { say("Changes saved"); }; p.rebuild = [this] { return resize(); }; return p;
    }
    void tilePicture(int i) {
        Popup q; q.title = "Tile picture"; auto v = pictures(), w = drawings(); { auto c = customFiles(false); v.insert(v.end(), c.begin(), c.end()); } std::string now = st.slots[i].art; auto set = [this, i](const std::string& f) { st.slots[i].art = f; st.slots[i].plain(); st.save(); pops.clear(); beep(880, .7f); if (!f.empty()) startFrame(i); };
        q.rows.push_back({"Original", [set] { set(""); }, now.empty() ? "Selected" : ""}); for (auto& f : w) { if (now == f) q.focus = (int)q.rows.size(); previewRow(q, f, now == f ? "Selected" : "flipSU", [set, f] { set(f); }); } for (auto& f : v) { if (now == f) q.focus = (int)q.rows.size(); previewRow(q, f, now == f ? "Selected" : "", [set, f] { set(f); }); }
        if (v.empty() && w.empty()) q.text = "Put .jpg, .png or .gif files in the folder custom on your SD card."; show(q);
    }
    void adjustRows(Popup& p, const Entry& e) { // pictures, sound and look of one game, console or collection
        std::string id = e.id; if (isGame(e) || e.kind == Kind::System) { const char* nm[] = {"Cover", "Wide picture", "Logo", "Sound clip"}; const std::string* f[] = {&e.cover, &e.hero, &e.logo, &e.clip}; for (int s = 0; s < (isGame(e) ? 4 : 3); s++) p.rows.push_back({nm[s], [this, id, s] { mediaSlot(id, s); }, !f[s]->empty() ? "Yours" : s == 0 ? "Original" : "None"}); if (isGame(e)) p.rows.push_back({"Find all online", [this, e] { pops.clear(); std::vector<Entry> v{e}; runFill(v); }}); }
        if (st.frames && (isGame(e) || e.kind == Kind::System)) p.rows.push_back({"Console-colored frame", [this, id] { if (!st.frame.erase(id)) st.frame[id] = "plain"; st.save(); }, st.frame.count(id) ? "Off" : "On"});
        if (e.kind == Kind::Collection) p.rows.push_back({"Background behind the name", [this, id] { if (!st.bare.erase(id)) st.bare.insert(id); st.save(); }, st.bare.count(id) ? "Off" : "On"}); if (e.kind == Kind::Collection) p.rows.push_back({"Fill the last row", [this, id] { if (!st.loose.erase(id)) st.loose.insert(id); st.save(); }, st.loose.count(id) ? "Off" : "On"});
    }
    Popup adjust(const std::string& id) { Popup p; p.title = "Adjust"; p.side = true; auto* e = lib.find(id); if (!e) return p; adjustRows(p, *e); p.rows.push_back({"Done", [this] { close(); }}); p.rebuild = [this, id] { return adjust(id); }; return p; }

    // ---- collections ----
    void newGroup() { // from the tile behind the last collection: a name first, then the games
        std::string n; if (!typeIn("Collection name", n) || (n = clean1(n)).empty()) return; for (auto& g : st.groups) if (g.name == n) { say("There is already a collection with that name"); return; }
        st.groups.push_back({n, {}}); std::sort(st.groups.begin(), st.groups.end(), [](const Group& a, const Group& b) { return a.name < b.name; }); st.save(); rebuild(); for (size_t i = 0; i < tabs[3].items.size(); i++) if (tabs[3].items[i].id == "c:" + n) tabs[3].focus = int(i); beep(880, .8f); push(fillGroup(n));
    }
    // ---- what belongs to a collection, and in which order ----
    int fillAt = 0, ordMove = -1; bool ordFinger = false; std::string ordOf;
    void fillTabs(Page& p, const std::string& n) { p.tabs = {"Choose", "Order"}; p.at = fillAt; p.onTab = [this, n](int t) { fillAt = t; Page q = fillGroup(n); pages_.back() = q; viewT = 0; focusT = 0; beep(620, .5f); }; p.back = [this] { fillAt = 0; ordMove = -1; ordFinger = false; pages_.pop_back(); if (!pages_.empty()) redo(); viewT = 0; ringSnap = true; say("Changes saved"); }; }
    Page orderPage(const std::string& n) {
        Page p; p.key = "order"; p.title = n; p.sub = "Move them into the order you like"; p.cols = 6; p.h = 172; p.tiles = true; p.none = "Choose some games first."; ordOf = n; fillTabs(p, n); for (auto& e : lib.groupOf(st, "c:" + n)) { Card c; c.pic = e; c.title = e.name; c.id = e.id; c.go = [this] { ordPick(); }; p.cards.push_back(c); } p.make = [this, n] { return fillGroup(n); }; return p;
    }
    void ordPick() { Page* c = card(); if (!c || c->cards.empty()) return; ordMove = c->focus; squish = 1; beep(760, .5f); thump(); }
    void ordTo(int i) { Page* c = card(); if (!c || ordMove < 0) return; i = std::clamp(i, 0, (int)c->cards.size() - 1); if (i == ordMove) return; Card q = c->cards[ordMove]; c->cards.erase(c->cards.begin() + ordMove); c->cards.insert(c->cards.begin() + i, q); ordMove = c->focus = i; beep(700, .4f); }
    void ordDrop(bool keep) { // games that are not on the card right now keep their place at the end
        Page* c = card(); int was = ordMove; ordMove = -1; ordFinger = false; if (!c || was < 0) return; squish = 1; beep(560, .6f); thump(); if (keep) { std::vector<std::string> v; for (auto& q : c->cards) v.push_back(q.id); for (auto& g : st.groups) if (g.name == ordOf) { for (auto& id : g.ids) if (std::find(v.begin(), v.end(), id) == v.end()) v.push_back(id); g.ids = v; } st.save(); rebuild(); } redo();
    }
    Page fillGroup(const std::string& n) {
        if (fillAt) return orderPage(n); Page p; p.key = "fill"; p.title = n; p.cols = 2; fillTabs(p, n); const Group* g = nullptr; for (auto& x : st.groups) if (x.name == n) g = &x; size_t in = g ? g->ids.size() : 0; p.sub = in ? std::to_string(in) + (in == 1 ? " item" : " items") + " in this collection" : "Pick what belongs here"; p.none = "There is nothing to add yet.";
        std::vector<Entry> v = games(); v.insert(v.end(), lib.roms.begin(), lib.roms.end()); for (auto& e : v) { std::string id = e.id; Card c; auto* q = lib.find(id); c.pic = q ? *q : e; c.title = e.name; c.sub = e.kind == Kind::Rom ? sysDef(e.sys)->name : homemade(e) ? "Homebrew" : "Switch"; bool on = g && std::find(g->ids.begin(), g->ids.end(), id) != g->ids.end(); c.value = on ? "Added" : ""; c.go = [this, n, id] { for (auto& g : st.groups) if (g.name == n) { auto i = std::find(g.ids.begin(), g.ids.end(), id); if (i == g.ids.end()) g.ids.push_back(id); else g.ids.erase(i); } st.save(); rebuild(); redo(); }; p.cards.push_back(c); }
        p.make = [this, n] { return fillGroup(n); }; return p;
    }
    void groupMenu(const Entry& e) {
        Popup p; p.title = "Add to collection"; std::string id = e.id;
        for (auto& g : st.groups) { bool in = std::find(g.ids.begin(), g.ids.end(), id) != g.ids.end(); std::string n = g.name; p.rows.push_back({n, [this, n, id] { for (auto& g : st.groups) if (g.name == n) { auto i = std::find(g.ids.begin(), g.ids.end(), id); if (i == g.ids.end()) g.ids.push_back(id); else g.ids.erase(i); } st.save(); rebuild(); }, in ? "Added" : ""}); }
        p.rows.push_back({"New collection…", [this, id] { std::string n; if (!typeIn("Collection name", n) || (n = clean1(n)).empty()) return; for (auto& g : st.groups) if (g.name == n) { say("There is already a collection with that name"); return; } st.groups.push_back({n, {id}}); std::sort(st.groups.begin(), st.groups.end(), [](const Group& a, const Group& b) { return a.name < b.name; }); st.save(); rebuild(); say("Added to “" + n + "”"); }});
        p.rebuild = [this, e] { size_t n = pops.size(); groupMenu(e); Popup q = pops.back(); pops.resize(n); return q; }; show(p);
    }

    // ---- app drawer ----
    void drawer(int at = 0) {
        Page p; p.key = "drawer"; p.title = "All apps"; p.tiles = true; p.cols = 7; p.h = 158; p.tabs = {"All", "Switch", "Homebrew", "Emulated", "Collections", "Tools"}; p.at = at; std::set<std::string> seen;
        auto add = [&](const Entry& e) { if (e.id == "a:quick" || !seen.insert(e.id).second) return; Card c; c.title = e.name; c.pic = e; c.go = [this, e] { open(e); }; p.cards.push_back(c); }; auto all = [&](const std::vector<Entry>& v) { for (auto& e : v) if (auto* q = lib.find(e.id)) add(*q); };
        if (at == 0) { for (auto* e : recents()) add(*e); std::vector<Entry> v; for (auto* l : {&lib.titles, &lib.homebrew, &lib.roms}) v.insert(v.end(), l->begin(), l->end()); std::sort(v.begin(), v.end(), [](const Entry& a, const Entry& b) { return a.name < b.name; }); all(v); }
        if (at == 1) all(games()); if (at == 2) all(tools()); if (at == 3) all(lib.roms); if (at == 4) all(lib.groups); if (at == 5) all(lib.actions);
        p.sub = at == 0 && !recents().empty() ? "Recent first" : std::to_string(p.cards.size()) + " here"; p.none = at == 4 ? "No collections yet. Press {X} on a game to make one." : "Nothing here yet."; p.onTab = [this](int t) { drawer(t); }; p.make = [this, at] { drawer(at); Page q = pages_.back(); return q; }; p.make = nullptr;
        if (!pages_.empty() && pages_.back().key == "drawer") pages_.pop_back(); push(p);
    }

    // ---- accounts, backup ----
    Popup accounts() {
        Popup p; p.title = "Online accounts"; p.text = "All free. The iiDB key is on your profile at iisu.network, the others are at steamgriddb.com and retroachievements.org. You can also type them in /config/swiisu/accounts.ini.";
        auto ask = [this](const char* l, std::string Accounts::*f) { std::string v; if (!typeIn(l, v)) return; acc.*f = clean1(v); if (!acc.save()) say("The SD card can't be written"); raP = raPage(); raAsked = false; };
        auto set = [](const std::string& s) { return s.empty() ? std::string("Not set") : std::string("Set"); };
        p.rows.push_back({"iiDB key (iiSU artwork)", [this, ask] { std::string o = acc.iidb; ask("iiDB API key", &Accounts::iidb); if (acc.iidb.empty() || acc.iidb == o) return; std::string k = acc.iidb; start("Checking your key", [k](Job& j) { return online::iidbCheck(k, &j); }, [this](const std::string& e) { say(e.empty() ? "iiDB is connected" : "iiDB: " + e); }); }, set(acc.iidb)}); p.rows.push_back({"SteamGridDB key", [ask] { ask("SteamGridDB API key", &Accounts::sgdb); }, set(acc.sgdb)}); p.rows.push_back({"RetroAchievements name", [ask] { ask("RetroAchievements user name", &Accounts::raUser); }, acc.raUser.empty() ? "Not set" : acc.raUser}); p.rows.push_back({"RetroAchievements key", [ask] { ask("RetroAchievements web API key", &Accounts::raKey); }, set(acc.raKey)});
        p.rows.push_back({"Remove all accounts", [this] { acc = Accounts(); acc.save(); raGames.clear(); raP = raPage(); }, "", true}); p.rebuild = [this] { return accounts(); }; return p;
    }
    Popup backupMenu() {
        Popup p; p.title = "Backup and restore"; p.text = "Keeps your Home, collections and settings. swiiSU also makes a backup by itself every week. Accounts are not included."; p.rows.push_back({"Back up now", [this] { st.save(); std::string n = makeBackup(); say(n.empty() ? "The backup could not be saved" : "Backup saved"); }});
        for (auto& b : backups()) { std::string n = b; std::string l = n.substr(0, n.size() - 4); for (size_t i = 11; i < l.size(); i++) if (l[i] == '.') l[i] = ':'; p.rows.push_back({"Restore " + l, [this, n] { confirm("Replace your current layout with this backup?", "Restore", [this, n] { st.save(); if (!restoreBackup(n)) { say("This backup could not be read"); return; } st = Store(); st.load(); setLite(); theme(); hx = hy = 0; pageX = 0; pops.clear(); stack.clear(); rebuild(); setTab(0); say("Backup restored"); }); }}); }
        p.rebuild = [this] { return backupMenu(); }; return p;
    }

    // ---- artwork and sound ----
    void refreshMedia(const std::string& id, const Media& n) { // only this item: going over the whole library makes the console stutter
        lib.media[mediaKey(id)] = n; auto put = [&](Entry& e) { if (e.id != id) return; e.cover = n.f[0]; e.hero = n.f[1]; e.logo = n.f[2]; e.clip = n.f[3]; }; for (auto* v : {&lib.titles, &lib.homebrew, &lib.roms, &lib.groups}) for (auto& e : *v) put(e); auto i = lib.byId.find(id); if (i != lib.byId.end()) put(i->second);
        for (auto& v : tabs) for (auto& e : v.items) put(e); for (auto& v : stack) for (auto& e : v.items) put(e);
    }
    void mediaChanged(const std::string& id) { Media old, n = mediaOf(id); auto i = lib.media.find(mediaKey(id)); if (i != lib.media.end()) old = i->second; refreshMedia(id, n); art::forget(id); for (auto* m : {&old, &n}) for (int k = 0; k < 3; k++) { art::forget("x:" + m->f[k]); art::forget("m:" + m->f[k]); art::forget("p:" + m->f[k]); } redo(); }
    static Entry fileEntry(const std::string& path, const char* pre = "m:") { Entry e; e.id = pre + path; e.art = path; return e; }
    Page mediaPage(const std::string& id) {
        Page p; p.key = "media"; auto* e = lib.find(id); if (!e) return p; p.title = e->name; p.sub = "Artwork and sound"; p.cols = 2; p.h = 240; p.wide = true; Entry b = *e; const char* nm[] = {"Cover", "Wide picture", "Logo", "Sound clip"}; const std::string* f[] = {&b.cover, &b.hero, &b.logo, &b.clip};
        for (int s = 0; s < 4; s++) { if (s == 3 && !isGame(b)) break; Card c; c.title = nm[s]; c.sub = !f[s]->empty() ? "Yours" : s == 0 ? "Original" : "None"; if (s == 3) c.icon = "note"; else if (!f[s]->empty()) c.pic = fileEntry(*f[s]); else if (s == 0) c.pic = b; else c.icon = "album"; c.go = [this, id, s] { mediaSlot(id, s); }; p.cards.push_back(c); }
        if (isGame(b)) p.keys.push_back({"X", B_X, "Find all online", [this, b] { std::vector<Entry> v{b}; runFill(v); }}); p.make = [this, id] { return mediaPage(id); }; return p;
    }
    void mediaSlot(const std::string& id, int slot) {
        auto* q = lib.find(id); if (!q) return; Entry e = *q; const char* nm[] = {"Cover", "Wide picture", "Logo", "Sound clip"}; Popup p; p.title = nm[slot]; const std::string* f[] = {&e.cover, &e.hero, &e.logo, &e.clip};
        auto own = [this, id, slot](const std::string& file) { std::vector<uint8_t> b; size_t d = file.rfind('.'); if (!readFile(plat::sd() + file, b) || !setMedia(id, slot, b, file.substr(d + 1))) say("The file could not be copied"); pops.clear(); mediaChanged(id); };
        bool sys = e.kind == Kind::System; if (!(sys && slot == 3)) if (slot < 2 && !sys) p.rows.push_back({"Search by name", [this, id, slot] { pops.pop_back(); findNamed(id, slot); }, "No account"}); p.rows.push_back({"Find on iiDB", [this, id, slot] { pops.pop_back(); iidbArt(id, slot); }, acc.iidb.empty() ? "Needs a key" : ""}); if (slot < 3 && !sys) p.rows.push_back({"Find on SteamGridDB", [this, id, slot] { pops.pop_back(); findArt(id, slot); }, acc.sgdb.empty() ? "Needs a key" : ""});
        if (!acc.iidb.empty() && !sys) p.rows.push_back({"Wrong game on iiDB? Choose it", [this, id, slot] { pops.pop_back(); auto* q = lib.find(id); if (!q) return; std::string n = q->name, key = acc.iidb; auto could = std::make_shared<std::vector<Match>>(); start("Searching iiDB", [=](Job& j) { return online::iidbSearch(key, n, *could, &j); }, [this, id, slot, could](const std::string& e) { if (e.empty()) whichGame(id, slot, *could); else say(e); }); }});
        if (slot == 0 && e.kind == Kind::Rom && !online::boxArtUrl(e).empty()) p.rows.push_back({"Original box art, no account needed", [this, e] { pops.pop_back(); start("Getting box art", [e](Job& j) { return online::fetchInto(e.id, 0, online::boxArtUrl(e), &j); }, [this, e](const std::string& r) { if (r.empty()) mediaChanged(e.id); say(r.empty() ? "Cover saved" : r); }); }});
        if (slot == 3 && !e.clip.empty()) p.rows.push_back({"Listen", [e] { clip::play(plat::sd() + e.clip); }});
        p.rows.push_back({"Choose from the SD card", [this, slot, own] { Popup s; s.title = slot == 3 ? "Sounds" : "Pictures"; auto v = slot == 3 ? soundFiles() : pictures(); if (v.empty()) s.text = slot == 3 ? "Put .mp3, .ogg or .wav files in /config/swiisu/sounds on your SD card. The first 20 seconds are used." : "Put .jpg or .png files in /config/swiisu/pictures on your SD card."; for (auto& x : v) s.rows.push_back({x.substr(x.rfind('/') + 1), [own, x] { own(x); }}); show(s); }});
        if (!f[slot]->empty()) p.rows.push_back({"Remove", [this, id, slot] { clip::hush(); setMedia(id, slot, {}, ""); pops.clear(); mediaChanged(id); }, "", true}); show(p);
    }
    void findNamed(const std::string& id, int slot, std::string name = "", bool typed = false) { // any item, no account
        auto* q = lib.find(id); if (!q) return; Entry e = *q; if (name.empty()) name = e.name; if (typed && !typeIn("Name to search for", name)) return; name = clean1(name); if (name.empty()) return; auto res = std::make_shared<std::vector<Pic>>();
        start("Searching by name", [=](Job& j) { return online::byName(e, name, slot, *res, &j); }, [this, res, id, slot, name](const std::string& r) { if (!r.empty() && r.rfind("Nothing", 0) != 0) { say(r); return; } if (!pages_.empty() && pages_.back().key == "find") pages_.pop_back(); pickArt(id, slot, name, *res); });
    }
    void whichGame(const std::string& id, int slot, const std::vector<Match>& v) { Popup p; p.title = "Which one is it?"; for (auto& m : v) { int n = m.id; p.rows.push_back({m.name, [this, id, slot, n] { online::iidbRemember(id, n); pops.pop_back(); iidbArt(id, slot); }, m.sub}); } show(p); }
    void iidbArt(const std::string& id, int slot) {
        if (acc.iidb.empty()) { show(accounts()); say("Add your free iiDB key first"); return; } auto* q = lib.find(id); if (!q) return; Entry e = *q; std::string key = acc.iidb; auto game = std::make_shared<int>(0); auto could = std::make_shared<std::vector<Match>>(); auto res = std::make_shared<std::vector<Pic>>();
        start("Searching iiDB", [=](Job& j) { std::string r = online::iidbFind(key, e, *game, *could, &j); return !r.empty() || !*game ? r : online::iidbGallery(key, e, *game, slot, *res, &j); }, [=](const std::string& r) {
            if (!r.empty()) say(r); else if (!*game) whichGame(id, slot, *could); else if (slot < 3) pickArt(id, slot, e.name, *res);
            else { Popup p; p.title = "Choose a sound"; for (auto& x : *res) { std::string u = x.url; p.rows.push_back({x.name, [this, u, id] { start("Downloading", [=](Job& j) { return online::fetchInto(id, 3, u, &j); }, [this, id](const std::string& r) { if (!r.empty()) { say(r); return; } mediaChanged(id); if (auto* e = lib.find(id)) clip::play(plat::sd() + e->clip); say("Saved. Press {B} when you like it."); }); }}); } show(p); } });
    }
#ifndef __SWITCH__
    // PC preview only: a real console has each game's own icon. demo_online.txt says where the official pictures are.
    void previewArt() {
        std::vector<uint8_t> b; if (!readFile(plat::sd() + "/demo_online.txt", b)) return; struct W { std::string id, url; int slot; }; auto v = std::make_shared<std::vector<W>>(); std::string s(b.begin(), b.end()); const char* mine = getenv("SWU_MY");
        for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p); if (e == std::string::npos) e = s.size(); std::string l = s.substr(p, e - p); p = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); size_t t = l.find('\t'), u = l.find('\t', t + 1); if (u == std::string::npos) continue; W w; w.id = l.substr(0, t); w.slot = l[t + 1] == '1'; w.url = l.substr(u + 1); if (mediaOf(w.id).f[w.slot].empty()) { if (mine) w.url = std::string(mine) + (w.slot ? "/hero" : "/icon") + std::to_string(v->size()); v->push_back(w); } }
        if (v->empty() && pack::ready()) return; start("Getting the pictures for your games", [v](Job& j) { std::string bad; j.total = (int)v->size(); for (auto& w : *v) { if (j.cancel) return std::string(); j.note(w.slot ? "Wide art" : "Cover"); std::string e = online::fetchInto(w.id, w.slot, w.url, &j); if (!e.empty()) bad = e; j.done++; } if (pack::ready() || j.cancel) return bad; const char* t = getenv("SWU_PACK"); std::vector<uint8_t> z; int n; j.note("Console icons from iiSU, 24 MB"); j.done = 0; j.bytes = 25028027; std::string e = net::get(t ? t : pack::kUrl, z, "", &j); j.bytes = 0; j.done = 0; if (e.empty()) e = pack::install(z, &j, n); return e.empty() ? bad : e; },
            [this](const std::string& e) { scanMedia(lib); pack::look(); art::clear(); rebuild(); say(e.empty() ? "Your games are ready" : "Some pictures are missing: " + e); });
    }
#endif
    // ---- iiSU's Starter Pack ----
    void getPack(const std::string& zip, std::function<void()> then = nullptr) {
        auto n = std::make_shared<int>(0); start("Getting console icons", [=](Job& j) { std::string f = plat::sd() + zip, tmp = plat::saveDir() + "/cache/starter-pack.zip"; if (zip.empty()) { const char* t = getenv("SWU_PACK"); j.note("Downloading from iiSU's GitHub page"); f = tmp; std::string e = net::save(t ? t : pack::kUrl, f, t ? 0 : 25028027, "", &j); if (!e.empty()) return e; } j.note("Unpacking"); std::string e = pack::installFile(f, &j, *n); if (zip.empty()) ::remove(tmp.c_str()); return e; },
            [this, n, then](const std::string& e) { pack::look(); art::clear(); rebuild(); redo(); say(e.empty() ? "Console icons are ready" : e); if (e.empty() && then) then(); });
    }
    Popup iconsMenu() {
        Popup p; p.title = "Console icons"; bool on = pack::ready(); p.text = on ? "iiSU's Starter Pack is in use. The light or dark icons follow your theme." : "Uses iiSU's own console icons from their official Starter Pack. Only the ones for your consoles are kept, about 5 MB.";
        p.rows.push_back({on ? "Download again" : "Download from iiSU", [this] { pops.clear(); getPack(""); }, "24 MB"}); std::string z = pack::zipOnCard(); if (!z.empty()) p.rows.push_back({"Use the zip on the SD card", [this, z] { pops.clear(); getPack(z); }});
        if (on) p.rows.push_back({"Remove the icons", [this] { pops.clear(); pack::remove(); art::clear(); rebuild(); say("swiiSU's own console tiles are back"); }, "", true}); return p;
    }
    bool needKey() { if (!acc.sgdb.empty()) return false; show(accounts()); say("Add a free SteamGridDB key to search for artwork"); return true; }
    void findArt(const std::string& id, int slot) {
        if (needKey()) return; auto* q = lib.find(id); if (!q) return; std::string name = q->name, key = acc.sgdb; auto res = std::make_shared<std::vector<Pic>>();
        start("Searching for artwork", [=](Job& j) { return online::search(key, name, slot, *res, &j); }, [this, res, id, slot, name](const std::string& r) { if (r.empty()) pickArt(id, slot, name, *res); else say(r); });
    }
    void pickArt(const std::string& id, int slot, const std::string& name, const std::vector<Pic>& res) {
        Page p; p.key = "find"; p.title = name; p.sub = "Choose a picture"; p.tiles = true; p.cols = slot == 1 ? 3 : 5; p.h = slot == 1 ? 150 : 200;
            for (auto& x : res) { if (p.cards.size() == 60) break; Card c; c.title = x.name; c.url = x.thumb; c.file = online::cacheDir() + "/thumbs/" + mediaKey(x.thumb); std::string u = x.url; c.go = [this, u, id, slot] { start("Downloading", [=](Job& j) { return online::fetchInto(id, slot, u, &j); }, [this, id](const std::string& r) { if (!r.empty()) { say(r); return; } net::forget(); if (!pages_.empty()) pages_.pop_back(); mediaChanged(id); viewT = 0; say("Saved"); }); }; p.cards.push_back(c); } p.none = "Nothing was found with this name. Press {Y} to try another one."; if (slot < 2) p.keys.push_back({"Y", B_Y, "Other name", [this, id, slot, name] { findNamed(id, slot, name, true); }}); push(p);
    }
    void runFill(const std::vector<Entry>& v, bool replace = false) {
        auto f = std::make_shared<online::Fill>(); Accounts a = acc; auto ids = std::make_shared<std::vector<Entry>>(v);
        start("Downloading artwork", [=](Job& j) { return online::fillMissing(*ids, a, replace, j, *f); }, [this, f, ids](const std::string& r) { for (auto& e : *ids) { Media m = mediaOf(e.id); lib.media[mediaKey(e.id)] = m; art::forget(e.id); for (int k = 0; k < 3; k++) for (auto p : {"m:", "p:", "x:"}) if (!m.f[k].empty()) art::forget(p + m.f[k]); } rebuild(); redo(); std::string n = f->added ? std::to_string(f->added) + (f->added == 1 ? " file added" : " files added") : "Nothing new was found"; if (f->choose) n += ". " + std::to_string(f->choose) + (f->choose == 1 ? " game needs" : " games need") + " you to choose: {X}, Artwork and sound"; say(r.empty() ? n : r); });
    }
    void fillArt() {
        bool ii = !acc.iidb.empty(), any = ii || !acc.sgdb.empty(); Popup p; p.title = "Download artwork"; p.text = !any ? "Box art for emulated games and sharp pictures for Switch games work without an account. Add a free iiDB or SteamGridDB key for iiSU-style icons, logos and more." : "Only missing files are downloaded. You can stop at any time and continue later.";
        auto all = [this](bool rom, bool title, bool con, bool replace = false) { std::vector<Entry> v; for (auto* l : {&lib.titles, &lib.roms}) for (auto& e : *l) if ((e.kind == Kind::Rom && rom) || (e.kind == Kind::Title && title)) v.push_back(*lib.find(e.id)); if (con) for (auto& e : lib.systems()) v.push_back(*lib.find(e.id)); pops.clear(); runFill(v, replace); };
        if (any) p.rows.push_back({"Everything", [all, ii] { all(true, true, ii); }}); p.rows.push_back({"Emulated games", [all] { all(true, false, false); }, std::to_string(lib.roms.size())}); p.rows.push_back({"Switch games", [all] { all(false, true, false); }, std::to_string(lib.titles.size())}); if (ii) p.rows.push_back({"Consoles", [all] { all(false, false, true); }, std::to_string(lib.systems().size())});
        if (ii) p.rows.push_back({"iiSU-style icons for all games", [this, all] { confirm("Replace every cover with its iiDB icon?", "Replace", [all] { all(true, true, false, true); }); }}); p.rows.push_back({"Console icons", [this] { pops.pop_back(); show(iconsMenu()); }, pack::ready() ? "Installed" : ""}); p.rows.push_back({"Online accounts", [this] { pops.pop_back(); show(accounts()); }}); p.rows.push_back({"Clear prepared pictures", [this] { art::clear(); art::clearDisk(); pops.clear(); say("Pictures will be prepared again as you browse"); }}); show(p);
    }

    // ---- RetroAchievements ----
    static std::string raMedia(const std::string& p) { const char* b = getenv("SWU_RAMEDIA"); return std::string(b ? b : "https://media.retroachievements.org") + p; }
    static std::string raFile(const std::string& p) { std::string f = p; for (auto& c : f) if (c == '/') c = '_'; return online::cacheDir() + "/ra/" + f; }
    void loadMatches() { std::vector<uint8_t> b; if (!readFile(online::cacheDir() + "/ra-match.txt", b)) return; std::string s(b.begin(), b.end()); for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p); if (e == std::string::npos) break; size_t t = s.find('\t', p); if (t < e) raIds[s.substr(t + 1, e - t - 1)] = atoi(s.c_str() + p); p = e + 1; } }
    void saveMatches() { std::string s; for (auto& m : raIds) s += std::to_string(m.second) + "\t" + m.first + "\n"; writeSafe(online::cacheDir() + "/ra-match.txt", s); }
    const RaGame* raOf(const std::string& id) const { auto i = raIds.find(id); if (i == raIds.end()) return nullptr; for (auto& g : raGames) if (g.id == i->second) return &g; return nullptr; }
    void raOpen() { raP = raPage(); if (!raTab && !raAsked && !acc.raUser.empty() && !acc.raKey.empty()) raRefresh(); }
    void raRefresh() { raAsked = true; auto r = std::make_shared<std::vector<RaGame>>(); Accounts a = acc; start("Getting your achievements", [=](Job& j) { return online::raProgress(a, *r, &j); }, [this, r](const std::string& e) { if (e.empty()) raGames = *r; else say(e); raP = raPage(); }); }
    Page raPage() { Page p = raTab ? switchGoals() : raOwn(); p.tabs = {"RetroAchievements", "Switch games"}; p.at = raTab; p.onTab = [this](int t) { raTab = t; raOpen(); viewT = 0; beep(620, .5f); }; return p; }
    Page raOwn() {
        Page p; p.key = "ra"; p.title = "Achievements"; p.cols = 2; p.h = 104; bool set = !acc.raUser.empty() && !acc.raKey.empty(); int done = 0; for (auto& g : raGames) done += g.got == g.total;
        p.sub = !set ? "Connect your account" : raGames.empty() ? acc.raUser : acc.raUser + "  ·  " + std::to_string(raGames.size()) + " games, " + std::to_string(done) + " completed";
        if (!set) { Card c; c.title = "Connect RetroAchievements"; c.sub = "Free account, see your progress here"; c.icon = "trophy"; c.go = [this] { show(accounts()); }; p.cards.push_back(c); p.cols = 1; return p; }
        for (auto& g : raGames) { Card c; c.title = g.title; c.sub = g.system; c.value = std::to_string(g.got) + " / " + std::to_string(g.total); c.prog = float(g.got) / g.total; c.url = raMedia(g.icon); c.file = raFile(g.icon); c.mark = g.got == g.total; int id = g.id; c.go = [this, id] { raGame(id); }; p.cards.push_back(c); }
        p.none = "Play a supported game with achievements turned on in RetroArch, then refresh."; p.keys.push_back({"Y", B_Y, "Refresh", [this] { raRefresh(); }}); return p;
    }
    void raGame(int id) {
        auto g = std::make_shared<RaGame>(); auto v = std::make_shared<std::vector<RaItem>>(); Accounts a = acc;
        start("Getting achievements", [=](Job& j) { return online::raItems(a, id, *g, *v, &j); }, [this, g, v](const std::string& e) {
            if (!e.empty()) { say(e); return; } Page p; p.key = "raitems"; p.title = g->title; p.sub = g->system + "  ·  " + std::to_string(g->got) + " of " + std::to_string(g->total) + " earned"; p.cols = 2; p.h = 104; p.none = "This game has no achievements yet.";
            for (auto& x : *v) { Card c; c.title = x.title; c.sub = x.desc; c.value = std::to_string(x.points) + " pt"; c.dim = !x.earned; c.mark = x.earned; std::string b = "/Badge/" + x.badge + (x.earned ? "" : "_lock") + ".png"; c.url = raMedia(b); c.file = raFile(b); RaItem i = x; c.go = [this, i] { info(i.title, i.desc + (i.earned ? "\nEarned " + i.date.substr(0, 10) + "." : "\nNot earned yet.")); }; p.cards.push_back(c); } push(p); });
    }
    void raFor(const Entry& e) {
        if (acc.raUser.empty() || acc.raKey.empty()) { show(accounts()); say("Add your RetroAchievements account first"); return; } auto k = raIds.find(e.id); if (k != raIds.end()) { raGame(k->second); return; }
        auto id = std::make_shared<int>(0); Accounts a = acc; Entry c = e; start("Finding this game", [=](Job& j) { return online::raMatch(a, c, *id, &j); }, [this, id, c](const std::string& r) { if (!r.empty()) { say(r); return; } raIds[c.id] = *id; saveMatches(); raGame(*id); });
    }

    // ---- save transfer ----
    static std::string day(uint64_t t) { char b[40]; time_t n = t; strftime(b, sizeof b, "%d %b %H:%M", localtime(&n)); return b; }
    void loadSaves(std::function<void()> then) {
        auto h = std::make_shared<std::vector<SaveInfo>>(); auto c = std::make_shared<std::vector<SaveCopy>>(); start("Reading saves", [=](Job&) { *h = plat::saveList(); *c = saves::copies(); return std::string(); }, [this, h, c, then](const std::string&) { svHere = *h; svCopies = *c; for (auto& s : svHere) s.title = saveTitle(s.tid); if (then) then(); });
    }
    std::string saveTitle(const std::string& tid) { if (auto* e = lib.find("t:" + tid)) return e->name; for (auto& c : svCopies) if (c.tid == tid && !c.title.empty()) return c.title; return "Game " + tid; }
    void openSaves() { loadSaves([this] { push(savesPage()); }); }
    void savesAgain(const std::string& msg = "") { loadSaves([this, msg] { redo(); if (!msg.empty()) say(msg); }); }
    std::vector<SaveCopy> across(bool safety = false) const { // newest copy of every save that came from another system
        std::vector<SaveCopy> v; for (auto& c : svCopies) { if (c.nand == plat::nandId() || (c.safety && !safety)) continue; bool dup = false; for (auto& o : v) dup |= o.tid == c.tid && o.uid == c.uid && o.device == c.device; if (!dup) v.push_back(c); } return v;
    }
    Page savesPage() {
        Page p; p.key = "saves"; p.title = "Save transfer"; p.sub = "You are in: " + plat::nandName(); p.cols = 2; p.h = 116; std::vector<std::string> ids; auto add = [&](const std::string& t) { if (std::find(ids.begin(), ids.end(), t) == ids.end()) ids.push_back(t); }; for (auto& s : svHere) add(s.tid); for (auto& c : svCopies) add(c.tid);
        std::sort(ids.begin(), ids.end(), [&](const std::string& a, const std::string& b) { return saveTitle(a) < saveTitle(b); });
        for (auto& t : ids) {
            Card c; c.title = saveTitle(t); if (auto* e = lib.find("t:" + t)) c.pic = *e; else c.icon = "console"; int n = 0; int64_t z = 0; for (auto& s : svHere) if (s.tid == t) { n++; z += s.size; } c.sub = !n ? "No save here" : (n == 1 ? "1 save here" : std::to_string(n) + " saves here") + std::string("  ·  ") + saves::human(z);
            std::string o; std::set<std::string> seen; for (auto& k : svCopies) if (k.tid == t && !k.safety && seen.insert(k.nand).second) o += (o.empty() ? "On SD: " : ", ") + std::string(k.nand == "sys" ? "sysMMC " : "emuMMC ") + day(k.time); c.note = o.empty() ? "Not on the SD card yet" : o; c.mark = false; for (auto& k : svCopies) c.mark |= k.tid == t && !k.safety && k.nand != plat::nandId(); c.go = [this, t] { show(gameSaves(t)); }; p.cards.push_back(c);
        }
        p.none = "No game saves were found."; p.keys = {{"Y", B_Y, "Copy all to SD", [this] { copyAll(); }}, {"X", B_X, "Bring in", [this] { bringAll(); }}}; if (plat::canSwapNand()) p.keys.push_back({"–", B_MINUS, "Switch system (preview)", [this] { plat::swapNand(); savesAgain("Pretending to restart into " + plat::nandName()); }}); p.make = [this] { return savesPage(); }; return p;
    }
    Popup gameSaves(const std::string& tid) {
        Popup p; p.title = saveTitle(tid); p.text = "You are in " + plat::nandName() + ". Copy here, restart into the other system, then bring the copy in there."; auto who = [](const std::string& u, bool dev) { return dev ? std::string("shared save") : u + "’s save"; };
        for (auto& s : svHere) if (s.tid == tid) { SaveInfo x = s; p.rows.push_back({"Copy " + who(s.user, s.device) + " to the SD card", [this, x] { pops.clear(); start("Copying save", [x](Job& j) { j.note(x.title); return saves::backup(x, j, false, nullptr); }, [this](const std::string& e) { savesAgain(e.empty() ? "Copied and checked" : e); }); }, saves::human(s.size)}); }
        int old = 0; std::set<std::string> seen; for (auto& c : svCopies) if (c.tid == tid) { SaveCopy x = c; if (!seen.insert(c.nand + (c.safety ? "s" : "") + c.uid).second) old++; std::string from = c.safety ? "Undo: " : c.nand == "sys" ? "From sysMMC: " : "From " + c.nandName + ": "; p.rows.push_back({from + who(c.user, c.device), [this, x] { pops.pop_back(); copyMenu(x); }, day(c.time)}); }
        for (auto& s : svHere) if (s.tid == tid) { SaveInfo x = s; p.rows.push_back({"Look inside " + who(s.user, s.device), [this, x] { auto v = std::make_shared<std::vector<SaveFile>>(); start("Reading save", [=](Job&) { std::string e; *v = saves::look(x, e); return e; }, [this, v, x](const std::string& e) { if (!e.empty()) say(e); else files(x.title, *v); }); }}); }
        if (old) p.rows.push_back({"Delete older copies", [this, tid] { confirm("Delete older copies? The newest of each stays.", "Delete", [this, tid] { std::set<std::string> k; for (auto& c : svCopies) if (c.tid == tid && !k.insert(c.nand + (c.safety ? "s" : "") + c.uid).second) saves::remove(c); pops.clear(); savesAgain("Older copies deleted"); }); }, std::to_string(old), true});
        if (p.rows.empty()) p.text = "This game has no save yet."; return p;
    }
    void files(const std::string& t, const std::vector<SaveFile>& v) { Popup p; p.title = t; for (auto& f : v) if (!f.dir) p.rows.push_back({f.path.substr(1), nullptr, saves::human(f.size)}); if (p.rows.empty()) p.text = "This save is empty."; show(p); }
    void copyMenu(const SaveCopy& c) {
        Popup p; p.title = saveTitle(c.tid); p.text = c.nandName + ", " + (c.device ? "shared save" : c.user) + ", " + day(c.time) + ", " + saves::human(c.bytes) + (c.safety ? ". This is what was here before a transfer." : "."); SaveCopy x = c; p.rows.push_back({c.safety ? "Put this back" : "Bring this save in here", [this, x] { pops.pop_back(); bringOne(x); }}); p.rows.push_back({"Look inside", [this, x] { files(x.title, x.files); }}); p.rows.push_back({"Delete this copy", [this, x] { confirm("Delete this copy from the SD card?", "Delete", [this, x] { saves::remove(x); pops.clear(); savesAgain("Copy deleted"); }); }, "", true}); show(p);
    }
    bool matchUser(const SaveCopy& c, SaveInfo& t) { // same user, or the same name, or the only one there is
        t = SaveInfo(); t.tid = c.tid; t.title = saveTitle(c.tid); t.device = c.device; if (c.device) return true; auto u = plat::saveUsers(); for (auto& x : u) if (x.first == c.uid) { t.uid = x.first; t.user = x.second; return true; } int n = 0; for (auto& x : u) if (x.second == c.user) { t.uid = x.first; t.user = x.second; n++; } if (n == 1) return true; if (u.size() == 1) { t.uid = u[0].first; t.user = u[0].second; return true; } return false;
    }
    void askUser(const std::string& from, std::function<void(std::string, std::string)> f) { Popup p; p.title = "Whose save should it become?"; p.text = "This copy belongs to " + from + "."; for (auto& u : plat::saveUsers()) p.rows.push_back({u.second, [this, u, f] { pops.pop_back(); f(u.first, u.second); }}); show(p); }
    void bringOne(const SaveCopy& c) {
        SaveInfo t; auto go = [this, c](const SaveInfo& t) { bool had = false; for (auto& s : svHere) had |= s.tid == t.tid && s.device == t.device && s.uid == t.uid; auto run = [this, c, t] { pops.clear(); start("Bringing the save in. Don't turn the console off.", [=](Job& j) { j.note(c.title); return saves::restore(c, t, j); }, [this](const std::string& e) { if (e.empty()) savesAgain("Done. The save was checked after writing."); else { savesAgain(); info("The save was not brought in", e); } }); };
            if (!had) run(); else { Popup p; p.title = "Replace " + (t.device ? std::string("the shared save") : t.user + "’s save") + " here?"; p.text = "The save in " + plat::nandName() + " will be replaced. A safety copy is made first, so you can undo this."; p.rows = {{"Cancel", [this] { close(); }}, {"Replace", run, "", true}}; show(p); } };
        if (matchUser(c, t)) go(t); else askUser(c.user, [t, go](std::string id, std::string n) mutable { t.uid = id; t.user = n; go(t); });
    }
    void copyAll() {
        if (svHere.empty()) { say("There are no saves here to copy"); return; } auto v = std::make_shared<std::vector<SaveInfo>>(svHere); auto bad = std::make_shared<std::string>(); auto n = std::make_shared<int>(0);
        start("Copying every save to the SD card", [=](Job& j) { j.total = (int)v->size(); auto have = saves::copies(); for (auto& s : *v) { if (j.cancel) break; j.note(s.title); bool same = false; for (auto& c : have) if (c.tid == s.tid && c.device == s.device && c.uid == s.uid && c.nand == plat::nandId() && !c.safety) { same = saves::matches(c, s); break; } std::string e = same ? "" : saves::backup(s, j, false, nullptr); if (!e.empty() && e != "Stopped.") *bad += s.title + ": " + e + " "; else if (!same && e.empty()) ++*n; j.done++; } return std::string(); },
            [this, bad, n](const std::string&) { if (bad->empty()) savesAgain(*n ? std::to_string(*n) + " copied. Restart into the other system to bring them in." : "The SD card already has the latest saves."); else { savesAgain(); info("Some saves were not copied", *bad); } });
    }
    void bringAll() {
        auto v = across(); if (v.empty()) { info("Nothing to bring in yet", "Restart into the other system, open swiiSU there and choose Copy all to SD. Then come back here."); return; } Popup p; p.title = "Bring saves in"; p.text = std::to_string(v.size()) + " saves on the SD card came from another system. Identical ones are skipped.";
        p.rows.push_back({"Only games with no save here", [this, v] { pops.clear(); bringMany(v, false, {}); }}); p.rows.push_back({"All of them, replacing saves here", [this, v] { confirm("Replace saves in " + plat::nandName() + "? Safety copies are made.", "Replace", [this, v] { pops.clear(); bringMany(v, true, {}); }); }, "", true}); show(p);
    }
    int closeness(const SaveCopy& c) { if (c.device) return 3; int n = 0; for (auto& x : plat::saveUsers()) { if (x.first == c.uid) return 3; n += x.second == c.user; } return n == 1 ? 2 : 1; }
    void bringMany(std::vector<SaveCopy> v, bool replace, std::map<std::string, std::pair<std::string, std::string>> who) {
        std::stable_sort(v.begin(), v.end(), [this](const SaveCopy& a, const SaveCopy& b) { return closeness(a) > closeness(b); }); // the same person's save wins over someone else's
        auto w = std::make_shared<std::vector<std::pair<SaveCopy, SaveInfo>>>(); for (auto& c : v) { SaveInfo t; if (!matchUser(c, t)) { auto i = who.find(c.uid); if (i == who.end()) { std::string u = c.uid; askUser(c.user, [this, v, replace, who, u](std::string id, std::string n) mutable { who[u] = {id, n}; bringMany(v, replace, who); }); return; } t.uid = i->second.first; t.user = i->second.second; } bool clash = false; for (auto& x : *w) clash |= x.second.tid == t.tid && x.second.uid == t.uid && x.second.device == t.device; if (!clash) w->push_back({c, t}); }
        auto bad = std::make_shared<std::string>(); auto n = std::make_shared<int>(0); auto kept = std::make_shared<int>(0);
        start("Bringing saves in. Don't turn the console off.", [=](Job& j) { for (auto& x : *w) { if (j.cancel) break; j.note(x.first.title); if (plat::saveExists(x.second)) { if (!replace) { ++*kept; continue; } if (saves::matches(x.first, x.second)) { ++*kept; continue; } } std::string e = saves::restore(x.first, x.second, j); if (e.empty()) ++*n; else *bad += x.first.title + ": " + e + " "; } return std::string(); },
            [this, bad, n, kept](const std::string&) { if (bad->empty()) savesAgain(std::to_string(*n) + " brought in" + (*kept ? ", " + std::to_string(*kept) + " left as they were" : "")); else { savesAgain(); info(std::to_string(*n) + " brought in, some were not", *bad); } });
    }

    // ---- setup guide ----
    void setup(int step) {
        Page p; p.key = "setup"; p.cols = 2; p.h = 500; p.sub = "Step " + std::to_string(step + 1) + " of 8"; auto next = [this, step] { setup(step + 1); }; auto opt = [&](const char* t, const char* s, const char* ic, std::function<void()> f, bool on = false) { Card c; c.title = t; c.sub = s; c.icon = ic; c.mark = on; c.go = f; p.cards.push_back(c); };
        if (step == 0) { p.title = "Welcome to swiiSU"; opt("Light", "Bright and pearly", "sun", [=] { st.light = true; theme(); next(); }, st.light); opt("Dark", "Easier at night", "moon", [=] { st.light = false; theme(); next(); }, !st.light); }
        if (step == 1) { p.title = "How do you like to browse?"; opt("Carousel", "One big game at a time", "play", [=] { st.carousel = true; next(); }, st.carousel); opt("Grid", "Many games at once", "apps", [=] { st.carousel = false; next(); }, !st.carousel); }
        if (step == 2) { p.title = "Your Home screen"; opt("Start empty", "Add things yourself with A", "home", next, true); opt("Fill it for me", "Recent games, favorites and consoles", "download", [=] { fillHome(); next(); }); }
        if (step == 3) { p.title = "Emulated games"; opt("Continue", lib.roms.empty() ? "No games in /roms yet" : "Your games were found", "pad", next, true); opt("Create the folders", "Makes one folder per console in /roms", "folder", [=] { int n = 0; for (auto& s : kSystems) n += makeDirs(plat::sd() + "/roms/" + s.id); say(n == (int)kSystems.size() ? "Folders are ready in /roms" : "Some folders could not be made"); next(); }); }
        if (step == 4 && !exists(plat::sd() + toolPath("tico"))) { setup(5); return; }
        if (step == 4) { p.title = "Emulators from TICO?"; opt("Not now", "You can do this later in System", "play", [=] { ticoNext = false; next(); }, !ticoNext); opt("tico-nect", "Opens after these steps: you choose the consoles, it downloads the emulators", "pad", [=] { ticoNext = true; next(); }, ticoNext); }
        if (step == 5) { p.title = "Console icons"; opt("Use iiSU's icons", pack::ready() ? "Already installed" : "Downloads their Starter Pack, 24 MB", "download", [=] { if (pack::ready()) next(); else getPack("", next); }, pack::ready()); opt("Not now", "Plain tiles, change it later in System", "cart", next, !pack::ready()); }
        if (step == 6) { p.title = "Online extras"; opt("Not now", "You can do this later in System", "play", next, true); opt("Add accounts", "iiSU artwork and achievements, all free", "key", [=] { show(accounts()); }); }
        if (step == 7 && plat::isHome()) { finishSetup(); return; }
        if (step == 7 && homeReady() && !homeOn()) { p.title = "Start the console with swiiSU?"; opt("Yes", "swiiSU takes the place of the HOME Menu", "home", [=] { std::string e = setHome(true); note(e.empty() ? "HOME Menu turned on in the setup guide" : e); bool tico = ticoNext; finishSetup(); if (!e.empty()) say(e); else if (tico) say("swiiSU starts with the console from the next restart on"); else { Popup q; q.title = "Restart the console now?"; q.text = "From then on it starts with swiiSU. Holding L and R while it starts brings Nintendo's menu back."; q.rows = {{"Restart now", [=] { pops.clear(); flushSaves(); healthy(); boost::leaving(); plat::power(true); }}, {"Later", [=] { pops.clear(); }}}; show(q); } }, true); opt("Not now", "You can turn it on later in System", "exit", [=] { finishSetup(); }); }
        else if (step == 7) { p.title = "Replace the Homebrew Menu?"; opt("Not now", "Nothing on the console changes", "exit", [=] { finishSetup(); }, true); opt("See how it works", "Easy to turn off again", "home", [=] { finishSetup(); show(mainPage()); }); }
        if (!pages_.empty() && pages_.back().key == "setup") pages_.pop_back(); p.back = [this, step] { if (step) setup(step == 5 && !exists(plat::sd() + toolPath("tico")) ? 3 : step - 1); else finishSetup(); }; push(p);
    }
    void finishSetup() { st.fresh = false; st.save(); pages_.clear(); tab = 0; stack.clear(); enter(); if (ticoNext) { ticoNext = false; openTico("/@setup"); } }
    void fillHome() {
        auto put = [&](const std::string& r, int w, int h) { if (!st.pinned(r) || r == "w:recent") st.add(r, w, h); }; st.fresh = false; if (st.slots.empty()) { put("w:recent", 3, 2); put("w:recentlist", 2, 2); put("w:clock", 2, 1); } int n = 0; for (auto& e : lib.titles) if (n++ < 6) put(e.id, 1, 1); for (auto& e : lib.systems()) put(e.id, 1, 1); for (auto a : {"a:saves", "a:drawer", "a:quick"}) put(a, 1, 1);
    }

    // ---- drawing: cards, carousel, list tiles, progress ----
    Rect chipRect(const Page& p, int i) const { float x = GX; for (int k = 0; k < i; k++) x += gfx::textW(p.tabs[k], 17, true) + 44; return {x, PY + 16, gfx::textW(p.tabs[i], 17, true) + 34, 36}; }
    float cardTop(const Page& p) const { return PY + (p.tabs.empty() ? 20 : 66); }
    Rect cardRect(const Page& p, int i) const { const float g = 16; if (p.key == "profile") return {GX + 352, cardTop(p) + i * (p.h + g) - p.scroll, GW - 352, p.h}; float w = (GW - g * (p.cols - 1)) / p.cols; return {GX + (i % p.cols) * (w + g), cardTop(p) + (i / p.cols) * (p.h + g) - p.scroll, w, p.h}; }
    float cardMax(const Page& p) const { if (p.cards.empty()) return 0; int rows = ((int)p.cards.size() - 1) / p.cols + 1; return std::max(0.f, rows * (p.h + 16) - 16 + 20 - (PY + PH - cardTop(p))); }
    void pressCard(Page& p, uint32_t b) {
        if (ordMove >= 0 && p.key == "order") { int c = p.cols; if (b & B_LEFT) ordTo(ordMove - 1); if (b & B_RIGHT) ordTo(ordMove + 1); if ((b & B_UP) && ordMove >= c) ordTo(ordMove - c); if (b & B_DOWN) ordTo(ordMove + c); if (b & B_A) ordDrop(true); else if (b & B_B) ordDrop(false); return; }
        int n = (int)p.cards.size(), o = p.focus; auto to = [&](int i) { i = std::clamp(i, 0, std::max(0, n - 1)); if (i != p.focus) { p.focus = i; focusT = 0; beep(620, .4f); } };
        if (p.cols == 1 && n && (b & (B_LEFT | B_RIGHT)) && p.cards[o].step) { beep(660, .3f); auto f = p.cards[o].step; f(b & B_LEFT ? -1 : 1); return; } if (p.cols > 1 && (b & B_LEFT)) to(o - 1); if (p.cols > 1 && (b & B_RIGHT)) to(o + 1); if ((b & B_UP) && o >= p.cols) to(o - p.cols); if ((b & B_DOWN) && o / p.cols < (n - 1) / p.cols) to(o + p.cols); int page = p.cols * std::max(1, int((PY + PH - cardTop(p)) / (p.h + 16))); if (b & B_ZL) to(o - page); if (b & B_ZR) to(o + page);
        for (auto& k : p.keys) if (b & k.b) { beep(700, .5f); auto f = k.go; f(); return; }
        if (b & B_A) { if (n && p.cards[p.focus].go) { squish = 1; thump(); beep(760, .6f); auto f = p.cards[p.focus].go; f(); } return; }
        if (b & B_B) { beep(420, .5f); if (p.back) { auto f = p.back; f(); return; } if (!pages_.empty()) { pages_.pop_back(); net::forget(); if (!pages_.empty() || tab == RA) redo(); viewT = 0; } else setTab(0); return; }
        if (b & (B_L | B_R)) { int d = b & B_R ? 1 : -1; if (p.key == "ra" ? p.at + d >= 0 && p.at + d < (int)p.tabs.size() : !p.tabs.empty()) { auto f = p.onTab; f((p.at + d + (int)p.tabs.size()) % (int)p.tabs.size()); } else if (p.key != "setup") setTab(tab + d); return; }
        if (b & B_PLUS) { show(quick()); return; } if ((b & B_MINUS) && p.key != "setup") search();
    }
    void lazy(Card& c) { // pictures from the internet arrive while you look
        if (c.file.empty() || !c.pic.id.empty()) return; if (have.count(c.file)) c.pic = fileEntry("@" + c.file, "f:"); else if (!c.url.empty()) { net::want(c.url, c.file); }
    }
    void drawPage(Page& p, float dt) {
        p.t = std::min(1.f, p.t + dt * 4); pearl({PX, PY, PW, PH}, 40); int n = (int)p.cards.size(); if (p.key == "profile") drawMe(p); if (!n && p.key == "profile") { gfx::text(p.none, GX + 352 + (GW - 352) / 2, 360, 19, th.dim, true, gfx::C, GW - 370); return; } if (!n) { float y = 344; for (auto& l : gfx::wrap(p.none, 22, true, 760, 3)) { gfx::text(l, 640, y, 22, th.text, true, gfx::C); y += 32; } }
        for (int i = 0; i < (int)p.tabs.size(); i++) { Rect r = chipRect(p, i); bool on = i == p.at; if (on) gfx::rrG(r, 18, mix(th.a, th.accent, .72f), mix(th.b, th.accent, .55f), 3.14f); gfx::text(p.tabs[i], r.x + r.w / 2, r.y + 18, 17, on ? th.onAccent : th.text, true, gfx::C); }
        if (!n) return; p.focus = std::clamp(p.focus, 0, n - 1); float top = cardTop(p); if (!wasTouch) { Rect f = cardRect(p, p.focus); float want = p.scroll; if (f.y < top) want -= top - f.y; if (f.y + f.h > PY + PH - 20) want += f.y + f.h - (PY + PH - 20); want = std::clamp(want, 0.f, cardMax(p)); p.scroll += (want - p.scroll) * (1 - std::exp(-dt * 16)); if (std::fabs(want - p.scroll) < .3f) p.scroll = want; }
        Rect area{PX, top - 12, PW, PY + PH - top + 8}; gfx::clip(&area); int first = std::max(0, int((p.scroll - 20) / (p.h + 16)) * p.cols), last = std::min(n, first + p.cols * (int(PH / (p.h + 16)) + 3));
        for (int i = first; i < last; i++) {
            Card& c = p.cards[i]; Rect r = cardRect(p, i); if (r.y > PY + PH || r.y + r.h < PY - 10) continue; lazy(c); bool f = i == p.focus; float t = std::clamp((viewT - .02f * ((i - first) % 12)) / .26f, 0.f, 1.f), al = ease(t); r.y += (1 - al) * 16; if (i == ordMove && p.key == "order") r.y -= 5 + 3 * std::sin(time * 5); if (f && squish > .01f) r = grow(r, -4 * squish);
            if (f) { gfx::glow(r, 20, 12, fade(mix(th.a, th.b, .5f), .34f * al)); gfx::rrG(grow(r, 5), 25, fade(th.a, al), fade(th.b, al), 0); } else gfx::glow({r.x + 2, r.y + 4, r.w - 4, r.h - 4}, 20, 9, fade(th.shade, (st.light ? .16f : .4f) * al)); gfx::rr(r, 20, fade(th.card, al), fade(mix(th.card, th.panelB, .5f), al));
            if (p.key == "setup") { float cx = r.x + r.w / 2, cy = r.y + r.h / 2 - 40; gfx::rrG({cx - 80, cy - 90, 160, 160}, 46, fade(mix(th.card, th.a, .30f), al), fade(mix(th.card, th.b, .34f), al), 0); gfx::icon(c.icon, cx, cy - 10, 86, fade(st.light ? th.accent : rgb(0xFFFFFF), al)); gfx::text(c.title, cx, cy + 112, 28, fade(th.text, al), true, gfx::C, r.w - 40); gfx::text(c.sub, cx, cy + 148, 18, fade(th.dim, al), false, gfx::C, r.w - 40); if (c.mark) gfx::rr({cx - 4, cy + 180, 8, 8}, 4, th.accent); continue; }
            float da = al * (c.dim ? .55f : 1); Rect q; if (p.tiles) { bool named = !c.title.empty(); float ph = r.h - (named ? 38 : 12), s = std::min(ph - 6, r.w - 12); q = named ? Rect{r.x + (r.w - s) / 2, r.y + 8, s, s} : Rect{r.x + 6, r.y + 6, r.w - 12, r.h - 12}; } else if (p.wide) q = {r.x + 12, r.y + 12, r.w - 24, r.h - 64}; else q = {r.x + 12, r.y + 12, r.h - 24, r.h - 24};
            if (!c.pic.id.empty()) { if (p.wide || (p.tiles && (c.title.empty() || p.key == "find"))) { gfx::rr(q, 14, fade(th.text, .06f * al)); whole(c.pic, q, 14, da); } else cardArt(c.pic, q, da, false, -1, 0); } else if (!c.icon.empty()) { gfx::rr(q, 16, fade(th.panelA, al), fade(th.panelB, al)); gfx::icon(c.icon, q.x + q.w / 2, q.y + q.h / 2, std::min(64.f, q.h * .56f), fade(st.light ? th.accent : th.a, al)); } else gfx::rr(q, 14, fade(th.text, .08f * al));
            if (p.key == "album" && c.mark) { gfx::rr({q.x + q.w / 2 - 22, q.y + q.h / 2 - 22, 44, 44}, 22, rgb(0x1B1924, .72f * da)); gfx::icon("play", q.x + q.w / 2 + 2, q.y + q.h / 2, 24, rgb(0xFFFFFF, da)); } if (p.tiles) { if (!c.title.empty()) gfx::text(c.title, r.x + r.w / 2, r.y + r.h - 17, 14, fade(th.text, al), true, gfx::C, r.w - 14); continue; }
            if (p.wide) { gfx::text(c.title, r.x + 20, r.y + r.h - 28, 20, fade(th.text, al), true); gfx::text(c.sub, r.x + r.w - 20, r.y + r.h - 28, 16, fade(th.dim, al), false, gfx::R); continue; }
            float x = q.x + q.w + 18, right = r.x + r.w - 20, vw = c.value.empty() ? 0 : gfx::textW(c.value, 17, true) + (c.step ? 50 : 14), cy = r.y + r.h / 2; int lines = 1 + !c.sub.empty() + (!c.note.empty() || c.prog >= 0); float y = cy - (lines - 1) * 13.f; gfx::text(c.title, x, y, 19, fade(th.text, c.dim ? al * .75f : al), true, gfx::L, right - x - vw); if (vw && p.key == "settings") gfx::text(f && c.step ? "‹  " + c.value + "  ›" : c.value, right, c.prog >= 0 ? y : cy, 17, fade(f ? (st.light ? th.accent : th.a) : th.dim, al), true, gfx::R); else if (vw) gfx::text(c.value, right, y, 16, fade(c.mark ? rgb(st.light ? 0x23894F : 0x5FD693) : th.dim, al), true, gfx::R);
            if (!c.sub.empty()) gfx::text(c.sub, x, y += 26, 16, fade(th.dim, al), false, gfx::L, right - x); if (!c.note.empty()) gfx::text(c.note, x, y += 25, 15, fade(c.mark ? (st.light ? th.accent : th.a) : th.dim, al), c.mark, gfx::L, right - x);
            if (c.prog >= 0) { y += 24; gfx::rr({x, y - 4, right - x, 8}, 4, fade(th.text, .14f * al)); if (c.prog > 0) gfx::rrG({x, y - 4, std::max(8.f, (right - x) * c.prog), 8}, 4, fade(th.a, al), fade(th.b, al), 3.14f); } else if (c.mark && c.value.empty() && c.note.empty()) { gfx::rr({right - 14, r.y + 18, 14, 14}, 7, th.accent); }
        }
        gfx::clip(nullptr); float mx = cardMax(p); if (mx > 0) { float H = PH - 80, h = std::max(30.f, H * PH / (PH + mx)); gfx::rr({PX + PW - 14, PY + 40 + (H - h) * p.scroll / mx, 5, h}, 2.5f, fade(th.text, .28f)); }
    }
    bool whole(const Entry& e, Rect r, float rad, float al) { // the entire picture, never cropped
        Art* a = art::get(e, art::Wide); if (!a) return false; int w, h; SDL_QueryTexture(a->tile, nullptr, nullptr, &w, &h); float k = std::min(r.w / w, r.h / h), W = w * k, H = h * k; gfx::texRound(a->tile, {r.x + (r.w - W) / 2, r.y + (r.h - H) / 2, W, H}, std::min(rad, std::min(W, H) / 2), al * ease(a->age / .2f)); return true;
    }
    static Rect carRect(float d) { float k = std::max(0.f, 1 - std::fabs(d)), s = 118 + 68 * k; return {640 + d * 136 + std::clamp(d, -1.f, 1.f) * 38 - s / 2, 520 - s / 2, s, s}; }
    // ---- full-screen game art behind the carousel ----
    static bool sameStage(const Stage& a, const Stage& b) { return a.mode == b.mode && a.id == b.id; }
    static int stageSize(const Stage& s) { return s.mode == 2 || s.mode == 5 ? art::Screen : art::Square; }
    static constexpr float WALL = 500; // from here on the picture shows
    void wall(Art* a, float al, float zoom = 1, bool all = false) { // fills everything right of the text; a wide picture may reach behind it
        int w, h; SDL_QueryTexture(a->tile, nullptr, nullptr, &w, &h); bool wide = w > h * 1.3f; Rect r = wide || all ? Rect{0, 0, 1280, 720} : Rect{WALL, 0, 1280 - WALL, 720}; float k = std::max(r.w / w, r.h / h) * zoom, W = w * k, H = h * k; Rect cut{r.x, r.y, r.w, r.h}; gfx::Cut c(cut); gfx::tex(a->tile, {r.x + (r.w - W) * .5f, (720 - H) * .3f, W, H}, al);
    }
    bool stageArt(const Stage& s, float al) { // true when nothing below it can be seen
        if (al <= 0 || !s.mode) return false; if (s.mode == 3) { gfx::rect({0, 0, 1280, 720}, fade(mix(th.base, s.a, st.light ? .42f : .30f), al), fade(mix(th.base2, s.b, st.light ? .42f : .30f), al)); return al >= 1; }
        if (s.mode == 4) { rotation(s.id, al); return false; } Art* a = art::get(s.e, stageSize(s)); if (!a) return false; if (s.mode == 1) { if (!a->blur) return false; gfx::tex(a->blur, {0, 0, 1280, 720}, al); return al >= 1; }
        wall(a, al, gfx::lite ? 1 : 1.035f - .035f * ease(stT)); return al >= 1;
    }
    void rotation(const std::string& id, float al) { // the cover of a collection's tile on the whole screen, pale, in step with the tile
        auto f = strips.find(id); if (f == strips.end()) return; auto& v = f->second; int n = (int)v.size(); auto& s = slides[id]; if (!n || s.at < 0 || s.now >= n || s.next >= n) return; auto pic = [&](int i) { const Entry& e = v[i]; return e.hero.empty() ? art::get(e, art::Screen) : art::get(fileEntry(e.hero, "x:"), art::Screen); }; const float P = st.light ? .34f : .30f;
        float k = n > 1 && s.t > SHOW - FADE ? (s.t - SHOW + FADE) / FADE : 0; k = std::clamp(k * k * (3 - 2 * k), 0.f, 1.f); Art *a = pic(s.now), *b = n > 1 ? pic(s.next) : nullptr; if (a) wall(a, al * P * (b ? 1 - k : 1) * ease(a->age / .4f), 1, true); if (b && k > 0) wall(b, al * P * k, 1, true); // the next one is loaded before it is needed
    }
    bool poster(const Entry& e) const { return isGame(e) && (!e.hero.empty() || e.kind == Kind::Title || (e.kind == Kind::Rom && (!e.cover.empty() || !e.art.empty())) || (e.kind == Kind::Homebrew && !e.cover.empty())); } // has a picture worth filling the screen with
    void stage(float dt) {
        View& v = view(); Stage n; if (!v.items.empty()) { const Entry* q = lib.find(v.items[std::min(v.focus, (int)v.items.size() - 1)].id); if (q) { n.id = q->id; if (q->kind == Kind::Collection) n.mode = 4; else if (!q->hero.empty()) { n.mode = 2; n.e = fileEntry(q->hero, "x:"); n.id = n.e.id; } else if (poster(*q)) { n.mode = 5; n.e = *q; } else if (!st.bg) n.mode = 0; else if (isGame(*q) && (q->kind != Kind::Rom || !q->art.empty())) { n.mode = 1; n.e = *q; } else { n.mode = 3; if (!tint(*q, n.a, n.b)) hash(q->name, n.a, n.b); } } }
        if (!sameStage(n, stNext)) { stNext = n; stWait = 0; } else stWait += dt; // settles only once the user rests on a game, so fast scrolling stays light
        if (!sameStage(stNext, stNow) && (stWait > .11f || !stNow.mode)) { bool plain = stNext.mode == 0 || stNext.mode >= 3; if (stNext.mode == 5) plain = false; Art* a = plain ? nullptr : art::get(stNext.e, stageSize(stNext)); if (plain || (a && (stNext.mode != 1 || a->blur))) { stOld = stNow; stNow = stNext; stT = 0; } }
        stT = std::min(1.f, stT + dt * 3.4f); float k = ease(stT); auto pixel = [](const Stage& s) { return s.mode == 2 || s.mode == 5; }; gfx::rect({0, 0, 1280, 720}, th.base, st.bg ? th.base2 : th.base); if (!(stT >= 1 && stNow.mode)) stageArt(stOld, stNow.mode ? 1 : 1 - k); if (stNow.mode == 4 || stOld.mode == 4) { if (stT < 1 && stNow.mode == 4) gfx::rect({0, 0, 1280, 720}, fade(th.base, k), fade(th.base, k)); } stageArt(stNow, k);
        float d = st.light ? .90f : .80f, px = pixel(stNow) ? (pixel(stOld) ? 1 : k) : pixel(stOld) && stT < 1 ? 1 - k : 0; if (px > 0) { Col on = fade(th.base, px), off = fade(th.base, 0); gfx::rect({0, 0, WALL + 2, 720}, on, on); float at = WALL + 2, was = 1; for (int i = 1; i <= 6; i++) { float u = i / 6.f, a = 1 - u * u * (3 - 2 * u); gfx::rectH({at, 0, 65, 720}, fade(th.base, was * px), fade(th.base, a * px)); at += 65; was = a; } gfx::rect({0, 400, 1280, 320}, off, fade(th.base, .92f * px)); } // the color of the theme on the left, the game on the right
        if (stNow.mode == 1 || stNow.mode == 3) { float w = stNow.mode == 3 ? (st.light ? .30f : .20f) : st.light ? .66f : .64f; gfx::rect({0, 0, 1280, 720}, fade(th.base, w * k), fade(th.base, w * k)); gfx::rect({0, 350, 1280, 370}, fade(th.base2, 0), fade(th.base2, d)); }
    }
    void carousel(float dt) {
        View& v = view(); int n = (int)v.items.size(); if (!n) { pearl({PX, PY, PW, PH}, 40); empty(); return; } v.focus = std::clamp(v.focus, 0, n - 1); if (!wasTouch) { v.scroll += (v.focus - v.scroll) * (1 - std::exp(-dt * 15)); if (std::fabs(v.focus - v.scroll) < .001f) v.scroll = v.focus; }
        const Entry* up = lib.find(v.items[v.focus].id); Entry e = up ? *up : v.items[v.focus]; float t = ease(std::min(focusT, viewT) / .24f), dx = (1 - t) * 22; Col fa, fb; bool tn = tint(e, fa, fb), hero = !e.hero.empty() || poster(e) || e.kind == Kind::Collection; float x = 96 - dx, W = 500, y = 150; // the picture fills the right side
        if (!hero) { // no wide picture to fill the screen with: the cover, or the console's title card, stands on the right
            Rect b{706 + dx, 104, 470, 300}; Entry p = e; bool con = e.kind == Kind::System && !e.packTitle.empty() && e.hero.empty(); if (con) p = fileEntry(e.packTitle); else if (!e.hero.empty()) p = fileEntry(e.hero); else if (e.kind == Kind::System && !e.packIcon.empty()) p = fileEntry(e.packIcon); Art* a = art::get(p, con ? art::Screen : art::Wide); float w = 300, h = 300; if (a) { int iw, ih; SDL_QueryTexture(a->tile, nullptr, nullptr, &iw, &ih); float k = std::min(b.w / iw, b.h / ih); w = iw * k; h = ih * k; }
            Rect q{b.x + (b.w - w) / 2, b.y + (b.h - h) / 2, w, h}; if (con) { if (a) gfx::tex(a->tile, q, t); } else if (!ownIcon(e).empty()) logoArt(e, {b.x + 85, b.y, 300, 300}, t); else { shade(q, 18, t); if (a) gfx::texRound(a->tile, grow(q, -2), 16, t * ease(a->age / .2f)); else cardArt(e, grow(q, -2), t, true, 16); edge(q, 18, 4.4f, t, &e); }
        }
        bool logo = false; if (!e.logo.empty()) if (Art* a = art::get(fileEntry(e.logo), art::Wide)) { int lw, lh; SDL_QueryTexture(a->tile, nullptr, nullptr, &lw, &lh); float k = std::min(400.f / lw, 130.f / lh); gfx::tex(a->tile, {x, 112 + (130 - lh * k) / 2, lw * k, lh * k}, t * ease(a->age / .2f)); logo = true; y = 272; }
        std::string about = e.desc.empty() ? e.sub : e.desc; auto brief = about.empty() ? std::vector<std::string>() : gfx::wrap(about, 17, true, W, 2);
        if (!logo) { auto l = gfx::wrap(e.name, 46, true, W, 2); if (l.size() == 1 && brief.size() < 2) y += 30; for (auto& s : l) { gfx::text(s, x, y, 46, fade(th.text, t), true); y += 52; } y -= 4; } for (auto& s : brief) { gfx::text(s, x, y, 17, fade(th.text, .60f * t), true); y += 23; } y += brief.empty() ? 6 : 14; std::string tag = e.kind == Kind::Rom ? sysDef(e.sys)->name : e.kind == Kind::Title ? "Nintendo Switch" : e.kind == Kind::Homebrew ? "Homebrew" : "";
        if (!tag.empty()) { float tw = gfx::textW(tag, 15, true) + 28; Rect q{x, y - 14, tw, 29}; if (tn) gfx::rrG(q, 14.5f, fade(fa, t), fade(fb, t), -float(M_PI) / 2); else gfx::rr(q, 14.5f, fade(th.card, t)); gfx::text(tag, x + 14, y + .5f, 15, fade(tn ? ink(mix(fa, fb, .5f)) : th.text, t), true); y += 38; }
        std::string f = e.minutes > 0 ? mins(e.minutes) : ""; for (auto& r : st.recent) if (r.first == e.id) { f += (f.empty() ? "" : "  ·  ") + std::string("last ") + day(r.second); break; } if (!f.empty()) { gfx::text(f, x, y, 17, fade(th.text, t), true, gfx::L, W); y += 34; }
        if (auto* g = raOf(e.id)) { gfx::icon("trophy", x + 11, y, 22, fade(rgb(0xC9A02E), t)); gfx::text(std::to_string(g->got) + " / " + std::to_string(g->total), x + 30, y, 16, fade(th.text, t), true); gfx::rr({x + 110, y - 4, 200, 8}, 4, fade(th.text, .16f * t)); if (g->got) gfx::rrG({x + 110, y - 4, std::max(8.f, 200.f * g->got / g->total), 8}, 4, fade(th.a, t), fade(th.b, t), 3.14f); y += 32; }
        ringSnap = true; for (int p = 0; p < 2; p++) for (int i = std::max(0, int(v.scroll) - 6); i < std::min(n, int(v.scroll) + 8); i++) { if ((i == v.focus) != (p == 1)) continue; Rect r = carRect(i - v.scroll); if (r.x > 1290 || r.x + r.w < -10) continue; if (p) { ringBare = !ownIcon(v.items[i]).empty(); ring(r, 0); } float q = std::clamp((viewT - .045f * std::fabs(i - v.scroll)) / .32f, 0.f, 1.f); drawTile(v.items[i], come(r, q), q, p, false, stack.empty() == false && v.key == "search"); }
    }
    void listTile(const Entry& e, Rect in, float ir, float al) { // recent games, or achievement progress, inside a Home tile
        gfx::rr(in, ir, fade(th.panelA, al), fade(th.panelB, al)); bool small = in.w < 200; struct L { std::string a, b; Entry p; float g; }; std::vector<L> v;
        if (e.id == "w:recentlist") { for (auto* r : recents(true)) { if (v.size() == 3) break; v.push_back({r->name, r->minutes ? hm(r->minutes) : r->sub, *r, -1}); } } else if (e.id == "w:top") { auto top = topPlayed(); for (auto* r : top) { if (v.size() == 3) break; v.push_back({r->name, hm(r->minutes), *r, float(r->minutes) / top[0]->minutes}); } }
        else for (auto& g : raGames) { if (v.size() == 3) break; Entry p; std::string f = raFile(g.icon); if (have.count(f)) p = fileEntry("@" + f, "f:"); else net::want(raMedia(g.icon), f); v.push_back({g.title, std::to_string(g.got) + " / " + std::to_string(g.total), p, float(g.got) / g.total}); }
        size_t rows = std::min<size_t>(v.size(), in.h < 160 ? 1 : 3); if (!rows) { gfx::icon(e.icon, in.x + in.w / 2, in.y + in.h / 2 - 14, 44, fade(st.light ? th.accent : th.a, al)); gfx::text(e.id == "w:ra" ? (acc.raUser.empty() ? "Not connected" : "No progress yet") : "Nothing yet", in.x + in.w / 2, in.y + in.h - 24, 15, fade(th.text, al), true, gfx::C, in.w - 12); return; }
        float h = std::min(in.h / rows, 96.f), y = in.y + (in.h - h * rows) / 2; for (size_t i = 0; i < rows; i++, y += h) { float s = h - 20; Rect q{in.x + 10, y + 10, s, s}; if (v[i].p.id.empty()) gfx::rr(q, 12, fade(th.text, .08f * al)); else cardArt(v[i].p, q, al, false); float x = q.x + s + 12, w = in.x + in.w - x - 10; if (small) continue; gfx::text(v[i].a, x, y + h / 2 - 12, 17, fade(th.text, al), true, gfx::L, w); if (v[i].g < 0) gfx::text(v[i].b, x, y + h / 2 + 12, 15, fade(th.dim, al), false, gfx::L, w); else { gfx::text(v[i].b, x + w, y + h / 2 + 12, 14, fade(th.dim, al), true, gfx::R); float bw = w - 74; gfx::rr({x, y + h / 2 + 8, bw, 8}, 4, fade(th.text, .14f * al)); if (v[i].g > 0) gfx::rrG({x, y + h / 2 + 8, std::max(8.f, bw * v[i].g), 8}, 4, fade(th.a, al), fade(th.b, al), 3.14f); } }
    }
    void drawJob() {
        gfx::rect({0, 0, 1280, 720}, rgb(st.light ? 0x3A3350 : 0, .40f), rgb(st.light ? 0x3A3350 : 0, .40f)); Rect d{370, 270, 540, 180}; gfx::glow({d.x + 6, d.y + 12, d.w - 12, d.h - 8}, 24, 26, fade(th.shade, .4f)); gfx::rr(d, 24, st.light ? rgb(0xF8F7FC) : rgb(0x2B2939)); gfx::text(job->title, 640, 312, 21, th.text, true, gfx::C, 490); gfx::text(job->note(), 640, 344, 16, th.dim, false, gfx::C, 480);
        float w = 460, x = 410, y = 378; int t = job->total, k = job->done; gfx::rr({x, y, w, 10}, 5, fade(th.text, .14f)); if (t > 0) gfx::rrG({x, y, std::clamp(w * k / t, 10.f, w), 10}, 5, th.a, th.b, 3.14f); else { float s = .5f + .5f * std::sin(time * 2.4f); gfx::rrG({x + (w - 120) * s, y, 120, 10}, 5, th.a, th.b, 3.14f); }
        gfx::text(job->canCancel ? (job->cancel ? "Stopping…" : "{B}  Stop") : "Please wait", 640, 420, 16, th.dim, true, gfx::C); hot.clear(); if (job->canCancel) hot.push_back({d, B_B});
    }
