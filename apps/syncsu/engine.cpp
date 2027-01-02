#ifdef _WIN32
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0601 // for WSAPoll
#endif
#include "engine.hpp"
#include "guard.hpp"
#include "library.hpp"
#include "net.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <ctime>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define CLOSE closesocket
#define POLL WSAPoll
typedef WSAPOLLFD PollFd; static int lastError() { return WSAGetLastError(); } static bool later(int e) { return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS; } static void free_(int s) { u_long on = 1; ioctlsocket(s, FIONBIO, &on); }
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#define CLOSE ::close
#define POLL ::poll
typedef pollfd PollFd; static int lastError() { return errno; } static bool later(int e) { return e == EAGAIN || e == EWOULDBLOCK || e == EINPROGRESS; } static void free_(int s) { fcntl(s, F_SETFL, O_NONBLOCK); }
#endif
static const int64_t kOpen = 12ll << 20; static const size_t kOut = 2 << 20; // bytes asked of one device at a time; bytes waiting to leave
static std::string hide(const std::string& s) { std::string o; char b[4]; for (unsigned char c : s) if (c < 32 || c == '%' || c == '|') { snprintf(b, sizeof b, "%%%02X", c); o += b; } else o += char(c); return o; }
static std::string seek(const std::string& s) { std::string o; for (size_t i = 0; i < s.size(); i++) if (s[i] == '%' && i + 2 < s.size()) { o += char(strtol(s.substr(i + 1, 2).c_str(), nullptr, 16)); i += 2; } else o += s[i]; return o; }
static std::vector<std::string> cut(const std::string& s, char c) { std::vector<std::string> v; size_t a = 0; while (a <= s.size()) { size_t b = std::min(s.size(), s.find(c, a)); v.push_back(s.substr(a, b - a)); a = b + 1; } return v; }
static std::string dotted(const sockaddr_in& a) { uint32_t i = ntohl(a.sin_addr.s_addr); return std::to_string(i >> 24) + "." + std::to_string(i >> 16 & 255) + "." + std::to_string(i >> 8 & 255) + "." + std::to_string(i & 255); }
static bool numeric(const std::string& h, uint32_t& ip) { unsigned a, b, c, d; char x; if (sscanf(h.c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &x) != 4 || a > 255 || b > 255 || c > 255 || d > 255) return false; ip = a << 24 | b << 16 | c << 8 | d; return true; }
std::string Engine::clean(const std::string& in, std::string& host, int& port) { // tcp://host:22000 from whatever was typed
    std::string s; for (char c : in) if ((unsigned char)c > 32) s += c; size_t p = s.find("://"); if (p != std::string::npos) { std::string k = s.substr(0, p); if (k != "tcp" && k != "tcp4" && k != "http" && k != "https") return ""; s = s.substr(p + 3); } s = s.substr(0, s.find_first_of("/?#")); port = 22000; p = s.rfind(':'); if (p != std::string::npos) { int n = atoi(s.c_str() + p + 1); if (n < 1 || n > 65535) return ""; port = n; s = s.substr(0, p); } // a web address of Syncthing: its page has another port
    for (char c : s) if (!isalnum((unsigned char)c) && c != '.' && c != '-' && c != '_') return ""; if (s.empty() || s.size() > 250) return ""; if (port == 8384) port = 22000; host = s; return "tcp://" + host + ":" + std::to_string(port);
}
std::string Engine::make() { uint8_t r[10]; sec::random(r, 10); std::string o; for (int i = 0; i < 10; i++) { if (i == 5) o += '-'; o += "abcdefghijkmnopqrstuvwxyz2345679"[r[i] & 31]; } return o; }
static std::string plainSize(int64_t b) { char s[40]; if (b < 1000000) snprintf(s, sizeof s, "%d KB", int((b + 999) / 1000)); else if (b < 1000000000) snprintf(s, sizeof s, "%.1f MB", b / 1e6); else snprintf(s, sizeof s, "%.2f GB", b / 1e9); return s; }
// ---- what is kept on the card, in two places ----
void Engine::say(const std::string& s) { note("sync: " + s); events.push_front(s); if (events.size() > 60) events.pop_back(); }
bool Engine::save() {
    std::string s = "syncSU settings 1\nname=" + hide(name) + "\n"; for (auto& d : devices) { std::string a; for (auto& x : d.addr) a += (a.empty() ? "" : " ") + x; s += "device=" + sec::text(d.id) + "|" + hide(d.name) + "|" + a + "|" + (d.named ? "1" : "0") + "\n"; } for (auto& f : shares) { std::string w; for (auto& x : f.with) w += (w.empty() ? "" : " ") + sec::text(x); s += "folder=" + hide(f.id) + "|" + hide(f.label) + "|" + hide(f.path) + "|" + std::to_string(f.mode) + "|" + (f.paused ? "1" : "0") + "|" + w + "\n"; } for (auto& d : declined) s += "declined=" + hide(d) + "\n"; s += "end\n";
    bool ok = writeSafe(store + "/settings.txt", s); std::string k = card + "/backup/syncsu/.keep"; makeDirs(k); writeSafe(k + "/settings.txt", s); if (!ok) trouble = "The SD card can't be written."; change++; return ok;
}
bool Engine::load() {
    const std::string k = card + "/backup/syncsu/.keep"; std::vector<uint8_t> b; makeDirs(store); bool got = (readFile(store + "/identity", b) && sec::load(b, who)) || (readFile(k + "/identity", b) && sec::load(b, who)); if (!got) { who = sec::make(); if (!who.good()) { why = "This console could not get a name for itself."; return false; } }
    auto f = sec::save(who); makeDirs(k); for (auto& p : {store + "/identity", k + "/identity"}) if (!readFile(p, b) || b != f) { if (!writeFile(p, f) && p[0] && p == store + "/identity") { why = "The SD card can't be written."; return false; } }
    std::string s; for (auto& p : {store + "/settings.txt", k + "/settings.txt"}) { if (!readFile(p, b)) continue; s.assign(b.begin(), b.end()); if (s.rfind("syncSU settings 1\n", 0) == 0 && s.size() > 4 && s.compare(s.size() - 4, 4, "end\n") == 0) break; s.clear(); }
    for (auto& l : cut(s, '\n')) { size_t e = l.find('='); if (e == std::string::npos) continue; std::string a = l.substr(0, e); auto v = cut(l.substr(e + 1), '|'); if (a == "name") name = seek(v[0]); if (a == "declined") declined.insert(seek(v[0])); if (a == "device" && v.size() >= 4) { Device d; if (!sec::parse(v[0], d.id)) continue; d.name = seek(v[1]); for (auto& x : cut(v[2], ' ')) if (!x.empty()) d.addr.push_back(x); d.named = v[3] == "1"; devices.push_back(d); }
        if (a == "folder" && v.size() >= 6) { Share f2; f2.id = seek(v[0]); f2.label = seek(v[1]); f2.path = seek(v[2]); f2.mode = std::clamp(atoi(v[3].c_str()), 0, 2); f2.paused = v[4] == "1"; for (auto& x : cut(v[5], ' ')) { sec::Id i; if (sec::parse(x, i)) f2.with.push_back(i); } shares.push_back(f2); } } return true;
}
Device* Engine::device(const sec::Id& id) { for (auto& d : devices) if (d.id == id) return &d; return nullptr; } Share* Engine::shareOf(const std::string& id) { for (auto& s : shares) if (s.id == id) return &s; return nullptr; }
Engine::Link* Engine::up(const sec::Id& id) { for (auto& l : links) if (l.at == Up && l.id == id) return &l; return nullptr; }
void Engine::grow(const Share& s, bool fresh) { auto t = std::make_unique<Tree>(card, s.path, store, s.id, who.id); t->label = s.label; t->mode = Tree::Mode(s.mode); t->say = [this](const std::string& x) { say(x); }; std::string e = t->open(fresh); if (!e.empty()) { say(s.label + ": " + e); trouble = s.label + ": " + e; if (fresh) return; } trees[s.id] = std::move(t); }
bool Engine::begin(const std::string& c, const std::string& s) {
    card = c; store = s; if (!load()) return false; if (!sec::start(who)) { why = "The protected connection could not be prepared."; return false; }
#ifdef _WIN32
    WSADATA d; WSAStartup(MAKEWORD(2, 2), &d);
#endif
    sec::random(&instance, 8); instance &= 0x7FFFFFFFFFFFFFFFll; Tree::recover(store, [this](const std::string& x) { say(x); }); for (auto& f : shares) grow(f, false); stop = false; halt.cancel = false; paint(); finder = SDL_CreateThreadWithStackSize(runFinder, "find", 512 * 1024, this); if (!alone) { th = SDL_CreateThreadWithStackSize(run, "sync", 2 * 1024 * 1024, this); if (!th) { why = "There is not enough memory."; end(); return false; } } return true;
}
void Engine::end() { stop = true; halt.cancel = true; if (th) SDL_WaitThread(th, nullptr); th = nullptr; if (finder) SDL_WaitThread(finder, nullptr); finder = nullptr; for (auto& l : links) { if (l.at == Up) { l.out.erase(0, l.sent); l.sent = 0; if (l.out.empty()) l.out = bep::bye("closed"); if (l.line) l.line->write((const uint8_t*)l.out.data(), (int)std::min<size_t>(l.out.size(), 16384)); } l.line.reset(); CLOSE(l.fd); } links.clear(); closePorts(); trees.clear(); sec::stop(); }
int Engine::run(void* p) { plat::backgroundThread(); auto* e = (Engine*)p; while (!e->stop) { try { e->work(50); } catch (const std::bad_alloc&) { e->say("There is not enough memory. Start syncSU over a game to give it more"); for (auto& l : e->links) e->shut(l, "no memory"); SDL_Delay(2000); } } return 0; }
// ---- questions that take a while: names of servers, and where a device is in the world ----
int Engine::runFinder(void* p) {
    plat::backgroundThread(); auto* e = (Engine*)p; while (!e->stop) {
        Find f; { std::lock_guard<std::mutex> g(e->fm); if (!e->finds.empty()) { f = e->finds.front(); e->finds.pop_front(); } } if (f.what.empty()) { SDL_Delay(100); continue; } Got r; r.id = f.id; r.probe = f.probe; r.from = f.what; std::vector<std::string> names;
        if (f.dns) names.push_back(f.what); else { std::vector<uint8_t> b; if (net::get(f.what, b, "", &e->halt).empty()) { std::string s(b.begin(), b.end()); for (size_t a = 0; (a = s.find("\"tcp", a)) != std::string::npos;) { size_t z = s.find('"', a + 1); if (z == std::string::npos) break; names.push_back(s.substr(a + 1, z - a - 1)); a = z; } } }
        for (auto& n : names) { std::string h; int port; if (n.find('[') != std::string::npos || clean(n, h, port).empty()) continue; uint32_t ip; if (numeric(h, ip)) { r.addr.push_back(n); continue; } addrinfo k{}, *v = nullptr; k.ai_family = AF_INET; k.ai_socktype = SOCK_STREAM; if (getaddrinfo(h.c_str(), nullptr, &k, &v) == 0) { for (auto* i = v; i; i = i->ai_next) if (i->ai_family == AF_INET) r.addr.push_back("tcp://" + dotted(*(sockaddr_in*)i->ai_addr) + ":" + std::to_string(port)); freeaddrinfo(v); } }
        std::lock_guard<std::mutex> g(e->fm); e->gots.push_back(r); } return 0;
}
// ---- orders ----
void Engine::order(std::function<void()> f) { std::lock_guard<std::mutex> g(m); orders.push_back(std::move(f)); }
void Engine::rename(const std::string& n) { order([=] { name = n.substr(0, 60); save(); for (auto& l : links) if (l.at == Up) shut(l, "new name"); }); }
void Engine::add(const sec::Id& id, const std::string& n, const std::string& a) { order([=] { if (id == who.id) return; Device* d = device(id); if (!d) { devices.push_back({}); d = &devices.back(); d->id = id; auto s = spots.find(id); d->name = !n.empty() ? n : s != spots.end() && !s->second.name.empty() ? s->second.name : "Device " + sec::brief(id); say(d->name + " added"); } std::string h; int p; std::string c = a.empty() ? "" : clean(a, h, p); if (!c.empty() && std::find(d->addr.begin(), d->addr.end(), c) == d->addr.end()) d->addr.push_back(c); plans[id] = Plan(); save(); }); }
void Engine::remove(const sec::Id& id) { order([=] { drop(id, "removed"); for (auto& s : shares) { auto i = std::find(s.with.begin(), s.with.end(), id); if (i == s.with.end()) continue; s.with.erase(i); if (trees.count(s.id)) trees[s.id]->forget(id); } devices.erase(std::remove_if(devices.begin(), devices.end(), [&](const Device& d) { return d.id == id; }), devices.end()); plans.erase(id); spots.erase(id); offers.erase(std::remove_if(offers.begin(), offers.end(), [&](const View::Offer& o) { return o.from == id; }), offers.end()); save(); }); }
void Engine::call(const sec::Id& id, const std::string& n) { order([=] { if (Device* d = device(id)) { d->name = n.substr(0, 60); d->named = true; save(); } }); }
void Engine::address(const sec::Id& id, const std::string& a) { order([=] { if (Device* d = device(id)) { d->addr.clear(); std::string h; int p; for (auto& x : cut(a, ' ')) { std::string c = x.empty() ? "" : clean(x, h, p); if (!c.empty()) d->addr.push_back(c); } plans[id] = Plan(); save(); } }); }
void Engine::probe(const std::string& a) { order([=] { std::string h; int p; std::string c = clean(a, h, p); uint32_t n; if (c.empty()) { say("“" + a + "” is not an address"); return; } if (numeric(h, n)) dial(c, nullptr, true); else { std::lock_guard<std::mutex> g(fm); Find f; f.what = c; f.dns = f.probe = true; finds.push_back(f); } }); }
void Engine::sweep() { order([=] { uint32_t me; if (!numeric(ip, me)) return; sweepList.clear(); for (uint32_t i = 1; i < 255; i++) if (i != (me & 255)) { uint32_t a = (me & 0xFFFFFF00) | i; sockaddr_in s{}; s.sin_addr.s_addr = htonl(a); sweepList.push_back("tcp://" + dotted(s) + ":22000"); } swept = 0; }); }
void Engine::share(const Share& s) { order([=] { Share* o = shareOf(s.id); if (o) { for (auto& w : s.with) if (std::find(o->with.begin(), o->with.end(), w) == o->with.end()) o->with.push_back(w); } else { shares.push_back(s); grow(s, true); if (!trees.count(s.id)) { shares.pop_back(); return; } say("“" + s.label + "” is shared now: " + s.path); } for (auto& w : s.with) declined.erase(sec::text(w) + " " + s.id); offers.erase(std::remove_if(offers.begin(), offers.end(), [&](const View::Offer& x) { return x.id == s.id; }), offers.end()); save(); retell(s.id); }); }
void Engine::unshare(const std::string& id) { order([=] { Share* s = shareOf(id); if (!s) return; auto with = s->with; say("“" + s->label + "” is not shared any more. Its files stay"); for (auto& w : with) declined.insert(sec::text(w) + " " + id); trees.erase(id); shares.erase(shares.begin() + (s - &shares[0])); save(); for (auto& w : with) drop(w, "folders changed"); }); }
void Engine::members(const std::string& id, const std::vector<sec::Id>& v) { order([=] { Share* s = shareOf(id); if (!s) return; std::vector<sec::Id> gone; for (auto& w : s->with) if (std::find(v.begin(), v.end(), w) == v.end()) gone.push_back(w); s->with = v; for (auto& g : gone) { if (trees.count(id)) trees[id]->forget(g); drop(g, "folders changed"); } save(); retell(id); }); }
void Engine::mode(const std::string& id, int k) { order([=] { Share* s = shareOf(id); if (!s || !trees.count(id) || (k != Tree::Send && !guard::put(s->path))) return; s->mode = k; trees[id]->change(Tree::Mode(k)); save(); retell(id); }); }
void Engine::pause(const std::string& id, bool on) { order([=] { Share* s = shareOf(id); if (!s) return; s->paused = on; if (trees.count(id)) { for (auto& w : s->with) { trees[id]->leave(w); drop(w, "folders changed"); } if (!on) trees[id]->look(); } save(); }); }
void Engine::look(const std::string& id) { order([=] { for (auto& t : trees) if (id.empty() || t.first == id) t.second->look(); for (auto& p : plans) p.second.next = 0; nextCry = 0; }); }
void Engine::decide(const std::string& id, bool all) { order([=] { Share* s = shareOf(id); auto t = trees.find(id); if (!s || t == trees.end()) return; bool back = !(all && t->second->trouble == Tree::Doubt); t->second->decide(all); if (back) for (auto& w : s->with) drop(w, "starting over"); }); }
void Engine::again(const std::string& id) { order([=] { if (trees.count(id)) trees[id]->fetchAgain(); }); }
void Engine::decline(const sec::Id& from, const std::string& id) { order([=] { declined.insert(sec::text(from) + " " + id); offers.erase(std::remove_if(offers.begin(), offers.end(), [&](const View::Offer& o) { return o.from == from && o.id == id; }), offers.end()); save(); }); }
void Engine::refuse(const sec::Id& id) { order([=] { auto s = spots.find(id); if (s != spots.end()) s->second.asks = false; declined.insert(sec::text(id)); save(); }); }
// ---- ports and finding each other ----
void Engine::closePorts() { if (fdTcp >= 0) CLOSE(fdTcp); if (fdUdp >= 0) CLOSE(fdUdp); fdTcp = fdUdp = -1; }
bool Engine::openPorts() {
    closePorts(); int on = 1; fdTcp = (int)socket(AF_INET, SOCK_STREAM, 0); if (fdTcp < 0) return false; sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); bool ok = false;
#ifndef _WIN32
    setsockopt(fdTcp, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof on);
#endif
    for (int i = 0; i < 4 && !ok; i++) { a.sin_port = htons(uint16_t(port + i)); ok = bind(fdTcp, (sockaddr*)&a, sizeof a) == 0; if (ok) port += i; } if (!ok || listen(fdTcp, 8) != 0) { CLOSE(fdTcp); fdTcp = -1; } else free_(fdTcp);
    fdUdp = (int)socket(AF_INET, SOCK_DGRAM, 0); if (fdUdp >= 0) { setsockopt(fdUdp, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof on);
#ifdef SO_REUSEPORT
        setsockopt(fdUdp, SOL_SOCKET, SO_REUSEPORT, (const char*)&on, sizeof on);
#endif
        setsockopt(fdUdp, SOL_SOCKET, SO_BROADCAST, (const char*)&on, sizeof on); a.sin_port = htons(uint16_t(lan)); if (bind(fdUdp, (sockaddr*)&a, sizeof a) != 0) { CLOSE(fdUdp); fdUdp = -1; } else free_(fdUdp); } nextCry = 0; return fdTcp >= 0;
}
void Engine::cry(const std::string& to) { // "here I am"
    if (fdUdp < 0) return; std::string b = bep::announce(who.id, {"tcp://0.0.0.0:" + std::to_string(port)}, instance); std::vector<uint32_t> v; uint32_t n; if (!to.empty()) { if (numeric(to, n)) v.push_back(n); } else { v.push_back(0xFFFFFFFF); if (numeric(ip, n) && (n >> 24) != 127) v.push_back(n | 255); } for (uint32_t x : v) { sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(uint16_t(lan)); a.sin_addr.s_addr = htonl(x); sendto(fdUdp, b.data(), (int)b.size(), 0, (sockaddr*)&a, sizeof a); }
}
void Engine::hear() {
    char b[4096]; for (int k = 0; k < 20; k++) { sockaddr_in f{}; socklen_t n = sizeof f; int r = (int)recvfrom(fdUdp, b, sizeof b, 0, (sockaddr*)&f, &n); if (r <= 0) return; sec::Id id; std::vector<std::string> a; int64_t inst = 0; if (!bep::heard(b, (size_t)r, id, a, inst) || id == who.id) continue; std::string from = dotted(f); std::vector<std::string> good;
        for (auto& x : a) { if (x.rfind("tcp", 0) != 0) continue; size_t p = x.rfind(':'); int port_ = p == std::string::npos ? 0 : atoi(x.c_str() + p + 1); if (port_ < 1 || port_ > 65535) continue; size_t h = x.find("://"); std::string host = h == std::string::npos ? "" : x.substr(h + 3, p - h - 3); uint32_t n4; if (host.empty() || host == "0.0.0.0" || host == "[::]") host = from; if (!numeric(host, n4)) continue; std::string y = "tcp://" + host + ":" + std::to_string(port_); if (std::find(good.begin(), good.end(), y) == good.end()) good.push_back(y); } if (good.empty()) continue;
        bool first = !spots.count(id) || ms() - spots[id].when > 90000; Spot& s = spots[id]; s.addr = good; s.when = ms(); s.shown = true; if (first) { cry(from); change++; if (device(id)) plans[id].next = 0; } }
}
// ---- connections ----
Engine::Link* Engine::dial(const std::string& addr, const sec::Id* aim, bool probe) {
    std::string h; int p; if (clean(addr, h, p).empty()) return nullptr; uint32_t n; if (!numeric(h, n)) return nullptr; for (auto& l : links) if (l.addr == h + ":" + std::to_string(p) && l.at != Gone && l.mine && l.probe == probe) return nullptr; int s = (int)socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return nullptr; free_(s); int on = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&on, sizeof on); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(uint16_t(p)); a.sin_addr.s_addr = htonl(n); if (connect(s, (sockaddr*)&a, sizeof a) != 0 && !later(lastError())) { CLOSE(s); return nullptr; }
    links.emplace_back(); Link& l = links.back(); l.fd = s; l.mine = true; l.probe = probe; l.addr = h + ":" + std::to_string(p); l.since = l.rx = l.tx = ms(); if (aim) { l.aimed = true; l.aim = *aim; } return &l;
}
void Engine::accept() { for (int k = 0; k < 8; k++) { sockaddr_in f{}; socklen_t n = sizeof f; int s = (int)::accept(fdTcp, (sockaddr*)&f, &n); if (s < 0) return; if (links.size() > 60) { CLOSE(s); continue; } free_(s); int on = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&on, sizeof on); links.emplace_back(); Link& l = links.back(); l.fd = s; l.addr = dotted(f); l.since = l.rx = l.tx = ms(); l.line = std::make_unique<sec::Line>(s, true); l.at = Shaking; } }
void Engine::shut(Link& l, const std::string& why_) {
    if (l.at == Gone) return; bool was = l.at == Up; l.at = Gone; if (l.known && was && !l.cluster && l.heard) { Plan& p = plans[l.id]; if (!p.waits) change++; p.waits = true; } if (was) { bool other = false; for (auto& o : links) other |= &o != &l && o.at == Up && o.id == l.id; if (!other) for (auto& t : trees) { if (l.cluster) t.second->leave(l.id); t.second->dropped(l.id); } if (l.cluster) { Device* d = device(l.id); say((d ? d->name : "A device") + " is not connected any more" + (why_.empty() || why_ == "closed" ? "" : ": " + why_)); } change++; Plan& p = plans[l.id]; p.next = ms() + 1500 + instance % 1500; }
    else if (l.aimed && !why_.empty()) plans[l.aim].last = why_; }
void Engine::drop(const sec::Id& id, const std::string& w) { for (auto& l : links) if (l.at == Up && l.id == id) { send(l, bep::bye(w)); drive(l, false, true); shut(l, w); } }
void Engine::send(Link& l, const std::string& b) { if (l.sent > 1 << 20) { l.out.erase(0, l.sent); l.sent = 0; } l.out += b; l.tx = ms(); }
void Engine::hello(Link& l) { // the protected connection stands: who is it?
    if (!l.line->peer(l.id)) { shut(l, "no certificate"); return; } if (l.id == who.id) { shut(l, ""); return; } if (l.aimed && l.id != l.aim) { shut(l, "Another device answers at " + l.addr); return; } l.known = device(l.id) != nullptr;
    if (l.probe) { Spot& s = spots[l.id]; if (std::find(s.addr.begin(), s.addr.end(), "tcp://" + l.addr) == s.addr.end()) s.addr.push_back("tcp://" + l.addr); s.when = ms(); s.shown = true; change++; shut(l, ""); return; } if (l.known && up(l.id)) { shut(l, ""); return; } if (!l.known && declined.count(sec::text(l.id))) { shut(l, ""); return; } l.at = Hello; bep::Hello h; h.device = name; h.client = "syncSU"; h.version = "v1.0.0"; h.time = (int64_t)time(nullptr) * 1000000000 + int64_t(ms() % 1000000); send(l, bep::put(h)); }
void Engine::meet(Link& l) {
    l.heard = true; if (!l.known) { Spot& s = spots[l.id]; if (!l.he.device.empty()) s.name = l.he.device; s.when = ms(); if (l.mine) { if (std::find(s.addr.begin(), s.addr.end(), "tcp://" + l.addr) == s.addr.end()) s.addr.push_back("tcp://" + l.addr); } else if (!s.asks) { s.asks = true; say((s.name.empty() ? "A device" : s.name) + " wants to connect"); } s.shown = true; change++; l.want = true; l.since = ms(); return; }
    if (up(l.id)) { shut(l, ""); return; } l.at = Up; Device* d = device(l.id); if (!d->named && !l.he.device.empty() && d->name != l.he.device) { d->name = l.he.device; save(); } cluster(l); change++; }
void Engine::cluster(Link& l) { // which folders both share, and how much of each other's lists is known
    bep::Cluster c; for (auto& s : shares) { auto t = trees.find(s.id); if (t == trees.end() || std::find(s.with.begin(), s.with.end(), l.id) == s.with.end()) continue; t->second->flush(); bep::Folder f; f.id = s.id; f.label = s.label; f.type = s.mode; f.stop = s.paused; bep::Member me; me.id = who.id; me.name = name; me.index = t->second->index; me.seq = t->second->seq; f.with.push_back(me); for (auto& w : s.with) { bep::Member o; o.id = w; if (Device* d = device(w)) o.name = d->name; if (const Tree::Other* x = t->second->other(w)) { o.index = x->index; o.seq = x->last; } f.with.push_back(o); } c.folders.push_back(f); } send(l, bep::put(c)); }
bool Engine::join(Link& l, const bep::Folder& f) { // a folder that both share: from where its list goes on
    Share* s = shareOf(f.id); auto t = trees.find(f.id); if (!s || t == trees.end() || std::find(s->with.begin(), s->with.end(), l.id) == s->with.end()) return false; const bep::Member *me = nullptr, *he = nullptr; for (auto& x : f.with) { if (x.id == who.id) me = &x; if (x.id == l.id) he = &x; } if (!me || !he || me->secret || he->secret || f.stop || s->paused) return false;
    if (!he->index) t->second->setIndex(l.id, 0); else t->second->setIndex(l.id, he->index); t->second->meet(l.id); Told k; if (me->index == t->second->index && me->seq > 0 && me->seq <= t->second->seq) { k.seq = me->seq; k.first = false; } l.told[f.id] = k; return true;
}
void Engine::retell(const std::string& id) { Share* s = shareOf(id); if (s) for (auto& w : s->with) if (Link* l = up(w)) { cluster(*l); if (l->cluster && !l->told.count(id)) for (auto& f : l->theirs) if (f.id == id) join(*l, f); } change++; } // the other side said already that it has this folder, and does not say it again
void Engine::offersOf(Link& l) {
    offers.erase(std::remove_if(offers.begin(), offers.end(), [&](const View::Offer& o) { return o.from == l.id; }), offers.end()); for (auto& f : l.theirs) { Share* s = shareOf(f.id); if (s && std::find(s->with.begin(), s->with.end(), l.id) != s->with.end()) continue; if (declined.count(sec::text(l.id) + " " + f.id)) continue; View::Offer o; o.from = l.id; Device* d = device(l.id); o.name = d ? d->name : ""; o.id = f.id; o.label = f.label.empty() ? f.id : f.label; for (auto& x : f.with) o.secret |= x.secret && x.id == who.id; offers.push_back(o); say(o.name + " offers the folder “" + o.label + "”"); } change++; }
void Engine::message(Link& l, int type, std::string& b) {
    if (type != bep::TCluster && type != bep::TClose && !l.cluster) { shut(l, "it spoke before its turn"); return; }
    if (type == bep::TCluster) { bep::Cluster c; if (!bep::get(b, c)) { shut(l, "a message without sense"); return; } if (c.secondary) return; bool first = !l.cluster; l.cluster = true; plans[l.id].waits = false; plans[l.id].tries = 0; l.theirs = c.folders; if (first) { Device* d = device(l.id); say((d ? d->name : "A device") + " is connected"); } std::set<std::string> on;
        for (auto& f : c.folders) if (join(l, f)) on.insert(f.id);
        for (auto& t : trees) if (!on.count(t.first) && t.second->knows(l.id)) t.second->leave(l.id); for (auto i = l.told.begin(); i != l.told.end();) if (!on.count(i->first)) i = l.told.erase(i); else ++i; offersOf(l); return; }
    if (type == bep::TIndex || type == bep::TUpdate) { bep::Index x; if (!bep::get(b, x)) { shut(l, "a list without sense"); return; } if (l.told.count(x.folder) && trees.count(x.folder)) trees[x.folder]->take(l.id, x, type == bep::TUpdate); return; }
    if (type == bep::TRequest) { bep::Request r; if (!bep::get(b, r) || l.todo.size() > 20000) { shut(l, "a request without sense"); return; } l.todo.push_back(r); return; }
    if (type == bep::TResponse) { bep::Response r; if (!bep::get(b, r)) { shut(l, "an answer without sense"); return; } auto i = l.sizes.find(r.id); if (i == l.sizes.end()) return; l.held -= i->second; l.sizes.erase(i); for (auto& t : trees) if (t.second->answer(l.id, r)) break; return; }
    if (type == bep::TClose) { shut(l, bep::getBye(b)); return; }
}
void Engine::drive(Link& l, bool r, bool w) { // moves one connection on as far as it goes without waiting
    if (l.at == Calling) { if (!w) return; int e = 0; socklen_t n = sizeof e; getsockopt(l.fd, SOL_SOCKET, SO_ERROR, (char*)&e, &n); if (e) { shut(l, "Nothing answers at " + l.addr); return; } l.line = std::make_unique<sec::Line>(l.fd, false); l.at = Shaking; }
    if (l.at == Shaking) { auto s = l.line->shake(); if (s == sec::Line::Broken) { shut(l, l.line->why); return; } if (s == sec::Line::Ready) { l.rx = ms(); hello(l); } if (l.at == Gone || l.at == Shaking) return; }
    while (l.sent < l.out.size()) { int n = l.line->write((const uint8_t*)l.out.data() + l.sent, (int)std::min<size_t>(l.out.size() - l.sent, 16384)); if (n < 0) { shut(l, l.line->why); return; } if (!n) break; l.sent += (size_t)n; outAll += n; busy = true; } if (l.sent == l.out.size()) { l.out.clear(); l.sent = 0; }
    if (!r && l.at != Hello && l.in.empty()) { return; } static thread_local std::vector<uint8_t> b(16384); size_t got = 0; while (got < 4 << 20) { int n = l.line->read(b.data(), (int)b.size()); if (n < 0) { if (l.want || !got) { shut(l, l.line->why); return; } break; } if (!n) break; l.in.append((char*)b.data(), (size_t)n); got += (size_t)n; inAll += n; l.rx = ms(); } if (got) busy = true;
    if (l.at == Hello && !l.heard) { int n = bep::take(l.in, l.he); if (n < 0) { shut(l, "it is not Syncthing"); return; } if (!n) return; l.in.erase(0, (size_t)n); meet(l); if (l.at == Gone) return; } if (l.at != Up) return;
    size_t at = 0; while (at < l.in.size() && l.at == Up) { int type; std::string body, why_; int n = bep::frame(l.in.data() + at, l.in.size() - at, type, body, why_); if (n < 0) { shut(l, why_); return; } if (!n) break; at += (size_t)n; message(l, type, body); } l.in.erase(0, at); }
void Engine::feed(Link& l) { // what this device still has to hear from here
    if (l.at != Up || !l.cluster) return; for (auto& t : l.told) { auto k = trees.find(t.first); if (k == trees.end() || k->second->trouble != Tree::Fine) continue; while (l.out.size() - l.sent < kOut && (t.second.first || k->second->seq > t.second.seq)) { bep::Index x; x.folder = t.first; int64_t last; x.files = k->second->news(t.second.seq, 1000, last); if (x.files.empty() && !t.second.first) break; k->second->flush(); x.last = last; x.prev = t.second.seq; send(l, bep::put(x, !t.second.first)); t.second.first = false; t.second.seq = last; busy = true; } }
    uint64_t t = ms() + 40; while (!l.todo.empty() && l.out.size() - l.sent < kOut && ms() < t) { bep::Request r = l.todo.front(); l.todo.pop_front(); bep::Response a; a.id = r.id; auto k = trees.find(r.folder); if (!l.told.count(r.folder) || k == trees.end() || !k->second->read(r, a.data)) a.code = 2; send(l, bep::put(a)); busy = true; }
}
void Engine::plan() { // whom to call now
    const uint64_t t = ms(); std::vector<Got> g; { std::lock_guard<std::mutex> k(fm); g.swap(gots); } for (auto& x : g) { if (x.probe) { if (x.addr.empty()) say("“" + x.from + "” is not known on the network"); for (auto& a : x.addr) dial(a, nullptr, true); continue; } if (!device(x.id)) continue; Plan& p = plans[x.id]; for (auto& a : x.addr) if (std::find(p.found.begin(), p.found.end(), a) == p.found.end()) { p.found.push_back(a); p.next = 0; } if (p.found.size() > 8) p.found.erase(p.found.begin(), p.found.end() - 8); }
    if (ip.empty()) return; int out = 0; for (auto& l : links) out += l.probe && l.at != Gone; while (!sweepList.empty() && out < 20) { dial(sweepList.front(), nullptr, true); sweepList.pop_front(); swept++; out++; }
    for (auto& d : devices) { if (up(d.id)) continue; Plan& p = plans[d.id]; if (p.next > t) continue; std::vector<std::string> a; auto s = spots.find(d.id); if (s != spots.end()) a = s->second.addr; for (auto& x : p.found) a.push_back(x); for (auto& x : d.addr) { std::string h; int o; uint32_t n; if (clean(x, h, o).empty()) continue; if (numeric(h, n)) a.push_back(x); else if (t >= p.lookup) { std::lock_guard<std::mutex> k(fm); Find f; f.id = d.id; f.what = x; f.dns = true; finds.push_back(f); } }
        if (t >= p.lookup) { if (world && (a.empty() || p.tries > 1) && p.tries > 0) { std::lock_guard<std::mutex> k(fm); Find f; f.id = d.id; f.what = "https://discovery-lookup.syncthing.net/v2/?device=" + sec::text(d.id); finds.push_back(f); p.lookup = t + 120000; } else if (!d.addr.empty()) p.lookup = t + 60000; }
        int n = 0; for (auto& x : a) if (n < 5 && dial(x, &d.id, false)) n++; p.tries++; p.next = t + (p.waits ? 4000 : p.tries < 20 ? 5000 : 20000) + (t * 2654435761u >> 7) % 1500; }
}
void Engine::work(int wait) {
    { std::vector<std::function<void()>> v; { std::lock_guard<std::mutex> g(m); v.swap(orders); } for (auto& f : v) f(); if (!v.empty()) nextView = 0; } uint64_t t = ms(); static thread_local uint64_t lastRound = 0; bool slept = lastRound && t - lastRound > 60000; lastRound = t;
    if (t >= nextIp || slept) { nextIp = t + 3000; std::string n = plat::address(); if (n != ip || slept || (fdTcp < 0 && !n.empty())) { for (auto& l : links) shut(l, "the network changed"); ip = n; change++; if (ip.empty()) closePorts(); else if (plat::netStart()) { openPorts(); for (auto& p : plans) p.second.next = 0; } } }
    std::vector<PollFd> v; std::vector<Link*> who_; auto want = [&](int fd, short e) { PollFd p{}; p.fd = fd; p.events = e; v.push_back(p); }; if (fdTcp >= 0) want(fdTcp, POLLIN); if (fdUdp >= 0) want(fdUdp, POLLIN); size_t base = v.size(); for (auto& l : links) if (l.at != Gone) { want(l.fd, short(l.at == Calling ? POLLOUT : POLLIN | (l.sent < l.out.size() ? POLLOUT : 0))); who_.push_back(&l); }
    int got = 0; if (v.empty()) { if (!busy && wait) SDL_Delay(wait); } else got = POLL(v.data(), (unsigned)v.size(), busy ? 0 : wait); busy = false;
    if (got > 0) { size_t i = 0; if (fdTcp >= 0) { if (v[i].revents & POLLIN) accept(); else if (v[i].revents) { closePorts(); nextIp = 0; return; } i++; } if (fdUdp >= 0 && i < base) { if (v[i].revents & POLLIN) hear(); i++; } for (size_t k = 0; k < who_.size(); k++) { short e = v[base + k].revents; if (e) drive(*who_[k], e & (POLLIN | POLLHUP | POLLERR), e & (POLLOUT | POLLHUP | POLLERR)); } }
    t = ms(); for (auto& l : links) { if (l.at == Gone) continue; if (l.at == Calling && t - l.since > (l.probe && !sweepList.empty() ? 900u : 6000u)) shut(l, "Nothing answers at " + l.addr); else if ((l.at == Shaking || (l.at == Hello && !l.want)) && t - l.since > 12000) shut(l, "No answer from " + l.addr); else if (l.want && t - l.since > 1500) shut(l, ""); else if (l.at == Up) { if (t - l.rx > 300000) { shut(l, "no answer"); continue; } if (!l.cluster && t - l.since > 30000) { shut(l, "no answer"); continue; } if (t - l.tx > 60000) send(l, bep::ping()); } }
    for (auto& l : links) feed(l); Tree::Ask ask = [this](const sec::Id& id, const bep::Request& r) { Link* l = up(id); if (!l || !l->told.count(r.folder) || (l->held && l->held + r.size > kOpen) || l->sizes.size() >= 256) return false; l->held += r.size; l->sizes[r.id] = r.size; send(*l, bep::put(r)); return true; };
    for (auto& k : trees) { Share* s = shareOf(k.first); if (s && !s->paused && k.second->step(20, ask)) busy = true; } for (auto& l : links) if (l.at == Up && l.sent < l.out.size()) drive(l, false, true);
    for (auto i = links.begin(); i != links.end();) if (i->at == Gone) { i->line.reset(); CLOSE(i->fd); i = links.erase(i); } else ++i; plan(); if (t >= nextCry && fdUdp >= 0) { cry(); nextCry = t + 30000; } if (t >= nextLook) { if (nextLook) for (auto& k : trees) k.second->look(); nextLook = t + 300000; } if (t >= nextView) { uint64_t a = ms(); for (auto& k : trees) k.second->flush(); paint(); nextView = ms() + std::max<uint64_t>(250, (ms() - a) * 25); }
}
// ---- the picture for the screen ----
View Engine::view() { std::lock_guard<std::mutex> g(m); return shown; }
void Engine::paint() {
    View v; uint64_t t = ms(); v.me = who.id; v.name = name; v.ip = ip; v.trouble = trouble; v.events.assign(events.begin(), events.end()); v.listening = fdTcp >= 0; v.sweeping = !sweepList.empty(); v.swept = swept; v.offers = offers; v.change = change; if (!rateAt || t - rateAt >= 1000) { double s = rateAt ? (t - rateAt) / 1000.0 : 1; inRate = (inAll - inWas) / s; outRate = (outAll - outWas) / s; inWas = inAll; outWas = outAll; rateAt = t; } v.in = inRate; v.out = outRate;
    for (auto& d : devices) { View::Dev x; x.id = d.id; x.name = d.name; x.fixed = d.addr; Link* l = up(d.id); x.on = l && l->cluster; Plan& p = plans[d.id]; x.waits = !x.on && p.waits; if (l) x.addr = l->addr; for (auto& s : shares) x.folders += std::count(s.with.begin(), s.with.end(), d.id) > 0; x.state = x.on ? "Connected" : ip.empty() ? "This console is not on a network" : x.waits ? "Waiting for a yes on " + d.name : p.tries < 2 ? "Looking for it" : p.last.empty() ? "Not found. Is Syncthing running there?" : p.last; v.devices.push_back(x); }
    for (auto& s : shares) { View::Fold f; f.s = s; auto k = trees.find(s.id); if (k == trees.end()) { f.state = "It could not be opened"; v.folders.push_back(f); continue; } Tree& r = *k->second; f.sums = r.sums(); f.trouble = r.trouble; f.gone = r.gone; f.problems = r.problems(); f.conflicts = r.conflicts(); auto w = r.working(); if (!w.empty()) f.file = w[0]; int on = 0, yes = 0; std::string names; int worst = 100; std::string slow;
        for (auto& m_ : r.all()) f.missing += m_.second.off; for (auto& id : s.with) { Link* l = up(id); Device* d = device(id); bool here = l && l->cluster; on += here; const Tree::Other* o = r.other(id); int pct = -1; if (here && l->told.count(s.id)) { yes++; if (o) { int64_t all = 0, has = 0; for (auto& m_ : r.all()) { if (m_.second.off) continue; int64_t z = m_.second.gone ? 0 : m_.second.size + 1; all += z; auto q = o->files.find(m_.first); if (q != o->files.end() && !q->second.invalid && q->second.ver == m_.second.ver) has += z; } pct = all ? int(has * 100 / all) : 100; if (pct == 100 && has < all) pct = 99; if (pct < worst) { worst = pct; slow = d ? d->name : ""; } } } f.others.push_back({id, pct}); if (!here || !l->told.count(s.id)) names += (names.empty() ? "" : ", ") + (d ? d->name : std::string("a device")); }
        f.busy = r.looking() || f.sums.needFiles || f.sums.needGone; if (r.trouble == Tree::Lost) f.state = "The folder is gone from the SD card"; else if (r.trouble == Tree::Doubt) f.state = std::to_string(r.gone) + " files are suddenly gone. What now?"; else if (r.trouble == Tree::Card) f.state = "The SD card can't be read or written"; else if (s.paused) f.state = "Paused"; else if (r.looking()) { f.state = r.toRead() ? "Reading " + std::to_string(r.toRead()) + (r.toRead() == 1 ? " file" : " files") + " here" : "Looking at the files here"; f.file = r.reading(); }
        else if (f.sums.needFiles || f.sums.needGone) { f.state = f.sums.needFiles ? "Getting " + std::to_string(f.sums.needFiles) + (f.sums.needFiles == 1 ? " file, " : " files, ") + plainSize(f.sums.needBytes) : "Tidying up"; int64_t all = f.sums.bytes + f.sums.needBytes; f.pct = all ? int(f.sums.bytes * 100 / all) : 0; } else if (s.with.empty()) f.state = "Not shared with anybody yet"; else if (!on) f.state = "Waiting for " + names; else if (!yes) f.state = "Waiting for a yes on " + names; else if (worst < 100 && s.mode != Tree::Receive) { f.state = "Sending to " + slow; f.pct = worst; f.busy = true; } else { f.state = yes == (int)s.with.size() ? "Up to date" : "Up to date. Waiting for " + names; f.done = true; } v.folders.push_back(f); }
    for (auto& s : spots) { if (device(s.first) || !s.second.shown || (s.second.asks && declined.count(sec::text(s.first)))) continue; if (t - s.second.when > 180000 && !s.second.asks) continue; View::Near n; n.id = s.first; n.name = s.second.name; n.asks = s.second.asks; if (!s.second.addr.empty()) n.addr = s.second.addr[0].substr(6); v.around.push_back(n); }
    std::lock_guard<std::mutex> g(m); shown = std::move(v);
}
