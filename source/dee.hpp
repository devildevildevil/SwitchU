#pragma once
// The "3dee" theme: glossy white plastic, thick rims, floating tiles and a breathing blue cursor, in the spirit of a certain handheld from 2011. All shapes are our own.
#include "gfx.hpp"
#include <cmath>
namespace dee {
inline bool on = false;
template <class T> void colors(T& t, int accent, const uint32_t* k) { // k: ring start, ring end, solid
    t.base = rgb(0xFBFCFD); t.base2 = rgb(0xD3DCE3); t.panelA = rgb(0xFFFFFF); t.panelB = rgb(0xDDE5EB); t.card = rgb(0xFFFFFF); t.text = rgb(0x3B444C); t.dim = rgb(0x66717B); t.shade = rgb(0x33414D);
    t.a = accent ? rgb(k[0]) : rgb(0x3FD4F5); t.b = accent ? rgb(k[1]) : rgb(0x1899E0); t.accent = accent ? rgb(k[2]) : rgb(0x127FB8);
}
inline float tuck(float rad, float h) { return std::max(0.f, rad - h / 2); } // a low strip can only be half as round as it is high: this far in, its corners stay inside the bigger curve
inline void gloss(Rect r, float rad, float al) { // light from above: bright upper half with a soft lower edge, a darker foot
    if (al <= .01f) return; float h = std::min(r.h * .46f, 70.f), i = tuck(rad - 2, h), j = tuck(rad, r.h * .28f); gfx::rr({r.x + 2 + i, r.y + 2, r.w - 4 - 2 * i, h}, std::max(2.f, rad - 2), rgb(0xFFFFFF, .42f * al), rgb(0xFFFFFF, .07f * al)); gfx::rr({r.x + j, r.y + r.h * .72f, r.w - 2 * j, r.h * .28f}, rad, rgb(0x1D2B36, 0), rgb(0x1D2B36, .13f * al));
}
inline void slab(Rect r, float rad, float al) { // a panel or a button
    gfx::glow({r.x + 2, r.y + 5, r.w - 4, r.h - 3}, rad, 11, rgb(0x33414D, .26f * al)); gfx::rr(r, rad, rgb(0xFFFFFF, .98f * al), rgb(0xD2DCE4, .98f * al)); float h = std::min(r.h * .48f, 60.f), i = tuck(rad - 3, h); gfx::rr({r.x + 3 + i, r.y + 3, r.w - 6 - 2 * i, h}, std::max(2.f, rad - 3), rgb(0xFFFFFF, .95f * al), rgb(0xF3F7FA, r.h > 125 ? 0 : .75f * al)); gfx::ring(r, rad, 1.4f, rgb(0x8E9CA8, .55f * al)); gfx::ring({r.x + 1.4f, r.y + 1.4f, r.w - 2.8f, r.h - 2.8f}, rad - 1.4f, 1.8f, rgb(0xFFFFFF, .95f * al));
}
inline void hole(Rect r, float rad, float al) { gfx::rr(r, rad, rgb(0xAEBBC6, .62f * al), rgb(0xE6EDF2, .70f * al)); gfx::rr({r.x + 3, r.y + 6, r.w - 6, r.h - 8}, std::max(2.f, rad - 3), rgb(0xCBD6DE, .80f * al), rgb(0xEDF2F6, .85f * al)); gfx::ring(r, rad, 1.6f, rgb(0xFFFFFF, .85f * al)); } // an empty place, pressed into the surface
inline void rim(Rect r, float rad, float w, float al) { gfx::ring({r.x - 1.2f, r.y - 1.2f, r.w + 2.4f, r.h + 2.4f}, rad + 1.2f, 1.3f, rgb(0x74838F, .55f * al)); gfx::ring(r, rad, w + 1.6f, rgb(0xFFFFFF, al)); }
inline void cursor(Rect r, float rad, float time, float al, Col a, Col b) { float p = .5f + .5f * std::sin(time * 4.2f), g = 5 + 3.5f * p; Rect q{r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g}; gfx::glow(q, rad + g, 13 + 5 * p, fade(b, (.50f + .25f * p) * al)); gfx::ring({q.x - 1.5f, q.y - 1.5f, q.w + 3, q.h + 3}, rad + g + 1.5f, 7.5f, rgb(0xFFFFFF, .95f * al)); gfx::ring(q, rad + g, 4.6f, fade(mix(b, a, p), al)); }
inline void backdrop(float time, bool quiet) { // two layers of slow waves over fine lines; the nearer one moves faster, which gives the picture depth
    for (int y = 0; y < 720; y += 6) gfx::rect({0, float(y), 1280, 2}, rgb(0x8FA3B3, .075f), rgb(0x8FA3B3, .075f)); float t = quiet ? 0 : time;
    gfx::wave(250, 26, 780, t * .16f, 720, rgb(0xFFFFFF, .85f), rgb(0xCFDDE7, .25f)); gfx::wave(400, 34, 1040, -t * .22f + 2, 720, rgb(0xB5E2F5, .75f), rgb(0xDCE6ED, .05f)); gfx::wave(560, 22, 900, t * .34f + 4, 720, rgb(0xFFFFFF, .85f), rgb(0xE9F1F6, .35f));
}
}
