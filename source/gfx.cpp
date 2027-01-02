#include "gfx.hpp"
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <unordered_map>

namespace gfx {
SDL_Renderer* ren = nullptr;
float S = 1; bool lite = false, dry = false; double pixels = 0; int refused = 0;
static std::unordered_map<std::string, float> widths; static std::unordered_map<std::string, std::vector<std::string>> wraps; static SDL_Texture* kept;
static uint32_t paperKey[3]; static SDL_Texture* paperTex;
static std::string resDir; static std::vector<std::string> fallbacks;
static uint32_t frameNo = 0; static std::map<std::string, std::vector<uint8_t>> files;
} bool readFile(const std::string& p, std::vector<uint8_t>& out); namespace gfx {
static SDL_RWops* whole(const std::string& p) { auto i = files.find(p); if (i == files.end()) { i = files.emplace(p, std::vector<uint8_t>()).first; if (!readFile(p, i->second)) i->second.clear(); } return i->second.empty() ? nullptr : SDL_RWFromConstMem(i->second.data(), (int)i->second.size()); } // many small reads from the SD card made the first picture late
struct Txt { SDL_Texture* t; float w, h; uint32_t used; };
static std::unordered_map<std::string, Txt> texts;
static std::map<std::string, SDL_Texture*> icons;
static std::map<int, TTF_Font*> fonts;
static std::map<uint64_t, SDL_Texture*> shapes;

bool init(SDL_Window* w, int outW, const std::string& res, const std::string& fallback) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    ren = SDL_CreateRenderer(w, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (!ren) ren = SDL_CreateRenderer(w, -1, SDL_RENDERER_SOFTWARE);
    if (!ren || TTF_Init() != 0) return false;
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_WEBP);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    S = outW / 1280.f; resDir = res; fallbacks.clear(); for (size_t p = 0; p < fallback.size();) { size_t e = std::min(fallback.size(), fallback.find('|', p)); if (e > p) fallbacks.push_back(fallback.substr(p, e - p)); p = e + 1; }
    return true;
}
static void geo(SDL_Texture* t, const SDL_Vertex* v, int n, const int* idx, int k) {
    if (dry) { for (int i = 0; i < k; i += 3) { auto &a = v[idx[i]].position, &b = v[idx[i + 1]].position, &c = v[idx[i + 2]].position; pixels += std::fabs((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) / 2; } return; }
    SDL_RenderGeometry(ren, t, v, n, idx, k);
}
int textures() { return int(texts.size() + icons.size() + shapes.size()); }
void lighten() { for (auto it = texts.begin(); it != texts.end();) if (frameNo - it->second.used > 3) { SDL_DestroyTexture(it->second.t); it = texts.erase(it); } else ++it; }
bool full() { // only the checks on the PC pretend that the graphics memory is full
#ifndef __SWITCH__
    static int left = getenv("SWU_REFUSE") ? atoi(getenv("SWU_REFUSE")) : 0; if (left > 0) { left--; return true; }
#endif
    return false;
}
static SDL_Texture* made(SDL_Surface* s) { if (!s) return nullptr; SDL_Texture* t = full() ? nullptr : SDL_CreateTextureFromSurface(ren, s); if (!t) { refused++; lighten(); t = SDL_CreateTextureFromSurface(ren, s); } return t; }
static void dropSoft();
static void flush() {
    dropSoft();
    widths.clear(); wraps.clear(); drop();
    for (auto& t : texts) SDL_DestroyTexture(t.second.t);
    for (auto& t : icons) SDL_DestroyTexture(t.second);
    for (auto& t : shapes) SDL_DestroyTexture(t.second);
    for (auto& f : fonts) if (f.second) TTF_CloseFont(f.second);
    if (paperTex) SDL_DestroyTexture(paperTex); paperTex = nullptr;
    texts.clear(); icons.clear(); shapes.clear(); fonts.clear();
}
void resize(int outW) { if (std::fabs(outW / 1280.f - S) < .001f) return; flush(); S = outW / 1280.f; }
void quit() {
    flush();
    TTF_Quit(); IMG_Quit();
    if (ren) SDL_DestroyRenderer(ren);
    ren = nullptr;
}

// Shapes are small square textures stretched as nine-patches. kind: 0 fill, 1 ring, 2 glow.
static SDL_Texture* shape(int kind, int rad, int extra) {
    uint64_t key = (uint64_t)kind << 48 | (uint64_t)rad << 24 | (uint64_t)extra;
    auto it = shapes.find(key);
    if (it != shapes.end()) return it->second;
    int m = kind == 2 ? rad + extra : rad, n = 2 * m + 2;
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, n, n, 32, SDL_PIXELFORMAT_ABGR8888);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        float dx = std::max(0.f, std::fabs(x + .5f - n / 2.f) - 1), dy = std::max(0.f, std::fabs(y + .5f - n / 2.f) - 1);
        float d = std::sqrt(dx * dx + dy * dy) - rad, a; // distance outside the rounded edge
        if (kind == 0) a = std::clamp(.5f - d, 0.f, 1.f);
        else if (kind == 1) a = std::clamp(.5f - d, 0.f, 1.f) * std::clamp(d + extra + .5f, 0.f, 1.f);
        else { float t = std::clamp(1 - d / extra, 0.f, 1.f); a = t * t * (3 - 2 * t); }
        ((uint32_t*)((uint8_t*)s->pixels + y * s->pitch))[x] = uint32_t(a * 255 + .5f) << 24 | 0xffffff;
    }
    SDL_Texture* t = made(s); SDL_FreeSurface(s); if (!t) return nullptr; SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); return shapes[key] = t;
}
static void nine4(SDL_Texture* t, Rect r, float corner, int texCorner, const Col* q4, bool hollow = false) { // corners: tl tr br bl
    int n = 2 * texCorner + 2;
    corner = std::min(corner, std::min(r.w, r.h) / 2);
    float xs[4] = {r.x, r.x + corner, r.x + r.w - corner, r.x + r.w}, ys[4] = {r.y, r.y + corner, r.y + r.h - corner, r.y + r.h};
    float uv[4] = {0, float(texCorner) / n, float(texCorner + 2) / n, 1};
    SDL_Vertex v[16]; int idx[54], k = 0;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
        float fx = r.w > 0 ? (xs[i] - r.x) / r.w : 0, fy = r.h > 0 ? (ys[j] - r.y) / r.h : 0; Col c = mix(mix(q4[0], q4[1], fx), mix(q4[3], q4[2], fx), fy);
        v[j * 4 + i] = {{std::round(xs[i] * S), std::round(ys[j] * S)}, {c.r, c.g, c.b, c.a}, {uv[i], uv[j]}};
    }
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
        if (hollow && i == 1 && j == 1) continue; // frames and shadows: the middle is empty or covered anyway
        int a = j * 4 + i, q[6] = {a, a + 1, a + 5, a, a + 5, a + 4};
        for (int x : q) idx[k++] = x;
    }
    geo(t, v, 16, idx, k);
}
static void nine(SDL_Texture* t, Rect r, float corner, int tc, Col top, Col bot, bool hollow = false) { Col q[4] = {top, top, bot, bot}; nine4(t, r, corner, tc, q, hollow); }
static void turn(Col a, Col b, float ph, Col* q) { for (int i = 0; i < 4; i++) q[i] = mix(a, b, .5f + .5f * std::cos(ph + (i - 1) * float(M_PI) / 2)); }
void rrG(Rect r, float rad, Col a, Col b, float ph) {
    rad = std::min(rad, std::min(r.w, r.h) / 2); int p = std::max(1, (int)std::lround(rad * S)); Col q[4]; turn(a, b, ph, q); nine4(shape(0, p, 0), r, p / S, p, q);
}
void ringG(Rect r, float rad, float th, Col a, Col b, float ph) {
    rad = std::min(rad, std::min(r.w, r.h) / 2); int p = std::max(2, (int)std::lround(rad * S)), t = std::max(1, (int)std::lround(th * S)); Col q[4]; turn(a, b, ph, q); nine4(shape(1, p, t), r, p / S, p, q, true);
}
void paper(Col a, Col b, Col d) {
    uint32_t k[3]; memcpy(&k[0], &a, 4); memcpy(&k[1], &b, 4); memcpy(&k[2], &d, 4); int w = int(1280 * S), h = int(720 * S);
    if (!paperTex || memcmp(k, paperKey, sizeof k)) {
        if (paperTex) SDL_DestroyTexture(paperTex); memcpy(paperKey, k, sizeof k);
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888); float g = 14 * S, rad = 1.9f * S;
        for (int y = 0; y < h; y++) { Col row = mix(a, b, float(y) / h); auto* o = (uint8_t*)s->pixels + y * s->pitch; for (int x = 0; x < w; x++, o += 4) {
            float dx = std::fmod(x + .5f, g) - g / 2, dy = std::fmod(y + .5f, g) - g / 2, q = dx * dx + dy * dy, t = q > (rad + 1) * (rad + 1) ? 0 : std::clamp(rad - std::sqrt(q) + .5f, 0.f, 1.f) * d.a / 255; o[0] = uint8_t(row.r + (d.r - row.r) * t); o[1] = uint8_t(row.g + (d.g - row.g) * t); o[2] = uint8_t(row.b + (d.b - row.b) * t); o[3] = 255; } }
        paperTex = made(s); SDL_FreeSurface(s); if (!paperTex) { rect({0, 0, 1280, 720}, a, b); return; } SDL_SetTextureBlendMode(paperTex, SDL_BLENDMODE_NONE);
    }
    tex(paperTex, {0, 0, 1280, 720});
}
void rr(Rect r, float rad, Col top, Col bot) {
    if (!top.a && !bot.a) return;
    rad = std::min(rad, std::min(r.w, r.h) / 2);
    int p = std::max(1, (int)std::lround(rad * S));
    nine(shape(0, p, 0), r, p / S, p, top, bot);
}
void ring(Rect r, float rad, float th, Col c) {
    rad = std::min(rad, std::min(r.w, r.h) / 2);
    int p = std::max(2, (int)std::lround(rad * S)), t = std::max(1, (int)std::lround(th * S));
    nine(shape(1, p, t), r, p / S, p, c, c, true);
}
void glow(Rect r, float rad, float sp, Col c) {
    if (lite || !c.a) return;
    int p = std::max(1, (int)std::lround(rad * S)), e = std::max(1, (int)std::lround(sp * S));
    nine(shape(2, p, e), grow(r, sp), (p + e) / S, p + e, c, c, true);
}
void wave(float y, float amp, float len, float phase, float bottom, Col top, Col foot) {
    const int N = 64; SDL_Vertex v[(N + 1) * 2]; int idx[N * 6]; for (int i = 0; i <= N; i++) { float x = 1280.f * i / N, h = y + amp * std::sin(x / len * 6.2832f + phase) + amp * .4f * std::sin(x / len * 14.1f - phase * 1.3f); v[i * 2] = {{x * S, h * S}, {top.r, top.g, top.b, top.a}, {0, 0}}; v[i * 2 + 1] = {{x * S, bottom * S}, {foot.r, foot.g, foot.b, foot.a}, {0, 0}}; }
    for (int i = 0; i < N; i++) { int a = i * 2, q[6] = {a, a + 2, a + 3, a, a + 3, a + 1}; for (int k = 0; k < 6; k++) idx[i * 6 + k] = q[k]; } geo(nullptr, v, (N + 1) * 2, idx, N * 6);
}
void shine(Rect r, float rad, float k, float al) {
    struct P { float x, y; }; std::vector<P> round; const int M = 8; float cx[4] = {r.x + r.w - rad, r.x + rad, r.x + rad, r.x + r.w - rad}, cy[4] = {r.y + r.h - rad, r.y + r.h - rad, r.y + rad, r.y + rad}; for (int c = 0; c < 4; c++) for (int i = 0; i <= M; i++) { float th = (c + float(i) / M) * float(M_PI) / 2; round.push_back({cx[c] + std::cos(th) * rad, cy[c] + std::sin(th) * rad}); }
    float slant = .42f, w = std::min(r.w, r.h) * .42f, total = r.w + r.h * slant + 2.6f * w, mid = r.x - 1.3f * w + total * k; auto at = [&](const P& p) { return p.x + (p.y - r.y) * slant - mid; }; // distance from the middle of the band
    auto band = [&](float a, float b, float ta, float tb) { std::vector<P> s = round, q; for (int side = 0; side < 2; side++) { auto in = [&](const P& p) { return side ? at(p) <= b : at(p) >= a; }; q.clear(); for (size_t i = 0; i < s.size(); i++) { P m = s[i], n = s[(i + 1) % s.size()]; if (in(m)) q.push_back(m); if (in(m) != in(n)) { float e = side ? b : a, t = (e - at(m)) / (at(n) - at(m)); q.push_back({m.x + (n.x - m.x) * t, m.y + (n.y - m.y) * t}); } } s = q; } if (s.size() < 3) return;
        std::vector<SDL_Vertex> v; std::vector<int> idx; for (auto& p : s) { float t = std::clamp((at(p) - a) / (b - a), 0.f, 1.f); v.push_back({{p.x * S, p.y * S}, {255, 255, 255, uint8_t(255 * al * (ta + (tb - ta) * t))}, {0, 0}}); } for (int i = 1; i + 1 < (int)s.size(); i++) { idx.push_back(0); idx.push_back(i); idx.push_back(i + 1); } geo(nullptr, v.data(), (int)v.size(), idx.data(), (int)idx.size()); };
    band(-w * .5f, 0, 0, .42f); band(0, w * .12f, .42f, 0); band(w * .30f, w * .42f, 0, .24f); band(w * .42f, w * .48f, .24f, 0); // a broad reflection with a thin one behind it, like on glass
}
void line(float x0, float y0, float x1, float y1, float w, Col c) {
    float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy); if (l < .01f) return; dx /= l; dy /= l; float nx = -dy, ny = dx, e = .7f / S, h = std::max(.1f, w / 2 - e), o[4] = {-h - 2 * e, -h, h, h + 2 * e}; std::vector<SDL_Vertex> v; std::vector<int> idx; for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) { float x = k ? x1 : x0, y = k ? y1 : y0; v.push_back({{(x + nx * o[i]) * S, (y + ny * o[i]) * S}, {c.r, c.g, c.b, uint8_t(i % 3 ? c.a : 0)}, {0, 0}}); }
    for (int i = 0; i < 3; i++) for (int k : {0, 1, 2, 1, 3, 2}) idx.push_back(i * 2 + k); geo(nullptr, v.data(), 8, idx.data(), 18); if (c.a == 255) for (int k = 0; k < 2; k++) rr({(k ? x1 : x0) - w / 2, (k ? y1 : y0) - w / 2, w, w}, w / 2, c);
}
void rect(Rect r, Col a, Col b) {
    SDL_Vertex v[4] = {{{r.x * S, r.y * S}, {a.r, a.g, a.b, a.a}, {0, 0}}, {{(r.x + r.w) * S, r.y * S}, {a.r, a.g, a.b, a.a}, {0, 0}},
                       {{(r.x + r.w) * S, (r.y + r.h) * S}, {b.r, b.g, b.b, b.a}, {0, 0}}, {{r.x * S, (r.y + r.h) * S}, {b.r, b.g, b.b, b.a}, {0, 0}}};
    int i[6] = {0, 1, 2, 0, 2, 3};
    geo(nullptr, v, 4, i, 6);
}
void rectH(Rect r, Col a, Col b) { // left to right
    SDL_Vertex v[4] = {{{r.x * S, r.y * S}, {a.r, a.g, a.b, a.a}, {0, 0}}, {{(r.x + r.w) * S, r.y * S}, {b.r, b.g, b.b, b.a}, {0, 0}}, {{(r.x + r.w) * S, (r.y + r.h) * S}, {b.r, b.g, b.b, b.a}, {0, 0}}, {{r.x * S, (r.y + r.h) * S}, {a.r, a.g, a.b, a.a}, {0, 0}}}; int i[6] = {0, 1, 2, 0, 2, 3}; geo(nullptr, v, 4, i, 6);
}
void tex(SDL_Texture* t, Rect r, float al) {
    if (!t || al <= 0) return;
    if (dry) { pixels += r.w * r.h * S * S; return; }
    SDL_SetTextureAlphaMod(t, uint8_t(std::min(al, 1.f) * 255));
    SDL_FRect d{r.x * S, r.y * S, r.w * S, r.h * S};
    SDL_RenderCopyF(ren, t, nullptr, &d);
    SDL_SetTextureAlphaMod(t, 255);
}
void texRound(SDL_Texture* t, Rect r, float rad, float al, float u0, float v0, float u1, float v1) {
    if (!t) return;
    const int N = 10; std::vector<SDL_Vertex> v; std::vector<int> idx; uint8_t a = uint8_t(al * 255);
    auto add = [&](float x, float y) { v.push_back({{x * S, y * S}, {255, 255, 255, a}, {std::clamp(u0 + (x - r.x) / r.w * (u1 - u0), 0.f, 1.f), std::clamp(v0 + (y - r.y) / r.h * (v1 - v0), 0.f, 1.f)} /* SDL drops the whole shape if rounding leaves 0..1 */}); };
    add(r.x + r.w / 2, r.y + r.h / 2);
    float cx[4] = {r.x + r.w - rad, r.x + rad, r.x + rad, r.x + r.w - rad}, cy[4] = {r.y + r.h - rad, r.y + r.h - rad, r.y + rad, r.y + rad};
    for (int q = 0; q < 4; q++) for (int i = 0; i <= N; i++) { float th = (q + float(i) / N) * float(M_PI) / 2; add(cx[q] + std::cos(th) * rad, cy[q] + std::sin(th) * rad); }
    int n = (int)v.size() - 1;
    for (int i = 0; i < n; i++) { idx.push_back(0); idx.push_back(1 + i); idx.push_back(1 + (i + 1) % n); }
    geo(t, v.data(), (int)v.size(), idx.data(), (int)idx.size());
}
Fit fit(float tw, float th, Rect w, float zoom, float x, float y, float deg) {
    Fit f; float a = deg * float(M_PI) / 180, c = std::cos(a), s = std::sin(a), bw = std::fabs(w.w * c) + std::fabs(w.h * s), bh = std::fabs(w.w * s) + std::fabs(w.h * c); f.k = std::max(bw / tw, bh / th) * zoom; f.c = c / f.k; f.s = s / f.k; f.vw = bw / f.k; f.vh = bh / f.k; f.cx = f.vw / 2 + (tw - f.vw) * x; f.cy = f.vh / 2 + (th - f.vh) * y; f.tw = tw; f.th = th; return f;
}
static SDL_FPoint uvAt(const Fit& f, float dx, float dy, int flip) { float u = (f.cx + f.c * dx + f.s * dy) / f.tw, v = (f.cy - f.s * dx + f.c * dy) / f.th; if (flip & 1) u = 1 - u; if (flip & 2) v = 1 - v; return {std::clamp(u, 0.f, 1.f), std::clamp(v, 0.f, 1.f)}; }
void texFit(SDL_Texture* t, Rect r, float rad, float al, const Fit& f, int flip) {
    if (!t) return; const int N = 10; std::vector<SDL_Vertex> v; std::vector<int> idx; uint8_t a = uint8_t(std::clamp(al, 0.f, 1.f) * 255); float mx = r.x + r.w / 2, my = r.y + r.h / 2; auto add = [&](float x, float y) { v.push_back({{x * S, y * S}, {255, 255, 255, a}, uvAt(f, x - mx, y - my, flip)}); }; add(mx, my);
    float cx[4] = {r.x + r.w - rad, r.x + rad, r.x + rad, r.x + r.w - rad}, cy[4] = {r.y + r.h - rad, r.y + r.h - rad, r.y + rad, r.y + rad}; for (int q = 0; q < 4; q++) for (int i = 0; i <= N; i++) { float g = (q + float(i) / N) * float(M_PI) / 2; add(cx[q] + std::cos(g) * rad, cy[q] + std::sin(g) * rad); }
    int n = (int)v.size() - 1; for (int i = 0; i < n; i++) { idx.push_back(0); idx.push_back(1 + i); idx.push_back(1 + (i + 1) % n); } geo(t, v.data(), (int)v.size(), idx.data(), (int)idx.size());
}
void texWhole(SDL_Texture* t, Rect w, float al, const Fit& f, int flip) { // the complete picture as it lies behind the window
    if (!t) return; float mx = w.x + w.w / 2, my = w.y + w.h / 2, c = f.c * f.k, s = f.s * f.k; SDL_Vertex v[4]; uint8_t a = uint8_t(std::clamp(al, 0.f, 1.f) * 255); for (int i = 0; i < 4; i++) { float u = i == 1 || i == 2, y = i >= 2, px = (u * f.tw - f.cx) * f.k, py = (y * f.th - f.cy) * f.k; v[i] = {{(mx + c * px - s * py) * S, (my + s * px + c * py) * S}, {255, 255, 255, a}, {flip & 1 ? 1 - u : u, flip & 2 ? 1 - y : y}}; } int i[6] = {0, 1, 2, 0, 2, 3}; geo(t, v, 4, i, 6);
}
void texBand(SDL_Texture* t, Rect r, float rad, float x0, float x1, float u0, float v0, float u1, float v1, float al) {
    float a = std::max(x0, r.x), b = std::min(x1, r.x + r.w); if (!t || b - a < .25f) return; struct P { float x, y; }; std::vector<P> s, q; const int N = 8; float cx[4] = {r.x + r.w - rad, r.x + rad, r.x + rad, r.x + r.w - rad}, cy[4] = {r.y + r.h - rad, r.y + r.h - rad, r.y + rad, r.y + rad}; for (int c = 0; c < 4; c++) for (int i = 0; i <= N; i++) { float th = (c + float(i) / N) * float(M_PI) / 2; s.push_back({cx[c] + std::cos(th) * rad, cy[c] + std::sin(th) * rad}); }
    for (int side = 0; side < 2; side++) { float e = side ? b : a; auto in = [&](const P& p) { return side ? p.x <= e : p.x >= e; }; q.clear(); for (size_t i = 0; i < s.size(); i++) { P m = s[i], n = s[(i + 1) % s.size()]; if (in(m)) q.push_back(m); if (in(m) != in(n)) q.push_back({e, m.y + (n.y - m.y) * (e - m.x) / (n.x - m.x)}); } s = q; } if (s.size() < 3) return;
    std::vector<SDL_Vertex> v; std::vector<int> idx; uint8_t k = uint8_t(std::clamp(al, 0.f, 1.f) * 255); for (auto& p : s) v.push_back({{p.x * S, p.y * S}, {255, 255, 255, k}, {std::clamp(u0 + (p.x - x0) / (x1 - x0) * (u1 - u0), 0.f, 1.f), std::clamp(v0 + (p.y - r.y) / r.h * (v1 - v0), 0.f, 1.f)}}); for (int i = 1; i + 1 < (int)s.size(); i++) { idx.push_back(0); idx.push_back(i); idx.push_back(i + 1); } geo(t, v.data(), (int)v.size(), idx.data(), (int)idx.size());
}
void icon(const std::string& name, float cx, float cy, float size, Col c) {
    auto it = icons.find(name);
    if (it == icons.end()) { SDL_RWops* rw = whole(resDir + "/icons/" + name + ".png"); SDL_Surface* p = rw ? IMG_Load_RW(rw, 1) : nullptr; SDL_Texture* t = made(p); if (p) SDL_FreeSurface(p); if (p && !t) return; it = icons.emplace(name, t).first; }
    if (!it->second) return;
    SDL_SetTextureColorMod(it->second, c.r, c.g, c.b);
    tex(it->second, {cx - size / 2, cy - size / 2, size, size}, c.a / 255.f);
}
void sprite(const std::string& name, float cx, float cy, float size, float deg, float al) {
    icon(name, cx, cy, size, {255, 255, 255, 0}); auto got = icons.find(name); SDL_Texture* t = got == icons.end() ? nullptr : got->second; if (!t || al <= 0) return; // loads it if needed
    if (dry) { pixels += size * size * S * S; return; }
    SDL_SetTextureAlphaMod(t, uint8_t(std::min(1.f, al) * 255)); SDL_FRect d{(cx - size / 2) * S, (cy - size / 2) * S, size * S, size * S}; SDL_RenderCopyExF(ren, t, nullptr, &d, deg, nullptr, SDL_FLIP_NONE); SDL_SetTextureAlphaMod(t, 255);
}
std::vector<std::string> lemon; static int faceNo; static bool slant; void face(int f, bool italic) { faceNo = std::clamp(f, 0, 8); slant = italic; }
static std::string kind(bool bold) { return std::string(1, char('0' + faceNo * 4 + slant * 2 + bold)); } // part of every key, so words in two typefaces never share a picture
static TTF_Font* font(float size, int which) { // 0 medium, 1 bold, 2 and up fallbacks; a tile's own typeface and slant sit on top of that
    int own = which < 2 ? faceNo : 0, px = (int)std::lround(size * S), key = (px * 16 + which) * 32 + own * 2 + slant;
    auto it = fonts.find(key);
    if (it != fonts.end()) return it->second;
    static const char* own_[] = {"", "serif", "poster", "hand", "brush", "round", "type", "pixel"}; const bool milk = own == 8; std::string p = milk ? (lemon.size() == 4 ? lemon[(which == 1) + (slant ? 2 : 0)] : "") : own ? resDir + "/fonts/tile/" + own_[own] + ".ttf" : which >= 2 ? (which - 2 < (int)fallbacks.size() ? fallbacks[which - 2] : "") : resDir + (which ? "/fonts/bold.ttf" : "/fonts/medium.ttf");
    SDL_RWops* rw = p.empty() ? nullptr : whole(p); TTF_Font* f = rw ? TTF_OpenFontRW(rw, 1, px) : nullptr; if (f) { TTF_SetFontHinting(f, TTF_HINTING_NONE); if (!milk && (slant || (own && which == 1))) TTF_SetFontStyle(f, (slant ? TTF_STYLE_ITALIC : 0) | (own && which == 1 ? TTF_STYLE_BOLD : 0)); } return fonts[key] = f; // hinting swallows the dots on small letters
}
void freshFaces() { for (auto i = fonts.begin(); i != fonts.end();) i = i->second ? std::next(i) : fonts.erase(i); widths.clear(); } // a font that was missing may be there now
static int missing(TTF_Font* f, const std::string& s) { // how many of the characters this font can't draw
    int bad = 0; for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i]; uint32_t cp = c; int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        if (n > 1) { cp = c & (0xFF >> (n + 1)); for (int k = 1; k < n && i + k < s.size(); k++) cp = cp << 6 | (s[i + k] & 0x3F); }
        if (cp >= 32 && !TTF_GlyphIsProvided32(f, cp)) bad++; i += n;
    } return bad;
}
static TTF_Font* pick(const std::string& s, float size, bool bold) { // a string is drawn in one font: ours, or the system font that knows most of it
    TTF_Font* f = font(size, bold); if (!f) return f; int least = missing(f, s); for (int k = 0; least && k < (int)fallbacks.size(); k++) if (TTF_Font* g = font(size, 2 + k)) { int m = missing(g, s); if (m < least) { least = m; f = g; } } return f;
}
bool knows(const std::string& s) { TTF_Font* f = pick(s, 20, false); return f && !missing(f, s); }
static const Txt* get(const std::string& s, float size, bool bold) {
    if (s.empty()) return nullptr;
    std::string k = std::to_string((int)std::lround(size * S)) + kind(bold) + s;
    auto it = texts.find(k);
    if (it == texts.end()) {
        TTF_Font* f = pick(s, size, bold);
        SDL_Surface* sf = f ? TTF_RenderUTF8_Blended(f, s.c_str(), {255, 255, 255, 255}) : nullptr;
        if (!sf) return nullptr;
        Txt t{made(sf), sf->w / S, sf->h / S, frameNo}; SDL_FreeSurface(sf); if (!t.t) return nullptr;
        it = texts.emplace(k, t).first;
    }
    it->second.used = frameNo;
    return &it->second;
}
int ps = 0;
std::string named(const std::string& k) { // 1 to 4 stand for the four shapes
    if (!ps) return k == "–" ? "-" : k; static const std::map<std::string, std::string> m = {{"A", "\x01"}, {"B", "\x02"}, {"X", "\x03"}, {"Y", "\x04"}, {"L", "L1"}, {"R", "R1"}, {"ZL", "L2"}, {"ZR", "R2"}, {"LS", "L3"}, {"RS", "R3"}, {"+", "Options"}}; if (k == "-" || k == "–") return ps == 4 ? "Share" : "Create"; auto i = m.find(k); return i == m.end() ? k : i->second;
}
static std::string filled(const std::string& s) { // {A} and its relatives, for the controller in use
    std::string o; for (size_t i = 0; i < s.size(); i++) { size_t e = s[i] == '{' ? s.find('}', i) : std::string::npos; if (e != std::string::npos && e - i <= 4) { std::string k = s.substr(i + 1, e - i - 1); if (k == "A" || k == "B" || k == "X" || k == "Y" || k == "L" || k == "R" || k == "ZL" || k == "ZR" || k == "LS" || k == "RS" || k == "+" || k == "-") { o += named(k); i = e; continue; } } o += s[i]; } return o;
}
static bool marked(const std::string& s) { for (char c : s) if (c >= 1 && c <= 4) return true; return false; }
static void shapeAt(int k, float cx, float cy, float r, float w, Col base) { static const uint32_t col[] = {0, 0xE5484D, 0x5B8DE0, 0x2FB68A, 0xD66BB0}; Col c = ps == 5 ? base : Col{uint8_t(col[k] >> 16), uint8_t(col[k] >> 8), uint8_t(col[k]), base.a}; /* a DualSense has them in one color */ if (k == 1) ring({cx - r, cy - r, 2 * r, 2 * r}, r, w, c); else if (k == 2) { float q = r * .78f; line(cx - q, cy - q, cx + q, cy + q, w, c); line(cx - q, cy + q, cx + q, cy - q, w, c); } else if (k == 3) { float h = r * 1.02f, b = r * .62f, a = r * .98f; line(cx, cy - h, cx + a, cy + b, w, c); line(cx + a, cy + b, cx - a, cy + b, w, c); line(cx - a, cy + b, cx, cy - h, w, c); } else { float q = r * .80f; line(cx - q, cy - q, cx + q, cy - q, w, c); line(cx + q, cy - q, cx + q, cy + q, w, c); line(cx + q, cy + q, cx - q, cy + q, w, c); line(cx - q, cy + q, cx - q, cy - q, w, c); } }
void button(const std::string& k, float cx, float cy, float d, Col c) {
    ring({cx - d / 2, cy - d / 2, d, d}, d / 2, 1.8f, c); std::string n = named(k); if (n.size() == 1 && n[0] <= 4) { shapeAt(n[0], cx, cy, d * .25f, std::max(1.7f, d * .085f), c); return; }
    if (n == "Options") { for (int i = -1; i <= 1; i++) line(cx - d * .19f, cy + i * d * .15f, cx + d * .19f, cy + i * d * .15f, d * .075f, c); return; } if (n == "Create" || n == "Share") { for (int i = -1; i <= 1; i++) line(cx + i * d * .10f, cy + d * .15f + std::abs(i) * d * .03f, cx + i * d * .21f, cy - d * .17f + std::abs(i) * d * .05f, d * .075f, c); return; }
    text(n == "-" ? "–" : n, cx, cy, d * (n.size() > 1 && n != "–" ? .46f : .585f), c, true, C);
}
float textW(const std::string& s, float size, bool bold) {
    if (s.find('{') != std::string::npos) { std::string o = filled(s); if (o != s) return textW(o, size, bold); } if (marked(s)) { float w = 0; std::string p; for (char c : s) if (c >= 1 && c <= 4) { w += textW(p, size, bold) + size * 1.02f; p.clear(); } else p += c; return w + textW(p, size, bold); }
    if (s.empty()) return 0; std::string k = std::to_string((int)std::lround(size * S)) + kind(bold) + s; auto it = widths.find(k); if (it != widths.end()) return it->second; // measuring is slow on the console, and menus ask for the same words every frame
    int w = 0; TTF_Font* f = pick(s, size, bold); if (f) TTF_SizeUTF8(f, s.c_str(), &w, nullptr); if (widths.size() > 4000) widths.clear(); return widths[k] = w / S;
}
static void chop(std::string& s) { while (!s.empty() && (s.back() & 0xC0) == 0x80) s.pop_back(); if (!s.empty()) s.pop_back(); }
static std::string ellip(std::string s, float size, bool bold, float maxW) {
    static std::unordered_map<std::string, std::string> memo;
    if (textW(s, size, bold) <= maxW) return s;
    std::string k = std::to_string(int(size * 10)) + "|" + std::to_string(int(maxW)) + kind(bold) + s;
    auto it = memo.find(k); if (it != memo.end()) return it->second;
    if (memo.size() > 2000) memo.clear();
    while (!s.empty() && textW(s + "…", size, bold) > maxW) chop(s);
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return memo[k] = s + "…";
}
float text(const std::string& str, float x, float y, float size, Col c, bool bold, Align al, float maxW) {
    if (str.find('{') != std::string::npos) { std::string o = filled(str); if (o != str) return text(o, x, y, size, c, bold, al, maxW); }
    if (marked(str)) { float w = textW(str, size, bold); if (maxW > 0 && w > maxW) { size *= maxW / w; w = maxW; } float at = al == L ? x : al == C ? x - w / 2 : x - w; std::string p; auto put = [&] { if (!p.empty()) { text(p, at, y, size, c, bold); at += textW(p, size, bold); p.clear(); } }; for (char q : str) if (q >= 1 && q <= 4) { put(); shapeAt(q, at + size * .51f, y + size * .02f, size * .36f, std::max(1.5f, size * .11f), c); at += size * 1.02f; } else p += q; put(); return w; } // a shape stands between the words
    std::string s = maxW > 0 ? ellip(str, size, bold, maxW) : str;
    const Txt* t = get(s, size, bold);
    if (!t) return 0;
    SDL_SetTextureColorMod(t->t, c.r, c.g, c.b);
    float px = al == L ? x : al == C ? x - t->w / 2 : x - t->w;
    tex(t->t, {std::round(px * S) / S, std::round((y - t->h / 2) * S) / S, t->w, t->h}, c.a / 255.f); // y is the vertical centre
    return t->w;
}
std::vector<std::string> wrap(const std::string& s, float size, bool bold, float maxW, size_t maxLines) {
    if (s.find('{') != std::string::npos) { std::string o = filled(s); if (o != s) return wrap(o, size, bold, maxW, maxLines); }
    std::string key = std::to_string(int(size * 10)) + kind(bold) + std::to_string(int(maxW)) + "/" + std::to_string(maxLines) + "|" + s; auto memo = wraps.find(key); if (memo != wraps.end()) return memo->second; if (wraps.size() > 300) wraps.clear();
    std::vector<std::string>& out = wraps[key]; std::string line; size_t i = 0;
    while (i < s.size()) {
        size_t e = s.find_first_of(" \n", i); if (e == std::string::npos) e = s.size();
        std::string w = s.substr(i, e - i), t = line.empty() ? w : line + " " + w;
        if (!line.empty() && textW(t, size, bold) > maxW) { 
            if (out.size() + 1 == maxLines) { out.push_back(ellip(line + " " + s.substr(i), size, bold, maxW)); return out; }
            out.push_back(line); line = w;
        } else line = t;
        i = e + 1;
    }
    if (!line.empty()) out.push_back(ellip(line, size, bold, maxW));
    return out;
}
Cut::Cut(Rect r) { had = SDL_RenderIsClipEnabled(ren); SDL_RenderGetClipRect(ren, &was); SDL_Rect q{int(std::lround(r.x * S)), int(std::lround(r.y * S)), int(std::lround((r.x + r.w) * S)) - int(std::lround(r.x * S)), int(std::lround((r.y + r.h) * S)) - int(std::lround(r.y * S))}, m = q; if (had && !SDL_IntersectRect(&q, &was, &m)) m = {-9, -9, 1, 1}; if (m.w < 1 || m.h < 1) m = {-9, -9, 1, 1}; SDL_RenderSetClipRect(ren, &m); }
Cut::~Cut() { SDL_RenderSetClipRect(ren, had ? &was : nullptr); }
void textHalf(const std::string& s, float cx, float cy, float size, Col c, bool top, float k) {
    const Txt* t = get(s, size, true); if (!t || k <= 0) return; int tw, th; SDL_QueryTexture(t->t, nullptr, nullptr, &tw, &th); if (dry) { pixels += t->w * t->h / 2 * k * S * S; return; } SDL_Rect a{0, top ? 0 : th / 2, tw, top ? th / 2 : th - th / 2}; float h = t->h * a.h / th * k; SDL_FRect d{(cx - t->w / 2) * S, (top ? cy - h : cy) * S, t->w * S, h * S}; SDL_SetTextureColorMod(t->t, c.r, c.g, c.b); SDL_SetTextureAlphaMod(t->t, c.a); SDL_RenderCopyF(ren, t->t, &a, &d); SDL_SetTextureAlphaMod(t->t, 255);
}
void clip(const Rect* r) {
    if (!r) { SDL_RenderSetClipRect(ren, nullptr); return; }
    SDL_Rect q{int(r->x * S), int(r->y * S), int(r->w * S), int(r->h * S)};
    SDL_RenderSetClipRect(ren, &q);
}
static SDL_Texture* canvas(int w, int h) { // a picture to draw into. SDL does not report when the graphics memory is full, and drawing into such a picture ends the app (seen on the console when a game opened)
    typedef unsigned (*Ask)(); static Ask ask = (Ask)SDL_GL_GetProcAddress("glGetError"); if (full()) { refused++; return nullptr; } if (ask) for (int i = 0; i < 8 && ask(); i++) {} SDL_Texture* t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, w, h); if (t && ask && ask()) { SDL_DestroyTexture(t); t = nullptr; } if (!t) refused++; return t;
}
bool hold(bool on) {
    if (!on) { SDL_SetRenderTarget(ren, nullptr); return true; } int w = int(1280 * S), h = int(720 * S), kw = 0, kh = 0; if (kept) SDL_QueryTexture(kept, nullptr, nullptr, &kw, &kh); if (kept && (kw != w || kh != h)) drop();
    if (!kept) { if (!SDL_RenderTargetSupported(ren)) return false; kept = canvas(w, h); if (!kept) return false; SDL_SetTextureBlendMode(kept, SDL_BLENDMODE_NONE); } return SDL_SetRenderTarget(ren, kept) == 0;
}
void held() { if (kept) tex(kept, {0, 0, 1280, 720}); }
void heldPart(Rect f, Rect t) { if (!kept) return; SDL_Rect a{int(f.x * S), int(f.y * S), int(f.w * S), int(f.h * S)}; SDL_FRect d{t.x * S, t.y * S, t.w * S, t.h * S}; if (dry) { pixels += d.w * d.h; return; } SDL_RenderCopyF(ren, kept, &a, &d); }
void heldIn(Rect r) { if (kept) tex(kept, r); }
void drop() { if (kept) SDL_DestroyTexture(kept); kept = nullptr; }
struct Soft { SDL_Texture *t, *of; int kind; uint32_t used; }; static std::map<std::string, Soft> softs;
static void dropSoft() { for (auto& f : softs) SDL_DestroyTexture(f.second.t); softs.clear(); }
SDL_Texture* filtered(const std::string& key, SDL_Texture* t, int kind_, int amount, bool moves) {
    int kind = kind_; amount = std::clamp(amount, 1, 10); const int code = kind * 100 + amount;
    if (!t || kind < 1 || kind > 2 || dry) return t; for (auto i = softs.begin(); i != softs.end();) if (frameNo - i->second.used > 90) { SDL_DestroyTexture(i->second.t); i = softs.erase(i); } else ++i;
    auto i = softs.find(key); if (i != softs.end() && !moves && i->second.of == t && i->second.kind == code) { i->second.used = frameNo; return i->second.t; } int w, h; if (SDL_QueryTexture(t, nullptr, nullptr, &w, &h) || w < 1 || h < 1 || !SDL_RenderTargetSupported(ren)) return t;
    SDL_Texture* was = SDL_GetRenderTarget(ren); SDL_Rect cut; bool cutting = SDL_RenderIsClipEnabled(ren); SDL_RenderGetClipRect(ren, &cut); std::vector<SDL_Texture*> spent; auto step = [&](SDL_Texture* from, int W, int H) { SDL_Texture* o = canvas(W, H); if (!o) return (SDL_Texture*)nullptr; SDL_BlendMode m; Uint8 a, r, g, b; SDL_GetTextureBlendMode(from, &m); SDL_GetTextureAlphaMod(from, &a); SDL_GetTextureColorMod(from, &r, &g, &b); SDL_SetTextureBlendMode(from, SDL_BLENDMODE_NONE); SDL_SetTextureAlphaMod(from, 255); SDL_SetTextureColorMod(from, 255, 255, 255); SDL_SetRenderTarget(ren, o); SDL_RenderSetClipRect(ren, nullptr); SDL_RenderCopy(ren, from, nullptr, nullptr); SDL_SetTextureBlendMode(from, m); SDL_SetTextureAlphaMod(from, a); SDL_SetTextureColorMod(from, r, g, b); if (from != t) spent.push_back(from); return o; };
    static const int fine[] = {120, 88, 64, 48, 34, 27, 21, 16, 12, 8}, soft[] = {96, 64, 44, 30, 20, 15, 11, 8, 6, 4}; int most = (kind == 1 ? soft : fine)[amount - 1]; float k = std::min(1.f, float(most) / std::max(w, h)); int sw = std::max(2, int(w * k + .5f)), sh = std::max(2, int(h * k + .5f)); SDL_Texture* n = t; std::vector<std::pair<int, int>> path; for (int a = w / 2, b = h / 2; a > sw * 1.5f && b > sh * 1.5f; a /= 2, b /= 2) path.push_back({a, b}); path.push_back({sw, sh}); if (kind == 1) for (int q : {2, 4, 8}) path.push_back({sw * q, sh * q}); // halved again and again, so every pixel counts; a blur grows back in small steps
    for (auto& p : path) { SDL_Texture* o = step(n, p.first, p.second); if (!o) break; n = o; } SDL_SetRenderTarget(ren, was); SDL_RenderSetClipRect(ren, cutting ? &cut : nullptr); for (auto* x : spent) if (x != n) SDL_DestroyTexture(x); if (n == t) return t;
    SDL_SetTextureBlendMode(n, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(n, kind == 2 ? SDL_ScaleModeNearest : SDL_ScaleModeLinear); if (i != softs.end()) { SDL_DestroyTexture(i->second.t); i->second = {n, t, code, frameNo}; } else softs[key] = {n, t, code, frameNo}; return n;
}
SDL_Texture* picture(const uint8_t* p, int w, int h) { SDL_Texture* t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h); if (t) { SDL_UpdateTexture(t, nullptr, p, w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); } return t; }
void endFrame() {
    SDL_RenderPresent(ren);
    if (++frameNo % 30 == 0) // every word is a small picture of its own on the graphics chip: keep the ones in use, and never a crowd
        for (auto it = texts.begin(); it != texts.end();)
            if (frameNo - it->second.used > (texts.size() > 260 ? 20 : 120)) { SDL_DestroyTexture(it->second.t); it = texts.erase(it); } else ++it;
}
}
