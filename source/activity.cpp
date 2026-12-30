#include "activity.hpp"
#include <algorithm>
#include <cstdio>
#include <ctime>
namespace activity {
static const char *kLog = "/config/switchu/activity.txt", *kZero = "/config/switchu/activity-reset.txt";
static std::map<std::string, Zero> zero; static bool got = false;
static bool plain(const std::string& id) { return !id.empty() && id.find_first_of("\t\n") == std::string::npos; }
const std::map<std::string, Zero>& zeros(bool again) {
    if (got && !again) return zero; got = true; zero.clear(); std::vector<uint8_t> b; if (!readFile(plat::sd() + kZero, b)) return zero; std::string s(b.begin(), b.end());
    for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)); std::string l = s.substr(p, e - p); p = e + 1; unsigned long long at; int m, o, n = 0; if (sscanf(l.c_str(), "%llu %d %d\t%n", &at, &m, &o, &n) == 3 && n > 0 && size_t(n) < l.size()) { std::string id = l.substr(n); modern(id); zero[id] = {uint64_t(at), std::max(0, m), std::max(0, o)}; } } return zero;
}
bool reset(const Entry& e, uint64_t now) {
    if (!plain(e.id)) return false; zeros(true); Zero& z = zero[e.id]; z.at = now; z.minutes += e.minutes; z.opens += e.opens; std::string s; for (auto& i : zero) s += std::to_string(i.second.at) + " " + std::to_string(i.second.minutes) + " " + std::to_string(i.second.opens) + "\t" + i.first + "\n"; bool ok = writeSafe(plat::sd() + kZero, s); zeros(true); return ok;
}
static void line(const std::string& s) { makeDirs(plat::sd() + "/config/switchu"); if (FILE* f = fopen((plat::sd() + kLog).c_str(), "ab")) { fwrite(s.data(), 1, s.size(), f); fclose(f); } }
void opened(const std::string& id, uint64_t now) { if (plain(id)) line("o " + std::to_string(now) + " 0\t" + id + "\n"); }
void spent(const std::string& id, uint64_t from, int secs) { if (plain(id) && secs > 0) line("p " + std::to_string(from) + " " + std::to_string(secs) + "\t" + id + "\n"); }
std::vector<Play> own() {
    std::vector<Play> v; std::vector<uint8_t> b; if (!readFile(plat::sd() + kLog, b)) return v; std::string s(b.begin(), b.end());
    for (size_t p = 0; p < s.size();) { size_t e = std::min(s.size(), s.find('\n', p)); std::string l = s.substr(p, e - p); p = e + 1; char k; unsigned long long at; int d, n = 0; if (sscanf(l.c_str(), "%c %llu %d\t%n", &k, &at, &d, &n) != 3 || n <= 0 || size_t(n) >= l.size() || (k != 'o' && k != 'p') || d < 0 || d > 86400 * 2) continue; std::string id = l.substr(n); modern(id); v.push_back({id, uint64_t(at), d, k == 'o'}); } return v;
}
std::map<std::string, Stats> totals(const std::vector<Play>& v) { auto& z = zeros(); std::map<std::string, Stats> m; for (auto& p : v) { auto i = z.find(p.id); if (i != z.end() && p.at < i->second.at) continue; auto& s = m[p.id]; if (p.start) s.opens++; else s.minutes += p.secs / 60; if (!s.first || p.at < s.first) s.first = p.at; s.last = std::max(s.last, p.at + p.secs); } return m; }
void apply(Entry& e, const std::map<std::string, Stats>& mine) {
    auto& z = zeros(); auto i = z.find(e.id); if (e.kind != Kind::Title) { auto m = mine.find(e.id); if (m != mine.end()) { e.opens = m->second.opens; e.first = m->second.first; e.last = m->second.last; } } // its counts already start after the reset
    if (i != z.end()) { e.minutes = std::max(0, e.minutes - i->second.minutes); if (e.kind == Kind::Title) { e.opens = std::max(0, e.opens - i->second.opens); if (e.first < i->second.at) e.first = e.opens || e.minutes ? i->second.at : 0; if (e.last < i->second.at) e.last = 0; } }
    if (!e.opens && e.minutes > 0) e.opens = 1; // opened before anyone counted
}
int dayOf(uint64_t t) { time_t n = time_t(t); tm l = *localtime(&n); int y = l.tm_year + 1900, m = l.tm_mon + 1; y -= m <= 2; int era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + l.tm_mday - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return era * 146097 + doe - 719468; }
std::string date(uint64_t t) { if (!t) return "Not yet"; static const char* m[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}; time_t n = time_t(t); tm l = *localtime(&n); return std::to_string(l.tm_mday) + " of " + m[l.tm_mon] + ", " + std::to_string(l.tm_year + 1900); }
}
