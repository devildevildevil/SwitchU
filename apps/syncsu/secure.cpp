#include "secure.hpp"
#include <wolfssl/wolfcrypt/settings.h>
#include <wolfssl/ssl.h>
#include <wolfssl/wolfcrypt/ed25519.h>
#include <wolfssl/wolfcrypt/random.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include <cerrno>
#include <cstring>
#ifdef __SWITCH__
#include <sys/socket.h>
#include <switch.h>
extern "C" int syncsuRandomBlock(unsigned char* out, unsigned int n) { randomGet(out, n); return 0; }
#elif defined(_WIN32)
#include <winsock2.h>
extern "C" __declspec(dllimport) unsigned char __stdcall SystemFunction036(void*, unsigned long); // RtlGenRandom
extern "C" int syncsuRandomBlock(unsigned char* out, unsigned int n) { return SystemFunction036(out, n) ? 0 : -1; }
#else
#include <sys/random.h>
#include <sys/socket.h>
extern "C" int syncsuRandomBlock(unsigned char* out, unsigned int n) { while (n) { ssize_t r = getrandom(out, n > 256 ? 256 : n, 0); if (r <= 0) return -1; out += r; n -= (unsigned int)r; } return 0; }
#endif
namespace sec {
static const char* kAbc = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
static char check(const std::string& s) { int f = 1, sum = 0; for (char c : s) { int a = f * int(strchr(kAbc, c) - kAbc); f = f == 2 ? 1 : 2; sum += a / 32 + a % 32; } return kAbc[(32 - sum % 32) % 32]; } // Syncthing's own way of counting
static std::string base32(const Id& id) { std::string o; uint32_t v = 0; int bits = 0; for (uint8_t b : id) { v = v << 8 | b; bits += 8; while (bits >= 5) { o += kAbc[v >> (bits - 5) & 31]; bits -= 5; } } if (bits) o += kAbc[v << (5 - bits) & 31]; return o; }
std::string text(const Id& id) { std::string b = base32(id), l, o; for (int i = 0; i < 4; i++) { std::string g = b.substr(i * 13, 13); l += g + check(g); } for (int i = 0; i < 8; i++) o += (i ? "-" : "") + l.substr(i * 7, 7); return o; }
std::string brief(const Id& id) { return base32(id).substr(0, 7); }
bool parse(const std::string& in, Id& id) {
    std::string s; for (char c : in) { if (c >= 'a' && c <= 'z') c -= 32; if (c == '0') c = 'O'; if (c == '1') c = 'I'; if (c == '8') c = 'B'; if (c == '-' || c == ' ' || c == '\n' || c == '\r' || c == '\t') continue; if (!strchr(kAbc, c) || !c) return false; s += c; }
    if (s.size() == 56) { std::string o; for (int i = 0; i < 4; i++) { std::string g = s.substr(i * 14, 13); if (check(g) != s[i * 14 + 13]) return false; o += g; } s = o; } if (s.size() != 52) return false; uint32_t v = 0; int bits = 0; size_t n = 0; for (char c : s) { v = v << 5 | uint32_t(strchr(kAbc, c) - kAbc); bits += 5; if (bits >= 8 && n < 32) { id[n++] = uint8_t(v >> (bits - 8)); bits -= 8; } } return n == 32;
}
uint64_t number(const Id& id) { uint64_t v = 0; for (int i = 0; i < 8; i++) v = v << 8 | id[i]; return v; }
#ifdef __SWITCH__
void sha(const void* d, size_t n, uint8_t o[32]) { sha256CalculateHash(o, d, n); }
Sha::Sha() : c(new Sha256Context) { sha256ContextCreate((Sha256Context*)c); } Sha::~Sha() { delete (Sha256Context*)c; } void Sha::add(const void* d, size_t n) { sha256ContextUpdate((Sha256Context*)c, d, n); } void Sha::end(uint8_t o[32]) { sha256ContextGetHash((Sha256Context*)c, o); }
#else
void sha(const void* d, size_t n, uint8_t o[32]) { Sha s; s.add(d, n); s.end(o); }
Sha::Sha() : c(new wc_Sha256) { wc_InitSha256((wc_Sha256*)c); } Sha::~Sha() { wc_Sha256Free((wc_Sha256*)c); delete (wc_Sha256*)c; } void Sha::add(const void* d, size_t n) { while (n) { word32 k = word32(n > (1u << 30) ? 1u << 30 : n); wc_Sha256Update((wc_Sha256*)c, (const byte*)d, k); d = (const byte*)d + k; n -= k; } } void Sha::end(uint8_t o[32]) { wc_Sha256Final((wc_Sha256*)c, o); }
#endif
static WC_RNG rng; static bool rngUp = false; static bool rngReady() { if (!rngUp) rngUp = wc_InitRng(&rng) == 0; return rngUp; }
void random(void* d, size_t n) { if (rngReady()) wc_RNG_GenerateBlock(&rng, (byte*)d, word32(n)); }
// ---- the certificate: written by hand, because it always looks the same ----
typedef std::vector<uint8_t> B; static B operator+(const B& a, const B& b) { B o = a; o.insert(o.end(), b.begin(), b.end()); return o; }
static B der(uint8_t tag, const B& v) { B o{tag}; size_t n = v.size(); if (n < 128) o.push_back(uint8_t(n)); else if (n < 256) { o.push_back(0x81); o.push_back(uint8_t(n)); } else { o.push_back(0x82); o.push_back(uint8_t(n >> 8)); o.push_back(uint8_t(n)); } return o + v; }
static B str(const char* s) { return B(s, s + strlen(s)); } static B part(uint8_t last, const char* s) { return der(0x31, der(0x30, der(0x06, {0x55, 0x04, last}) + der(0x0C, str(s)))); }
Identity make() {
    Identity i; if (!rngReady()) return i; ed25519_key k; wc_ed25519_init(&k); if (wc_ed25519_make_key(&rng, 32, &k) != 0) return i; byte pub[32], sec_[64]; word32 np = 32, ns = 64; wc_ed25519_export_public(&k, pub, &np); wc_ed25519_export_private_only(&k, sec_, &(ns = 32)); B serial(8); random(serial.data(), 8); serial[0] = (serial[0] & 0x7F) | 0x40;
    const B alg = der(0x30, der(0x06, {0x2B, 0x65, 0x70})), name = der(0x30, part(0x0A, "Syncthing") + part(0x0B, "Automatically Generated") + part(0x03, "syncthing")); B zero{0}; zero = zero + B(pub, pub + 32);
    B body = der(0x30, der(0xA0, der(0x02, {2})) + der(0x02, serial) + alg + name + der(0x30, der(0x17, str("240101000000Z")) + der(0x17, str("491231235959Z"))) + name + der(0x30, alg + der(0x03, zero)) + der(0xA3, der(0x30, der(0x30, der(0x06, {0x55, 0x1D, 0x0F}) + der(0x01, {0xFF}) + der(0x04, der(0x03, {7, 0x80}))) + der(0x30, der(0x06, {0x55, 0x1D, 0x25}) + der(0x04, der(0x30, der(0x06, {0x2B, 6, 1, 5, 5, 7, 3, 1}) + der(0x06, {0x2B, 6, 1, 5, 5, 7, 3, 2})))) + der(0x30, der(0x06, {0x55, 0x1D, 0x13}) + der(0x01, {0xFF}) + der(0x04, der(0x30, {}))) + der(0x30, der(0x06, {0x55, 0x1D, 0x11}) + der(0x04, der(0x30, der(0x82, str("syncthing"))))))));
    byte sig[64]; word32 n = 64; if (wc_ed25519_sign_msg(body.data(), word32(body.size()), sig, &n, &k) == 0 && n == 64) { B s{0}; s = s + B(sig, sig + 64); i.cert = der(0x30, body + alg + der(0x03, s)); i.key = der(0x30, der(0x02, {0}) + alg + der(0x04, der(0x04, B(sec_, sec_ + 32)))); sha(i.cert.data(), i.cert.size(), i.id.data()); } wc_ed25519_free(&k); return i;
}
std::vector<uint8_t> save(const Identity& i) { B o = str("syncSU 1\n"); for (const B* p : {&i.cert, &i.key}) { o.push_back(uint8_t(p->size() >> 8)); o.push_back(uint8_t(p->size())); o = o + *p; } uint8_t h[32]; sha(o.data(), o.size(), h); return o + B(h, h + 32); }
bool load(const B& f, Identity& i) { if (f.size() < 50 || memcmp(f.data(), "syncSU 1\n", 9) != 0) return false; uint8_t h[32]; sha(f.data(), f.size() - 32, h); if (memcmp(h, f.data() + f.size() - 32, 32) != 0) return false; size_t p = 9; for (B* o : {&i.cert, &i.key}) { if (p + 2 > f.size() - 32) return false; size_t n = f[p] << 8 | f[p + 1]; p += 2; if (p + n > f.size() - 32) return false; o->assign(f.begin() + p, f.begin() + p + n); p += n; } sha(i.cert.data(), i.cert.size(), i.id.data()); return true; }
// ---- the connection ----
static WOLFSSL_CTX *in = nullptr, *out = nullptr;
static int take(WOLFSSL*, char* b, int n, void* c) { int fd = *(int*)c, r = (int)recv(fd, b, n, 0); if (r > 0) return r; if (r == 0) return WOLFSSL_CBIO_ERR_CONN_CLOSE;
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK ? WOLFSSL_CBIO_ERR_WANT_READ : WOLFSSL_CBIO_ERR_GENERAL;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? WOLFSSL_CBIO_ERR_WANT_READ : WOLFSSL_CBIO_ERR_GENERAL;
#endif
}
static int give(WOLFSSL*, char* b, int n, void* c) { int fd = *(int*)c;
#ifdef _WIN32
    int r = (int)send(fd, b, n, 0); if (r > 0) return r; return WSAGetLastError() == WSAEWOULDBLOCK ? WOLFSSL_CBIO_ERR_WANT_WRITE : WOLFSSL_CBIO_ERR_GENERAL;
#else
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
    int r = (int)send(fd, b, n, MSG_NOSIGNAL); if (r > 0) return r; return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? WOLFSSL_CBIO_ERR_WANT_WRITE : WOLFSSL_CBIO_ERR_GENERAL;
#endif
}
static int any(int, WOLFSSL_X509_STORE_CTX*) { return 1; } // certificates are their own: who it is follows from the SHA-256, and that the other side holds the key was proved before
static WOLFSSL_CTX* context(WOLFSSL_METHOD* m, const Identity& me) {
    WOLFSSL_CTX* c = wolfSSL_CTX_new(m); if (!c) return nullptr; bool ok = wolfSSL_CTX_use_certificate_buffer(c, me.cert.data(), (long)me.cert.size(), WOLFSSL_FILETYPE_ASN1) == WOLFSSL_SUCCESS && wolfSSL_CTX_use_PrivateKey_buffer(c, me.key.data(), (long)me.key.size(), WOLFSSL_FILETYPE_ASN1) == WOLFSSL_SUCCESS && wolfSSL_CTX_set_cipher_list(c, "TLS13-CHACHA20-POLY1305-SHA256:TLS13-AES128-GCM-SHA256:TLS13-AES256-GCM-SHA384") == WOLFSSL_SUCCESS;
    wolfSSL_CTX_set_verify(c, WOLFSSL_VERIFY_PEER | WOLFSSL_VERIFY_FAIL_IF_NO_PEER_CERT, any); wolfSSL_CTX_SetIORecv(c, take); wolfSSL_CTX_SetIOSend(c, give); if (!ok) { wolfSSL_CTX_free(c); return nullptr; } return c;
}
bool start(const Identity& me) { if (in) return true; wolfSSL_Init(); in = context(wolfTLSv1_3_server_method(), me); out = context(wolfTLSv1_3_client_method(), me); return in && out; }
void stop() { if (in) wolfSSL_CTX_free(in); if (out) wolfSSL_CTX_free(out); in = out = nullptr; if (rngUp) wc_FreeRng(&rng); rngUp = false; wolfSSL_Cleanup(); }
Line::Line(int f, bool sv) : fd(f), server(sv) { s = wolfSSL_new(sv ? in : out); if (!s) return; WOLFSSL* w = (WOLFSSL*)s; wolfSSL_SetIOReadCtx(w, &fd); wolfSSL_SetIOWriteCtx(w, &fd); char a[] = "bep/1.0"; wolfSSL_UseALPN(w, a, 7, WOLFSSL_ALPN_CONTINUE_ON_MISMATCH); if (!sv) wolfSSL_UseKeyShare(w, WOLFSSL_ECC_X25519); }
Line::~Line() { if (s) { if (up) wolfSSL_shutdown((WOLFSSL*)s); wolfSSL_free((WOLFSSL*)s); } }
Line::State Line::shake() { if (!s) return Broken; if (up) return Ready; WOLFSSL* w = (WOLFSSL*)s; int r = server ? wolfSSL_accept(w) : wolfSSL_connect(w); if (r == WOLFSSL_SUCCESS) { up = true; return Ready; } int e = wolfSSL_get_error(w, r); if (e == WOLFSSL_ERROR_WANT_READ || e == WOLFSSL_ERROR_WANT_WRITE) return Waiting; why = "TLS error " + std::to_string(e); return Broken; }
int Line::read(uint8_t* d, int n) { WOLFSSL* w = (WOLFSSL*)s; int r = wolfSSL_read(w, d, n); if (r > 0) return r; int e = wolfSSL_get_error(w, r); if (e == WOLFSSL_ERROR_WANT_READ || e == WOLFSSL_ERROR_WANT_WRITE) return 0; why = e == WOLFSSL_ERROR_ZERO_RETURN ? "closed" : "connection lost (" + std::to_string(e) + ")"; return -1; }
int Line::write(const uint8_t* d, int n) { WOLFSSL* w = (WOLFSSL*)s; int r = wolfSSL_write(w, d, n); if (r > 0) return r; int e = wolfSSL_get_error(w, r); if (e == WOLFSSL_ERROR_WANT_READ || e == WOLFSSL_ERROR_WANT_WRITE) return 0; why = "connection lost (" + std::to_string(e) + ")"; return -1; }
bool Line::peer(Id& id) const { WOLFSSL_X509* x = wolfSSL_get_peer_certificate((WOLFSSL*)s); if (!x) return false; int n = 0; const unsigned char* d = wolfSSL_X509_get_der(x, &n); if (d && n > 0) sha(d, (size_t)n, id.data()); wolfSSL_X509_free(x); return d && n > 0; }
}
