// Writes a picture with our JPEG writer: jpeg_test <in.raw 256x256 RGBA> <out.jpg>
#include "jpeg.hpp"
#include <cstdio>
int main(int, char** a) { std::vector<uint8_t> p(256 * 256 * 4); FILE* f = fopen(a[1], "rb"); if (!f || fread(p.data(), 1, p.size(), f) != p.size()) return 1; fclose(f); auto o = jpeg::write(p.data(), 256, 256, 90); f = fopen(a[2], "wb"); fwrite(o.data(), 1, o.size(), f); fclose(f); return 0; }
