/*
 * Host HMAC-SHA1 backend for the TOTP host test.
 *
 * Self-contained, portable C11 SHA-1 (FIPS 180-4) + HMAC (RFC 2104). No external
 * dependencies so the RFC vectors can be validated with a plain gcc on the PC.
 *
 * The device build replaces this file with an mbedTLS-backed implementation of
 * the same totp_hmac_sha1() hook; both are validated against the same vectors.
 */

#include "hmac_sha1.h"

#include <stdint.h>
#include <string.h>

#define SHA1_BLOCK 64
#define SHA1_DIGEST 20

typedef struct {
    uint32_t h[5];
    uint64_t len;            /* total message length in bytes */
    uint8_t  buf[SHA1_BLOCK];
    size_t   n;              /* bytes currently buffered */
} sha1_ctx;

static uint32_t rol32(uint32_t x, int n)
{
    return (x << n) | (x >> (32 - n));
}

static void sha1_init(sha1_ctx *c)
{
    c->h[0] = 0x67452301u;
    c->h[1] = 0xEFCDAB89u;
    c->h[2] = 0x98BADCFEu;
    c->h[3] = 0x10325476u;
    c->h[4] = 0xC3D2E1F0u;
    c->len = 0;
    c->n = 0;
}

static void sha1_block(sha1_ctx *c, const uint8_t *p)
{
    uint32_t w[80];
    uint32_t a, b, d, e, f, k, tmp, cc;

    for (int i = 0; i < 16; ++i) {
        w[i] = ((uint32_t)p[i * 4]     << 24)
             | ((uint32_t)p[i * 4 + 1] << 16)
             | ((uint32_t)p[i * 4 + 2] <<  8)
             | ((uint32_t)p[i * 4 + 3]);
    }
    for (int i = 16; i < 80; ++i) {
        w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }

    a = c->h[0]; b = c->h[1]; cc = c->h[2]; d = c->h[3]; e = c->h[4];

    for (int i = 0; i < 80; ++i) {
        if (i < 20)      { f = (b & cc) | ((~b) & d);          k = 0x5A827999u; }
        else if (i < 40) { f = b ^ cc ^ d;                     k = 0x6ED9EBA1u; }
        else if (i < 60) { f = (b & cc) | (b & d) | (cc & d);  k = 0x8F1BBCDCu; }
        else             { f = b ^ cc ^ d;                     k = 0xCA62C1D6u; }

        tmp = rol32(a, 5) + f + e + k + w[i];
        e = d;
        d = cc;
        cc = rol32(b, 30);
        b = a;
        a = tmp;
    }

    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d; c->h[4] += e;
}

static void sha1_update(sha1_ctx *c, const uint8_t *data, size_t len)
{
    c->len += len;

    while (len > 0) {
        size_t take = SHA1_BLOCK - c->n;
        if (take > len) take = len;

        memcpy(c->buf + c->n, data, take);
        c->n += take;
        data += take;
        len -= take;

        if (c->n == SHA1_BLOCK) {
            sha1_block(c, c->buf);
            c->n = 0;
        }
    }
}

static void sha1_final(sha1_ctx *c, uint8_t out[SHA1_DIGEST])
{
    uint64_t bits = c->len * 8u;
    uint8_t  pad = 0x80u;
    uint8_t  zero = 0x00u;
    uint8_t  lenb[8];

    sha1_update(c, &pad, 1);
    while (c->n != 56) sha1_update(c, &zero, 1);

    for (int i = 0; i < 8; ++i) lenb[i] = (uint8_t)(bits >> (56 - i * 8));
    sha1_update(c, lenb, 8);

    for (int i = 0; i < 5; ++i) {
        out[i * 4]     = (uint8_t)(c->h[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(c->h[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(c->h[i] >>  8);
        out[i * 4 + 3] = (uint8_t)(c->h[i]);
    }
}

int totp_hmac_sha1(const uint8_t *key, size_t key_len,
                   const uint8_t *msg, size_t msg_len,
                   uint8_t out[20])
{
    uint8_t  k[SHA1_BLOCK];
    uint8_t  ipad[SHA1_BLOCK];
    uint8_t  opad[SHA1_BLOCK];
    uint8_t  inner[SHA1_DIGEST];
    sha1_ctx c;

    memset(k, 0, sizeof(k));
    if (key != NULL && key_len > SHA1_BLOCK) {
        sha1_init(&c);
        sha1_update(&c, key, key_len);
        sha1_final(&c, k);
    } else if (key != NULL && key_len > 0) {
        memcpy(k, key, key_len);
    }

    for (int i = 0; i < SHA1_BLOCK; ++i) {
        ipad[i] = (uint8_t)(k[i] ^ 0x36u);
        opad[i] = (uint8_t)(k[i] ^ 0x5Cu);
    }

    sha1_init(&c);
    sha1_update(&c, ipad, SHA1_BLOCK);
    if (msg != NULL && msg_len > 0) sha1_update(&c, msg, msg_len);
    sha1_final(&c, inner);

    sha1_init(&c);
    sha1_update(&c, opad, SHA1_BLOCK);
    sha1_update(&c, inner, SHA1_DIGEST);
    sha1_final(&c, out);

    return 0;
}
