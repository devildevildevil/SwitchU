#include "unzip.hpp"
#include "library.hpp"
#include <cstring>
#include <memory>
namespace unzip {
struct Src { // the packed bytes of one file, read little by little
    FILE* f; uint32_t left; uint8_t buf[32768]; size_t at = 0, have = 0; uint32_t b = 0; int n = 0; bool bad = false;
    int byte() { if (at >= have) { size_t k = std::min<size_t>(left, sizeof buf); have = k ? fread(buf, 1, k, f) : 0; left -= uint32_t(have); at = 0; if (!have) { bad = true; return 0; } } return buf[at++]; }
    int get(int k) { while (n < k) { b |= uint32_t(byte()) << n; n += 8; if (bad) return 0; } int v = int(b & ((1u << k) - 1)); b >>= k; n -= k; return v; }
};
static uint32_t crcOf(uint32_t c, const uint8_t* p, size_t n) { static uint32_t t[256]; if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t q = i; for (int k = 0; k < 8; k++) q = q & 1 ? 0xEDB88320u ^ q >> 1 : q >> 1; t[i] = q; } while (n--) c = t[(c ^ *p++) & 255] ^ c >> 8; return c; }
struct Out { // the last 32 KB stay here, because packed data points back into them
    FILE* f; uint8_t win[65536]; size_t at = 0, sent = 0; uint64_t all = 0, want = 0; uint32_t crc = ~0u; bool bad = false; Job* j = nullptr;
    void flush() { size_t k = at - sent; if (!k) return; crc = crcOf(crc, win + sent, k); if (fwrite(win + sent, 1, k, f) != k) bad = true; if (j) j->done += int(k >> 10); sent = at; if (at == sizeof win) { memcpy(win, win + 32768, 32768); at = sent = 32768; } }
    void put(uint8_t c) { if (all >= want) { bad = true; return; } win[at++] = c; all++; if (at == sizeof win) flush(); }
};
struct Huff { // the ten most frequent lengths are answered at once from a table, longer codes bit by bit
    uint16_t count[16] = {}, sym[288] = {}, quick[1024] = {};
    void make(const uint8_t* len, int n) {
        memset(count, 0, sizeof count); memset(quick, 0, sizeof quick); for (int i = 0; i < n; i++) count[len[i]]++; count[0] = 0; uint16_t at[16] = {}; int next[16] = {}, code = 0; for (int i = 1; i < 16; i++) { if (i < 15) at[i + 1] = at[i] + count[i]; next[i] = code = (code + (i > 1 ? count[i - 1] : 0)) << 1; }
        for (int i = 0; i < n; i++) if (int l = len[i]) { sym[at[l]++] = uint16_t(i); int c = next[l]++; if (l <= 10) { int r = 0; for (int k = 0; k < l; k++) r |= (c >> k & 1) << (l - 1 - k); for (; r < 1024; r += 1 << l) quick[r] = uint16_t(l << 10 | i); } } // symbols need 9 bits, lengths 4
    }
    int read(Src& s) const {
        while (s.n < 10 && (s.at < s.have || s.left)) { s.b |= uint32_t(s.byte()) << s.n; s.n += 8; } if (uint16_t q = quick[s.b & 1023]) { int l = q >> 10; if (l <= s.n) { s.b >>= l; s.n -= l; return q & 1023; } }
        int code = 0, first = 0, idx = 0; for (int l = 1; l <= 15; l++) { code |= s.get(1); if (s.bad) return -1; int c = count[l]; if (code - c < first) return sym[idx + code - first]; idx += c; first = (first + c) << 1; code <<= 1; } return -1;
    }
};
static bool inflate(Src& s, Out& o, Job* j) {
    static const uint16_t lb[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258}, db[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t lx[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0}, dx[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13}, order[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    bool last = false; auto l = std::make_unique<Huff>(), d = std::make_unique<Huff>(), c = std::make_unique<Huff>();
    while (!last) {
        if (j && j->cancel) return false; last = s.get(1); int type = s.get(2); if (s.bad || type == 3) return false; uint8_t len[320] = {};
        if (type == 0) { s.get(s.n & 7); int a = s.get(8), b = s.get(8), e = s.get(8), f = s.get(8); uint32_t k = a | b << 8, x = e | f << 8; if (s.bad || (k ^ 0xFFFF) != x) return false; while (k--) { o.put(uint8_t(s.get(8))); if (s.bad || o.bad) return false; } continue; }
        if (type == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; l->make(len, 288); for (int i = 0; i < 30; i++) len[i] = 5; d->make(len, 30); }
        else {
            int nl = s.get(5) + 257, nd = s.get(5) + 1, nc = s.get(4) + 4; if (nl > 286 || nd > 30) return false; for (int i = 0; i < nc; i++) len[order[i]] = uint8_t(s.get(3)); c->make(len, 19); memset(len, 0, sizeof len);
            for (int i = 0; i < nl + nd;) { int y = c->read(s); if (y < 0) return false; if (y < 16) { len[i++] = uint8_t(y); continue; } int v = 0, r; if (y == 16) { if (!i) return false; v = len[i - 1]; r = 3 + s.get(2); } else r = y == 17 ? 3 + s.get(3) : 11 + s.get(7); if (i + r > nl + nd) return false; while (r--) len[i++] = uint8_t(v); }
            l->make(len, nl); d->make(len + nl, nd);
        }
        for (int turn = 0;; turn++) {
            if (!(turn & 0xFFFF) && j && j->cancel) return false; int y = l->read(s); if (y < 0 || s.bad || o.bad) return false; if (y == 256) break; if (y < 256) { o.put(uint8_t(y)); continue; }
            y -= 257; if (y > 28) return false; size_t k = lb[y] + s.get(lx[y]); int z = d->read(s); if (z < 0 || z > 29) return false; size_t back = db[z] + s.get(dx[z]); if (s.bad || back > o.all) return false; while (k--) { o.put(o.win[o.at - back]); if (o.bad) return false; }
        }
    }
    return true;
}
static uint32_t u16(const uint8_t* p) { return p[0] | p[1] << 8; } static uint32_t u32(const uint8_t* p) { return u16(p) | u16(p + 2) << 16; }
std::string run(const std::string& zip, const std::function<std::string(const std::string&, uint32_t)>& want, Job* j, int* files) {
    const std::string broken = "The download is damaged. Try again."; if (files) *files = 0; struct Close { FILE* f; ~Close() { if (f) fclose(f); } } z{fopen(zip.c_str(), "rb")}; if (!z.f) return "The file could not be read.";
    fseek(z.f, 0, SEEK_END); long size = ftell(z.f), tail = std::min(size, 65557L); if (size < 22) return broken; std::vector<uint8_t> t(tail), dir; fseek(z.f, size - tail, SEEK_SET); if (fread(t.data(), 1, tail, z.f) != size_t(tail)) return broken; long end = -1; for (long i = tail - 22; i >= 0; i--) if (u32(&t[i]) == 0x06054b50) { end = i; break; } if (end < 0) return broken;
    uint32_t n = u16(&t[end + 10]), len = u32(&t[end + 12]), off = u32(&t[end + 16]); if (len > 4u << 20 || uint64_t(off) + len > uint64_t(size)) return broken; dir.resize(len); fseek(z.f, long(off), SEEK_SET); if (len && fread(dir.data(), 1, len, z.f) != len) return broken;
    struct F { std::string to; uint32_t how, crc, packed, size, at; }; std::vector<F> v; uint64_t sum = 0; size_t at = 0; for (uint32_t i = 0; i < n; i++) { if (at + 46 > dir.size() || u32(&dir[at]) != 0x02014b50) return broken; const uint8_t* p = &dir[at]; F f{"", u16(p + 10), u32(p + 16), u32(p + 20), u32(p + 24), u32(p + 42)}; uint32_t nl = u16(p + 28); if (at + 46 + nl > dir.size() || (u16(p + 8) & 1)) return broken; std::string name((const char*)p + 46, nl); for (auto& c : name) if (c == '\\') c = '/'; at += 46 + nl + u16(p + 30) + u16(p + 32); if (name.empty() || name.back() == '/' || name[0] == '/' || name.find("..") != std::string::npos || name.find(':') != std::string::npos) continue; f.to = want(name, f.size); if (f.to.empty()) continue; sum += f.size; v.push_back(f); }
    if (j) { j->bytes = 0; j->done = 0; j->total = int(sum >> 10); } auto src = std::make_unique<Src>(); auto out = std::make_unique<Out>();
    for (auto& f : v) {
        if (j && j->cancel) return "Stopped."; if (j) j->note(f.to.substr(f.to.rfind('/') + 1)); uint8_t h[30]; if (fseek(z.f, long(f.at), SEEK_SET) || fread(h, 1, 30, z.f) != 30 || u32(h) != 0x04034b50 || fseek(z.f, long(u16(h + 26) + u16(h + 28)), SEEK_CUR)) return broken; makeDirs(f.to.substr(0, f.to.rfind('/'))); std::string part = f.to + ".part"; FILE* o = fopen(part.c_str(), "wb"); if (!o) return "A file could not be written. Is the SD card full?";
        src->f = z.f; src->left = f.packed; src->at = src->have = 0; src->b = 0; src->n = 0; src->bad = false; out->f = o; out->at = out->sent = 0; out->all = 0; out->want = f.size; out->crc = ~0u; out->bad = false; out->j = j; bool ok = true, full = false; if (f.how == 0) { for (uint32_t k = 0; k < f.size && ok; k++) { out->put(uint8_t(src->byte())); ok = !src->bad && !out->bad; if (!(k & 0xFFFFF) && j && j->cancel) ok = false; } } else ok = f.how == 8 && inflate(*src, *out, j); if (ok) out->flush(); full = ferror(o); if (fclose(o)) full = true;
        if (full) { remove(part.c_str()); return "A file could not be written. Is the SD card full?"; } if (j && j->cancel) { remove(part.c_str()); return "Stopped."; } if (!ok || out->bad || out->all != f.size || ~out->crc != f.crc) { remove(part.c_str()); return broken; } remove(f.to.c_str()); if (rename(part.c_str(), f.to.c_str())) { remove(part.c_str()); return "A file could not be put in place."; } if (files) ++*files;
    }
    return "";
}
static const uint32_t K[64] = {0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
Sha::Sha() { static const uint32_t s[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19}; memcpy(h, s, 32); }
void Sha::block(const uint8_t* p) { auto rr = [](uint32_t x, int n) { return x >> n | x << (32 - n); }; uint32_t w[64], s[8]; for (int i = 0; i < 16; i++) w[i] = uint32_t(p[i * 4]) << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3]; for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (rr(w[i - 15], 7) ^ rr(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (rr(w[i - 2], 17) ^ rr(w[i - 2], 19) ^ w[i - 2] >> 10); memcpy(s, h, 32); for (int i = 0; i < 64; i++) { uint32_t a = s[7] + (rr(s[4], 6) ^ rr(s[4], 11) ^ rr(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i], c = (rr(s[0], 2) ^ rr(s[0], 13) ^ rr(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2])); for (int k = 7; k > 0; k--) s[k] = s[k - 1]; s[4] += a; s[0] = a + c; } for (int i = 0; i < 8; i++) h[i] += s[i]; }
void Sha::add(const uint8_t* p, size_t k) { size_t r = n & 63; n += k; if (r) { size_t q = std::min(k, 64 - r); memcpy(b + r, p, q); p += q; k -= q; if (r + q < 64) return; block(b); } for (; k >= 64; p += 64, k -= 64) block(p); if (k) memcpy(b, p, k); }
std::string Sha::end() { uint64_t bits = n * 8; size_t r = n & 63; b[r++] = 0x80; if (r > 56) { memset(b + r, 0, 64 - r); block(b); r = 0; } memset(b + r, 0, 56 - r); for (int i = 0; i < 8; i++) b[63 - i] = uint8_t(bits >> (8 * i)); block(b); char o[65]; for (int i = 0; i < 8; i++) snprintf(o + i * 8, 9, "%08x", h[i]); return o; }
}
