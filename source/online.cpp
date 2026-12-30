#include "online.hpp"
#include "json.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <SDL2/SDL.h>
void Accounts::load() {
    std::vector<uint8_t> b; if (!readFile(plat::saveDir() + "/accounts.ini", b)) return; std::string s(b.begin(), b.end());
    for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p); if (e == std::string::npos) e = s.size(); std::string l = s.substr(p, e - p); p = e + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); size_t q = l.find('='); if (q == std::string::npos) continue; std::string k = l.substr(0, q), v = l.substr(q + 1); while (!v.empty() && v[0] == ' ') v.erase(0, 1); while (!k.empty() && k.back() == ' ') k.pop_back(); if (k == "iidb_key") iidb = v; if (k == "steamgriddb_key") sgdb = v; if (k == "retroachievements_user") raUser = v; if (k == "retroachievements_key") raKey = v; }
}
bool Accounts::save() const { return writeSafe(plat::saveDir() + "/accounts.ini", "iidb_key=" + iidb + "\nsteamgriddb_key=" + sgdb + "\nretroachievements_user=" + raUser + "\nretroachievements_key=" + raKey + "\n"); }
namespace online {
const char* kSlots[4] = {"cover", "hero", "logo", "clip"};
struct Net { const char *id, *set; int ra; }; // thumbnail set name, RetroAchievements console number
static const Net kNet[] = {{"nes", "Nintendo - Nintendo Entertainment System", 7}, {"snes", "Nintendo - Super Nintendo Entertainment System", 3}, {"n64", "Nintendo - Nintendo 64", 2}, {"gb", "Nintendo - Game Boy", 4}, {"gbc", "Nintendo - Game Boy Color", 6}, {"gba", "Nintendo - Game Boy Advance", 5}, {"nds", "Nintendo - Nintendo DS", 18}, {"gc", "Nintendo - GameCube", 16},
    {"mastersystem", "Sega - Master System - Mark III", 11}, {"megadrive", "Sega - Mega Drive - Genesis", 1}, {"gamegear", "Sega - Game Gear", 15}, {"segacd", "Sega - Mega-CD - Sega CD", 9}, {"saturn", "Sega - Saturn", 39}, {"dreamcast", "Sega - Dreamcast", 40}, {"psx", "Sony - PlayStation", 12}, {"psp", "Sony - PlayStation Portable", 41}, {"pcengine", "NEC - PC Engine - TurboGrafx 16", 8}, {"neogeo", "FBNeo - Arcade Games", 27}, {"arcade", "FBNeo - Arcade Games", 27}, {"3ds", "Nintendo - Nintendo 3DS", 0}, {"wii", "Nintendo - Wii", 0}, {"ps2", "Sony - PlayStation 2", 21}, {"virtualboy", "Nintendo - Virtual Boy", 28}, {"wonderswan", "Bandai - WonderSwan", 53}, {"sega32x", "Sega - 32X", 10}, {"sg1000", "Sega - SG-1000", 33}, {"atari2600", "Atari - 2600", 25}, {"msx", "Microsoft - MSX", 29}, {"colecovision", "Coleco - ColecoVision", 44}};
static const Net* netOf(const std::string& s) { for (auto& n : kNet) if (s == n.id) return &n; return nullptr; }
static std::string base(const char* env, const char* d) { const char* v = getenv(env); return v ? v : d; } // tests point these at a local server
static std::string stem(const std::string& p) { std::string f = p.substr(p.rfind('/') + 1); return f.substr(0, f.rfind('.')); }
std::string cacheDir() { return plat::saveDir() + "/cache"; }
std::string boxArtUrl(const Entry& e) {
    auto* n = netOf(e.sys); if (!n) return ""; std::string f = stem(e.path); for (auto& c : f) if (strchr("&*/:`<>?\\|\"", c)) c = '_';
    return base("SWU_THUMBS", "https://thumbnails.libretro.com") + "/" + net::enc(n->set) + "/Named_Boxarts/" + net::enc(f) + ".png";
}
std::string hdUrl(const Entry& e, int slot) { return e.kind != Kind::Title || slot > 1 ? "" : base("SWU_NLIB", "https://api.nlib.cc") + "/nx/" + e.id.substr(2) + (slot ? "/banner/720p" : "/icon"); }
// ---- pictures by name, no account: libretro's lists, the Homebrew App Store and Wikipedia ----
static std::vector<std::string> words(const std::string& in) { // accents, brackets and punctuation make no difference
    std::vector<std::string> v; std::string w; int d = 0; auto end = [&] { static const std::map<std::string, std::string> same = {{"ii", "2"}, {"iii", "3"}, {"iv", "4"}, {"vi", "6"}, {"vii", "7"}, {"viii", "8"}, {"ix", "9"}, {"the", ""}, {"and", ""}, {"a", ""}}; if (w.empty()) return; auto i = same.find(w); if (i != same.end()) w = i->second; if (!w.empty()) v.push_back(w); w.clear(); };
    for (size_t i = 0; i < in.size(); i++) { unsigned char c = in[i]; if (c == '(' || c == '[') { d++; end(); continue; } if ((c == ')' || c == ']') && d) { d--; continue; } if (d) continue; if (c == '\'') continue;
        if (c == 0xC3 && i + 1 < in.size()) { static const char* m = "aaaaaaaceeeeiiiidnooooo ouuuuy  aaaaaaaceeeeiiiidnooooo ouuuuy y"; char l = m[(unsigned char)in[++i] & 63]; if (l != ' ') w += l; continue; } if (c >= 0x80) { size_t n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; if (n == 1) w += in.substr(i, 2); i += n; continue; }
        if (isalnum(c)) w += char(tolower(c)); else end(); }
    end(); return v;
}
float alike(const std::string& a, const std::string& b) {
    auto x = words(a), y = words(b); if (x.empty() || y.empty()) return 0; std::string p, q; for (auto& w : x) p += w; for (auto& w : y) q += w; if (p == q) return 1; int hit = 0; auto z = y; for (auto& w : x) { auto i = std::find(z.begin(), z.end(), w); if (i != z.end()) { hit++; z.erase(i); } }
    float f = 2.f * hit / (x.size() + y.size()); auto nums = [](const std::vector<std::string>& v) { std::string s; for (auto& w : v) if (isdigit((unsigned char)w[0])) s += w + " "; return s; }; return nums(x) == nums(y) ? f : f * .6f; // "2" and "3" are different games
}
static std::string unenc(const std::string& s) { std::string o; for (size_t i = 0; i < s.size(); i++) if (s[i] == '%' && i + 2 < s.size()) { o += char(strtol(s.substr(i + 1, 2).c_str(), nullptr, 16)); i += 2; } else o += s[i]; return o; }
static bool cachedList(const std::string& id, std::vector<std::string>& v) { std::vector<uint8_t> b; if (!readFile(cacheDir() + "/lists/" + id + ".txt", b)) return false; std::string s(b.begin(), b.end()); for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)); if (e > p) v.push_back(s.substr(p, e - p)); p = e + 1; } return !v.empty(); }
static void keepList(const std::string& id, const std::vector<std::string>& v) { std::string s; for (auto& x : v) s += x + "\n"; makeDirs(cacheDir() + "/lists"); writeSafe(cacheDir() + "/lists/" + id + ".txt", s); }
static std::string boxList(const std::string& sys, std::vector<std::string>& v, Job* j) { // addresses as the server writes them
    auto* n = netOf(sys); if (!n) return ""; if (cachedList(sys, v)) return ""; if (j) j->note("Getting the list of covers"); std::vector<uint8_t> b; std::string e = net::get(base("SWU_THUMBS", "https://thumbnails.libretro.com") + "/" + net::enc(n->set) + "/Named_Boxarts/", b, "", j); if (!e.empty()) return e;
    std::string s(b.begin(), b.end()); for (size_t p = 0; (p = s.find("href=\"", p)) != std::string::npos;) { p += 6; size_t q = s.find('"', p); if (q == std::string::npos) break; std::string h = s.substr(p, q - p); if (h.size() > 4 && h.substr(h.size() - 4) == ".png" && h.find('/') == std::string::npos) v.push_back(h); p = q; } if (!v.empty()) keepList(sys, v); return "";
}
static std::string storeList(std::vector<std::string>& v, Job* j) { // "package<tab>title<tab>file"
    if (cachedList("homebrew", v)) return ""; if (j) j->note("Getting the list of apps"); std::vector<uint8_t> b; std::string e = net::get(base("SWU_HBAS", "https://switch.cdn.fortheusers.org") + "/repo.json", b, "", j); if (!e.empty()) return e;
    Json r = Json::parse(std::string(b.begin(), b.end())); for (auto& p : r["packages"].a) { std::string x = p["name"].s + "\t" + p["title"].s + "\t" + p["binary"].s; if (x.find('\n') == std::string::npos && !p["name"].s.empty()) v.push_back(x); } if (!v.empty()) keepList("homebrew", v); return "";
}
struct Found { float score; Pic pic; };
static std::string gather(const Entry& e, const std::string& name, int slot, std::vector<Found>& out, Job* j) {
    std::string err; size_t from = out.size(); auto rank = [&](size_t keep) { std::stable_sort(out.begin() + from, out.end(), [](const Found& a, const Found& b) { return a.score > b.score; }); if (out.size() > from + keep) out.resize(from + keep); from = out.size(); };
    if (e.kind == Kind::Title) { if (slot < 2) out.push_back({alike(name, e.name) * .5f, {hdUrl(e, slot), hdUrl(e, slot), e.name}}); if (slot == 1) for (int k = 1; k < 5; k++) { std::string u = base("SWU_NLIB", "https://api.nlib.cc") + "/nx/" + e.id.substr(2) + "/screen/" + std::to_string(k); out.push_back({.1f, {u, u, "Screenshot " + std::to_string(k)}}); } from = out.size(); }
    if (e.kind == Kind::Rom) if (auto* n = netOf(e.sys)) { std::vector<std::string> v; err = boxList(e.sys, v, j); std::string root = base("SWU_THUMBS", "https://thumbnails.libretro.com") + "/" + net::enc(n->set); for (auto& h : v) { std::string t = unenc(h); t.resize(t.size() - 4); float s = alike(name, t); if (s < .45f) continue; s += t.find("(USA") != std::string::npos || t.find("USA)") != std::string::npos ? .02f : t.find("Europe") != std::string::npos || t.find("World") != std::string::npos ? .01f : 0; std::string u = root + (slot ? "/Named_Snaps/" : "/Named_Boxarts/") + h; out.push_back({s, {u, u, t}}); } rank(slot ? 6 : 9); }
    if (e.kind != Kind::Rom && e.kind != Kind::System) { std::vector<std::string> v; std::string er = storeList(v, j); if (err.empty()) err = er; for (auto& l : v) { size_t a = l.find('\t'), b = l.find('\t', a + 1); if (b == std::string::npos) continue; std::string id = l.substr(0, a), t = l.substr(a + 1, b - a - 1), f = l.substr(b + 1); float s = std::max(alike(name, t), alike(name, id)); if (!e.path.empty() && f == e.path) s = 1; if (s < .5f) continue; std::string u = base("SWU_HBAS", "https://switch.cdn.fortheusers.org") + "/packages/" + net::enc(id) + (slot ? "/screen.png" : "/icon.png"); out.push_back({s, {u, u, t}}); } rank(6); }
    if (j && j->cancel) return "Stopped."; if (e.kind != Kind::Homebrew) { if (j) j->note("Searching for " + name); std::vector<uint8_t> b; std::string er = net::get(base("SWU_WIKI", "https://en.wikipedia.org/w/api.php") + "?action=query&format=json&generator=search&gsrlimit=8&prop=pageimages%7Cdescription&pilicense=any&piprop=thumbnail%7Coriginal&pithumbsize=600&gsrsearch=" + net::enc(name + (e.kind == Kind::System ? " console" : " video game")), b, "", j);
        if (er.empty()) { Json r = Json::parse(std::string(b.begin(), b.end())); for (auto& p : r["query"]["pages"].o) { auto& g = p.second; std::string o = g["original"]["source"].s, t = g["thumbnail"]["source"].s, low; for (char c : o.substr(0, o.find('?'))) low += char(tolower(c)); if (t.empty()) continue; auto ends = [&](const char* x) { size_t n = strlen(x); return low.size() > n && !low.compare(low.size() - n, n, x); }; float s = alike(name, g["title"].s); if (s < .34f) continue; bool game = g["description"].s.find("game") != std::string::npos; std::string u = (ends(".jpg") || ends(".jpeg") || ends(".png")) && g["original"]["width"].num() <= 1600 ? o : t; out.push_back({game ? s * .97f : s * .4f, {u, t, g["title"].s}}); } rank(6); } else if (err.empty() && out.empty()) err = er; }
    return err;
}
std::string byName(const Entry& e, const std::string& name, int slot, std::vector<Pic>& out, Job* j) { std::vector<Found> f; std::string err = gather(e, name, slot, f, j); for (auto& x : f) out.push_back(x.pic); return !out.empty() ? "" : !err.empty() ? err : "Nothing was found with this name."; }
std::string autoCover(const Entry& e, Job* j) {
    std::string u = e.kind == Kind::Rom ? boxArtUrl(e) : e.kind == Kind::Title ? hdUrl(e, 0) : ""; if (!u.empty()) { std::string r = fetchInto(e.id, 0, u, j); if (r.empty() || r == "Stopped." || r.rfind("No connection", 0) == 0) return r; }
    std::vector<uint8_t> own; if (e.kind == Kind::Title && plat::titleIcon(e.tid, own)) return "Nothing was found online."; // the console's own picture is right for sure
    std::vector<Found> f; std::string err = gather(e, e.name, 0, f, j); std::stable_sort(f.begin(), f.end(), [](const Found& a, const Found& b) { return a.score > b.score; }); for (auto& x : f) { if (x.score < .85f) break; if (x.pic.url == u) continue; std::string r = fetchInto(e.id, 0, x.pic.url, j); if (r.empty() || r == "Stopped.") return r; } return err.empty() ? "Nothing was found online." : err;
}
static std::string sgdb(const std::string& path, const std::string& key, Json& out, Job* j) {
    std::vector<uint8_t> b; std::string e = net::get(base("SWU_SGDB", "https://www.steamgriddb.com/api/v2") + path, b, key, j); if (!e.empty()) return e;
    out = Json::parse(std::string(b.begin(), b.end())); return out["success"].s == "true" ? "" : "The artwork service sent an answer SwitchU couldn't read.";
}
static std::string findGame(const std::string& key, const std::string& name, int& id, Job* j) {
    static std::map<std::string, int> memo; auto m = memo.find(name); if (m != memo.end()) { id = m->second; return id ? "" : "Nothing was found online."; }
    Json r; std::string e = sgdb("/search/autocomplete/" + net::enc(name), key, r, j); if (!e.empty()) return e; id = r["data"].a.empty() ? 0 : r["data"].a[0]["id"].num(); memo[name] = id; return id ? "" : "Nothing was found online.";
}
std::string search(const std::string& key, const std::string& name, int slot, std::vector<Pic>& out, Job* j) {
    int id = 0; std::string e = findGame(key, name, id, j); if (!e.empty()) return e; const char* what[] = {"grids", "heroes", "logos"}; const char* q[] = {"?dimensions=512x512,1024x1024,600x900&mimes=image/png,image/jpeg&types=static", "?mimes=image/png,image/jpeg&types=static", "?mimes=image/png&types=static"};
    Json r; e = sgdb(std::string("/") + what[slot] + "/game/" + std::to_string(id) + q[slot], key, r, j); if (!e.empty()) return e; for (auto& i : r["data"].a) if (!i["url"].s.empty()) out.push_back({i["url"].s, i["thumb"].s.empty() ? i["url"].s : i["thumb"].s}); return out.empty() ? "Nothing was found online." : "";
}
std::string fetchInto(const std::string& id, int slot, const std::string& url, Job* j) {
    std::vector<uint8_t> b; std::string e = net::get(url, b, "", j); if (!e.empty()) return e; const char* x = nullptr; auto is = [&](size_t at, const char* m) { size_t n = strlen(m); return b.size() > at + n && !memcmp(b.data() + at, m, n); };
    if (slot == 3) x = is(0, "ID3") || (b.size() > 2 && b[0] == 0xFF && (b[1] & 0xE0) == 0xE0 && (b[1] & 6)) ? "mp3" : is(0, "OggS") ? "ogg" : is(0, "RIFF") && is(8, "WAVE") ? "wav" : nullptr; else x = is(0, "\x89PNG") ? "png" : b.size() > 3 && b[0] == 0xFF && b[1] == 0xD8 ? "jpg" : is(0, "RIFF") && is(8, "WEBP") ? "webp" : nullptr;
    if (!x) return slot == 3 ? "This sound is in a format that can't be played here." : "The download wasn't a picture.";
    return setMedia(id, slot, b, x) ? "" : "The file could not be saved. Is the SD card full?";
}
// ---- iiDB, iiSU's artwork database: documented public API, each user with their own key ----
static std::string iidb(const std::string& path, const std::string& key, Json& out, Job* j, const std::string& body = "") {
    for (int turn = 0;; turn++) {
        std::vector<uint8_t> b; std::string e = net::get(base("SWU_IIDB", "https://iidb-api.iisu.network/api/v1") + path, b, "X-API-Key: " + key, j, body);
        if (e.find("busy") != std::string::npos && turn < 3) { for (int i = 0; i < 20 * (turn + 1); i++) { if (j && j->cancel) return "Stopped."; SDL_Delay(100); } continue; } // their limit is per second: wait and go on
        if (!e.empty()) return e; out = Json::parse(std::string(b.begin(), b.end())); return out.t == Json::Null ? "iiDB sent an answer SwitchU couldn't read." : "";
    }
}
static std::string quoted(const std::string& s) { std::string o = "\""; char b[8]; for (unsigned char c : s) if (c == '"' || c == '\\') { o += '\\'; o += char(c); } else if (c < 32) { snprintf(b, sizeof b, "\\u%04x", c); o += b; } else o += char(c); return o + "\""; }
static std::string consoleOf(const Entry& e) { return e.kind == Kind::Title ? "switch" : e.sys; }
static std::map<std::string, int> known; static std::mutex knownM; static bool knownRead = false;
static std::string knownFile() { return cacheDir() + "/iidb-games.txt"; }
static int recall(const std::string& id) { std::lock_guard<std::mutex> g(knownM); if (!knownRead) { knownRead = true; std::vector<uint8_t> b; if (readFile(knownFile(), b)) { std::string s(b.begin(), b.end()); for (size_t p = 0; p < s.size();) { size_t e = s.find('\n', p), t = s.find('\t', p); if (e == std::string::npos) break; if (t < e) known[s.substr(t + 1, e - t - 1)] = atoi(s.c_str() + p); p = e + 1; } } } auto i = known.find(id); return i == known.end() ? 0 : i->second; }
static void saveKnown() { std::lock_guard<std::mutex> g(knownM); std::string s; for (auto& k : known) s += std::to_string(k.second) + "\t" + k.first + "\n"; writeSafe(knownFile(), s); }
static void learn(const std::string& id, int n) { recall(id); std::lock_guard<std::mutex> g(knownM); known[id] = n; }
void iidbRemember(const std::string& id, int n) { learn(id, n); saveKnown(); }
std::string iidbCheck(const std::string& key, Job* j) { Json r; return iidb("/me/access", key, r, j); }
std::string iidbFind(const std::string& key, const Entry& e, int& id, std::vector<Match>& could, Job* j) {
    could.clear(); id = recall(e.id); if (id) return ""; Json r; std::string err; bool sys = e.kind == Kind::System;
    if (sys) err = iidb("/resolve/platforms?console_id=" + net::enc(e.sys) + "&title=" + net::enc(e.name), key, r, j);
    else { std::string q = "/resolve?title=" + net::enc(e.name) + "&max_candidates=12"; if (!consoleOf(e).empty()) q += "&preferred_console=" + net::enc(consoleOf(e)); if (e.kind == Kind::Title) q += "&identity_kind=title_id&identity_namespace=nintendo-switch.title-id&identity_value=" + net::enc(e.id.substr(2)); err = iidb(q, key, r, j); }
    if (!err.empty()) return err; id = r["match"][sys ? "platform" : "parent"]["id"].num(); if (id) { iidbRemember(e.id, id); return ""; }
    for (auto& c : r["candidates"].a) { const Json& g = sys ? c["platform"] : c; std::string y = g["year"].s, p = g["primary_platform"].s; if (g["id"].num()) could.push_back({g["id"].num(), g["name"].s, p + (p.empty() || y.empty() ? "" : ", ") + y}); }
    return could.empty() ? "iiDB doesn't know this one yet." : "";
}
std::string iidbSearch(const std::string& key, const std::string& name, std::vector<Match>& out, Job* j) {
    Json r; std::string e = iidb("/search/parents?q=" + net::enc(name) + "&limit=20", key, r, j); if (!e.empty()) return e; for (auto& c : r.t == Json::Arr ? r.a : r["results"].a) { int id = c["parent_id"].num() ? c["parent_id"].num() : c["id"].num(); std::string y = c["initial_release_year"].s, p = c["primary_platform"].s; if (id) out.push_back({id, c["name"].s, p + (p.empty() || y.empty() ? "" : ", ") + y}); } return out.empty() ? "iiDB doesn't know a game with that name yet." : "";
}
std::string iidbGallery(const std::string& key, const Entry& e, int id, int slot, std::vector<Pic>& out, Job* j) {
    bool sys = e.kind == Kind::System; static const char* game[4][2] = {{"icon", "boxart"}, {"hero", "banner"}, {"logo", nullptr}, {"soundbite", nullptr}}; static const char* con[4][2] = {{"platform_icon", nullptr}, {"platform_hero", nullptr}, {"platform_logo", nullptr}, {nullptr, nullptr}}; std::string err;
    for (auto* t : sys ? con[slot] : game[slot]) { if (!t) continue; Json r; err = iidb(std::string("/assets/") + (sys ? "platforms/" : "parents/") + std::to_string(id) + "/gallery?asset_type=" + t + "&limit=30" + (slot == 3 ? "" : "&animated=false"), key, r, j); if (!err.empty()) break;
        for (auto& i : r["items"].a) { if (i["url"].s.empty()) continue; std::string n = i["display_name"].s; int ms = i["duration_ms"].num(); if (slot == 3) n = (n.empty() ? "Sound " + std::to_string(out.size() + 1) : n) + (ms ? "  ·  " + std::to_string((ms + 500) / 1000) + " s" : ""); out.push_back({i["url"].s, i["thumbnail_url"].s.empty() ? i["url"].s : i["thumbnail_url"].s, n}); } }
    return !out.empty() ? "" : !err.empty() ? err : slot == 3 ? "iiDB has no sounds for this game yet." : "iiDB has no pictures of this kind yet.";
}
static bool gone(const std::string& e) { return e.rfind("No connection", 0) == 0 || e.find("not accepted") != std::string::npos || e.find("busy") != std::string::npos || e == "Stopped." || e.find("SD card") != std::string::npos; }
static std::string iidbFill(std::vector<Entry>& all, const std::string& key, bool replace, Job& j, Fill& f) { // 25 games per request
    std::string stop;
    for (int round = 0; round < 2; round++) { // consoles are looked up separately from games
        std::vector<Entry*> v; for (auto& e : all) if ((e.kind == Kind::System) == (round == 1)) v.push_back(&e);
        for (size_t at = 0; at < v.size() && !j.cancel; at += 25) {
            std::string body = "{\"lookups\":["; std::vector<Entry*> row;
            for (size_t i = at; i < std::min(v.size(), at + 25); i++) {
                Entry& e = *v[i]; std::string slots; auto add = [&](const char* s) { slots += (slots.empty() ? "\"" : ",\"") + std::string(s) + "\""; }; bool sys = round == 1, art = !e.cover.empty() || !e.art.empty() || !e.packIcon.empty() || e.kind == Kind::Title;
                if (!art || (replace && !sys)) { add(sys ? "platform_icon" : "icon"); if (!sys && !art) add("boxart"); } if (e.hero.empty()) add(sys ? "platform_hero" : "background"); if (e.logo.empty()) add(sys ? "platform_logo" : "logo"); if (!sys && e.clip.empty()) add("soundbite");
                if (slots.empty()) { j.done++; continue; } int id = recall(e.id); std::string who;
                if (sys) who = id ? "\"platform_id\":" + std::to_string(id) : "\"console_id\":" + quoted(e.sys); else if (id) who = "\"parent_id\":" + std::to_string(id);
                else { who = "\"title\":" + quoted(e.name); if (!consoleOf(e).empty()) who += ",\"preferred_console\":" + quoted(consoleOf(e)); if (e.kind == Kind::Title) who += ",\"identity\":{\"kind\":\"title_id\",\"namespace\":\"nintendo-switch.title-id\",\"value\":" + quoted(e.id.substr(2)) + "}"; }
                if (!sys && !consoleOf(e).empty()) who += ",\"preferred_artwork_console\":" + quoted(consoleOf(e));
                body += (row.empty() ? "{" : ",{") + who + ",\"artwork\":\"recommended\",\"slots\":[" + slots + "]}"; row.push_back(&e);
            }
            if (row.empty()) continue; j.note("Asking iiDB"); Json r; stop = iidb(round ? "/resolve/platforms/batch" : "/resolve/batch", key, r, &j, body + "]}"); if (!stop.empty()) return stop; auto& res = r["results"].a;
            for (size_t i = 0; i < row.size() && !j.cancel; i++, j.done++) {
                Entry& e = *row[i]; if (i >= res.size()) continue; auto& m = res[i]["match"]; j.note(e.name); if (m["status"].s == "needs_choice") { f.choose++; continue; } int id = m[round ? "platform" : "parent"]["id"].num(); if (!id) continue; learn(e.id, id);
                auto take = [&](int slot, std::initializer_list<const char*> types, std::string& mark) { for (auto* t : types) for (auto& p : res[i]["artwork"][t].a) { if (j.cancel) return; std::string x = fetchInto(e.id, slot, p["url"].s, &j); if (x.empty()) { f.added++; mark = "+"; return; } if (x.find("SD card") != std::string::npos || x.rfind("No connection", 0) == 0) { stop = x; return; } } };
                take(0, {"icon", "boxart", "platform_icon"}, e.cover); take(1, {"background", "platform_hero"}, e.hero); take(2, {"logo", "platform_logo"}, e.logo); take(3, {"soundbite"}, e.clip); if (!stop.empty()) { saveKnown(); return stop; }
            }
            saveKnown();
        }
    }
    return "";
}
std::string fillMissing(std::vector<Entry> all, const Accounts& a, bool replace, Job& j, Fill& f) {
    int passes = !a.iidb.empty() + !replace; j.total = (int)all.size() * std::max(1, passes); int fails = 0; const std::string& key = a.sgdb;
    if (!a.iidb.empty()) { std::string e = iidbFill(all, a.iidb, replace, j, f); if (!e.empty() && (replace || gone(e))) return e == "Stopped." ? "" : e; } if (replace) return "";
    for (auto& e : all) { // whatever is still missing: libretro box art, then SteamGridDB
        if (j.cancel) break; j.note(e.name); std::string err; bool cover = e.kind == Kind::Rom && e.art.empty() && e.cover.empty();
        if (e.kind == Kind::Title) for (int s = 0; s < 2 && !j.cancel; s++) if ((s ? e.hero : e.cover).empty()) { err = fetchInto(e.id, s, hdUrl(e, s), &j); if (err.empty()) { f.added++; (s ? e.hero : e.cover) = "+"; } else if (err.rfind("No connection", 0) == 0) break; }
        if (cover) { err = autoCover(e, &j); if (err.empty()) { f.added++; cover = false; } }
        if (!key.empty() && e.kind != Kind::System) for (int s = 0; s < 3 && !j.cancel; s++) {
            if ((s == 0 && !cover) || (s == 1 && !e.hero.empty()) || (s == 2 && !e.logo.empty())) continue; std::vector<Pic> p; err = search(key, e.name, s, p, &j); if (err.empty()) err = fetchInto(e.id, s, p[0].url, &j); if (err.empty()) f.added++; if (err.find("not accepted") != std::string::npos) return err;
        }
        if (err.rfind("No connection", 0) == 0) { if (++fails >= 3) return err; } else fails = 0; j.done++;
    }
    return "";
}
// ---- RetroAchievements ----
static std::string ra(const Accounts& a, const std::string& page, const std::string& q, std::string& body, Job* j) {
    if (a.raUser.empty() || a.raKey.empty()) return "Add your RetroAchievements account first."; std::vector<uint8_t> b;
    std::string e = net::get(base("SWU_RA", "https://retroachievements.org/API") + "/" + page + "?y=" + net::enc(a.raKey) + "&u=" + net::enc(a.raUser) + q, b, "", j); body.assign(b.begin(), b.end()); return e;
}
static bool readProgress(const std::string& body, std::vector<RaGame>& out, int& total) {
    Json r = Json::parse(body); if (r["Results"].t != Json::Arr) return false; total = r["Total"].num();
    for (auto& i : r["Results"].a) { RaGame g; g.id = i["GameID"].num(); g.console = i["ConsoleID"].num(); g.title = i["Title"].s; g.icon = i["ImageIcon"].s; g.system = i["ConsoleName"].s; g.total = i["MaxPossible"].num(); g.got = i["NumAwarded"].num(); g.date = i["MostRecentAwardedDate"].s; if (g.id && g.total) out.push_back(g); } return true;
}
static void newest(std::vector<RaGame>& v) { std::stable_sort(v.begin(), v.end(), [](const RaGame& a, const RaGame& b) { return a.date > b.date; }); }
std::string raProgress(const Accounts& a, std::vector<RaGame>& out, Job* j) {
    out.clear(); int total = 1; for (int o = 0; o < total && o < 5000; o += 500) { std::string b, e = ra(a, "API_GetUserCompletionProgress.php", "&c=500&o=" + std::to_string(o), b, j); if (!e.empty()) return e; if (!readProgress(b, out, total)) return "RetroAchievements sent an answer SwitchU couldn't read."; if (!o) writeSafe(cacheDir() + "/ra-progress.json", b); }
    newest(out); return "";
}
bool raCached(std::vector<RaGame>& out) { std::vector<uint8_t> b; int t; if (!readFile(cacheDir() + "/ra-progress.json", b)) return false; bool ok = readProgress(std::string(b.begin(), b.end()), out, t); newest(out); return ok; }
std::string raItems(const Accounts& a, int game, RaGame& g, std::vector<RaItem>& out, Job* j) {
    std::string b, e = ra(a, "API_GetGameInfoAndUserProgress.php", "&g=" + std::to_string(game), b, j); if (!e.empty()) return e; Json r = Json::parse(b); if (r["ID"].num() == 0) return "This game isn't on RetroAchievements.";
    g.id = game; g.title = r["Title"].s; g.icon = r["ImageIcon"].s; g.system = r["ConsoleName"].s; g.total = r["NumAchievements"].num(); g.got = r["NumAwardedToUser"].num(); std::vector<std::pair<int, RaItem>> v;
    for (auto& p : r["Achievements"].o) { auto& i = p.second; RaItem x; x.title = i["Title"].s; x.desc = i["Description"].s; x.badge = i["BadgeName"].s; x.points = i["Points"].num(); x.date = i["DateEarned"].s; if (x.date.empty()) x.date = i["DateEarnedHardcore"].s; x.earned = !x.date.empty(); v.push_back({i["DisplayOrder"].num(), x}); }
    std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second.earned != b.second.earned ? a.second.earned : a.first < b.first; }); for (auto& p : v) out.push_back(p.second); return "";
}
static std::string md5(const uint8_t* d, size_t n) {
    static const uint32_t r[] = {7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21}; static uint32_t K[64]; if (!K[0]) for (int i = 0; i < 64; i++) K[i] = uint32_t(std::fabs(std::sin(double(i + 1))) * 4294967296.0);
    uint32_t h[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476}; auto block = [&](const uint8_t* p) { uint32_t w[16], a = h[0], b = h[1], c = h[2], e = h[3]; memcpy(w, p, 64); for (int i = 0; i < 64; i++) { uint32_t f; int g; if (i < 16) { f = (b & c) | (~b & e); g = i; } else if (i < 32) { f = (e & b) | (~e & c); g = (5 * i + 1) % 16; } else if (i < 48) { f = b ^ c ^ e; g = (3 * i + 5) % 16; } else { f = c ^ (b | ~e); g = 7 * i % 16; } uint32_t t = e; e = c; c = b; uint32_t x = a + f + K[i] + w[g], s = r[i / 16 * 4 + i % 4]; b += x << s | x >> (32 - s); a = t; } h[0] += a; h[1] += b; h[2] += c; h[3] += e; };
    size_t i = 0; for (; i + 64 <= n; i += 64) block(d + i); uint8_t t[128] = {}; size_t m = n - i; if (m) memcpy(t, d + i, m); t[m] = 0x80; size_t z = m < 56 ? 64 : 128; uint64_t bits = uint64_t(n) * 8; memcpy(t + z - 8, &bits, 8); block(t); if (z == 128) block(t + 64);
    char o[33]; for (int k = 0; k < 16; k++) snprintf(o + k * 2, 3, "%02x", ((uint8_t*)h)[k]); return o;
}
static std::string plain(const std::string& s) { std::string o, low; int d = 0; for (unsigned char c : s) { if (c == '(' || c == '[') d++; else if ((c == ')' || c == ']') && d) d--; else if (!d) low += char(tolower(c)); } if (low.size() > 5 && low.rfind("the ", 0) == 0) low = low.substr(4); size_t p = low.find(", the"); if (p != std::string::npos) low.erase(p, 5); for (unsigned char c : low) if (isalnum(c) || c >= 0x80) o += c; return o; }
std::string raMatch(const Accounts& a, const Entry& e, int& game, Job* j) {
    auto* n = netOf(e.sys); if (!n || !n->ra) return "This system isn't on RetroAchievements."; std::string f = cacheDir() + "/ra-list-" + std::to_string(n->ra) + ".json"; std::vector<uint8_t> b; std::string s;
    if (readFile(f, b)) s.assign(b.begin(), b.end()); else { if (j) j->note("Getting the list of games"); std::string err = ra(a, "API_GetGameList.php", "&f=1&h=1&i=" + std::to_string(n->ra), s, j); if (!err.empty()) return err; }
    Json l = Json::parse(s); if (l.t != Json::Arr) return "RetroAchievements sent an answer SwitchU couldn't read."; if (b.empty()) writeSafe(f, s);
    std::string hash, sys = e.sys; std::vector<uint8_t> rom; std::string x = e.path.substr(e.path.rfind('.') + 1); for (auto& c : x) c = tolower(c);
    if (std::string(" nes snes gb gbc gba mastersystem megadrive gamegear ").find(" " + sys + " ") != std::string::npos && x != "zip" && x != "7z" && readFile(plat::sd() + e.path, rom)) { size_t skip = sys == "nes" && rom.size() > 16 && !memcmp(rom.data(), "NES\x1a", 4) ? 16 : sys == "snes" && rom.size() % 1024 == 512 ? 512 : 0; hash = md5(rom.data() + skip, rom.size() - skip); }
    std::string want = plain(e.name), file = plain(stem(e.path)); int byName = 0;
    for (auto& g : l.a) { if (!hash.empty()) for (auto& h : g["Hashes"].a) if (h.s == hash) { game = g["ID"].num(); return ""; } std::string t = plain(g["Title"].s); if (!byName && (t == want || t == file)) byName = g["ID"].num(); }
    if (byName) { game = byName; return ""; } return "This game wasn't found on RetroAchievements.";
}
}
