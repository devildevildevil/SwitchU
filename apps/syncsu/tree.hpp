#pragma once
// One synchronized folder: what lies on the SD card, what the other devices have, and what has to happen so that all end up the same. It knows no network: it asks for blocks and gets them.
// What it promises: a file that is replaced or deleted from outside moves to /backup/syncsu first; two changes that did not know of each other leave both files; a power cut in between is put
// right at the next start; and when many files are suddenly gone here, it stops and asks instead of deleting them everywhere.
#include "bep.hpp"
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
struct Own : bep::Info { int64_t dsize = 0, dtime = 0; bool off = false, young = false; }; // young: it just came in and was not looked at since
 // dsize, dtime: how it lay on the card when it was read. off: changed here, and this folder only receives
class Tree {
public:
    enum Mode { Both, Send, Receive }; enum Trouble { Fine, Lost, Doubt, Card }; // Lost: the folder is gone. Doubt: many files are gone. Card: it can't be read
    struct Other { std::map<std::string, bep::Info> files; bool here = false; uint64_t index = 0; int64_t last = 0; };
    struct Sums { int files = 0, dirs = 0; int64_t bytes = 0; int needFiles = 0, needGone = 0; int64_t needBytes = 0; };
    typedef std::function<bool(const sec::Id&, const bep::Request&)> Ask; // false: this device has enough to do
    std::string id, label; Mode mode = Both; Trouble trouble = Fine; int gone = 0; /* how many files the doubt is about */ uint64_t index = 0; int64_t seq = 0;
    Tree(const std::string& card, const std::string& path, const std::string& store, const std::string& id, const sec::Id& me); ~Tree(); Tree(const Tree&) = delete; Tree& operator=(const Tree&) = delete;
    std::string open(bool fresh); // fresh: shared for the first time, so the folder is made and marked. "" or what is wrong
    static void recover(const std::string& store, std::function<void(const std::string&)> say); // a file whose exchange was cut off
    void change(Mode m); void look() { wantLook = true; } bool looking() const { return walk != Rest; } int looked() const { return seen.size(); } int toRead() const { return (int)todo.size(); } std::string reading() const { return todo.empty() ? "" : todo.front().name; }
    bool step(int ms, const Ask& ask); // some work; false: nothing to do now
    void meet(const sec::Id& d), leave(const sec::Id& d), forget(const sec::Id& d); void take(const sec::Id& d, bep::Index& i, bool update); bool answer(const sec::Id& d, bep::Response& r); void dropped(const sec::Id& d); // dropped: what was asked there will not come
    std::vector<bep::Info> news(int64_t from, size_t most, int64_t& last) const; // what changed here after this point
    bool read(const bep::Request& r, std::string& data);   // a block for another device
    void decide(bool everywhere); void fetchAgain(); void flush(); // decide: after Lost and Doubt
    Sums sums() const; std::vector<std::pair<std::string, std::string>> problems() const; int conflicts() const; std::vector<std::string> working() const; int64_t moved = 0; // moved: bytes that came in
    const std::map<std::string, Own>& all() const { return mine; } const std::string& where() const { return path; } bool knows(const sec::Id& d) const { return others.count(d); } const Other* other(const sec::Id& d) const { auto i = others.find(d); return i == others.end() ? nullptr : &i->second; } void setIndex(const sec::Id& d, uint64_t x);
    std::function<void(const std::string&)> say = [](const std::string&) {}; std::function<int64_t()> now; static std::string wrong(const std::string& name); // why an SD card can't keep this name, or ""
    static std::string fold(const std::string& s); // without the difference between capitals and small letters, as the SD card sees names
private:
    struct Pull { bep::Info f; std::string part; int fd = -1; size_t wrote = 0; std::vector<uint8_t> st; /* 0 nothing, 1 asked, 2 here */ std::map<size_t, std::string> early; std::map<int32_t, std::pair<sec::Id, size_t>> asked; std::set<sec::Id> bad; std::string from; bool whole = false, checking = false; int64_t held = 0; }; // from: a file here that has the same blocks, all of them when whole
    struct Found { std::string name; int64_t size, time; }; enum Walk { Rest, Dirs, Reading, Missing };
    std::string card, path, root, store, file, tag; sec::Id me; uint64_t my; std::map<std::string, Own> mine; std::map<int64_t, std::string> order; std::unordered_map<std::string, std::string> lower; std::unordered_multimap<std::string, std::string> same; std::map<sec::Id, Other> others;
    std::set<std::string> need; std::map<std::string, std::pair<std::string, int64_t>> later; /* name: why not, and when to try again */ std::map<std::string, std::string> cannot; std::list<Pull> pulls; std::string cursor; bool any = true; int64_t ahead = 0, tried = 0; int fdLog = -1; std::string logged; int records = 0;
    /* hush: something is gone here, and until everything was read it is not known whether it only moved. The others hear both together */ Walk walk = Rest; bool wantLook = true, again = false, hush = false; std::vector<std::string> dirs; std::set<std::string> seen; std::list<Found> todo; std::deque<std::string> young; std::set<std::string> twice; /* came in since the last look: a change in the same second would carry the same time, so these are read once more */ int fdRead = -1; int64_t readAt = 0; std::string hashes; sec::Sha* sum = nullptr; int64_t inBlock = 0; std::vector<uint8_t> buf; bool cleaned = false, accepted = false;
    std::string full(const std::string& n) const { return root + "/" + n; } void link(const Own& i), unlink(const Own& i); void set(Own i, bool quiet = false); void log(const Own& i); bool load(); bool rewrite(); void fresh();
    const bep::Info* winner(const std::string& n) const; bool needs(const std::string& n); void consider(const std::string& n); void considerAll(); void fail(const std::string& n, const std::string& why, int secs);
    bool lookStep(int ms), readSome(int ms); void endRead(); void settled(const Found& f, const std::string& h); void missing(), suspects(); void tidyOld(); void tidyParts(); std::string aside() const;
    bool pullStep(int ms, const Ask& ask); int begin(const std::string& n); bool advance(Pull& p, int ms, const Ask& ask, bool& dead); bool finish(Pull& p); void stop(Pull& p); bool remove(const std::string& n, const bep::Info& w); std::string clear(const std::string& n, const bep::Info& now, bool& retry); std::string keep(const std::string& n); std::string parents(const std::string& n);
    std::string conflict(const std::string& n, uint64_t by); bool giveWay(const std::string& d); void revive(Own& i); static int32_t ids; int64_t clock() const; std::string marker() const { return root + "/.stfolder"; } bool there() const;
};
