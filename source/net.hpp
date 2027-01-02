#pragma once
#include "job.hpp"
#include <string>
#include <vector>
namespace net {
extern size_t LIMIT; // the largest download that is accepted
// Downloads over HTTPS with certificates checked. Returns "" or a message for the user.
std::string get(const std::string& url, std::vector<uint8_t>& out, const std::string& auth = "", Job* job = nullptr, const std::string& body = ""); // auth: a bearer key, or whole "Name: value" headers, one per line; they never follow a redirect to another address. body: sent as a JSON POST
std::string save(const std::string& url, const std::string& file, int64_t size = 0, const std::string& sha256 = "", Job* job = nullptr, const std::string& auth = ""); // to a file on the SD card, checked before it gets its name; needs almost no memory
std::string enc(const std::string& s);
// Small background queue for thumbnails: files appear one by one.
void start(); void stop();
void close(); // the very last thing, when no thread uses the network any more
void want(const std::string& url, const std::string& file); // file: full path on the SD card
bool arrived(std::string& file);                            // one finished file per call, from the interface thread
void forget();                                              // drop what is still waiting
}
