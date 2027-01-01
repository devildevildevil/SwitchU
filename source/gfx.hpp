#pragma once
#include <SDL2/SDL.h>
#include <string>
#include <vector>

struct Col { uint8_t r, g, b, a; };
inline Col rgb(uint32_t h, float a = 1) { return {uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), uint8_t(a * 255 + .5f)}; }
inline Col fade(Col c, float a) { c.a = uint8_t(c.a * (a < 0 ? 0 : a > 1 ? 1 : a)); return c; }
inline Col mix(Col a, Col b, float t) {
    auto m = [t](uint8_t x, uint8_t y) { return uint8_t(x + (y - x) * t); };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)};
}
struct Rect { float x, y, w, h; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
inline Rect grow(Rect r, float d) { return {r.x - d, r.y - d, r.w + 2 * d, r.h + 2 * d}; }

// All coordinates are in 1280x720 units; the renderer scales them to the real output.
namespace gfx {
extern SDL_Renderer* ren;
extern float S;
bool init(SDL_Window* w, int outW, const std::string& res, const std::string& fallback);
void quit();
void rr(Rect r, float rad, Col top, Col bottom);
inline void rr(Rect r, float rad, Col c) { rr(r, rad, c, c); }
void ring(Rect r, float rad, float thick, Col c);
void rrG(Rect r, float rad, Col a, Col b, float phase = 0);              // colours turn around the shape
void ringG(Rect r, float rad, float thick, Col a, Col b, float phase);
void paper(Col top, Col bottom, Col dot); // opaque background, painted once and reused
void resize(int outW);                    // new output size: drops everything baked at the old one
extern bool lite;                         // skip soft shadows
extern bool dry; extern double pixels;    // measuring only
void glow(Rect r, float rad, float spread, Col c);
void rect(Rect r, Col top, Col bottom);
void wave(float y, float amp, float len, float phase, float bottom, Col top, Col foot); // the screen below a slow curve
void shine(Rect r, float rad, float k, float al); // a slanted band of light crossing a rounded tile, k from 0 (left) to 1 (right)
void line(float x0, float y0, float x1, float y1, float w, Col c); // round ends, soft edges
void rectH(Rect r, Col left, Col right);
void tex(SDL_Texture* t, Rect r, float alpha = 1);
void texRound(SDL_Texture* t, Rect r, float rad, float alpha, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1);
void texBand(SDL_Texture* t, Rect r, float rad, float x0, float x1, float u0, float v0, float u1, float v1, float alpha); // the part of a rounded tile between two x positions
void icon(const std::string& name, float cx, float cy, float size, Col c);
void sprite(const std::string& name, float cx, float cy, float size, float deg, float alpha);
struct Fit { float k, c, s, vw, vh, cx, cy, tw, th; }; // a turned picture behind a window: k its scale; c, s the turn; vw, vh how much of it the window needs; cx, cy the spot in the middle
Fit fit(float tw, float th, Rect w, float zoom, float x, float y, float deg);
void texFit(SDL_Texture* t, Rect r, float rad, float alpha, const Fit& f, int flip); void texWhole(SDL_Texture* t, Rect window, float alpha, const Fit& f, int flip); // flip: 1 left and right, 2 top and bottom
extern std::vector<std::string> lemon; /* its files: regular, bold, italic, bold italic */ void face(int f, bool italic); void freshFaces(); // the typeface for what follows: 0 ours, 1 to 8 those of text tiles; 8 is Lemon Milk, which the user puts on the card. Set it back to 0
enum Align { L, C, R };
float text(const std::string& s, float x, float y, float size, Col c, bool bold = false, Align a = L, float maxW = 0);
extern int ps; // the controller in use: 0 Nintendo, 4 and 5 PlayStation. Words write a button as {A}, {ZL} or {+}, and it shows the way that controller names it
std::string named(const std::string& k); void button(const std::string& k, float cx, float cy, float d, Col c); // a button in its ring
float textW(const std::string& s, float size, bool bold = false); extern int refused; bool full(); int textures(); void lighten(); bool knows(const std::string& s); // some font here can draw all of it
std::vector<std::string> wrap(const std::string& s, float size, bool bold, float maxW, size_t maxLines);
void clip(const Rect* r); struct Cut { SDL_Rect was; bool had; Cut(Rect r); ~Cut(); }; // draw only inside r for a while, also inside a clip that is already there
void textHalf(const std::string& s, float cx, float cy, float size, Col c, bool top, float k); // the upper or lower half of a bold word, folded towards the middle: k from 1 (flat) to 0
bool hold(bool on);                       // paint into a kept picture instead of the screen; false when the console can't
void held(); void heldIn(Rect r); void heldPart(Rect from, Rect to); void drop();                 // show the kept picture; let it go
SDL_Texture* picture(const uint8_t* rgba, int w, int h);
SDL_Texture* filtered(const std::string& key, SDL_Texture* t, int kind, int amount, bool moves); // 1 blur, 2 pixels, amount 1 to 10: a small copy, kept while it is in use
void endFrame();
}
