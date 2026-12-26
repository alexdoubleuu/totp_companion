#ifndef TOTP_H
#define TOTP_H

#include <stddef.h>
#include <stdint.h>

#define TOTP_HMAC_SHA1_LEN 20

/*
 * Base32 decode (RFC 4648 alphabet A-Z a-z 2-7).
 *   in      : NUL-terminated string; '=' padding, spaces and tabs are ignored.
 *   out     : destination buffer, out_cap bytes.
 *   out_len : receives the number of decoded bytes.
 * Returns the decoded byte count (>= 0) on success, -1 on invalid input,
 * -2 if out_cap is too small.
 */
int base32_decode(const char *in, uint8_t *out, size_t out_cap, size_t *out_len);

/*
 * HOTP (RFC 4226) with SHA-1.
 *   counter : 64-bit moving factor.
 *   digits  : 6..9 output digits.
 *   out     : buffer of at least digits + 1 bytes; receives a NUL-terminated,
 *             zero-padded decimal code.
 * Returns 0 on success, non-zero on error.
 */
int hotp_sha1(const uint8_t *key, size_t key_len, uint64_t counter,
              unsigned digits, char *out, size_t out_len);

/*
 * TOTP (RFC 6238) with SHA-1.
 *   unix_time : seconds since the Unix epoch.
 *   t0        : epoch offset (normally 0).
 *   time_step : seconds per step (normally 30); must be non-zero.
 * RFC 4226 requires a non-negative counter, so unix_time < t0 is rejected.
 * Returns 0 on success, non-zero on error.
 */
int totp_sha1(const uint8_t *key, size_t key_len, uint64_t unix_time,
              uint64_t t0, uint64_t time_step, unsigned digits,
              char *out, size_t out_len);

#endif /* TOTP_H */
