/*
 * TOTP core (RFC 6238) built on HOTP (RFC 4226) with SHA-1.
 *
 * Pure C11, no ESP-IDF or mbedTLS headers. The only external dependency is the
 * totp_hmac_sha1() backend hook (see hmac_sha1.h).
 */

#include "totp.h"
#include "hmac_sha1.h"

#include <stddef.h>
#include <stdint.h>

static int is_b32_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int b32_value(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';        /* 0..25  */
    if (c >= 'a' && c <= 'z') return c - 'a';        /* 0..25  */
    if (c >= '2' && c <= '7') return c - '2' + 26;   /* 26..31 */
    return -1;
}

int base32_decode(const char *in, uint8_t *out, size_t out_cap, size_t *out_len)
{
    uint32_t acc = 0;
    int bits = 0;
    size_t n = 0;

    if (in == NULL || out == NULL || out_len == NULL) return -1;

    for (const char *p = in; *p != '\0'; ++p) {
        char c = *p;

        if (c == '=' || is_b32_space(c)) continue;   /* padding / whitespace */

        int v = b32_value(c);
        if (v < 0) return -1;

        acc = (acc << 5) | (uint32_t)v;
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            if (n >= out_cap) return -2;
            out[n++] = (uint8_t)((acc >> bits) & 0xFFu);
        }
    }

    *out_len = n;
    return (int)n;
}

/* RFC 4226 section 5.3 dynamic truncation + RFC 4226 section 5.4 decimalisation. */
static int format_truncated(const uint8_t mac[TOTP_HMAC_SHA1_LEN], unsigned digits,
                            char *out, size_t out_len)
{
    uint32_t mod, code;
    unsigned offset;

    if (digits < 6 || digits > 9) return -1;
    if (out == NULL || out_len < (size_t)digits + 1) return -2;

    offset = mac[TOTP_HMAC_SHA1_LEN - 1] & 0x0Fu;

    uint32_t bin = ((uint32_t)(mac[offset]     & 0x7Fu) << 24)
                 | ((uint32_t) mac[offset + 1]           << 16)
                 | ((uint32_t) mac[offset + 2]           <<  8)
                 | ((uint32_t) mac[offset + 3]);

    mod = 1;
    for (unsigned i = 0; i < digits; ++i) mod *= 10u;

    code = bin % mod;

    out[digits] = '\0';
    for (int i = (int)digits - 1; i >= 0; --i) {
        out[i] = (char)('0' + (code % 10u));
        code /= 10u;
    }
    return 0;
}

int hotp_sha1(const uint8_t *key, size_t key_len, uint64_t counter,
              unsigned digits, char *out, size_t out_len)
{
    uint8_t msg[8];
    uint8_t mac[TOTP_HMAC_SHA1_LEN];

    for (int i = 7; i >= 0; --i) {
        msg[i] = (uint8_t)(counter & 0xFFu);
        counter >>= 8;
    }

    if (totp_hmac_sha1(key, key_len, msg, sizeof(msg), mac) != 0) return -3;

    return format_truncated(mac, digits, out, out_len);
}

int totp_sha1(const uint8_t *key, size_t key_len, uint64_t unix_time,
              uint64_t t0, uint64_t time_step, unsigned digits,
              char *out, size_t out_len)
{
    if (time_step == 0) return -1;
    if (unix_time < t0) return -1;   /* RFC 4226 requires a non-negative counter */

    return hotp_sha1(key, key_len, (unix_time - t0) / time_step, digits, out, out_len);
}
