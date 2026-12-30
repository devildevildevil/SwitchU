#pragma once
// Small read-only JSON, enough for the two web services. Never throws; missing values read as empty.
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>
struct Json {
    enum T { Null, Bool, Num, Str, Arr, Obj } t = Null; std::string s; std::vector<Json> a; std::vector<std::pair<std::string, Json>> o;
    const Json& operator[](const char* k) const { static const Json none; for (auto& p : o) if (p.first == k) return p.second; return none; }
    int num() const { return atoi(s.c_str()); }
    static Json parse(const std::string& in) { size_t i = 0; Json j; if (!val(in, i, j, 0)) return Json(); return j; }
private:
    static void ws(const std::string& s, size_t& i) { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) i++; }
    static void utf8(std::string& o, unsigned c) { if (c < 0x80) o += char(c); else if (c < 0x800) { o += char(0xC0 | c >> 6); o += char(0x80 | (c & 63)); } else if (c < 0x10000) { o += char(0xE0 | c >> 12); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); } else { o += char(0xF0 | c >> 18); o += char(0x80 | (c >> 12 & 63)); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); } }
    static bool str(const std::string& s, size_t& i, std::string& o) {
        if (i >= s.size() || s[i] != '"') return false; i++;
        while (i < s.size() && s[i] != '"') {
            if (s[i] != '\\') { o += s[i++]; continue; } if (++i >= s.size()) return false; char c = s[i++];
            if (c == 'u') { if (i + 4 > s.size()) return false; unsigned u = strtoul(s.substr(i, 4).c_str(), nullptr, 16); i += 4; if (u >= 0xD800 && u < 0xDC00 && i + 6 <= s.size() && s[i] == '\\') { u = 0x10000 + ((u - 0xD800) << 10) + (strtoul(s.substr(i + 2, 4).c_str(), nullptr, 16) - 0xDC00); i += 6; } utf8(o, u); }
            else o += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' || c == 'b' || c == 'f' ? ' ' : c;
        }
        return i++ < s.size();
    }
    static bool val(const std::string& s, size_t& i, Json& j, int d) {
        ws(s, i); if (i >= s.size() || d > 40) return false; char c = s[i];
        if (c == '"') { j.t = Str; return str(s, i, j.s); }
        if (c == '{' || c == '[') {
            bool ob = c == '{'; j.t = ob ? Obj : Arr; i++; ws(s, i); if (i < s.size() && s[i] == (ob ? '}' : ']')) { i++; return true; }
            while (true) { std::string k; ws(s, i); if (ob) { if (!str(s, i, k)) return false; ws(s, i); if (i >= s.size() || s[i++] != ':') return false; } Json v; if (!val(s, i, v, d + 1)) return false; if (ob) j.o.emplace_back(std::move(k), std::move(v)); else j.a.push_back(std::move(v)); ws(s, i); if (i >= s.size()) return false; char e = s[i++]; if (e == ',') continue; return e == (ob ? '}' : ']'); }
        }
        size_t b = i; while (i < s.size() && !strchr_(",]} \n\r\t", s[i])) i++; j.s = s.substr(b, i - b); j.t = j.s == "null" ? Null : j.s == "true" || j.s == "false" ? Bool : Num; if (j.t == Null) j.s.clear(); return i > b;
    }
    static bool strchr_(const char* l, char c) { for (; *l; l++) if (*l == c) return true; return false; }
};
