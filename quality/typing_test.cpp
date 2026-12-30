// Writing in Korean, Japanese and Portuguese, key by key.
#include "../source/typing.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace typing; static int bad = 0; static void is(const std::string& a, const std::string& b, const char* w) { if (a != b) { printf("FAIL %s: %s, expected %s\n", w, a.c_str(), b.c_str()); bad++; } }
static std::string ko(const char* s, int del = 0) { Line l; for (auto& x : split(s)) if (x == " ") l.put(x); else l.jamo(x); while (del--) l.erase(); return join(l.c); }
int main(int, char** v) {
    is(ko("ㅎㅏㄴㄱㅜㄱㅇㅓ"), "한국어", "hangul"); is(ko("ㅇㅏㄴㄴㅕㅇㅎㅏㅅㅔㅇㅛ"), "안녕하세요", "greeting"); is(ko("ㄱㅗㅏㅇㅣㄹ"), "과일", "joined vowel"); is(ko("ㅇㅏㄴㅈㅇㅏ"), "앉아", "double ending"); is(ko("ㅇㅏㄴㅈㅏ"), "안자", "double ending split"); is(ko("ㅇㅓㅂㅅㄷㅏ"), "없다", "two endings"); is(ko("ㅃㅏㄹㄹㅣ"), "빨리", "doubled"); is(ko("ㅎㅏㄴ", 1), "하", "delete one stroke"); is(ko("ㅎㅏㄴ", 2), "ㅎ", "delete two"); is(ko("ㅎㅏㄴ", 3), "", "delete three"); is(ko("ㅋㅋㅋ"), "ㅋㅋㅋ", "laughing"); is(ko("ㅇㅡㅣㅅㅏ"), "의사", "ui"); is(ko("ㄱㅏㅂㅅㅣ"), "갑시", "moving ending"); is(ko("ㄴㅏ ㄴㅓ"), "나 너", "space");
    std::ifstream f(v[1], std::ios::binary); std::stringstream s; s << f.rdbuf(); std::string d = s.str(); auto ja = [&](const char* k, int more = 0) { Line l; for (auto& x : split(k)) l.put(x); while (l.convert(d) && more-- > 0) {} return join(l.c); };
    is(ja("にほんご"), "日本語", "word"); is(ja("たべる"), "食べる", "verb"); is(ja("おくる"), "送る", "verb with ending"); is(ja("おくる", 1), "遅る", "next choice"); { Line l; for (auto& x : split("わたしのなまえ")) l.put(x); l.convert(d); std::string one = join(l.c); l.settle(); l.convert(d); std::string two = join(l.c); is(one.substr(0, 3), "私", "first word"); if (one == two) { puts("FAIL second word"); bad++; } l.erase(); is(join(l.c).substr(0, 3), "私", "back keeps the first word"); }
    is(Japanese::voice("か"), "が", "voiced"); is(Japanese::voice(Japanese::voice("は")), "ぱ", "half voiced"); is(Japanese::voice("カ"), "ガ", "katakana voiced"); is(Japanese::small("つ"), "っ", "small"); is(Japanese::kata("すいっちゆー"), "スイッチユー", "katakana");
    { Line l; for (auto& x : split("coraca")) l.put(x); l.mark("~"); l.put("o"); is(join(l.c), "coracão", "til"); l.set("a"); l.mark("´"); l.mark("´"); is(join(l.c), "à", "grave"); l.set("E"); l.mark("^"); is(join(l.c), "Ê", "capital"); l.set("x"); l.mark("~"); is(join(l.c), "x~", "no accent possible"); l.set("ã"); l.mark("´"); is(join(l.c), "á", "changing the accent"); }
    { Line l; l.set("abc"); l.step(-1); l.put("X"); l.erase(); l.erase(); is(join(l.c), "ac", "in the middle"); l.most = 3; l.put("defg"); is(std::to_string(l.c.size()), "3", "limit"); }
    if (!bad) puts("all passed"); return bad != 0;
}
