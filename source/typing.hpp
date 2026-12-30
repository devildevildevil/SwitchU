#pragma once
// What a keyboard has to know about writing: joining Korean letters into syllables, Japanese kana into words, and accents onto letters. No drawing here.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
namespace typing {
typedef std::vector<std::string> Chars;
inline Chars split(const std::string& s) { Chars v; for (size_t i = 0; i < s.size();) { unsigned char c = s[i]; size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; v.push_back(s.substr(i, n)); i += n; } return v; }
inline uint32_t code(const std::string& s) { if (s.empty()) return 0; unsigned char c = s[0]; int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; uint32_t v = n == 1 ? c : c & (0xFF >> (n + 1)); for (int i = 1; i < n && i < (int)s.size(); i++) v = v << 6 | (s[i] & 63); return v; }
inline std::string text(uint32_t c) { std::string s; if (c < 0x80) s += char(c); else if (c < 0x800) { s += char(0xC0 | c >> 6); s += char(0x80 | (c & 63)); } else if (c < 0x10000) { s += char(0xE0 | c >> 12); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); } else { s += char(0xF0 | c >> 18); s += char(0x80 | (c >> 12 & 63)); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); } return s; }
inline std::string join(const Chars& c, size_t a = 0, size_t b = size_t(-1)) { std::string o; for (size_t i = a; i < std::min(b, c.size()); i++) o += c[i]; return o; }
inline std::string upper(const std::string& s) { uint32_t c = code(s); if (c >= 'a' && c <= 'z') return text(c - 32); if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return text(c - 32); if (s == "œ") return "Œ"; static const char* k[][2] = {{"ㅂ", "ㅃ"}, {"ㅈ", "ㅉ"}, {"ㄷ", "ㄸ"}, {"ㄱ", "ㄲ"}, {"ㅅ", "ㅆ"}, {"ㅐ", "ㅒ"}, {"ㅔ", "ㅖ"}}; for (auto& p : k) if (s == p[0]) return p[1]; return s; }

// ---- Korean ----
struct Korean {
    static const Chars& lead() { static const Chars v = split("ㄱㄲㄴㄷㄸㄹㅁㅂㅃㅅㅆㅇㅈㅉㅊㅋㅌㅍㅎ"); return v; } static const Chars& vowel() { static const Chars v = split("ㅏㅐㅑㅒㅓㅔㅕㅖㅗㅘㅙㅚㅛㅜㅝㅞㅟㅠㅡㅢㅣ"); return v; } static const Chars& tail() { static const Chars v = [] { Chars t = split("ㄱㄲㄳㄴㄵㄶㄷㄹㄺㄻㄼㄽㄾㄿㅀㅁㅂㅄㅅㅆㅇㅈㅊㅋㅌㅍㅎ"); t.insert(t.begin(), ""); return t; }(); return v; }
    static int at(const Chars& v, const std::string& s) { auto i = std::find(v.begin(), v.end(), s); return i == v.end() ? -1 : int(i - v.begin()); }
    static std::string both(const std::string& a, const std::string& b) { static const char* p[][3] = {{"ㅗ", "ㅏ", "ㅘ"}, {"ㅗ", "ㅐ", "ㅙ"}, {"ㅗ", "ㅣ", "ㅚ"}, {"ㅜ", "ㅓ", "ㅝ"}, {"ㅜ", "ㅔ", "ㅞ"}, {"ㅜ", "ㅣ", "ㅟ"}, {"ㅡ", "ㅣ", "ㅢ"}, {"ㄱ", "ㅅ", "ㄳ"}, {"ㄴ", "ㅈ", "ㄵ"}, {"ㄴ", "ㅎ", "ㄶ"}, {"ㄹ", "ㄱ", "ㄺ"}, {"ㄹ", "ㅁ", "ㄻ"}, {"ㄹ", "ㅂ", "ㄼ"}, {"ㄹ", "ㅅ", "ㄽ"}, {"ㄹ", "ㅌ", "ㄾ"}, {"ㄹ", "ㅍ", "ㄿ"}, {"ㄹ", "ㅎ", "ㅀ"}, {"ㅂ", "ㅅ", "ㅄ"}}; for (auto& x : p) if (a == x[0] && b == x[1]) return x[2]; return ""; }
    static bool parts(const std::string& both_, std::string& a, std::string& b) { for (auto* l : {&vowel(), &tail()}) for (auto& x : *l) for (auto& y : *l) if (!x.empty() && !y.empty() && both(x, y) == both_) { a = x; b = y; return true; } return false; }
    static std::string block(int l, int v, int t) { return text(0xAC00 + (l * 21 + v) * 28 + t); }
    static bool cut(const std::string& s, int& l, int& v, int& t) { uint32_t c = code(s); if (c < 0xAC00 || c > 0xD7A3) return false; c -= 0xAC00; t = c % 28; v = c / 28 % 21; l = c / 588; return true; }
    static Chars add(const std::string& last, const std::string& j) { // what the last character becomes, and what follows it
        int l, v, t, jv = at(vowel(), j), jl = at(lead(), j), jt = at(tail(), j); if (last.empty()) return {j}; bool syl = cut(last, l, v, t); std::string x;
        if (jv < 0) { if (syl && !t && jt > 0) return {block(l, v, jt)}; if (syl && t && !(x = both(tail()[t], j)).empty()) return {block(l, v, at(tail(), x))}; return {last, j}; } (void)jl;
        if (syl && !t) { x = both(vowel()[v], j); return x.empty() ? Chars{last, j} : Chars{block(l, at(vowel(), x), 0)}; }
        if (syl) { std::string a, b; if (parts(tail()[t], a, b)) return {block(l, v, at(tail(), a)), block(at(lead(), b), jv, 0)}; return {block(l, v, 0), block(at(lead(), tail()[t]), jv, 0)}; }
        if (at(lead(), last) >= 0) return {block(at(lead(), last), jv, 0)}; x = both(last, j); return x.empty() ? Chars{last, j} : Chars{x};
    }
    static std::string less(const std::string& s) { int l, v, t; std::string a, b; if (!cut(s, l, v, t)) return parts(s, a, b) ? a : ""; if (t) return parts(tail()[t], a, b) ? block(l, v, at(tail(), a)) : block(l, v, 0); return parts(vowel()[v], a, b) ? block(l, at(vowel(), a), 0) : lead()[l]; } // Delete takes one stroke back
};

// ---- Japanese ----
struct Japanese {
    static bool hira(const std::string& s) { uint32_t c = code(s); return (c >= 0x3041 && c <= 0x3096) || c == 0x30FC; }
    static std::string kata(const std::string& s) { std::string o; for (auto& x : split(s)) { uint32_t c = code(x); o += c >= 0x3041 && c <= 0x3096 ? text(c + 0x60) : x; } return o; }
    static std::string turn(const std::string& s, const char* const* rows, int n) { for (int i = 0; i < n; i++) { Chars r = split(rows[i]); for (size_t k = 0; k < r.size(); k++) { if (r[k] == s) return r[(k + 1) % r.size()]; if (kata(r[k]) == s) return kata(r[(k + 1) % r.size()]); } } return s; }
    static std::string voice(const std::string& s) { static const char* r[] = {"かが", "きぎ", "くぐ", "けげ", "こご", "さざ", "しじ", "すず", "せぜ", "そぞ", "ただ", "ちぢ", "つづ", "てで", "とど", "はばぱ", "ひびぴ", "ふぶぷ", "へべぺ", "ほぼぽ", "うゔ"}; return turn(s, r, 21); }
    static std::string small(const std::string& s) { static const char* r[] = {"あぁ", "いぃ", "うぅ", "えぇ", "おぉ", "つっ", "やゃ", "ゆゅ", "よょ", "わゎ", "かゕ", "けゖ"}; return turn(s, r, 12); }
    static char sound(const std::string& s) { static const char* r[] = {"aあ", "iい", "uう", "eえ", "oお", "kかきくけこ", "gがぎぐげご", "sさしすせそ", "zざじずぜぞ", "tたちつてとっ", "dだぢづでど", "nなにぬねのん", "hはひふへほ", "bばびぶべぼ", "pぱぴぷぺぽ", "mまみむめも", "yやゆよ", "rらりるれろ", "wわを"}; for (auto* x : r) if (strstr(x + 1, s.c_str())) return x[0]; return 0; }
    // the word list: sorted lines of "reading<tab>word/word"
    static Chars look(const std::string& list, const std::string& key) { size_t lo = 0, hi = list.size(); std::string k = key + "\t"; while (lo < hi) { size_t m = lo + (hi - lo) / 2, b = m ? list.rfind('\n', m - 1) : std::string::npos; b = b == std::string::npos ? 0 : b + 1; size_t e = list.find('\n', b); if (e == std::string::npos) e = list.size(); int c = list.compare(b, std::min(k.size(), e - b), k); if (!c) { Chars v; for (size_t p = b + k.size(); p < e;) { size_t q = std::min(e, list.find('/', p)); v.push_back(list.substr(p, q - p)); p = q + 1; } return v; } if (c < 0) lo = e + 1; else hi = b; } return {}; }
    static Chars words(const std::string& list, const Chars& kana) { Chars v = look(list, join(kana)); for (size_t i = kana.size(); i-- > 1 && kana.size() - i <= 3;) { char s = sound(kana[i]); if (!s) continue; for (auto& w : look(list, join(kana, 0, i) + s)) { std::string x = w + join(kana, i); if (std::find(v.begin(), v.end(), x) == v.end()) v.push_back(x); } } return v; } // also verbs and adjectives with their endings
};

// ---- accents: typed after the letter, like on a phone. The same key again gives the next one ----
inline std::string accent(const std::string& s, const std::string& mark) {
    static const char* t[][2] = {{"´", "aáà"}, {"´", "eéè"}, {"´", "iíì"}, {"´", "oóò"}, {"´", "uúùü"}, {"^", "aâ"}, {"^", "eê"}, {"^", "iî"}, {"^", "oô"}, {"^", "uûü"}, {"~", "aã"}, {"~", "oõ"}, {"~", "nñ"}, {"´", "cç"}}; static const char* base[] = {"aáàâãä", "eéèêë", "iíìîï", "oóòôõö", "uúùûü", "cç", "nñ"};
    for (int up = 0; up < 2; up++) { auto cs = [&](const std::string& x) { return up ? upper(x) : x; }; for (auto& r : t) if (mark == r[0]) { Chars v = split(r[1]); for (size_t i = 0; i < v.size(); i++) if (cs(v[i]) == s) return cs(v[(i + 1) % v.size()]); for (auto* b : base) if (b[0] == r[1][0]) for (auto& x : split(b)) if (cs(x) == s) return cs(v[1]); } } return "";
}

// ---- the line being written ----
class Line {
    size_t open = size_t(-1), fixed = 0, from = 0, len = 0; int pick = -1; Chars cand; // open: the syllable that can still change ends here; from, len: the word being converted
public:
    Chars c; size_t at = 0, most = 100;
    void set(const std::string& s) { c = split(s); at = c.size(); fixed = at; settle(); }
    void settle() { if (pick >= 0) fixed = from + len; pick = -1; cand.clear(); open = size_t(-1); fixed = std::min(fixed, c.size()); }
    void put(const std::string& s) { settle(); for (auto& x : split(s)) if (c.size() < most) { if (at < fixed) fixed++; c.insert(c.begin() + at++, x); } }
    void jamo(const std::string& j) { bool in = open == at && at > 0; if (pick >= 0) settle(); Chars v = Korean::add(in ? c[at - 1] : "", j); if (in) { c[at - 1] = v[0]; for (size_t i = 1; i < v.size() && c.size() < most; i++) c.insert(c.begin() + at++, v[i]); } else if (c.size() < most) c.insert(c.begin() + at++, v[0]); open = at; fixed = at; }
    void erase() { if (pick >= 0) { back(); return; } if (!at) return; if (open == at) { std::string l = Korean::less(c[at - 1]); if (!l.empty()) { c[at - 1] = l; return; } } c.erase(c.begin() + --at); if (fixed > at) fixed = at; open = size_t(-1); }
    void step(int d) { settle(); at = size_t(std::clamp(int(at) + d, 0, int(c.size()))); fixed = at; }
    bool change(const std::string& to) { if (!at || to.empty() || to == c[at - 1]) return false; settle(); c[at - 1] = to; if (fixed == at) fixed = at - 1; return true; }
    void mark(const std::string& m) { std::string x = at ? accent(c[at - 1], m) : ""; if (x.empty()) put(m); else { settle(); c[at - 1] = x; } }
    // Japanese: the kana before the cursor become words; the longest one that is known comes first
    Chars kana() const { size_t a = at; while (a > fixed && Japanese::hira(c[a - 1])) a--; return Chars(c.begin() + a, c.begin() + at); }
    std::string reading; bool convert(const std::string& list) {
        if (pick >= 0) { choose((pick + 1) % int(cand.size())); return true; } Chars k = kana(); if (k.empty()) return false; size_t n = k.size(); Chars v = Japanese::words(list, k); while (v.empty() && n > 1) v = Japanese::look(list, join(k, 0, --n)); if (v.empty()) for (n = k.size(); v.empty() && n > 1;) v = Japanese::words(list, Chars(k.begin(), k.begin() + --n)); if (v.empty()) n = k.size();
        reading = join(k, 0, n); for (auto& x : {Japanese::kata(reading), reading}) if (std::find(v.begin(), v.end(), x) == v.end()) v.push_back(x); cand = v; from = at - k.size(); len = n; pick = 0; choose(0); return true;
    }
    void choose(int i) { if (i < 0 || i >= (int)cand.size()) return; Chars w = split(cand[i]); c.erase(c.begin() + from, c.begin() + from + len); c.insert(c.begin() + from, w.begin(), w.end()); at = at + w.size() - len; len = w.size(); pick = i; }
    void back() { Chars w = split(reading); c.erase(c.begin() + from, c.begin() + from + len); c.insert(c.begin() + from, w.begin(), w.end()); at = at + w.size() - len; pick = -1; cand.clear(); }
    const Chars& choices() const { return cand; } int picked() const { return pick; } bool in(size_t i) const { return pick >= 0 && i >= from && i < from + len; }
};
}
