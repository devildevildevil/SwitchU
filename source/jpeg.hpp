#pragma once
// Writes a plain baseline JPEG (4:2:0), the kind the console keeps user pictures in. Input: RGBA, both sides a multiple of 16.
#include <cmath>
#include <cstdint>
#include <vector>
namespace jpeg {
inline std::vector<uint8_t> write(const uint8_t* rgba, int w, int h, int quality) {
    static const uint8_t zz[64] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
    static const uint8_t qy[64] = {16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};
    static const uint8_t qc[64] = {17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};
    static const uint8_t nDY[16] = {0, 1, 5, 1, 1, 1, 1, 1, 1}, nDC[16] = {0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1}, vD[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    static const uint8_t nAY[16] = {0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D}, nAC[16] = {0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77};
    static const uint8_t vAY[162] = {0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};
    static const uint8_t vAC[162] = {0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0, 0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};
    struct Code { uint16_t c = 0; uint8_t n = 0; }; auto table = [](const uint8_t* n, const uint8_t* v) { std::vector<Code> t(256); int c = 0, k = 0; for (int l = 1; l <= 16; l++, c <<= 1) for (int i = 0; i < n[l - 1]; i++) { t[v[k]].c = uint16_t(c++); t[v[k++]].n = uint8_t(l); } return t; };
    const uint8_t *nn[4] = {nDY, nAY, nDC, nAC}, *vv[4] = {vD, vAY, vD, vAC}; std::vector<Code> hc[4]; for (int i = 0; i < 4; i++) hc[i] = table(nn[i], vv[i]);
    int s = quality < 50 ? 5000 / quality : 200 - quality * 2; uint8_t q[2][64]; for (int i = 0; i < 64; i++) for (int k = 0; k < 2; k++) { int v = ((k ? qc : qy)[i] * s + 50) / 100; q[k][i] = uint8_t(v < 1 ? 1 : v > 255 ? 255 : v); }
    std::vector<uint8_t> o; auto b = [&](int v) { o.push_back(uint8_t(v)); }; auto b2 = [&](int v) { b(v >> 8); b(v); };
    b2(0xFFD8); b2(0xFFE0); b2(16); for (char c : {'J', 'F', 'I', 'F', '\0'}) b(c); b2(0x0101); b(0); b2(1); b2(1); b2(0); b2(0xFFDB); b2(132); for (int k = 0; k < 2; k++) { b(k); for (int i = 0; i < 64; i++) b(q[k][zz[i]]); }
    b2(0xFFC0); b2(17); b(8); b2(h); b2(w); b(3); for (int k = 0; k < 3; k++) { b(k + 1); b(k ? 0x11 : 0x22); b(k > 0); }
    for (int i = 0; i < 4; i++) { int n = 0; for (int k = 0; k < 16; k++) n += nn[i][k]; b2(0xFFC4); b2(19 + n); b((i & 1) << 4 | i >> 1); for (int k = 0; k < 16; k++) b(nn[i][k]); for (int k = 0; k < n; k++) b(vv[i][k]); }
    b2(0xFFDA); b2(12); b(3); b(1); b(0); b(2); b(0x11); b(3); b(0x11); b(0); b(63); b(0);
    uint32_t acc = 0; int have = 0; auto put = [&](uint32_t c, int n) { acc = acc << n | (c & ((1u << n) - 1)); have += n; while (have >= 8) { uint8_t v = uint8_t(acc >> (have - 8)); o.push_back(v); if (v == 0xFF) o.push_back(0); have -= 8; } };
    static float cs[8][8]; static bool made = false; if (!made) { for (int u = 0; u < 8; u++) for (int x = 0; x < 8; x++) cs[u][x] = float(std::cos((2 * x + 1) * u * 3.14159265 / 16) * (u ? .5 : .353553391)); made = true; }
    int dc[3] = {0, 0, 0}; auto size = [](int v) { int n = 0; v = v < 0 ? -v : v; while (v) { n++; v >>= 1; } return n; }; auto bits = [](int v, int n) { return uint32_t(v < 0 ? v + (1 << n) - 1 : v); };
    auto block = [&](const float* p, int step, int comp) {
        float t[64], f[64]; for (int y = 0; y < 8; y++) for (int u = 0; u < 8; u++) { float v = 0; for (int x = 0; x < 8; x++) v += p[y * step + x] * cs[u][x]; t[y * 8 + u] = v; } for (int u = 0; u < 8; u++) for (int v = 0; v < 8; v++) { float a = 0; for (int y = 0; y < 8; y++) a += t[y * 8 + u] * cs[v][y]; f[v * 8 + u] = a; }
        int k = comp > 0, z[64]; for (int i = 0; i < 64; i++) z[i] = int(std::lround(f[zz[i]] / q[k][zz[i]])); int d = z[0] - dc[comp], n = size(d); dc[comp] = z[0]; auto &D = hc[k * 2], &A = hc[k * 2 + 1]; put(D[n].c, D[n].n); if (n) put(bits(d, n), n);
        int run = 0; for (int i = 1; i < 64; i++) { if (!z[i]) { run++; continue; } while (run > 15) { put(A[0xF0].c, A[0xF0].n); run -= 16; } n = size(z[i]); put(A[run << 4 | n].c, A[run << 4 | n].n); put(bits(z[i], n), n); run = 0; } if (run) put(A[0].c, A[0].n);
    };
    for (int my = 0; my < h; my += 16) for (int mx = 0; mx < w; mx += 16) {
        float Y[256], U[64] = {}, V[64] = {}; for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { const uint8_t* p = rgba + ((my + y) * w + mx + x) * 4; float r = p[0], g = p[1], c = p[2]; Y[y * 16 + x] = .299f * r + .587f * g + .114f * c - 128; int k = y / 2 * 8 + x / 2; U[k] += (-.168736f * r - .331264f * g + .5f * c) / 4; V[k] += (.5f * r - .418688f * g - .081312f * c) / 4; }
        block(Y, 16, 0); block(Y + 8, 16, 0); block(Y + 128, 16, 0); block(Y + 136, 16, 0); block(U, 8, 1); block(V, 8, 2);
    }
    if (have) put(0x7F, 8 - have); b2(0xFFD9); return o;
}
}
