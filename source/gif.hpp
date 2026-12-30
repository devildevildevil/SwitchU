#pragma once
// Plays a GIF one picture at a time, so a long drawing needs the memory of a single picture. Damaged files end early and never read outside the data.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
class Gif {
    std::vector<uint8_t> f; size_t p = 0, first = 0; uint8_t pal[768] = {}; int left = 0; std::vector<uint32_t> keep; struct { int x = 0, y = 0, w = 0, h = 0; } cut;
    bool has(size_t n) const { return p + n <= f.size(); } int u16() { int v = f[p] | f[p + 1] << 8; p += 2; return v; } void blocks() { while (has(1)) { size_t n = f[p++]; if (!n) return; p += n; } p = std::min(p, f.size()); }
public:
    int w = 0, h = 0, shown = 0; float wait = .1f; std::vector<uint32_t> px; // ABGR, ready for a texture
    bool open(std::vector<uint8_t> d) {
        f = std::move(d); p = 6; if (f.size() < 14 || memcmp(f.data(), "GIF8", 4)) return false; w = u16(); h = u16(); int k = f[p]; p += 3; if (w < 1 || h < 1 || w > 1024 || h > 1024) return false;
        if (k & 128) { size_t n = size_t(3) << ((k & 7) + 1); if (!has(n)) return false; memcpy(pal, &f[p], n); p += n; } first = p; px.assign(size_t(w) * h, 0); return next();
    }
    bool next() { // the next picture; after the last one the first comes again
        int clear = -1, after = 0; float gap = .1f; bool again = false;
        while (true) {
            if (!has(1) || f[p] == 0x3B) { if (again || !shown) return false; again = true; p = first; clear = -1; after = 0; gap = .1f; std::fill(px.begin(), px.end(), 0); left = 0; continue; }
            int c = f[p++]; if (c == 0x21) { if (!has(1)) continue; int t = f[p++]; if (t == 0xF9 && has(6) && f[p] == 4) { after = f[p + 1] >> 2 & 7; if (f[p + 1] & 1) clear = f[p + 4]; int g = f[p + 2] | f[p + 3] << 8; gap = g < 2 ? .1f : g / 100.f; } blocks(); continue; }
            if (c != 0x2C || !has(9)) { p = f.size(); continue; }
            if (left == 3 && keep.size() == px.size()) px = keep; if (left == 2) for (int y = cut.y; y < cut.y + cut.h; y++) std::fill_n(px.begin() + size_t(y) * w + cut.x, cut.w, 0); left = after; int x0 = u16(), y0 = u16(), iw = u16(), ih = u16(), k = f[p++]; uint8_t own[768]; const uint8_t* col = pal; if (k & 128) { size_t n = size_t(3) << ((k & 7) + 1); if (!has(n)) { p = f.size(); continue; } memset(own, 0, sizeof own); memcpy(own, &f[p], n); p += n; col = own; } if (!has(1) || !iw || !ih || x0 + iw > w || y0 + ih > h) { p = f.size(); continue; } if (after == 3) keep = px;
            int min = f[p++]; if (min < 1 || min > 11) { p = f.size(); continue; } static uint16_t prev[4096]; static uint8_t last[4096], out[4097]; const int CL = 1 << min, END = CL + 1; for (int i = 0; i < CL && i < 4096; i++) { prev[i] = 0xFFFF; last[i] = uint8_t(i); } int top = END + 1, bits = min + 1, old = -1, lead = 0, x = 0, y = 0, pass = 0; uint32_t acc = 0; int have = 0; bool lace = k & 64, over = false;
            auto put = [&](uint8_t v) { if (y < ih) { if (v != clear) px[size_t(y0 + y) * w + x0 + x] = 0xFF000000u | uint32_t(col[v * 3 + 2]) << 16 | uint32_t(col[v * 3 + 1]) << 8 | col[v * 3]; if (++x == iw) { x = 0; if (!lace) y++; else { static const int st[] = {8, 8, 4, 2}, go[] = {0, 4, 2, 1}; y += st[pass]; while (y >= ih && pass < 3) y = go[++pass]; } } } };
            while (has(1)) { size_t n = f[p++]; if (!n) break; size_t end = std::min(f.size(), p + n); while (p < end) { if (over) { p = end; break; } acc |= uint32_t(f[p++]) << have; have += 8; while (have >= bits && !over) { int code = int(acc & ((1u << bits) - 1)); acc >>= bits; have -= bits; if (code == CL) { top = END + 1; bits = min + 1; old = -1; continue; } if (code == END || code > top || (old < 0 && code >= CL)) { over = true; break; }
                int s = 0, q = code; if (code == top) { out[s++] = uint8_t(lead); q = old; } while (q >= CL && s < 4096) { out[s++] = last[q]; q = prev[q]; } lead = last[q]; out[s++] = uint8_t(lead); while (s) put(out[--s]); if (old >= 0 && top < 4096) { prev[top] = uint16_t(old); last[top] = uint8_t(lead); top++; if (top == 1 << bits && bits < 12) bits++; } old = code; } } }
            if (after == 2) { cut.x = x0; cut.y = y0; cut.w = iw; cut.h = ih; } wait = std::clamp(gap, .02f, 10.f); shown++; return true;
        }
    }
};
