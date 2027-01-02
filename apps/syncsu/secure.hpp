#pragma once
// Who this console is for Syncthing, and the protected connection to another device. Nothing in here knows about folders.
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace sec {
typedef std::array<uint8_t, 32> Id; // the SHA-256 of a device's certificate
std::string text(const Id& id);     // the way Syncthing writes it: eight groups of seven
std::string brief(const Id& id);    // the first group
bool parse(const std::string& s, Id& id); // forgiving: spaces, missing dashes, small letters, 0 1 8 for O I B
uint64_t number(const Id& id);      // the short number that stands in versions of files
void sha(const void* d, size_t n, uint8_t out[32]);
class Sha { void* c; public: Sha(); ~Sha(); void add(const void* d, size_t n); void end(uint8_t out[32]); };
void random(void* d, size_t n);
struct Identity { std::vector<uint8_t> cert, key; Id id{}; bool good() const { return !cert.empty(); } };
Identity make();                                   // a new one
bool load(const std::vector<uint8_t>& file, Identity& i); std::vector<uint8_t> save(const Identity& i);
bool start(const Identity& me);                    // once, before the first Line
void stop();
class Line { // one connection over a socket that never waits
    void* s = nullptr; int fd = -1; bool server = false, up = false;
public:
    Line(int socket, bool server); ~Line(); Line(const Line&) = delete; Line& operator=(const Line&) = delete;
    enum State { Waiting, Ready, Broken }; State shake(); // until Ready
    int read(uint8_t* d, int n);   // bytes, 0: nothing yet, -1: closed or broken
    int write(const uint8_t* d, int n);
    bool peer(Id& id) const; std::string why;
};
}
