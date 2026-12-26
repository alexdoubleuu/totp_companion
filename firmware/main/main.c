/*
 * ESP32-C3 device self-test for the TOTP spine (Phase 1, step 3 - pre-hardware part).
 *
 * Runs the SAME RFC 4226 / RFC 6238 vectors as the host test, but through the
 * mbedTLS HMAC-SHA1 backend, and prints expected vs actual over the serial console.
 * This proves the on-chip crypto path matches the host, before any display/button
 * hardware is involved.
 *
 * STATUS: written, NOT yet compiled - requires ESP-IDF to build:
 *   idf.py set-target esp32c3
 *   idf.py build flash monitor
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "totp.h"

static int s_pass = 0;
static int s_fail = 0;

static void expect_str(const char *what, const char *exp, const char *got)
{
    int ok = strcmp(exp, got) == 0;
    if (ok) s_pass++; else s_fail++;
    printf("[%s] %-24s expected=%-9s actual=%s\n",
           ok ? "PASS" : "FAIL", what, exp, got);
}

void app_main(void)
{
    const char *b32 = "GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ";
    uint8_t key[64];
    size_t  klen = 0;

    printf("\nTOTP device self-test (mbedTLS HMAC-SHA1)\n\n");

    int rc = base32_decode(b32, key, sizeof(key), &klen);
    printf("base32 decode: rc=%d len=%u\n\n", rc, (unsigned)klen);

    static const char *hotp_exp[10] = {
        "755224", "287082", "359152", "969429", "338314",
        "254676", "287922", "162583", "399871", "520489"
    };
    printf("HOTP RFC 4226 Appendix D (6 digits):\n");
    for (uint64_t c = 0; c < 10; ++c) {
        char got[16];
        char what[32];
        snprintf(what, sizeof(what), "counter=%u", (unsigned)c);
        if (hotp_sha1(key, klen, c, 6, got, sizeof(got)) != 0) {
            printf("[FAIL] %-24s hotp_sha1 error\n", what);
            s_fail++;
            continue;
        }
        expect_str(what, hotp_exp[c], got);
    }

    static const struct { uint64_t t; const char *e8; } tv[] = {
        {          59ULL, "94287082" },
        {  1111111109ULL, "07081804" },
        {  1111111111ULL, "14050471" },
        {  1234567890ULL, "89005924" },
        {  2000000000ULL, "69279037" },
        { 20000000000ULL, "65353130" },
    };
    printf("\nTOTP RFC 6238 Appendix B (8 digits):\n");
    for (size_t i = 0; i < sizeof(tv) / sizeof(tv[0]); ++i) {
        char got[16];
        char what[32];
        snprintf(what, sizeof(what), "t=%llu", (unsigned long long)tv[i].t);
        totp_sha1(key, klen, tv[i].t, 0, 30, 8, got, sizeof(got));
        expect_str(what, tv[i].e8, got);
    }

    printf("\n----\n%d passed, %d failed\n", s_pass, s_fail);
}
