#pragma once
#include "library.hpp"
#include "net.hpp"
// Artwork (libretro thumbnails without an account, iiDB and SteamGridDB with a free key) and RetroAchievements.
struct Accounts { std::string iidb, sgdb, raUser, raKey; void load(); bool save() const; };
struct Pic { std::string url, thumb, name; };
struct Match { int id = 0; std::string name, sub; }; // a game iiDB thinks this could be
struct RaGame { int id = 0, console = 0, got = 0, total = 0; std::string title, icon, system, date; };
struct RaItem { std::string title, desc, badge, date; int points = 0; bool earned = false; };
namespace online {
extern const char* kSlots[4];                                 // cover, hero, logo, clip
std::string hdUrl(const Entry& e, int slot);                  // sharp cover (0) or wide picture (1) of a Switch game, no account needed
float alike(const std::string& a, const std::string& b);      // 0..1, how much two game names have in common
std::string byName(const Entry& e, const std::string& name, int slot, std::vector<Pic>& out, Job* j); // no account needed
std::string autoCover(const Entry& e, Job* j);                // saves a cover only when the name clearly matches
std::string boxArtUrl(const Entry& e);                        // "" when the system has no thumbnail set
std::string search(const std::string& key, const std::string& name, int slot, std::vector<Pic>& out, Job* j);
std::string fetchInto(const std::string& id, int slot, const std::string& url, Job* j); // saves as this item's media
struct Fill { int added = 0, choose = 0; };
std::string fillMissing(std::vector<Entry> all, const Accounts& a, bool replace, Job& j, Fill& f); // replace: iiDB icons take the place of covers
std::string iidbCheck(const std::string& key, Job* j);
std::string iidbFind(const std::string& key, const Entry& e, int& id, std::vector<Match>& could, Job* j); // id stays 0 when the user must choose
std::string iidbSearch(const std::string& key, const std::string& name, std::vector<Match>& out, Job* j);
void iidbRemember(const std::string& entry, int id);
std::string iidbGallery(const std::string& key, const Entry& e, int id, int slot, std::vector<Pic>& out, Job* j);
std::string raProgress(const Accounts& a, std::vector<RaGame>& out, Job* j); // also kept for offline use
bool raCached(std::vector<RaGame>& out);
std::string raItems(const Accounts& a, int game, RaGame& g, std::vector<RaItem>& out, Job* j);
std::string raMatch(const Accounts& a, const Entry& e, int& game, Job* j);   // finds the game by its contents, then by name
std::string cacheDir();
}
