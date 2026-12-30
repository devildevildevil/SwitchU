// Unpacks zips with the reader the console uses. unzip_test <zip> <folder>: prints "" or the message, and how many files came out.
#include "unzip.hpp"
#include "library.hpp"
#include <cstdio>
int main(int c, char** v) { if (c < 3) return 2; int n = 0; Job j; std::string e = unzip::run(v[1], [&](const std::string& p, uint32_t) { return std::string(v[2]) + "/" + p; }, &j, &n); printf("%d|%s\n", n, e.c_str()); unzip::Sha h; std::vector<uint8_t> b; if (readFile(v[1], b)) for (size_t i = 0; i < b.size(); i += 7777) h.add(&b[i], std::min<size_t>(7777, b.size() - i)); printf("%s\n", h.end().c_str()); return 0; }
