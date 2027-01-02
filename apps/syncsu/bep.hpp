#pragma once
// What devices say to each other: the messages of the Block Exchange Protocol of Syncthing, as bytes and back. Everything that comes from outside is read with its limits checked.
#include "secure.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>
namespace bep {
enum Order { Same, Newer, Older, Apart }; // Apart: both were changed without knowing of each other
struct Version { std::vector<std::pair<uint64_t, uint64_t>> c; // device, counter; by device
    Order against(const Version& o, bool* higher = nullptr) const; // higher: who counts as the better one when apart, the same on every device
    void bump(uint64_t device, uint64_t now); void join(const Version& o); bool operator==(const Version& o) const { return against(o) == Same; } bool none() const { return c.empty(); } };
typedef std::shared_ptr<const std::string> Hashes; // 32 bytes for every block
struct Info {
    std::string name; int type = 0; /* 0 file, 1 folder, the rest links */ int64_t size = 0, time = 0; int32_t ns = 0; uint32_t perm = 0644; bool gone = false, invalid = false, noPerm = true;
    Version ver; int64_t seq = 0; uint64_t by = 0; int32_t block = 0; Hashes hashes; std::string all, before; /* all: the hash of the hashes. before: that of the content this one was made from */ bool odd = false; /* odd: it contradicts itself, so it is not used */
    size_t blocks() const { return hashes ? hashes->size() / 32 : 0; } int64_t at(size_t i) const { return int64_t(i) * block; } int64_t len(size_t i) const { return std::min<int64_t>(block, size - at(i)); } const char* hash(size_t i) const { return hashes->data() + i * 32; }
    bool file() const { return type == 0; } bool dir() const { return type == 1; } bool link() const { return type > 1; }
    bool same(const Info& o) const { return gone == o.gone && type == o.type && (gone || dir() || (size == o.size && !all.empty() && all == o.all)); } // the same content
};
int32_t blockFor(int64_t size);           // the size Syncthing cuts a file of this size into
std::string hashAll(const std::string& hashes);
bool beats(const Info& a, const Info& b); // which of two states everybody has to end up with
bool clash(const Info& now, const Info& had); // taking `now` would lose something that was made here without knowing of it
struct Hello { std::string device, client, version; int64_t time = 1; };
struct Member { sec::Id id{}; std::string name; int64_t seq = 0; uint64_t index = 0; bool secret = false; };
struct Folder { std::string id, label; int type = 0, stop = 0; std::vector<Member> with; };
struct Cluster { std::vector<Folder> folders; bool secondary = false; };
struct Index { std::string folder; std::vector<Info> files; int64_t last = 0, prev = 0; };
struct Request { int32_t id = 0; std::string folder, name; int64_t at = 0; int32_t size = 0; std::string hash; bool temp = false; int32_t block = 0; };
struct Response { int32_t id = 0; std::string data; int32_t code = 0; };
enum Type { TCluster, TIndex, TUpdate, TRequest, TResponse, TProgress, TPing, TClose };
std::string put(const Hello& h);          // with its own start, the only message without the frame
std::string put(const Cluster& c); std::string put(const Index& i, bool update); std::string put(const Request& r); std::string put(const Response& r); std::string ping(); std::string bye(const std::string& why);
std::string put(const Info& f);           // alone, for the list on the card
int take(const std::string& in, Hello& h);                                   // bytes used, 0: more is needed, -1: this is no Syncthing
int frame(const char* d, size_t n, int& type, std::string& body, std::string& why); // the same for every other message
bool get(const std::string& b, Cluster& c); bool get(const std::string& b, Index& i); bool get(const std::string& b, Request& r); bool get(const std::string& b, Response& r); bool get(const char* d, size_t n, Info& f); std::string getBye(const std::string& b);
std::string announce(const sec::Id& me, const std::vector<std::string>& addr, int64_t instance); bool heard(const char* d, size_t n, sec::Id& id, std::vector<std::string>& addr, int64_t& instance); // finding each other on a network
}
