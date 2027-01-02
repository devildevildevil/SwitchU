#pragma once
// The part of syncSU that runs beside the screen: finds devices, keeps the protected connections, and lets each folder do its work. One thread does everything; the screen gives orders and
// reads a picture of the state, both through one lock.
#include "job.hpp"
#include "tree.hpp"
#include <SDL2/SDL.h>
#include <atomic>
#include <deque>
#include <mutex>
struct Device { sec::Id id{}; std::string name; std::vector<std::string> addr; bool named = false; }; // addr: fixed addresses such as tcp://server.example:22000. named: the user chose this name
struct Share { std::string id, label, path; int mode = 0; bool paused = false; std::vector<sec::Id> with; };
struct View {
    struct Dev { sec::Id id; std::string name, addr, state; bool on = false, waits = false; std::vector<std::string> fixed; int folders = 0; }; // waits: it was reached, but has not said yes yet
    struct Fold { Share s; std::string state, file; int pct = -1; Tree::Sums sums; Tree::Trouble trouble = Tree::Fine; int gone = 0, conflicts = 0, missing = 0; bool busy = false, done = false; std::vector<std::pair<std::string, std::string>> problems; std::vector<std::pair<sec::Id, int>> others; }; // others: how far each device is, in percent. missing: changed or deleted here while it only receives
    struct Near { sec::Id id; std::string name, addr; bool asks = false; }; struct Offer { sec::Id from; std::string name, id, label; bool secret = false; }; // asks: it called by itself
    sec::Id me{}; std::string name, ip, trouble; std::vector<Dev> devices; std::vector<Fold> folders; std::vector<Near> around; std::vector<Offer> offers; std::vector<std::string> events; double in = 0, out = 0; bool listening = false, sweeping = false; int swept = 0; uint32_t change = 0; // events: newest first. change: another number when something the lists show is different
};
class Engine {
public:
    bool begin(const std::string& card, const std::string& store); // store: /switch/syncsu. false: no thread
    void end(); View view(); bool running() const { return th != nullptr; } std::string why; // why it does not run
    // orders of the user, done by the other thread in this order
    void rename(const std::string& n); void add(const sec::Id& id, const std::string& name, const std::string& addr); void remove(const sec::Id& id); void call(const sec::Id& id, const std::string& name); void address(const sec::Id& id, const std::string& addr); void probe(const std::string& addr); void sweep();
    void share(const Share& s); void unshare(const std::string& id); void members(const std::string& id, const std::vector<sec::Id>& v); void mode(const std::string& id, int m); void pause(const std::string& id, bool on); void look(const std::string& id = ""); void decide(const std::string& id, bool everywhere); void again(const std::string& id); void decline(const sec::Id& from, const std::string& id); void refuse(const sec::Id& id);
    static std::string make(); static std::string clean(const std::string& address, std::string& host, int& port); // make: an id for a new folder. clean: an address as the user typed it
    int port = 22000, lan = 21027; bool world = true, alone = false; // for the tests: other ports, no outside help, no thread of its own
    void work(int wait); // one round; the thread does nothing else
private:
    struct Told { int64_t seq = 0; bool first = true; }; enum At { Calling, Shaking, Hello, Up, Gone };
    struct Link { int fd = -1; std::unique_ptr<sec::Line> line; At at = Calling; bool mine = false, probe = false, known = false, heard = false, cluster = false, want = false; sec::Id id{}, aim{}; bool aimed = false; std::string in, out, addr; size_t sent = 0; uint64_t since = 0, rx = 0, tx = 0; bep::Hello he; int64_t held = 0; int asked = 0; std::map<int32_t, int32_t> sizes; std::deque<bep::Request> todo; std::map<std::string, Told> told; std::vector<bep::Folder> theirs; };
    struct Spot { std::vector<std::string> addr; uint64_t when = 0; std::string name; bool asks = false, shown = false; }; struct Plan { uint64_t next = 0, lookup = 0; int tries = 0; bool waits = false; std::string last; std::vector<std::string> found; };
    struct Find { sec::Id id{}; std::string what; bool dns = false, probe = false; }; struct Got { sec::Id id{}; std::vector<std::string> addr; bool probe = false; std::string from; };
    std::string card, store, name = "Nintendo Switch"; sec::Identity who; std::vector<Device> devices; std::vector<Share> shares; std::set<std::string> declined; std::map<std::string, std::unique_ptr<Tree>> trees; std::list<Link> links; std::map<sec::Id, Spot> spots; std::map<sec::Id, Plan> plans; std::vector<View::Offer> offers; std::deque<std::string> sweepList;
    std::mutex m, fm; View shown; std::vector<std::function<void()>> orders; std::deque<std::string> events; SDL_Thread *th = nullptr, *finder = nullptr; std::atomic<bool> stop{false}; Job halt; /* only to end a question to the internet early */ std::deque<Find> finds; std::vector<Got> gots; int fdTcp = -1, fdUdp = -1; std::string ip, trouble; uint64_t nextCry = 0, nextLook = 0, nextView = 0, nextIp = 0, rateAt = 0; int64_t inAll = 0, outAll = 0, inWas = 0, outWas = 0; double inRate = 0, outRate = 0; int64_t instance = 0; uint32_t change = 0; int swept = 0; bool busy = false;
    static int run(void* p), runFinder(void* p); void order(std::function<void()> f); void say(const std::string& s); bool load(); bool save(); Device* device(const sec::Id& id); Share* shareOf(const std::string& id); void grow(const Share& s, bool fresh); bool openPorts(); void closePorts(); uint64_t ms() const { return SDL_GetTicks64(); }
    void cry(const std::string& to = ""); void hear(); void plan(); Link* dial(const std::string& addr, const sec::Id* aim, bool probe); void accept(); void drive(Link& l, bool r, bool w); void hello(Link& l); void message(Link& l, int type, std::string& body); void cluster(Link& l); void meet(Link& l); void feed(Link& l); void shut(Link& l, const std::string& why); void drop(const sec::Id& id, const std::string& why); Link* up(const sec::Id& id); void retell(const std::string& id); void paint(); void send(Link& l, const std::string& b); void offersOf(Link& l); bool join(Link& l, const bep::Folder& f);
};
