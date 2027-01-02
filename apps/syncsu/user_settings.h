// How wolfSSL is built for syncSU: TLS 1.3 alone, both ends of the connection, and the certificates Syncthing makes or made (Ed25519, ECDSA P-384 and P-256, RSA).
#pragma once
#include <stddef.h>
#define WOLFSSL_GENERAL_ALIGNMENT 8
#define SINGLE_THREADED
#define NO_FILESYSTEM
#define WOLFSSL_USER_IO
#define NO_WRITEV
#define NO_SESSION_CACHE
#define NO_ASN_TIME
#define NO_OLD_TLS
#define WOLFSSL_NO_TLS12
#define WOLFSSL_TLS13
#define HAVE_TLS_EXTENSIONS
#define HAVE_SUPPORTED_CURVES
#define HAVE_EXTENDED_MASTER
#define HAVE_ALPN
#define HAVE_HKDF
#define HAVE_FFDHE_2048
#define NO_DH
#undef HAVE_FFDHE_2048
#define WC_RSA_PSS
#define WOLFSSL_SP_MATH_ALL
#define SP_INT_BITS 4096
#define HAVE_ECC
#define ECC_TIMING_RESISTANT
#define ECC_USER_CURVES
#define HAVE_ECC256
#define HAVE_ECC384
#define HAVE_CURVE25519
#define HAVE_ED25519
#define TFM_TIMING_RESISTANT
#define WC_RSA_BLINDING
#define HAVE_AESGCM
#define GCM_TABLE_4BIT
#define HAVE_CHACHA
#define HAVE_POLY1305
#define HAVE_ONE_TIME_AUTH
#define WOLFSSL_SHA224
#define WOLFSSL_SHA384
#define WOLFSSL_SHA512
#define KEEP_PEER_CERT
#define WOLFSSL_ALWAYS_VERIFY_CB
#define NO_DSA
#define NO_RC4
#define NO_MD4
#define NO_MD5
#define NO_DES3
#define NO_PWDBASED
#define NO_PSK
#define WOLFSSL_IGNORE_FILE_WARN
#define NO_MAIN_DRIVER
#define NO_ERROR_QUEUE
// the chance of the machine itself: the console's own generator, and that of the PC in the preview
#define CUSTOM_RAND_GENERATE_BLOCK syncsuRandomBlock
#ifdef __cplusplus
extern "C"
#endif
int syncsuRandomBlock(unsigned char* out, unsigned int n);
