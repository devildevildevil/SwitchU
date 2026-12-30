#include "pack.hpp"
#include "library.hpp"
#include "unzip.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
namespace pack {
const char* kUrl = "https://github.com/iisu-network/iiSU/releases/download/starter-v1.2.0/iiSU_StarterPack.zip";
static const char* kDir = "/config/switchu/platforms";
static std::set<std::string> names;
void look() { names.clear(); for (auto& i : listDir(plat::sd() + kDir)) if (!i.dir && i.name.size() > 5 && i.name.substr(i.name.size() - 5) == ".webp") names.insert(i.name); }
static std::string has(const std::string& n) { return names.count(n) ? std::string(kDir) + "/" + n : ""; }
bool ready() { return !names.empty(); }
std::string icon(const std::string& s, bool dark) { std::string p = has((dark ? "dark_" : "") + s + ".webp"); return p.empty() ? has(s + ".webp") : p; }
std::string title(const std::string& s) { return has(s + "_title.webp"); }
std::string zipOnCard() {
    for (auto d : {"/config/switchu", "/switch/switchu", "/switch", "/Download", "/downloads", ""}) for (auto& i : listDir(plat::sd() + (*d ? d : "/"))) {
        std::string l = i.name; for (auto& c : l) c = tolower(c); if (!i.dir && l.find("starterpack") != std::string::npos && l.size() > 4 && l.substr(l.size() - 4) == ".zip") return std::string(d) + "/" + i.name; }
    return "";
}
void remove() { look(); for (auto& n : names) ::remove((plat::sd() + kDir + "/" + n).c_str()); names.clear(); }

// ---- just enough of the zip format (RFC 1951 for the compressed parts) ----
struct Bits { const uint8_t *p, *e; uint32_t b = 0; int n = 0; bool bad = false; int get(int k) { while (n < k) { if (p >= e) { bad = true; return 0; } b |= uint32_t(*p++) << n; n += 8; } int v = int(b & ((1u << k) - 1)); b >>= k; n -= k; return v; } };
struct Huff {
    uint16_t count[16] = {}, sym[288] = {};
    void make(const uint8_t* len, int n) { memset(count, 0, sizeof count); for (int i = 0; i < n; i++) count[len[i]]++; count[0] = 0; uint16_t at[16] = {}; for (int i = 1; i < 15; i++) at[i + 1] = at[i] + count[i]; for (int i = 0; i < n; i++) if (len[i]) sym[at[len[i]]++] = uint16_t(i); }
    int read(Bits& s) const { int code = 0, first = 0, idx = 0; for (int l = 1; l <= 15; l++) { code |= s.get(1); if (s.bad) return -1; int c = count[l]; if (code - c < first) return sym[idx + code - first]; idx += c; first = (first + c) << 1; code <<= 1; } return -1; }
};
static bool inflate(const uint8_t* in, size_t n, std::vector<uint8_t>& out, size_t want) {
    static const uint16_t lb[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258}, db[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t lx[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0}, dx[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13}, order[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    Bits s{in, in + n}; out.clear(); out.reserve(want); bool last = false;
    while (!last) {
        last = s.get(1); int type = s.get(2); if (s.bad || type == 3) return false; Huff l, d; uint8_t len[320] = {};
        if (type == 0) { s.b = 0; s.n = 0; if (s.e - s.p < 4) return false; size_t k = s.p[0] | s.p[1] << 8, c = s.p[2] | s.p[3] << 8; s.p += 4; if ((k ^ 0xFFFF) != c || size_t(s.e - s.p) < k || out.size() + k > want) return false; out.insert(out.end(), s.p, s.p + k); s.p += k; continue; }
        if (type == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; l.make(len, 288); for (int i = 0; i < 30; i++) len[i] = 5; d.make(len, 30); }
        else {
            int nl = s.get(5) + 257, nd = s.get(5) + 1, nc = s.get(4) + 4; if (nl > 286 || nd > 30) return false; for (int i = 0; i < nc; i++) len[order[i]] = uint8_t(s.get(3)); Huff c; c.make(len, 19); memset(len, 0, sizeof len);
            for (int i = 0; i < nl + nd;) { int y = c.read(s); if (y < 0) return false; if (y < 16) { len[i++] = uint8_t(y); continue; } int v = 0, r; if (y == 16) { if (!i) return false; v = len[i - 1]; r = 3 + s.get(2); } else r = y == 17 ? 3 + s.get(3) : 11 + s.get(7); if (i + r > nl + nd) return false; while (r--) len[i++] = uint8_t(v); }
            l.make(len, nl); d.make(len + nl, nd);
        }
        while (true) {
            int y = l.read(s); if (y < 0 || s.bad) return false; if (y == 256) break; if (y < 256) { if (out.size() >= want) return false; out.push_back(uint8_t(y)); continue; }
            y -= 257; if (y > 28) return false; size_t k = lb[y] + s.get(lx[y]); int z = d.read(s); if (z < 0 || z > 29) return false; size_t back = db[z] + s.get(dx[z]); if (s.bad || back > out.size() || out.size() + k > want) return false; size_t from = out.size() - back; for (size_t i = 0; i < k; i++) out.push_back(out[from + i]);
        }
    }
    return out.size() == want;
}
static uint32_t crc(const std::vector<uint8_t>& v) { static uint32_t t[256]; if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1; t[i] = c; } uint32_t c = ~0u; for (uint8_t b : v) c = t[(c ^ b) & 255] ^ c >> 8; return ~c; }
static uint32_t u16(const uint8_t* p) { return p[0] | p[1] << 8; } static uint32_t u32(const uint8_t* p) { return u16(p) | u16(p + 2) << 16; }
std::string unzip(const std::vector<uint8_t>& z, const std::function<bool(const std::string&, size_t)>& want, const std::function<std::string(const std::string&, std::vector<uint8_t>&)>& take, Job* j) {
    const std::string broken = "The download is damaged. Try again."; if (z.size() < 22) return broken; size_t end = std::string::npos; for (size_t i = z.size() - 22, stop = i > 65535 ? i - 65535 : 0;; i--) { if (u32(&z[i]) == 0x06054b50) { end = i; break; } if (i == stop) break; } if (end == std::string::npos) return broken;
    size_t n = u16(&z[end + 10]), at = u32(&z[end + 16]); for (size_t i = 0; i < n; i++) {
        if (at + 46 > z.size() || u32(&z[at]) != 0x02014b50) return broken; uint32_t flags = u16(&z[at + 8]), how = u16(&z[at + 10]), sum = u32(&z[at + 16]), packed = u32(&z[at + 20]), size = u32(&z[at + 24]), nl = u16(&z[at + 28]), off = u32(&z[at + 42]); if (at + 46 + nl > z.size() || (flags & 1)) return broken; std::string name((const char*)&z[at + 46], nl); at += 46 + nl + u16(&z[at + 30]) + u16(&z[at + 32]); for (auto& c : name) if (c == '\\') c = '/';
        if (name.empty() || name.back() == '/' || !want(name, size)) continue; if (j && j->cancel) return "Stopped."; if (size > 128u << 20 || size_t(off) + 30 > z.size() || u32(&z[off]) != 0x04034b50) return broken; size_t data = size_t(off) + 30 + u16(&z[off + 26]) + u16(&z[off + 28]); if (data + packed > z.size()) return broken;
        std::vector<uint8_t> b; if (how == 0) { if (packed != size) return broken; b.assign(z.begin() + data, z.begin() + data + size); } else if (how != 8 || !inflate(&z[data], packed, b, size)) return broken; if (crc(b) != sum) return broken; std::string e = take(name, b); if (!e.empty()) return e; } return "";
}
std::string installFile(const std::string& zip, Job* j, int& added) {
    std::set<std::string> need; for (auto& s : kSystems) for (auto n : {std::string(s.id), "dark_" + std::string(s.id), std::string(s.id) + "_title"}) need.insert(n + ".webp"); std::string e = unzip::run(zip, [&](const std::string& n, uint32_t size) { std::string b = n.substr(n.rfind('/') + 1); return need.count(b) && size < 4u << 20 ? plat::sd() + kDir + "/" + b : std::string(); }, j, &added); return !e.empty() ? e : added ? "" : "No console icons were found in this file.";
}
std::string install(const std::vector<uint8_t>& z, Job* j, int& added) {
    const std::string broken = "This isn't a complete Starter Pack zip. Try downloading it again."; added = 0; if (z.size() < 22) return broken;
    size_t end = std::string::npos; for (size_t i = z.size() - 22, stop = i > 65535 ? i - 65535 : 0;; i--) { if (u32(&z[i]) == 0x06054b50) { end = i; break; } if (i == stop) break; } if (end == std::string::npos) return broken;
    std::set<std::string> need; for (auto& s : kSystems) for (auto n : {std::string(s.id), "dark_" + std::string(s.id), std::string(s.id) + "_title"}) need.insert(n + ".webp");
    size_t n = u16(&z[end + 10]), at = u32(&z[end + 16]); if (j) j->total = (int)need.size(); makeDirs(plat::sd() + kDir);
    for (size_t i = 0; i < n; i++) {
        if (at + 46 > z.size() || u32(&z[at]) != 0x02014b50) return broken; uint32_t how = u16(&z[at + 10]), sum = u32(&z[at + 16]), packed = u32(&z[at + 20]), size = u32(&z[at + 24]), nl = u16(&z[at + 28]), off = u32(&z[at + 42]); if (at + 46 + nl > z.size()) return broken;
        std::string name((const char*)&z[at + 46], nl); at += 46 + nl + u16(&z[at + 30]) + u16(&z[at + 32]); name = name.substr(name.rfind('/') + 1); if (!need.count(name)) continue; if (j && j->cancel) return "Stopped.";
        if (size > 4 * 1024 * 1024 || size_t(off) + 30 > z.size() || u32(&z[off]) != 0x04034b50) return broken; size_t data = size_t(off) + 30 + u16(&z[off + 26]) + u16(&z[off + 28]); if (data + packed > z.size()) return broken;
        std::vector<uint8_t> b; if (how == 0) { if (packed != size) return broken; b.assign(z.begin() + data, z.begin() + data + size); } else if (how != 8 || !inflate(&z[data], packed, b, size)) return broken; if (crc(b) != sum) return broken;
        if (!writeFile(plat::sd() + kDir + "/" + name, b)) return "The icons could not be saved. Is the SD card full?"; added++; if (j) { j->note(name); j->done++; }
    }
    return added ? "" : "No console icons were found in this file.";
}
}
