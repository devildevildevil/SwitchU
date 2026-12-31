#pragma once
// The keyboard, drawn in our own look. It runs until the text is ready, like the console's own one. Finger, buttons, or a real keyboard on a PC.
#include "gfx.hpp"
#include "library.hpp"
#include "platform.hpp"
#include "typing.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#ifndef __SWITCH__
#include <SDL2/SDL_image.h>
#endif
namespace keys {
struct Look { bool light, flat; Col panelA, panelB, card, text, dim, accent, a, b, shade; std::function<void()> tick; size_t most = 100; }; // tick: the sound of a key
enum Lang { English, Portuguese, Japanese, Korean, Special, LANGS };
class Board {
    enum Act { Put, Mark, Jamo, Kana, Voice, Small, Del, Shift, Page, Tongue, Space, Prev, Next, Cancel, Done }; struct Key { Rect r; std::string s; Act act; const char* tip; }; std::vector<Key> ks; std::vector<Rect> choice; typing::Line l; int page = 0, shift = 0, f = 0, buzzing = 0; float t = 0, time = 0, rep = 0, hot = 9; uint32_t prev = ~0u; bool touch0 = true; int finger = -1, lit = -1; Look k; std::string prompt;
    static int& lang() { static int v = English; return v; }
    struct Sheet { const char* name; std::vector<std::vector<std::string>> rows; bool shift = false; Act act = Put; };
    static std::vector<Sheet> sheets(int lang) {
        auto rows = [](std::initializer_list<const char*> r) { std::vector<std::vector<std::string>> v; for (auto* x : r) v.push_back(typing::split(x)); return v; };
        Sheet abc{"abc", rows({"1234567890", "qwertyuiop'", "asdfghjkl-_", "zxcvbnm,./"}), true}, sign{"!#1", rows({"1234567890", "!@#$%&*()=+", ":;\"'?~^{}[]", "<>|\\`´°,./"}), true}, marks{"áñ", rows({"1234567890", "áàâãäéèêíìî", "óòôõöúùûüçñ", "åæøœß¡ý,./"}), true};
        switch (lang) {
        case Portuguese: { Sheet pt{"abc", rows({"1234567890", "qwertyuiop´", "asdfghjklç~", "zxcvbnm,.^"}), true}; Sheet more{"áã", rows({"1234567890", "áàâãéêíóôõú", "ÁÀÂÃÉÊÍÓÔÕÚ", "üÜçÇªº€?!/"}), true}; return {pt, more, sign}; }
        case Korean: { Sheet ko{"가나", rows({"1234567890", "ㅂㅈㄷㄱㅅㅛㅕㅑㅐㅔ'", "ㅁㄴㅇㄹㅎㅗㅓㅏㅣ-~", "ㅋㅌㅊㅍㅠㅜㅡ,.?"}), true, Jamo}; Sheet more{"!#1", rows({"1234567890", "!@#₩%&*()=+", ":;\"'?~^{}[]", "「」『』·…※,./"}), true}; return {ko, more, abc}; }
        case Japanese: { Sheet hi{"かな", rows({"あかさたなはまやらわ", "いきしちにひみ「りを", "うくすつぬふむゆるん", "えけせてねへめ」れ、", "おこそとのほもよろ。"}), false, Kana}, ka = hi; ka.name = "カナ"; for (auto& r : ka.rows) for (auto& x : r) x = typing::Japanese::kata(x); Sheet more{"記号", rows({"1234567890", "！？・…ー〜（）『』々", "【】〈〉《》＝＋－／＆", "￥％＠＃＊：；〒※〆"}), true}; return {hi, ka, abc, more}; }
        case Special: { Sheet a{"★♥", rows({"★☆♥♡♦♢♣♠●○", "◎◇◆□■△▲▽▼※†", "♪♫♬♩♭♯☀☁☂☎☺", "←↑→↓↔⇒∞✿❀✖✔"})}, c{"¤°º", rows({"¤ø°º¨´`¸·•", "˜¯¬¦¶§©®™¡‡", "«»‹›“”„‚‘’…", "×÷±√≈≠≤≥∂∑Ω"})}, d{"αв¢", rows({"αвс∂єƒgнιנ", "кℓмησρqяѕтυ", "νωχуzßÐ€£¥¢", "ÅÆØŦłŋđħƒµπ"})}, e{"·.¸", {}};
            e.rows = {{"¸.·´¯`·.¸", "(¯`·._.·", "·._.·´¯)", "♪♫♪"}, {"×÷·.·´¯`·)»", "«(·´¯`·.·÷×", "-=[", "]=-", "ミ★"}, {"★彡", "(^_^)", "(>_<)", "(T_T)", "(*-*)"}, {"o.O", "\\o/", "¬¬", "<3 <3", "XD"}}; std::vector<Sheet> all{a, c, d, e}; for (auto& p : all) for (auto& r : p.rows) { r.erase(std::remove_if(r.begin(), r.end(), [](const std::string& x) { return !gfx::knows(x); }), r.end()); if (r.empty()) r.push_back("*"); } return all; } // a sign without a picture in the console's fonts gets no key
        default: return {abc, sign, marks}; }
    }
    static const std::string& words() { static std::string s; static bool got = false; if (!got) { got = true; std::vector<uint8_t> b; if (readFile(plat::res() + "/keys/japanese.txt", b)) s.assign(b.begin(), b.end()); } return s; }
    void build() {
        auto all = sheets(lang()); page %= int(all.size()); Sheet& s = all[page]; ks.clear(); int R = int(s.rows.size()); bool kana = s.act == Kana; float X = 116, Y = 408, W = 1056, H = R > 4 ? 51 : 61, tall = H - 7; auto add = [&](float x, float y, float w, const std::string& c, Act a, const char* tip = "") { ks.push_back({{X + x, Y + y * H, w - 8, tall}, c, a, tip}); };
        for (int r = 0; r < R; r++) { auto& v = s.rows[r]; float n = float(v.size()) + (kana || r == 0 ? 1 : 0) + (s.shift && r == R - 1 ? 1 : 0), w = W / n, x = 0; if (s.shift && r == R - 1) { add(0, r, w, "Shift", Shift, "ZL"); x = w; }
            for (auto& c : v) { Act a = s.act == Jamo && typing::code(c) < 0x3131 ? Put : s.act; if (lang() == Portuguese && page == 0 && c.size() <= 2 && (c == "´" || c == "^" || c == "~")) a = Mark; add(x, r, w, shift ? typing::upper(c) : c, a); x += w; }
            if (kana) { static const char* n5[] = {"Delete", "゛ ゜", "小", "ー", "？"}; static const Act a5[] = {Del, Voice, Small, Kana, Put}; add(x, r, w, n5[r], a5[r], r ? r == 1 ? "ZL" : "" : "B"); } else if (r == 0) add(x, 0, w, "Delete", Del, "B"); }
        static const char* names[] = {"English", "Português", "日本語", "한국어", "★ 90s"}; bool conv = lang() == Japanese && (l.picked() >= 0 || !l.kana().empty()); add(0, R, 120, all[(page + 1) % all.size()].name, Page, "ZR"); add(120, R, 84, "", Prev, "L"); add(204, R, 84, "", Next, "R"); add(288, R, 144, names[lang()], Tongue, "–"); add(432, R, 288, conv ? "変換" : "Space", Space, "Y"); add(720, R, 144, "Cancel", Cancel, "X"); add(864, R, 192, "Done", Done, "+");
    }
    void act(int i) {
        if (i < 0 || i >= (int)ks.size()) return; lit = i; hot = 0; if (k.tick) k.tick(); plat::buzz(true); buzzing = 1 + std::max(1, plat::buzzLevel); Key q = ks[i];
        switch (q.act) { case Put: case Kana: l.put(q.s); break; case Jamo: l.jamo(q.s); break; case Mark: l.mark(q.s); break; case Voice: if (l.at) l.change(typing::Japanese::voice(l.c[l.at - 1])); break; case Small: if (l.at) l.change(typing::Japanese::small(l.c[l.at - 1])); break;
            case Space: if (lang() != Japanese || !l.convert(words())) l.put(" "); break; case Del: l.erase(); break; case Shift: shift = (shift + 1) % 3; break; case Page: page++; shift = 0; break; case Tongue: l.settle(); lang() = (lang() + 1) % LANGS; page = shift = 0; break; case Prev: l.step(-1); break; case Next: l.step(1); break; case Cancel: done = true; break; case Done: l.settle(); ok = !l.c.empty(); done = true; break; }
        if (shift == 1 && (q.act == Put || q.act == Jamo)) shift = 0; Act was = q.act; build(); time = 0; if (was == Page || was == Tongue) { for (int j = 0; j < (int)ks.size(); j++) if (ks[j].act == was) lit = j; } float best = 1e9f; int to = f; for (int j = 0; j < (int)ks.size(); j++) { float d = std::fabs(ks[j].r.x + ks[j].r.w / 2 - focus0.x) + std::fabs(ks[j].r.y + ks[j].r.h / 2 - focus0.y) * 2; if (d < best) { best = d; to = j; } } f = to; // the ring stays where it was, also when the keys change
    }
    struct { float x = 160, y = 490; } focus0; void aim() { focus0.x = ks[f].r.x + ks[f].r.w / 2; focus0.y = ks[f].r.y + ks[f].r.h / 2; }
    int find(Act a) const { for (int i = 0; i < (int)ks.size(); i++) if (ks[i].act == a) return i; return -1; }
    void move(int dx, int dy) { Rect a = ks[f].r; float ax = a.x + a.w / 2, ay = a.y, best = 1e9f; int to = f; for (int i = 0; i < (int)ks.size(); i++) { Rect b = ks[i].r; if (dx ? std::fabs(b.y - ay) > 1 || (b.x - a.x) * dx <= 0 : (b.y - ay) * dy <= 0) continue; float s = dx ? std::fabs(b.x - a.x) : std::fabs(b.y - ay) * 20 + std::max(0.f, std::fabs(b.x + b.w / 2 - ax) - b.w / 2 + 4); if (s < best) { best = s; to = i; } } if (to == f) { for (int i = 0; i < (int)ks.size(); i++) if (dx && std::fabs(ks[i].r.y - ay) < 1 && (to == f || (ks[i].r.x - ks[to].r.x) * dx < 0)) to = i; } f = to; aim(); } // off one side, back in on the other
public:
    bool done = false, ok = false;
    Board(const std::string& p, const std::string& s, const Look& x) : k(x), prompt(p) { l.most = x.most; l.set(s); build(); for (int i = 0; i < (int)ks.size(); i++) if (ks[i].r.y > 409 && f == 0) f = i; aim(); }
    ~Board() { plat::buzz(false); }
    std::string text() const { return typing::join(l.c); }
    void insert(const std::string& s) { l.put(s); time = 0; } void erase() { l.erase(); time = 0; } void step(int d) { l.step(d); time = 0; }
    void frame(const Input& in, float dt) {
        if (buzzing && !--buzzing) plat::buzz(false); t = std::min(1.f, t + dt * 6); time += dt; hot += dt; uint32_t dn = in.held & ~prev; const uint32_t again = B_UP | B_DOWN | B_LEFT | B_RIGHT | B_B | B_L | B_R; if (dn) rep = .36f; else if ((in.held & again & prev) && (rep -= dt) <= 0) { rep = .06f; dn = in.held & again; } prev = in.held;
        if (in.touching && !touch0) { finger = -1; bool hit = false; for (size_t i = 0; i < choice.size(); i++) if (choice[i].has(in.tx, in.ty)) { l.choose(int(i)); l.settle(); build(); hit = true; if (k.tick) k.tick(); break; } if (!hit) for (int i = 0; i < (int)ks.size(); i++) if (grow(ks[i].r, 4).has(in.tx, in.ty)) { finger = i; act(i); break; } } touch0 = in.touching; if (dn) finger = -1; if (done) return;
        if (dn & B_LEFT) move(-1, 0); if (dn & B_RIGHT) move(1, 0); if (dn & B_UP) move(0, -1); if (dn & B_DOWN) move(0, 1);
        if (dn & B_A) act(f); else if (dn & B_B) { if (l.c.empty()) done = true; else act(find(Del)); } else if (dn & B_X) act(find(Cancel)); else if (dn & B_Y) act(find(Space)); else if (dn & B_L) act(find(Prev)); else if (dn & B_R) act(find(Next)); else if (dn & B_ZL) act(find(Shift) >= 0 ? find(Shift) : find(Voice)); else if (dn & B_ZR) act(find(Page)); else if (dn & B_MINUS) act(find(Tongue)); else if (dn & B_PLUS) act(find(Done));
    }
    void draw() {
        float e = 1 - std::pow(1 - t, 3.f), y = (1 - e) * 60; gfx::rect({0, 0, 1280, 720}, rgb(k.light ? 0x3A3350 : 0, .44f * e), rgb(k.light ? 0x3A3350 : 0, .44f * e)); Rect p{84, 296 + y, 1112, 470}; if (!k.flat) gfx::glow({p.x + 4, p.y - 4, p.w - 8, p.h}, 34, 22, fade(k.shade, .3f * e)); gfx::rr(p, 34, fade(k.panelA, e), fade(k.panelB, e)); gfx::ring(p, 34, 2, rgb(0xFFFFFF, (k.light ? .85f : .13f) * e));
        gfx::text(prompt, 118, 324 + y, 17, fade(k.dim, e), true); gfx::text(std::to_string(l.c.size()) + " / " + std::to_string(l.most), 1160, 324 + y, 14, fade(k.dim, e * (l.c.size() + 10 > l.most ? 1 : .0f)), true, gfx::R); Rect b{116, 342 + y, 1048, 52}; gfx::rr(b, 18, fade(k.card, e)); gfx::ringG(b, 18, 2.4f, fade(k.a, e), fade(k.b, e), 0); std::string before = typing::join(l.c, 0, l.at), all = text(); float bw = gfx::textW(before, 24), x = b.x + 20 - std::max(0.f, bw - (b.w - 60)); Rect in = grow(b, -4); gfx::clip(&in);
        { size_t u = 0, v = 0; for (size_t i = 0; i < l.c.size(); i++) if (l.in(i)) { if (!v) u = i; v = i + 1; } if (!v && lang() == Japanese) { size_t n = l.kana().size(); if (n) { v = l.at; u = v - n; } } if (v) { float x0 = x + gfx::textW(typing::join(l.c, 0, u), 24), x1 = x + gfx::textW(typing::join(l.c, 0, v), 24); gfx::rr({x0, b.y + 41, x1 - x0, 3}, 1.5f, fade(l.picked() >= 0 ? k.accent : k.dim, e)); } } // the word that is still being written
        gfx::text(all, x, b.y + 26, 24, fade(k.text, e)); if (std::fmod(time, 1.f) < .55f) gfx::rr({x + bw + 1, b.y + 11, 2.6f, 30}, 1.3f, fade(k.accent, e)); gfx::clip(nullptr);
        choice.clear(); if (l.picked() >= 0) { std::vector<float> w; float sum = 0, upto = 0; for (size_t i = 0; i < l.choices().size(); i++) { w.push_back(gfx::textW(l.choices()[i], 22) + 34); if ((int)i < l.picked()) upto += w.back(); sum += w.back(); } Rect c{84, 226 + y, std::min(1112.f, sum + 24), 58}; if (!k.flat) gfx::glow({c.x + 4, c.y + 4, c.w - 8, c.h - 4}, 24, 14, fade(k.shade, .3f)); gfx::rr(c, 24, k.card); gfx::ring(c, 24, 2, fade(k.text, .12f)); float off = std::max(0.f, upto + w[l.picked()] - (c.w - 24)), cx = c.x + 12 - off; Rect cl = grow(c, -6); gfx::clip(&cl);
            for (size_t i = 0; i < w.size(); i++) { Rect q{cx, c.y + 8, w[i], 42}; bool on = (int)i == l.picked(); if (on) gfx::rr(q, 16, k.accent); gfx::text(l.choices()[i], q.x + q.w / 2, q.y + 21, 22, on ? rgb(0xFFFFFF) : k.text, false, gfx::C); choice.push_back(q); cx += w[i]; } gfx::clip(nullptr); }
        for (int i = 0; i < (int)ks.size(); i++) { Key& q = ks[i]; Rect r = q.r; r.y += y; bool on = i == f && finger < 0, press = i == lit && hot < .14f, main = q.act == Done, held = q.act == Shift && shift; if (press) r = grow(r, -3.f * (1 - hot / .14f)); if (on) gfx::rrG(grow(r, 4), 19, fade(k.a, e), fade(k.b, e), 0); else if (!k.flat) gfx::glow({r.x + 2, r.y + 3, r.w - 4, r.h - 3}, 15, 6, fade(k.shade, (k.light ? .13f : .35f) * e)); else gfx::rr(grow(r, 1.5f), 16.5f, fade(k.text, .16f * e));
            bool full = main || held, letter = q.act == Put || q.act == Jamo || q.act == Kana || q.act == Mark; if (full) gfx::rr(r, 15, fade(mix(k.a, k.accent, .75f), e), fade(mix(k.b, k.accent, .6f), e)); else gfx::rr(r, 15, fade(press ? mix(k.card, k.accent, .22f) : letter || q.act == Space ? k.card : mix(k.card, k.panelB, .75f), e)); Col ink = fade(full ? rgb(0xFFFFFF) : k.text, e); float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
            if (q.act == Prev || q.act == Next) gfx::icon(q.act == Prev ? "left" : "right", cx, cy, 24, ink); else gfx::text(q.act == Shift && shift == 2 ? "CAPS" : q.s, cx, cy, letter && q.s.size() < 5 ? 23 : 17, ink, !letter || typing::code(q.s) < 0x250, gfx::C, r.w - 10); if (*q.tip && gfx::ps) gfx::button(q.tip, r.x + r.w - 14, r.y + 13, 19, fade(ink, .8f)); else if (*q.tip) gfx::text(q.tip, r.x + r.w - 8, r.y + 11, 11, fade(ink, .62f), true, gfx::R); }
    }
};
// Shows the keyboard over whatever `behind` draws. `stop` may end it, when HOME was pressed. False when nothing was entered.
inline bool ask(const std::string& prompt, std::string& out, const Look& look, const std::function<void()>& behind, const std::function<bool()>& stop = nullptr) {
    Board b(prompt, out, look); Input in;
#ifdef __SWITCH__
    uint64_t last = SDL_GetPerformanceCounter(); float late = 0; while (plat::pump(in)) { uint64_t n = SDL_GetPerformanceCounter(); float dt = std::min(.05f, float(n - last) / SDL_GetPerformanceFrequency()); last = n; if (!b.done) b.frame(in, dt); if (stop && stop()) { b.done = true; b.ok = false; } behind(); b.draw(); gfx::endFrame(); if (b.done && ((!in.held && !in.touching) || (late += dt) > 1)) break; } // the buttons are let go first, so they do nothing on the screen below
#else
    if (const char* t = getenv("SWU_OSK") ? nullptr : getenv("SWU_TYPE")) { out = t; return true; } auto show = [&] { behind(); b.draw(); gfx::endFrame(); };
    if (const char* s = getenv("SWU_OSK")) { static const std::map<std::string, uint32_t> m = {{"a", B_A}, {"b", B_B}, {"x", B_X}, {"y", B_Y}, {"up", B_UP}, {"down", B_DOWN}, {"left", B_LEFT}, {"right", B_RIGHT}, {"plus", B_PLUS}, {"l", B_L}, {"r", B_R}, {"zl", B_ZL}, {"zr", B_ZR}, {"minus", B_MINUS}}; std::string l = s; for (int i = 0; i < 12; i++) { b.frame({}, 1 / 60.f); show(); }
        for (size_t p = 0; p < l.size() && !b.done;) { size_t q = std::min(l.size(), l.find(',', p)); std::string c = l.substr(p, q - p); p = q + 1; if (c.rfind("shot:", 0) == 0) { behind(); b.draw(); int W, H; SDL_GetRendererOutputSize(gfx::ren, &W, &H); SDL_Surface* f = SDL_CreateRGBSurfaceWithFormat(0, W, H, 24, SDL_PIXELFORMAT_RGB24); SDL_RenderReadPixels(gfx::ren, nullptr, f->format->format, f->pixels, f->pitch); IMG_SavePNG(f, c.c_str() + 5); SDL_FreeSurface(f); continue; } Input i; if (sscanf(c.c_str(), "tap:%f:%f", &i.tx, &i.ty) == 2) i.touching = true; else { auto k = m.find(c); if (k != m.end()) i.held = k->second; } b.frame(i, 1 / 60.f); show(); if (!b.done) { b.frame({}, 1 / 60.f); show(); } }
        out = b.text(); return b.ok; }
    if (getenv("SWU_SCRIPT")) return false; SDL_StartTextInput(); uint64_t last = SDL_GetPerformanceCounter(); bool gone = false; while (!b.done && !gone) { SDL_Event e; in.held = 0; while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) { SDL_PushEvent(&e); gone = true; break; } int w = 1280, h = 720; SDL_GetWindowSize(SDL_RenderGetWindow(gfx::ren), &w, &h); if (e.type == SDL_TEXTINPUT) b.insert(e.text.text); else if (e.type == SDL_MOUSEBUTTONDOWN) { in.touching = true; in.tx = e.button.x * 1280.f / w; in.ty = e.button.y * 720.f / h; } else if (e.type == SDL_MOUSEBUTTONUP) in.touching = false; else if (e.type == SDL_KEYDOWN) switch (e.key.keysym.sym) { case SDLK_RETURN: b.ok = !b.text().empty(); b.done = true; break; case SDLK_ESCAPE: b.done = true; break; case SDLK_BACKSPACE: b.erase(); break; case SDLK_LEFT: b.step(-1); break; case SDLK_RIGHT: b.step(1); break; default: break; } }
        uint64_t n = SDL_GetPerformanceCounter(); float dt = std::min(.05f, float(n - last) / SDL_GetPerformanceFrequency()); last = n; if (!b.done) b.frame(in, dt); show(); } SDL_StopTextInput(); if (gone) return false;
#endif
    out = b.text(); return b.ok && !out.empty();
}
}
