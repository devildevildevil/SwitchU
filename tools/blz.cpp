// Compresses the parts of a console boot module (backwards LZ, as the console's kernel unpacks it, in place).
// Usage: blz <in> <out> <size>. The result has exactly that size, so nothing around it moves. Built by boot_pictures.py.
// The kernel copies upwards inside a run, so a run may never overlap its own source: distance >= length.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
typedef std::vector<uint8_t> Bytes;
struct Run { int len, dist; };
static std::vector<Run> best(const Bytes& r) { // the longest run at every place
    const int N = int(r.size()); std::vector<int> head(1 << 16, -1), prev(N, -1); std::vector<Run> v(N, Run{0, 0}); auto key = [&](int p) { return (r[p] << 8 ^ r[p + 1] << 4 ^ r[p + 2]) & 0xFFFF; };
    for (int p = 0; p + 2 < N; p++) { int k = key(p), tries = 400; for (int q = head[k]; q >= 0 && p - q <= 0x1002 && tries--; q = prev[q]) { int d = p - q, most = std::min(std::min(18, d), N - p), n = 0; while (n < most && r[q + n] == r[p + n]) n++; if (n >= 3 && n > v[p].len) { v[p] = {n, d}; if (n == 18) break; } } prev[p] = head[k]; head[k] = p; }
    return v;
}
static Bytes build(const Bytes& d, const Bytes& r, const std::vector<Run>& runs, int plain, size_t want, bool fit) { // the first `plain` bytes are written without runs, to use up room
    const int N = int(r.size()); Bytes out; int p = 0, bit = 8; size_t ctl = 0;
    while (p < N) { if (bit == 8) { ctl = out.size(); out.push_back(0); bit = 0; } Run m = p < plain ? Run{0, 0} : runs[p]; if (m.len >= 3) { int v = (m.len - 3) << 12 | (m.dist - 3); out[ctl] |= 0x80 >> bit; out.push_back(uint8_t(v >> 8)); out.push_back(uint8_t(v)); p += m.len; } else out.push_back(r[p++]); bit++; }
    Bytes o(out.rbegin(), out.rend()); size_t pad = 0; if (fit) { if (o.size() + 12 > want || want - o.size() - 12 > 64) return {}; pad = want - o.size() - 12; } o.insert(o.end(), pad, 0xFF); uint32_t hs = uint32_t(pad) + 12, cs = uint32_t(o.size()) + 12, more = uint32_t(N) - cs; for (uint32_t v : {cs, hs, more}) for (int i = 0; i < 4; i++) o.push_back(uint8_t(v >> 8 * i)); return o;
}
int main(int argc, char** argv) {
    if (argc < 4) return 1; const size_t want = size_t(atol(argv[3])); FILE* f = fopen(argv[1], "rb"); if (!f) return 1; Bytes d; int c; while ((c = fgetc(f)) != EOF) d.push_back(uint8_t(c)); fclose(f); Bytes r(d.rbegin(), d.rend()); auto runs = best(r); int lo = 0, hi = int(r.size());
    if (build(d, r, runs, 0, 0, false).size() > want) { printf("%zu of %zu\n", build(d, r, runs, 0, 0, false).size(), want); return 2; } while (hi - lo > 1) { int m = (lo + hi) / 2; (build(d, r, runs, m, 0, false).size() <= want ? lo : hi) = m; }
    for (int k = lo; k >= 0 && k > lo - 4000; k--) { Bytes o = build(d, r, runs, k, want, true); if (o.size() != want || o[o.size() - 8] > 15) continue; f = fopen(argv[2], "wb"); fwrite(o.data(), 1, o.size(), f); fclose(f); printf("%zu -> %zu, tail %d\n", d.size(), o.size(), o[o.size() - 8]); return 0; } printf("no exact fit\n"); return 3;
}
