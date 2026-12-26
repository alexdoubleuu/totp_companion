#ifndef TOTP_HMAC_SHA1_H
#define TOTP_HMAC_SHA1_H

#include <stddef.h>
#include <stdint.h>

/*
 * Crypto backend interface.
 *
 * The TOTP core (totp.c) never talks to a crypto library directly; it calls this
 * one hook. That keeps the exact same TOTP logic on host and device while letting
 * each platform supply its own HMAC-SHA1:
 *
 *   - host   : firmware/host/hmac_sha1_host.c (portable, self-contained)
 *   - device : a thin wrapper over mbedTLS/PSA psa_mac_compute(PSA_ALG_HMAC(SHA-1))
 *
 * Computes HMAC-SHA1(key, msg) and writes the 20-byte tag to out[0..19].
 * key may be NULL when key_len is 0; msg may be NULL when msg_len is 0.
 * Returns 0 on success, non-zero on failure.
 */
int totp_hmac_sha1(const uint8_t *key, size_t key_len,
                   const uint8_t *msg, size_t msg_len,
                   uint8_t out[20]);

#endif /* TOTP_HMAC_SHA1_H */
