#pragma once
// A QR code for short texts: bytes, error correction L, 21 to 37 dots wide. Enough for a device ID or an address.
#include <cstdint>
#include <string>
#include <vector>
struct Qr {
    int n = 0; std::vector<uint8_t> dot; bool at(int x, int y) const { return dot[y * n + x] & 1; } // the second bit: this dot belongs to the pattern, not to the text
    explicit Qr(const std::string& s) {
        static const int data[] = {0, 19, 34, 55, 80, 108}, ecc[] = {0, 7, 10, 15, 20, 26}; int v = 1; while (v <= 5 && (int)s.size() + 2 > data[v]) v++; if (v > 5) return; n = 17 + 4 * v; dot.assign(n * n, 0);
        std::vector<uint8_t> b; int bits = 0; auto put = [&](int x, int k) { for (int i = k - 1; i >= 0; i--) { if (!(bits & 7)) b.push_back(0); b.back() |= (x >> i & 1) << (7 - (bits & 7)); bits++; } }; put(4, 4); put((int)s.size(), 8); for (unsigned char c : s) put(c, 8); put(0, std::min(4, data[v] * 8 - bits)); for (int i = 0; (int)b.size() < data[v]; i++) b.push_back(i & 1 ? 0x11 : 0xEC);
        uint8_t ex[512], lg[256]; for (int i = 0, x = 1; i < 255; i++) { ex[i] = ex[i + 255] = uint8_t(x); lg[x] = uint8_t(i); x <<= 1; if (x & 256) x ^= 0x11D; } auto mul = [&](int a, int c) { return a && c ? ex[lg[a] + lg[c]] : 0; }; int e = ecc[v]; std::vector<uint8_t> g{1}, r(e, 0); for (int i = 0; i < e; i++) { g.push_back(0); for (int k = (int)g.size() - 1; k > 0; k--) g[k] = uint8_t(g[k] ^ mul(g[k - 1], ex[i])); } for (uint8_t x : b) { int f = x ^ r[0]; r.erase(r.begin()); r.push_back(0); for (int k = 0; k < e; k++) r[k] = uint8_t(r[k] ^ mul(g[k + 1], f)); } b.insert(b.end(), r.begin(), r.end());
        auto set = [&](int x, int y, int c) { if (x >= 0 && y >= 0 && x < n && y < n) dot[y * n + x] = uint8_t(2 | (c ? 1 : 0)); }; for (int i = 0; i < n; i++) { set(i, 6, !(i & 1)); set(6, i, !(i & 1)); } auto eye = [&](int cx, int cy) { for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) { int d = std::max(abs(x), abs(y)); set(cx + x, cy + y, d != 2 && d != 4); } }; eye(3, 3); eye(n - 4, 3); eye(3, n - 4); if (v > 1) for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) set(n - 7 + x, n - 7 + y, std::max(abs(x), abs(y)) != 1);
        int f = 1 << 3, q = f; for (int i = 0; i < 10; i++) q = q << 1 ^ (q >> 9) * 0x537; f = (f << 10 | q) ^ 0x5412; /* correction L, pattern 0 */ auto fb = [&](int i) { return f >> i & 1; }; for (int i = 0; i < 6; i++) set(8, i, fb(i)); set(8, 7, fb(6)); set(8, 8, fb(7)); set(7, 8, fb(8)); for (int i = 9; i < 15; i++) set(14 - i, 8, fb(i)); for (int i = 0; i < 8; i++) set(n - 1 - i, 8, fb(i)); for (int i = 8; i < 15; i++) set(8, n - 15 + i, fb(i)); set(8, n - 8, 1);
        size_t k = 0; for (int right = n - 1; right >= 1; right -= 2) { if (right == 6) right = 5; for (int i = 0; i < n; i++) for (int j = 0; j < 2; j++) { int x = right - j, y = (right + 1) & 2 ? i : n - 1 - i; uint8_t& d = dot[y * n + x]; if (d & 2) continue; int c = k < b.size() * 8 ? b[k >> 3] >> (7 - (k & 7)) & 1 : 0; k++; d = uint8_t(c ^ ((x + y) % 2 == 0)); } }
    }
};
