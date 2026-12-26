/*
 * Host test: validate the TOTP core against the official RFC vectors.
 *
 *   - HMAC-SHA1 RFC 2202 (incl. the >64-byte-key path) - validates the primitive.
 *   - Base32    RFC 4648 decode + edge cases.
 *   - HOTP      RFC 4226 Appendix D (counters 0..9, SHA-1, 6 digits).
 *   - TOTP      RFC 6238 Appendix B (SHA-1, 30 s step, 8 digits).
 *   - Derived   6-digit code must equal the last 6 digits of the 8-digit code.
 *   - Bounds    step-boundary behaviour and RFC 4226 input rejection.
 *
 * Prints every input -> expected -> actual row and exits non-zero on any failure.
 */

#include "totp.h"
#include "hmac_sha1.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

static void report(int ok, const char *what, const char *expected, const char *actual)
{
    if (ok) g_pass++; else g_fail++;
    printf("  [%s] %-24s expected=%-40s actual=%s\n",
           ok ? "PASS" : "FAIL", what, expected, actual);
}

static void check_str(const char *what, const char *expected, const char *actual)
{
    report(strcmp(expected, actual) == 0, what, expected, actual);
}

static void check_long(const char *what, long expected, long actual)
{
    char e[32], a[32];
    snprintf(e, sizeof(e), "%ld", expected);
    snprintf(a, sizeof(a), "%ld", actual);
    report(expected == actual, what, e, a);
}

static void check_hex(const char *what, const char *expected_hex,
                      const uint8_t *buf, size_t len)
{
    char got[2 * 20 + 1];
    for (size_t i = 0; i < len; ++i) snprintf(got + i * 2, 3, "%02x", buf[i]);
    got[len * 2] = '\0';
    report(strcmp(expected_hex, got) == 0, what, expected_hex, got);
}

static void print_hex(const char *label, const uint8_t *buf, size_t len)
{
    printf("  %s = ", label);
    for (size_t i = 0; i < len; ++i) printf("%02x", buf[i]);
    printf("\n");
}

/* ---- HMAC-SHA1 (RFC 2202) -------------------------------------------------*/
static void test_hmac(void)
{
    uint8_t key[80];
    uint8_t mac[20];

    printf("== HMAC-SHA1 RFC 2202 ==\n");

    /* #1 key = 0x0b x20, data = "Hi There" */
    memset(key, 0x0b, 20);
    totp_hmac_sha1(key, 20, (const uint8_t *)"Hi There", 8, mac);
    check_hex("case 1 (0x0b x20)", "b617318655057264e28bc0b6fb378c8ef146be00", mac, 20);

    /* #2 key = "Jefe" */
    totp_hmac_sha1((const uint8_t *)"Jefe", 4,
                   (const uint8_t *)"what do ya want for nothing?", 28, mac);
    check_hex("case 2 (Jefe)", "effcdf6ae5eb2fa2d27416d5f184df9c259a7c79", mac, 20);

    /* #3 key = 0xaa x20, data = 0xdd x50 */
    {
        uint8_t data[50];
        memset(key, 0xaa, 20);
        memset(data, 0xdd, 50);
        totp_hmac_sha1(key, 20, data, 50, mac);
        check_hex("case 3 (0xaa x20)", "125d7342b9ac11cd91a39af48aa17b4f63f175d3", mac, 20);
    }

    /* #4 key = 0x01..0x19 (25 bytes), data = 0xcd x50 */
    {
        uint8_t data[50];
        for (int i = 0; i < 25; ++i) key[i] = (uint8_t)(i + 1);
        memset(data, 0xcd, 50);
        totp_hmac_sha1(key, 25, data, 50, mac);
        check_hex("case 4 (0x01..0x19)", "4c9007f4026250c6bc8414f9bf50c86c2d7235da", mac, 20);
    }

    /* #5 key = 0x0c x20, data = "Test With Truncation" */
    memset(key, 0x0c, 20);
    totp_hmac_sha1(key, 20, (const uint8_t *)"Test With Truncation", 20, mac);
    check_hex("case 5 (0x0c x20)", "4c1a03424b55e07fe7f27be1d58bb9324a9a5a04", mac, 20);

    /* #6 key = 0xaa x80 (> block size), short data */
    {
        const char *d = "Test Using Larger Than Block-Size Key - Hash Key First";
        memset(key, 0xaa, 80);
        totp_hmac_sha1(key, 80, (const uint8_t *)d, strlen(d), mac);
        check_hex("case 6 (key>block)", "aa4ae5e15272d00e95705637ce8a3b55ed402112", mac, 20);
    }

    /* #7 key = 0xaa x80 (> block size), long data */
    {
        const char *d = "Test Using Larger Than Block-Size Key and Larger Than One Block-Size Data";
        memset(key, 0xaa, 80);
        totp_hmac_sha1(key, 80, (const uint8_t *)d, strlen(d), mac);
        check_hex("case 7 (key>block,long)", "e8e99d0f45237d786d6bbaa7965c7808bbff1a91", mac, 20);
    }
}

int main(void)
{
    /* RFC 6238 / RFC 4226 shared SHA-1 secret. */
    const char *secret_ascii = "12345678901234567890";
    const char *secret_b32   = "GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ";

    uint8_t key[64];
    size_t  key_len = 0;

    printf("TOTP host test -- RFC 2202 / 4226 / 4648 / 6238 vectors (SHA-1)\n\n");

    test_hmac();

    /* ---- Base32 decode (RFC 4648) ---------------------------------------- */
    printf("\n== Base32 decode (RFC 4648) ==\n");
    int rc = base32_decode(secret_b32, key, sizeof(key), &key_len);
    check_long("decode return (bytes)", 20, rc < 0 ? rc : (long)key_len);
    print_hex("decoded", key, key_len);
    {
        char key_show[21];
        memcpy(key_show, key, 20);
        key_show[20] = '\0';
        report(key_len == 20 && memcmp(key, secret_ascii, 20) == 0,
               "decoded == ASCII secret", secret_ascii, key_show);
    }
    {
        uint8_t  k2[64];
        size_t   n2 = 0;
        int      r2 = base32_decode("gezdgnbvgy3tqojqgezdgnbvgy3tqojq== ",
                                    k2, sizeof(k2), &n2);
        check_long("lowercase+pad rc", 20, r2 < 0 ? r2 : (long)n2);
    }
    {
        uint8_t  k3[8];
        size_t   n3 = 0;
        check_long("invalid char '0' -> -1",
                   -1, base32_decode("AB0CD", k3, sizeof(k3), &n3));
        check_long("buffer too small -> -2",
                   -2, base32_decode(secret_b32, k3, 4, &n3));
        check_long("empty string -> 0 bytes",
                   0, base32_decode("", k3, sizeof(k3), &n3));
    }

    /* ---- HOTP (RFC 4226 Appendix D) -------------------------------------- */
    printf("\n== HOTP RFC 4226 Appendix D (SHA-1, 6 digits) ==\n");
    {
        static const char *expect[10] = {
            "755224", "287082", "359152", "969429", "338314",
            "254676", "287922", "162583", "399871", "520489"
        };
        for (uint64_t ctr = 0; ctr < 10; ++ctr) {
            char got[16];
            char what[32];
            snprintf(what, sizeof(what), "counter=%llu", (unsigned long long)ctr);
            int r = hotp_sha1(key, key_len, ctr, 6, got, sizeof(got));
            if (r != 0) {
                printf("  [FAIL] %-24s hotp_sha1 error %d\n", what, r);
                g_fail++;
                continue;
            }
            check_str(what, expect[ctr], got);
        }
    }

    /* ---- TOTP (RFC 6238 Appendix B) -------------------------------------- */
    printf("\n== TOTP RFC 6238 Appendix B (SHA-1, 30 s, 8 digits) ==\n");
    {
        struct { uint64_t t; const char *exp8; } vec[] = {
            {          59ULL, "94287082" },
            {  1111111109ULL, "07081804" },
            {  1111111111ULL, "14050471" },
            {  1234567890ULL, "89005924" },
            {  2000000000ULL, "69279037" },
            { 20000000000ULL, "65353130" },
        };

        for (size_t i = 0; i < sizeof(vec) / sizeof(vec[0]); ++i) {
            char got8[16];
            char got6[16];
            char what[48];

            totp_sha1(key, key_len, vec[i].t, 0, 30, 8, got8, sizeof(got8));
            totp_sha1(key, key_len, vec[i].t, 0, 30, 6, got6, sizeof(got6));

            snprintf(what, sizeof(what), "t=%llu (8-digit)",
                     (unsigned long long)vec[i].t);
            check_str(what, vec[i].exp8, got8);

            snprintf(what, sizeof(what), "t=%llu 6d=last6",
                     (unsigned long long)vec[i].t);
            check_str(what, vec[i].exp8 + 2, got6);
        }
    }

    /* ---- Boundary behaviour ---------------------------------------------- */
    printf("\n== Bounds / step boundary (SHA-1, 30 s) ==\n");
    {
        char a[16], b[16], c[16];

        /* t=30 and t=59 fall in the same 30 s window (step 1) -> identical. */
        totp_sha1(key, key_len, 30, 0, 30, 6, a, sizeof(a));
        totp_sha1(key, key_len, 59, 0, 30, 6, b, sizeof(b));
        report(strcmp(a, b) == 0, "t=30 == t=59 (same step)", b, a);

        /* t=29 is the last second of step 0 -> must differ from t=30. */
        totp_sha1(key, key_len, 29, 0, 30, 6, c, sizeof(c));
        report(strcmp(a, c) != 0, "t=29 != t=30 (boundary)", "different", 
               strcmp(a, c) != 0 ? "different" : "same");

        /* RFC 4226 input rejection. */
        check_long("time_step=0 -> -1",
                   -1, totp_sha1(key, key_len, 59, 0, 0, 6, a, sizeof(a)));
        check_long("t < t0 -> -1",
                   -1, totp_sha1(key, key_len, 10, 100, 30, 6, a, sizeof(a)));
        check_long("digits=5 -> -1",
                   -1, hotp_sha1(key, key_len, 0, 5, a, sizeof(a)));
        check_long("digits=10 -> -1",
                   -1, hotp_sha1(key, key_len, 0, 10, a, sizeof(a)));
    }

    printf("\n----\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
