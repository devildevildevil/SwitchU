#include "net.hpp"
#include "library.hpp"
#include "unzip.hpp"
#include <cstring>
#include <deque>
#include <set>
#ifdef _WIN32
#include <windows.h>
#include <wininet.h>
#else
#include <curl/curl.h>
#endif
namespace net {
size_t LIMIT = 32 * 1024 * 1024;
static std::vector<std::string> headers(const std::string& a) { std::vector<std::string> v; if (a.empty()) return v; if (a.find(": ") == std::string::npos) return {"Authorization: Bearer " + a}; for (size_t p = 0; p < a.size();) { size_t e = std::min(a.size(), a.find('\n', p)); if (e > p) v.push_back(a.substr(p, e - p)); p = e + 1; } return v; }
static std::string say(long code) { return code == 401 || code == 403 ? "The account or key was not accepted." : code == 404 ? "Nothing was found online." : code == 429 ? "The service is busy. Try again in a minute." : "The service answered with error " + std::to_string(code) + "."; }
using Sink = std::function<std::string(const uint8_t*, size_t)>; // takes what arrives; a message stops the download
static const char* offline = "No connection. Check that the console is online.";
#ifdef _WIN32
static std::string fetch(const std::string& url, const Sink& sink, const std::string& auth, Job* job, const std::string& body) {
    HINTERNET n = InternetOpenA("swiiSU/1.0", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0); if (!n) return offline; DWORD ms = 15000; InternetSetOptionA(n, INTERNET_OPTION_CONNECT_TIMEOUT, &ms, sizeof ms); InternetSetOptionA(n, INTERNET_OPTION_RECEIVE_TIMEOUT, &ms, sizeof ms);
    std::string h; for (auto& x : headers(auth)) h += x + "\r\n"; const bool secret = h.find("Authorization") != std::string::npos && body.empty(); HINTERNET u, c = nullptr; bool tls = url.rfind("https", 0) == 0;
    if (!body.empty()) {
        h += "Content-Type: application/json\r\n"; char host[256] = "", path[2048] = ""; URL_COMPONENTSA p = {}; p.dwStructSize = sizeof p; p.lpszHostName = host; p.dwHostNameLength = sizeof host; p.lpszUrlPath = path; p.dwUrlPathLength = sizeof path; if (!InternetCrackUrlA(url.c_str(), 0, 0, &p)) { InternetCloseHandle(n); return offline; }
        c = InternetConnectA(n, host, p.nPort, nullptr, nullptr, INTERNET_SERVICE_HTTP, 0, 0); u = c ? HttpOpenRequestA(c, "POST", path, nullptr, nullptr, nullptr, INTERNET_FLAG_NO_UI | INTERNET_FLAG_NO_COOKIES | INTERNET_FLAG_RELOAD | (tls ? INTERNET_FLAG_SECURE : 0), 0) : nullptr;
        if (u && !HttpSendRequestA(u, h.c_str(), DWORD(-1), (void*)body.data(), (DWORD)body.size())) { InternetCloseHandle(u); u = nullptr; }
    } else u = InternetOpenUrlA(n, url.c_str(), h.empty() ? nullptr : h.c_str(), h.empty() ? 0 : DWORD(-1), INTERNET_FLAG_NO_UI | INTERNET_FLAG_NO_COOKIES | INTERNET_FLAG_RELOAD | (tls ? INTERNET_FLAG_SECURE : 0) | (secret ? INTERNET_FLAG_NO_AUTO_REDIRECT : 0), 0);
    std::string e; if (!u) e = offline; else { DWORD code = 0, sz = sizeof code; HttpQueryInfoA(u, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &code, &sz, nullptr); if (secret && code >= 301 && code <= 308) { char to[4096] = ""; DWORD k = sizeof to; bool ok = HttpQueryInfoA(u, HTTP_QUERY_LOCATION, to, &k, nullptr); InternetCloseHandle(u); InternetCloseHandle(n); return ok && !strncmp(to, "https://", 8) ? fetch(to, sink, "", job, "") : offline; } // the key stays with the address it belongs to
        if (code != 200) e = say(code);
        char b[16384]; DWORD got = 0; size_t all = 0; while (e.empty() && InternetReadFile(u, b, sizeof b, &got) && got) { e = sink((const uint8_t*)b, got); all += got; if (job && job->bytes) { job->total = job->bytes.load(); job->done = int(all); } if (job && job->cancel) e = "Stopped."; } InternetCloseHandle(u); }
    if (c) InternetCloseHandle(c); InternetCloseHandle(n); return e;
}
void close() {}
#else
static std::mutex m; static bool up = false; void close() { std::lock_guard<std::mutex> g(m); if (up) curl_global_cleanup(); up = false; }
struct Taker { const Sink* s; std::string bad; }; static size_t put(char* p, size_t a, size_t b, void* o) { auto* t = (Taker*)o; t->bad = (*t->s)((const uint8_t*)p, a * b); return t->bad.empty() ? a * b : 0; }
static int tick(void* j, curl_off_t, curl_off_t now, curl_off_t, curl_off_t) { if (j && ((Job*)j)->bytes) { ((Job*)j)->total = ((Job*)j)->bytes.load(); ((Job*)j)->done = int(now); } return j && ((Job*)j)->cancel ? 1 : 0; }
static std::string fetch(const std::string& url, const Sink& sink, const std::string& auth, Job* job, const std::string& body) {
    { std::lock_guard<std::mutex> g(m); if (!up) { if (!plat::netStart()) return offline; curl_global_init(CURL_GLOBAL_DEFAULT); up = true; } }
    Taker take{&sink, ""}; CURL* c = curl_easy_init(); if (!c) return offline; curl_slist* h = nullptr; for (auto& x : headers(auth)) h = curl_slist_append(h, x.c_str()); if (!body.empty()) { h = curl_slist_append(h, "Content-Type: application/json"); curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)body.size()); curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str()); } long code = 0;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str()); curl_easy_setopt(c, CURLOPT_USERAGENT, "swiiSU/1.0"); curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L); curl_easy_setopt(c, CURLOPT_MAXREDIRS, 4L); curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L); curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 200L); curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 15L); curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, put); curl_easy_setopt(c, CURLOPT_WRITEDATA, &take); curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L); curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, tick); curl_easy_setopt(c, CURLOPT_XFERINFODATA, job); if (h) curl_easy_setopt(c, CURLOPT_HTTPHEADER, h);
    CURLcode r = curl_easy_perform(c); curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code); curl_slist_free_all(h); curl_easy_cleanup(c);
    if (!take.bad.empty()) return take.bad; if (r == CURLE_ABORTED_BY_CALLBACK) return "Stopped."; if (r == CURLE_PEER_FAILED_VERIFICATION || r == CURLE_SSL_CONNECT_ERROR) return "The secure connection failed. Check the console's date and time."; if (r != CURLE_OK) return offline; return code == 200 ? "" : say(code);
}
#endif
std::string get(const std::string& url, std::vector<uint8_t>& out, const std::string& auth, Job* job, const std::string& body) { out.clear(); if (job && job->bytes > 0 && size_t(job->bytes) < LIMIT) out.reserve(size_t(job->bytes) + 4096); return fetch(url, [&](const uint8_t* p, size_t n) { if (out.size() + n > LIMIT) return std::string("The file is too large."); out.insert(out.end(), p, p + n); return std::string(); }, auth, job, body); }
std::string save(const std::string& url, const std::string& file, int64_t size, const std::string& sha, Job* job, const std::string& auth) { // straight to the SD card, so its size doesn't matter
    makeDirs(file.substr(0, file.rfind('/'))); std::string part = file + ".part"; FILE* f = fopen(part.c_str(), "wb"); if (!f) return "A file could not be written. Is the SD card full?"; unzip::Sha h; int64_t got = 0; if (job && size) job->bytes = int(std::min<int64_t>(size, 2000000000)); std::string e = fetch(url, [&](const uint8_t* p, size_t n) { h.add(p, n); got += int64_t(n); return std::string(got > (int64_t(1) << 30) ? "The file is too large." : fwrite(p, 1, n, f) == n ? "" : "The file could not be saved. Is the SD card full?"); }, auth, job, ""); if (job) job->bytes = 0;
    if (fclose(f) && e.empty()) e = "The file could not be saved. Is the SD card full?"; if (e.empty() && size && got != size) e = "The download stopped early. Try again."; if (e.empty() && !sha.empty() && h.end() != sha) e = "The download doesn't match what the project published. Nothing was changed."; if (e.empty()) { remove(file.c_str()); if (rename(part.c_str(), file.c_str())) e = "The file could not be saved."; } if (!e.empty()) remove(part.c_str()); return e;
}
std::string enc(const std::string& s) { std::string o; char b[4]; for (unsigned char c : s) if (isalnum(c) || strchr("-_.~", c)) o += c; else { snprintf(b, sizeof b, "%%%02X", c); o += b; } return o; }
struct Item { std::string url, file; }; static std::deque<Item> q; static std::deque<std::string> ok; static std::set<std::string> asked; static SDL_mutex* mx; static SDL_cond* cv; static SDL_Thread* th; static bool run; static Job stopper;
static int work(void*) {
    plat::backgroundThread(); SDL_LockMutex(mx);
    while (run) { if (q.empty()) { SDL_CondWait(cv, mx); continue; } Item i = q.front(); q.pop_front(); SDL_UnlockMutex(mx); std::vector<uint8_t> b; bool good = exists(i.file) || (get(i.url, b, "", &stopper).empty() && writeFile(i.file, b)); SDL_LockMutex(mx); if (good) ok.push_back(i.file); }
    SDL_UnlockMutex(mx); return 0;
}
void start() { mx = SDL_CreateMutex(); cv = SDL_CreateCond(); run = true; th = SDL_CreateThreadWithStackSize(work, "net", 512 * 1024, nullptr); }
void stop() { SDL_LockMutex(mx); run = false; stopper.cancel = true; SDL_CondSignal(cv); SDL_UnlockMutex(mx); SDL_WaitThread(th, nullptr); }
void want(const std::string& u, const std::string& f) { SDL_LockMutex(mx); if (asked.insert(f).second) { q.push_back({u, f}); SDL_CondSignal(cv); } SDL_UnlockMutex(mx); }
bool arrived(std::string& f) { SDL_LockMutex(mx); bool a = !ok.empty(); if (a) { f = ok.front(); ok.pop_front(); } SDL_UnlockMutex(mx); return a; }
void forget() { SDL_LockMutex(mx); for (auto& i : q) asked.erase(i.file); q.clear(); SDL_UnlockMutex(mx); }
}
