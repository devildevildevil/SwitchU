#pragma once
// The swiiSU look for its tools: same colors, pills, panel, ring and hints. A tool is a stack of sheets with rows.
#include "gfx.hpp"
#include "dee.hpp"
#include "job.hpp"
#include "keep.hpp"
#include "keys.hpp"
#include "library.hpp"
#include "net.hpp"
#include "status.hpp"
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <map>
#include <memory>
#ifdef main
#undef main
#endif
inline std::string toolArg; // what the front end passed along
struct KRow { std::string title, sub, value, icon; std::function<void()> go; bool danger = false, mark = false; float prog = -1; SDL_Texture* pic = nullptr; std::function<void(int)> step; std::function<void()> more; };
struct KKey { const char* k; uint32_t b; std::string label; std::function<void()> go; };
struct Sheet { std::string title, sub, note; std::vector<KRow> rows; std::vector<KKey> keys; std::function<Sheet()> make; int focus = 0; float scroll = 0, t = 0; };
struct Ask { std::string title, text; std::vector<KRow> rows; int focus = 0; float t = 0, scroll = 0; bool middle = false; };
class Kit {
protected:
    struct { Col base, base2, panelA, panelB, card, text, dim, accent, a, b, shade; } th; bool light = true, flat = false; int accent = 0; std::string app; std::vector<Sheet> stack; std::vector<Ask> asks; std::unique_ptr<Job> job; std::string toast; float toastT = 0, statT = 9, rep = 0, time = 0, focusT = 1, still = 0; uint32_t prev = 0; Status stat; bool touch0 = false; float ty0 = 0, tx0 = 0, ts0 = 0; bool moved = false; bool closing = false; float heldT = 0; std::vector<std::pair<Rect, uint32_t>> taps; // the hints at the bottom are buttons for the finger
    static constexpr float PX = 85, PY = 92, PW = 1110, PH = 536, RH = 78, GAP = 12;
    static float ease(float t) { t = std::clamp(t, 0.f, 1.f); return 1 - std::pow(1 - t, 3.f); }
    void look() {
        std::vector<uint8_t> b; if (readFile(plat::sd() + "/config/swiisu/swiisu.cfg", b)) { std::string s = "\n" + std::string(b.begin(), b.end()); size_t p = s.find("\nlight="); if (p != std::string::npos) light = s[p + 7] != '0'; p = s.find("\nhaptic="); if (p != std::string::npos) plat::buzzLevel = std::clamp(atoi(s.c_str() + p + 8), 0, 3); p = s.find("\npadicons="); if (p != std::string::npos) plat::padIcons = std::clamp(atoi(s.c_str() + p + 10), 0, 3); p = s.find("\naccent="); if (p != std::string::npos) accent = std::clamp(atoi(s.c_str() + p + 8), 0, 5); }
        static const uint32_t k[6][3] = {{0x55C8F2, 0xC77CF0, 0x5F6FD6}, {0x4FD8C0, 0x4B9BF0, 0x1E8796}, {0xFFC35A, 0xFF7E8A, 0xC2553F}, {0xFF8FB6, 0xB48CFF, 0xB34C8B}, {0x9BE36B, 0x3CC7B4, 0x2F8560}, {0xB9BDCB, 0x7C829A, 0x5B6078}}; auto& c = k[accent]; { std::string s = "\n" + std::string(b.begin(), b.end()); dee::on = !flat && s.find("\ntheme=2") != std::string::npos; } if (dee::on) { light = true; dee::colors(th, accent, c); return; }
        if (light) th = {rgb(0xF7F6FA), rgb(0xECEDF3), rgb(0xF3F0FA), rgb(0xE3EAF1), rgb(0xFFFFFF), rgb(0x3F3848), rgb(0x6C6478), rgb(c[2]), rgb(c[0]), rgb(c[1]), rgb(0x5A4C86)}; else th = {rgb(0x1B1924), rgb(0x12111A), rgb(0x343145), rgb(0x252535), rgb(0x45425A), rgb(0xF6F4FB), rgb(0xBAB4C9), rgb(c[2]), rgb(c[0]), rgb(c[1]), rgb(0x05040A)};
    }
    virtual void tick() {} virtual void pulse() {} // pulse: every frame, before anything else
    bool typeIn(const std::string& p, std::string& o, size_t most = 100) { return keys::ask(p, o, {light, flat, th.panelA, th.panelB, th.card, th.text, th.dim, th.accent, th.a, th.b, th.shade, [this] { tick(); }, most}, [this] { draw(0); }); }
    void soft(Rect r, float rad, float spread, Col c) { if (!flat) gfx::glow(r, rad, spread, c); }
    void say(const std::string& s) { toast = s; toastT = 3.6f; }
    void push(std::function<Sheet()> make) { Sheet s = make(); s.make = make; stack.push_back(std::move(s)); focusT = 0; }
    void redo() { if (stack.empty() || !stack.back().make) return; auto mk = stack.back().make; Sheet n = mk(); Sheet& o = stack.back(); n.make = mk; n.focus = std::clamp(o.focus, 0, std::max(0, (int)n.rows.size() - 1)); n.scroll = o.scroll; n.t = 1; o = std::move(n); }
    void back() { if (stack.size() > 1) { stack.pop_back(); redo(); focusT = 0; } else closing = true; }
    void ask(const std::string& t, const std::string& x, std::vector<KRow> r) { Ask a; a.title = t; a.text = x; a.rows = std::move(r); asks.push_back(std::move(a)); }
    void info(const std::string& t, const std::string& x) { ask(t, x, {{"OK", "", "", "", [this] { asks.pop_back(); }}}); }
    void confirm(const std::string& t, const std::string& x, const std::string& yes, std::function<void()> f, bool danger = true) { ask(t, x, {{"Cancel", "", "", "", [this] { asks.pop_back(); }}, {yes, "", "", "", [this, f] { asks.pop_back(); f(); }, danger}}); }
    void start(const std::string& t, std::function<std::string(Job&)> run, std::function<void(const std::string&)> then) {
        if (job) return; job = std::make_unique<Job>(); job->title = t; job->run = std::move(run); job->then = std::move(then); job->th = SDL_CreateThreadWithStackSize(runJob, "job", 1024 * 1024, job.get()); plat::keepAwake(true); note("started: " + t); if (!job->th) { job.reset(); say("There is not enough memory for this."); }
    }
    SDL_Texture* picture(const std::vector<uint8_t>& b) { SDL_Texture* t = b.empty() ? nullptr : IMG_LoadTexture_RW(gfx::ren, SDL_RWFromConstMem(b.data(), (int)b.size()), 1); if (t) SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); return t; }
    void pearl(Rect r, float rad) { if (dee::on) { dee::slab(r, rad, 1); return; } if (flat) { gfx::rr(r, rad, th.card); gfx::ring(r, rad, 2, fade(th.text, .2f)); return; } gfx::glow({r.x + 2, r.y + 6, r.w - 4, r.h - 4}, rad, 16, fade(th.shade, light ? .17f : .5f)); gfx::rrG(r, rad, fade(th.panelA, .97f), fade(th.panelB, .97f), 3.14f); gfx::ring(r, rad, 2, rgb(0xFFFFFF, light ? .85f : .13f)); }
    float noteH(const Sheet& s) const { return s.note.empty() ? 0 : 20 + 23.f * gfx::wrap(s.note, 17, false, PW - 92, 4).size(); }
    Rect rowRect(const Sheet& s, int i) const { return {PX + 28, PY + 20 + noteH(s) + i * (RH + GAP) - s.scroll, PW - 56, RH}; }
    float maxScroll(const Sheet& s) const { return std::max(0.f, noteH(s) + s.rows.size() * (RH + GAP) + 30 - PH); }
    Rect askRect(const Ask& a) const { float h = 92 + (a.text.empty() ? 0 : 12 + 22.f * gfx::wrap(a.text, 16, false, 536, 9).size()) + std::min<size_t>(a.rows.size(), 7) * 56.f; return {340, 360 - h / 2, 600, h}; }
    Rect askRow(const Ask& a, int i) const { Rect r = askRect(a); return {r.x + 16, r.y + 74 + (a.text.empty() ? 0 : 12 + 22.f * gfx::wrap(a.text, 16, false, 536, 9).size()) + i * 56 - a.scroll, r.w - 32, 50}; }
    void press(uint32_t b) {
        if (!asks.empty()) { moved = false; Ask& a = asks.back(); int n = (int)a.rows.size(); if (b & B_B) { asks.pop_back(); return; } if (!n) return; if (b & B_UP) a.focus = (a.focus + n - 1) % n; if (b & B_DOWN) a.focus = (a.focus + 1) % n; if (b & B_A) { auto f = a.rows[a.focus].go; if (f) f(); } return; }
        moved = false; if (stack.empty()) return; Sheet& s = stack.back(); int n = (int)s.rows.size(), o = s.focus; if ((b & B_UP) && s.focus > 0) s.focus--; if ((b & B_DOWN) && s.focus < n - 1) s.focus++; if (b & B_ZL) s.focus = std::max(0, s.focus - 5); if (b & B_ZR) s.focus = std::max(0, std::min(n - 1, s.focus + 5)); if (s.focus != o) focusT = 0;
        if (b & (B_LEFT | B_RIGHT)) if (n && s.rows[s.focus].step) { auto f = s.rows[s.focus].step; f(b & B_LEFT ? -1 : 1); redo(); return; }
        if (b & B_A) { if (n && s.rows[s.focus].go) { auto f = s.rows[s.focus].go; f(); } return; } if (b & B_B) { back(); return; } for (auto& k : s.keys) if (b & k.b) { auto f = k.go; f(); return; }
    }
    Rect moreRect(const Sheet& s, int i) const { Rect r = rowRect(s, i); return {r.x + r.w - 62, r.y + 15, 48, 48}; }
    static uint32_t bit(const char* k) { return k[0] == 'A' ? B_A : k[0] == 'B' ? B_B : k[0] == 'X' ? B_X : k[0] == 'Y' ? B_Y : k[0] == '+' ? B_PLUS : k[0] == '-' ? B_MINUS : 0; }
    void hint(float& x, const char* k, const std::string& l) { float w = gfx::textW(l, 17, true), end = x; x -= w; gfx::text(l, x, 672, 17, th.text, true); x -= 24; gfx::button(k, x + 1, 672, 22, th.text); x -= 24; taps.push_back({{x, 640, end - x + 12, 80}, bit(k)}); }
public:
    virtual ~Kit() {}
    virtual void begin() = 0; virtual void end() {}
    virtual bool canvas() { return false; } virtual void canvasInput(const Input&, uint32_t, float) {} virtual void canvasDraw(float) {} virtual bool quiet() { return false; } virtual bool lively() { return false; } // a tool with a screen of its own; menus and messages still lie on top
    virtual bool intro() const { return false; } bool idle() const { return !job && (getenv("SWU_INTRO") || !intro()); } // the checks wait until an opening is over
    bool leaving() const { return closing; }
    bool frame(const Input& in, float dt) {
        pulse(); time += dt; toastT -= dt; focusT += dt; if ((statT += dt) > 2) { statT = 0; stat = plat::status(); gfx::ps = stat.pad; } if (job && job->finished) { SDL_WaitThread(job->th, nullptr); plat::keepAwake(false); note(job->result.empty() ? "finished" : "ended: " + job->result); auto j = std::move(job); if (j->then) j->then(j->result); }
        uint32_t down = in.held & ~prev; const uint32_t dirs = B_UP | B_DOWN | B_LEFT | B_RIGHT; const bool own = asks.empty() && canvas(); if (job) { if ((down & B_B) && job->canCancel) job->cancel = true; } else if (asks.empty() && canvas()) canvasInput(in, down, dt); else { if (down) { rep = .36f; press(down); } else if ((in.held & dirs) && (rep -= dt) <= 0) { rep = .08f; press(in.held & dirs); } } prev = in.held;
        if (!job && !stack.empty() && !(asks.empty() && canvas()) && !own) { Sheet& s = stack.back(); if (in.touching && !touch0) { ty0 = in.ty; tx0 = in.tx; ts0 = asks.empty() ? s.scroll : asks.back().scroll; moved = false; heldT = 0; } if (in.touching) { heldT += dt; if (std::fabs(in.ty - ty0) > 12) moved = true; if (moved && asks.empty()) s.scroll = std::clamp(ts0 + ty0 - in.ty, 0.f, maxScroll(s)); if (moved && !asks.empty()) { Ask& a = asks.back(); a.scroll = std::clamp(ts0 + ty0 - in.ty, 0.f, std::max(0.f, (int(a.rows.size()) - 7) * 56.f)); }
                if (!moved && heldT > .55f && asks.empty()) for (int i = 0; i < (int)s.rows.size(); i++) if (s.rows[i].more && rowRect(s, i).has(tx0, ty0) && ty0 > PY && ty0 < PY + PH) { moved = true; s.focus = i; auto f = s.rows[i].more; f(); break; } }
            if (!in.touching && touch0 && !moved) { if (!asks.empty()) { Ask& a = asks.back(); bool hit = false; for (int i = 0; i < (int)a.rows.size(); i++) if (askRow(a, i).has(tx0, ty0)) { hit = true; a.focus = i; press(B_A); break; } if (!hit && !askRect(a).has(tx0, ty0)) press(B_B); } else if (!canvas()) { for (int i = 0; i < (int)s.rows.size(); i++) if (rowRect(s, i).has(tx0, ty0) && ty0 > PY && ty0 < PY + PH) { s.focus = i; focusT = 0; if (s.rows[i].more && moreRect(s, i).has(tx0, ty0)) { auto f = s.rows[i].more; f(); } else press(B_A); break; } for (auto& t : taps) if (t.second && t.first.has(tx0, ty0)) { press(t.second); break; } } } touch0 = in.touching; } else touch0 = in.touching;
        if (closing) return false; draw(dt); return !closing;
    }
    void draw(float dt) {
        SDL_SetRenderDrawColor(gfx::ren, th.base.r, th.base.g, th.base.b, 255); SDL_RenderClear(gfx::ren); if (dee::on) dee::backdrop(time, true); if (stack.empty()) return; if (canvas()) canvasDraw(dt); else sheet(dt); over(dt);
    }
    void sheet(float dt) {
        Sheet& s = stack.back(); s.t = std::min(1.f, s.t + dt * 5); float in = ease(s.t);
        float lw = gfx::textW(app, 18, true) + 92; pearl({-30, 20, 30 + lw, 50}, 25); gfx::rrG({22, 27, 36, 36}, 11, th.a, th.b, 0); gfx::icon(home(), 40, 45, 24, rgb(0xFFFFFF)); gfx::text(app, 70, 45, 18, th.text, true); Rect p{350, 14, 580, 62}; pearl(p, 31); gfx::text(s.title, 640, s.sub.empty() ? 45 : 36, 25, fade(th.text, in), true, gfx::C, 530); gfx::text(s.sub, 640, 60, 14.5f, fade(th.dim, in), false, gfx::C, 530);
        { float w = top::width(stat) + 24; pearl({top::RIGHT - w, 20, w + 60, 50}, 25); top::draw(stat, th.text); }
        pearl({PX, PY, PW, PH}, 40); Rect area{PX, PY + 6, PW, PH - 12}; gfx::clip(&area); if (!touch0 && !s.rows.empty()) { Rect f = rowRect(s, s.focus); float want = s.scroll; if (f.y < PY + 18) want -= PY + 18 - f.y; if (f.y + f.h > PY + PH - 18) want += f.y + f.h - (PY + PH - 18); if (s.focus == 0) want = 0; want = std::clamp(want, 0.f, maxScroll(s)); s.scroll += (want - s.scroll) * (1 - std::exp(-dt * 18)); }
        float y = PY + 34 - s.scroll; for (auto& l : s.note.empty() ? std::vector<std::string>() : gfx::wrap(s.note, 17, false, PW - 92, 4)) { gfx::text(l, PX + 46, y, 17, fade(th.dim, in)); y += 23; }
        for (int i = 0; i < (int)s.rows.size(); i++) { KRow& o = s.rows[i]; Rect q = rowRect(s, i); if (q.y > PY + PH || q.y + q.h < PY) continue; bool f = i == s.focus; q.y += (1 - in) * 14; if (f) gfx::rrG(grow(q, 5), 27, th.a, th.b, 0); else if (flat) gfx::rr(grow(q, 1.6f), 23.6f, fade(th.text, .2f)); else gfx::glow({q.x + 2, q.y + 4, q.w - 4, q.h - 4}, 22, 8, fade(th.shade, light ? .14f : .4f)); gfx::rr(q, 22, th.card, mix(th.card, th.panelB, .5f));
            Rect ic{q.x + 13, q.y + 13, 52, 52}; if (o.pic) gfx::texRound(o.pic, ic, 13, 1); else { gfx::rr(ic, 15, th.panelA, th.panelB); gfx::icon(o.icon.empty() ? "play" : o.icon, ic.x + 26, ic.y + 26, 30, light ? th.accent : th.a); }
            Col tc = o.danger ? rgb(light ? 0xC23B4E : 0xFF8A97) : th.text; if (o.more) { Rect m = moreRect(s, i); m.y = q.y + 15; gfx::rr(m, 16, fade(th.text, .08f)); for (int k = -1; k <= 1; k++) gfx::rr({m.x + 24 + k * 10 - 2.5f, m.y + 21.5f, 5, 5}, 2.5f, th.text); } float vx = q.x + q.w - 22 - (o.more ? 54 : 0), vw = o.value.empty() ? 0 : gfx::textW(o.value, 17, true); if (vw) gfx::text(o.value, vx, q.y + q.h / 2, 17, o.mark ? (light ? rgb(0x23894F) : rgb(0x5FD693)) : th.dim, true, gfx::R, 330); float tw = vx - std::min(330.f, vw) - q.x - 98; bool two = !o.sub.empty() || o.prog >= 0; gfx::text(o.title, q.x + 82, q.y + (two ? 27 : q.h / 2), 20, tc, true, gfx::L, tw); if (!o.sub.empty()) gfx::text(o.sub, q.x + 82, q.y + 53, 15.5f, th.dim, false, gfx::L, tw); if (o.prog >= 0) { gfx::rr({q.x + 82, q.y + 60, tw, 6}, 3, fade(th.text, .13f)); gfx::rrG({q.x + 82, q.y + 60, std::max(6.f, tw * std::min(1.f, o.prog)), 6}, 3, th.a, th.b, 3.14f); } }
        gfx::clip(nullptr); float mx = maxScroll(s); if (mx > 0) { float H = PH - 80, h = std::max(30.f, H * PH / (PH + mx)); gfx::rr({PX + PW - 14, PY + 40 + (H - h) * s.scroll / mx, 5, h}, 2.5f, fade(th.text, .28f)); }
        taps.clear(); if (asks.empty() && !job) { float w = 40; std::vector<std::pair<const char*, std::string>> v; v.push_back({"B", stack.size() > 1 ? "Back" : "Close"}); if (!s.rows.empty() && s.rows[s.focus].go) v.push_back({"A", "Select"}); for (auto& k : s.keys) v.push_back({k.k, k.label}); for (auto& k : v) w += gfx::textW(k.second, 17, true) + 48; pearl({1280 - w - 8, 645, w + 40, 54}, 24); float x = 1256; for (auto& k : v) hint(x, k.first, k.second); }
    }
    void over(float dt) {
        for (auto& a : asks) { a.t = std::min(1.f, a.t + dt * 7); float t = ease(a.t); gfx::rect({0, 0, 1280, 720}, rgb(flat && light ? 0x3A3028 : light ? 0x3A3350 : 0, .40f * t), rgb(flat && light ? 0x3A3028 : light ? 0x3A3350 : 0, .40f * t)); Rect d = askRect(a); soft({d.x + 6, d.y + 12, d.w - 12, d.h - 8}, 24, 26, fade(th.shade, .4f * t)); gfx::rr(d, 24, flat ? fade(th.card, t) : light ? rgb(0xF8F7FC, t) : rgb(0x2B2939, t)); gfx::text(a.title, a.middle ? d.x + d.w / 2 : d.x + 32, d.y + 42, 22, fade(th.text, t), true, a.middle ? gfx::C : gfx::L, d.w - 64); float ty = d.y + 82; if (!a.text.empty()) for (auto& l : gfx::wrap(a.text, 16, false, 536, 9)) { gfx::text(l, d.x + 32, ty, 16, fade(th.dim, t)); ty += 22; }
            float top = askRow(a, 0).y + a.scroll; Rect ar{d.x, top - 2, d.w, d.y + d.h - top - 6}; if (!a.rows.empty()) { Rect f = askRow(a, a.focus); float want = a.scroll; if (f.y < ar.y) want -= ar.y - f.y; if (f.y + f.h > ar.y + ar.h) want += f.y + f.h - ar.y - ar.h; if (!touch0 && !(moved && a.t >= 1)) a.scroll += (want - a.scroll) * (1 - std::exp(-dt * 18)); } gfx::clip(&ar);
            for (int i = 0; i < (int)a.rows.size(); i++) { Rect q = askRow(a, i); if (q.y > d.y + d.h || q.y + q.h < top - 10) continue; bool f = i == a.focus; if (f) gfx::rrG(q, 14, fade(mix(th.a, th.accent, .72f), t), fade(mix(th.b, th.accent, .55f), t), 3.14f); Col c = f ? rgb(0xFFFFFF) : a.rows[i].danger ? rgb(light ? 0xC23B4E : 0xFF8A97) : th.text; gfx::text(a.rows[i].title, q.x + 18, q.y + q.h / 2, 18, fade(c, t), true, gfx::L, q.w - 36 - (a.rows[i].value.empty() ? 0 : 150)); if (!a.rows[i].value.empty()) gfx::text(a.rows[i].value, q.x + q.w - 18, q.y + q.h / 2, 15, fade(f ? c : th.dim, t), false, gfx::R, 220); } gfx::clip(nullptr); }
        if (job && !quiet()) { gfx::rect({0, 0, 1280, 720}, rgb(flat && light ? 0x3A3028 : light ? 0x3A3350 : 0, .40f), rgb(flat && light ? 0x3A3028 : light ? 0x3A3350 : 0, .40f)); Rect d{340, 266, 600, 188}; gfx::rr(d, 24, flat ? th.card : light ? rgb(0xF8F7FC) : rgb(0x2B2939)); gfx::text(job->title, 640, 310, 21, th.text, true, gfx::C, 550); gfx::text(job->note(), 640, 344, 16, th.dim, false, gfx::C, 540); int t = job->total, k = job->done; float w = 500, x = 390; gfx::rr({x, 378, w, 10}, 5, fade(th.text, .14f)); if (t > 0) gfx::rrG({x, 378, std::clamp(w * k / t, 10.f, w), 10}, 5, th.a, th.b, 3.14f); else { float q = .5f + .5f * std::sin(time * 2.4f); gfx::rrG({x + (w - 120) * q, 378, 120, 10}, 5, th.a, th.b, 3.14f); } gfx::text(job->canCancel ? (job->cancel ? "Stopping…" : "{B}  Stop") : "Please wait", 640, 424, 16, th.dim, true, gfx::C); }
        if (toastT > 0) { float a = ease(std::min(toastT, 3.6f - toastT) / .2f), w = std::min(1000.f, gfx::textW(toast, 18) + 48); Rect q{640 - w / 2, 612, w, 46}; gfx::rrG(q, 23, fade(mix(th.a, th.accent, .8f), a), fade(mix(th.b, th.accent, .65f), a), 3.14f); gfx::text(toast, 640, q.y + 23, 18, rgb(0xFFFFFF, a), true, gfx::C, w - 30); }
    }
    virtual const char* home() { return "gear"; }
    void open(const std::string& name) { app = name; look(); begin(); }
    void stop() { if (job) { job->cancel = true; SDL_WaitThread(job->th, nullptr); job.reset(); } end(); }
    bool resting(const Input& in, float dt) { bool busy = in.held != prev || in.held || in.touching || touch0 || job || toastT > 0 || lively() || (!stack.empty() && stack.back().t < 1); for (auto& a : asks) busy |= a.t < 1; if (busy) { still = 0; return false; } still += dt; return still > .8f && std::fmod(still, 1.f) > dt * 1.5f; }
};
template <class T> int runTool(int argc, char** argv, const char* name, const char* version) {
    if (argc > 1) toolArg = argv[1]; if (const char* a = getenv("SWU_ARG")) toolArg = a; plat::started(argc > 0 ? argv[0] : nullptr); startedAt(); adoptOldName(); note(std::string(name) + " " + version); keep::bring(); moveDrawings(); if (!plat::init()) return 1; if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0 && SDL_Init(SDL_INIT_VIDEO) != 0) { plat::quit(); return 1; }
    int w = plat::outputWidth(), rc = 1; SDL_Window* win = SDL_CreateWindow(name, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, w * 9 / 16, getenv("SWU_SCRIPT") ? SDL_WINDOW_HIDDEN : 0);
    if (win && gfx::init(win, w, plat::res(), plat::fallbackFont())) {
        { T app; app.open(name); rc = 0;
#ifndef __SWITCH__
        if (const char* e = getenv("SWU_SCRIPT")) {
            static const std::map<std::string, uint32_t> k = {{"a", B_A}, {"b", B_B}, {"x", B_X}, {"y", B_Y}, {"up", B_UP}, {"down", B_DOWN}, {"left", B_LEFT}, {"right", B_RIGHT}, {"plus", B_PLUS}, {"minus", B_MINUS}, {"l", B_L}, {"r", B_R}, {"zl", B_ZL}, {"zr", B_ZR}, {"ls", B_LS}, {"rs", B_RS}}; std::string s = e; auto step = [&](uint32_t h, int n) { Input in; in.held = h; bool ok = true; while (n-- && ok) { ok = app.frame(in, 1 / 60.f); gfx::endFrame(); } return ok; }; auto settle = [&] { for (int i = 0; i < 6000 && !app.idle(); i++) { step(0, 1); SDL_Delay(4); } step(0, 30); }; settle();
            for (size_t p = 0; p < s.size();) { size_t q = std::min(s.size(), s.find(',', p)); std::string c = s.substr(p, q - p); p = q + 1; if (c.rfind("shot:", 0) == 0 || c.rfind("grab:", 0) == 0) { if (c[0] == 's') { settle(); app.frame({}, 0); } int W, H; SDL_GetRendererOutputSize(gfx::ren, &W, &H); SDL_Surface* f = SDL_CreateRGBSurfaceWithFormat(0, W, H, 24, SDL_PIXELFORMAT_RGB24); SDL_RenderReadPixels(gfx::ren, nullptr, f->format->format, f->pixels, f->pitch); IMG_SavePNG(f, c.c_str() + 5); SDL_FreeSurface(f); } else if (c.rfind("draw:", 0) == 0 || c.rfind("tap:", 0) == 0 || c.rfind("hold:", 0) == 0) { float v[4] = {}; int m = sscanf(c.c_str() + c.find(':') + 1, "%f:%f:%f:%f", v, v + 1, v + 2, v + 3); if (m < 4) { v[2] = v[0]; v[3] = v[1]; } Input in; in.touching = true; for (int i = 0; i <= (c[0] == 'h' ? 45 : m < 4 ? 2 : 12); i++) { float t = m < 4 ? 0 : i / 12.f; in.tx = v[0] + (v[2] - v[0]) * t; in.ty = v[1] + (v[3] - v[1]) * t; app.frame(in, 1 / 60.f); gfx::endFrame(); } step(0, 6); settle(); } else if (c.rfind("wait:", 0) == 0) step(0, atoi(c.c_str() + 5)); else if (c.rfind("pass:", 0) == 0) { uint32_t until = SDL_GetTicks() + atoi(c.c_str() + 5) * 100; while (SDL_GetTicks() < until && !app.leaving()) { step(0, 1); SDL_Delay(10); } } else if (k.count(c)) { step(k.at(c), 2); step(0, 4); settle(); } if (app.leaving()) break; }
        } else
#endif
        { Input in; uint64_t last = SDL_GetPerformanceCounter(), seen = last; const float hz = SDL_GetPerformanceFrequency(); while (plat::pump(in)) { uint64_t n = SDL_GetPerformanceCounter(); float g = (n - seen) / hz; seen = n; if (app.resting(in, g)) { SDL_Delay(15); continue; } int want = plat::outputWidth(); if (want != w) { w = want; SDL_SetWindowSize(win, w, w * 9 / 16); gfx::resize(w); } float dt = (n - last) / hz; last = n; if (!app.frame(in, std::min(.05f, dt))) break; gfx::endFrame(); } }
        app.stop(); note("closed normally"); }
    }
    keep::mirror(true); gfx::quit(); if (win) SDL_DestroyWindow(win); net::close(); plat::quit(); SDL_Quit(); return rc;
}
