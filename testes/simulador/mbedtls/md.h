#pragma once
#include <openssl/hmac.h>
#include <openssl/sha.h>
typedef int mbedtls_md_info_t; enum { MBEDTLS_MD_SHA256 = 1 };
inline const mbedtls_md_info_t *mbedtls_md_info_from_type(int) { static int x; return &x; }
inline int mbedtls_md(const mbedtls_md_info_t *, const unsigned char *in, size_t n, unsigned char *out) { SHA256(in, n, out); return 0; }
inline int mbedtls_md_hmac(const mbedtls_md_info_t *, const unsigned char *k, size_t kl, const unsigned char *in, size_t n, unsigned char *out) { unsigned int l; HMAC(EVP_sha256(), k, kl, in, n, out, &l); return 0; }
