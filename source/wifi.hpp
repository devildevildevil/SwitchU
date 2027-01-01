#pragma once
// Reads the console's list of networks. Its entries grew with the firmware and are not documented, so their size is measured from the data: the name is always the same block of 1 + 32 bytes.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
namespace wifi {
struct Seen { std::string ssid; int auth = 0, enc = 0, bars = -1; }; // auth and enc stay 0 when their place is not known
struct Shape { int base = -1, step = 0, sec = -1, rssi = -1; bool loose = false; }; // loose: something else may stand behind a name
inline int nameAt(const uint8_t* p, bool loose = false) { int n = p[0]; if (n > 32) return -1; for (int i = 1; i <= n; i++) if (p[i] < 32 && p[i]) return -1; if (n && !p[1]) return -1; if (loose) return n; for (int i = n + 1; i <= 32; i++) if (p[i]) return -1; return n; } // -1: not a name
inline Shape shape(const std::vector<uint8_t>& d, int n, const std::string& known = "", int auth = 0, int enc = 0) {
    Shape s; if (n < 1) return s; auto is = [&](const uint8_t* p) { return !known.empty() && p[0] == known.size() && !memcmp(p + 1, known.data(), known.size()); };
    for (int pass = 0, most = 0; pass < 2 && s.base < 0; pass++) for (int base = 0; base <= 64; base++) for (int step = n == 1 ? 0x400 : 0x28; step <= 0x400; step++) { if (size_t(base + step * (n - 1) + 33) > d.size()) break; int real = 0; bool ok = true, hit = false; for (int i = 0; i < n && ok; i++) { const uint8_t* p = &d[base + step * i]; int k = nameAt(p, pass); ok = k >= 0; real += k > 0; hit |= is(p); } if (ok && real > most && real * 2 > n && (!pass || hit || (real == n && n > 3))) { most = real; s.base = base; s.step = step; s.loose = pass; } } // first strictly, then with the connected network as a landmark; whatever explains the most names wins
    if (s.base < 0) return s; int end = n == 1 ? 0x34 : s.step; auto at = [&](int i, int o) { return int(d[s.base + s.step * i + o]); }; if (size_t(s.base + s.step * (n - 1) + end) > d.size()) return s;
    for (int o = 39; o < end && s.rssi < 0; o++) { bool ok = true; for (int i = 0; i < n && ok; i++) { int v = int8_t(at(i, o)); ok = v <= -15 && v >= -100; } if (ok && n > 2) s.rssi = o; } // signal in dBm; name and address take the first 39 bytes
    if (auth && !known.empty()) for (int w : {1, 4}) for (int o = 39; o + w < end && s.sec < 0; o++) { bool hit = false, ok = true; for (int i = 0; i < n && ok; i++) { int a = at(i, o), e = at(i, o + w); ok = a >= 1 && a <= 12 && e >= 1 && e <= 8 && (a == 1 ? e <= 2 : true); if (is(&d[s.base + s.step * i])) hit |= a == auth && e == enc; } if (ok && hit) s.sec = o | (w << 16); } // found with the help of a network whose lock is known
    return s;
}
inline std::vector<Seen> read(const std::vector<uint8_t>& d, int n, const Shape& s) {
    std::vector<Seen> v; if (s.base < 0) return v; for (int i = 0; i < n; i++) { const uint8_t* p = &d[s.base + s.step * i]; int k = nameAt(p, s.loose); if (k < 1) continue; Seen x; x.ssid.assign((const char*)p + 1, size_t(k)); if (s.sec >= 0) { int o = s.sec & 0xFFFF; x.auth = p[o]; x.enc = p[o + (s.sec >> 16)]; } if (s.rssi >= 0) { int r = int8_t(p[s.rssi]); x.bars = r > -60 ? 3 : r > -72 ? 2 : 1; } bool again = false; for (auto& y : v) if (y.ssid == x.ssid) { again = true; if (x.bars > y.bars) y.bars = x.bars; } if (!again) v.push_back(x); } return v;
}
inline std::string sketch(const std::vector<uint8_t>& d, size_t n) { std::string o; size_t gap = 0; for (size_t i = 0; i < n && i < d.size(); i++) { uint8_t c = d[i]; if (!c) { gap++; continue; } if (gap) { o += gap > 3 ? "(" + std::to_string(gap) + ")" : std::string(gap, '.'); gap = 0; } o += c < 16 ? "0123456789abcdef"[c] : c < 127 && c >= 32 ? '*' : 'x'; } return o; } // the shape of an answer for the diagnostics: no names, no addresses
inline std::string shown(const std::string& s) { std::string o; for (size_t i = 0; i < s.size();) { uint8_t c = uint8_t(s[i]); int n = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0; bool ok = n && c >= 32 && i + n <= s.size(); for (int k = 1; ok && k < n; k++) ok = (uint8_t(s[i + k]) & 0xC0) == 0x80; if (ok) { o += s.substr(i, size_t(n)); i += size_t(n); } else { o += '?'; i++; } } return o; } // a name can hold any bytes
inline std::string wrong(const std::string& p, int auth) { if (auth == 2) return p.size() == 5 || p.size() == 10 || p.size() == 13 || p.size() == 26 ? "" : "This old kind of network needs 5, 10, 13 or 26 characters"; return p.size() >= 8 && p.size() <= 64 ? "" : "A Wi-Fi password has at least 8 characters"; }
}
