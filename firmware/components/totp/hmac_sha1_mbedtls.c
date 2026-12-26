/*
 * Device HMAC-SHA1 backend for the TOTP core (ESP-IDF / mbedTLS).
 *
 * Mirrors the host backend's totp_hmac_sha1() hook but delegates to mbedTLS so the
 * on-chip path uses the same crypto library as the rest of the ESP-IDF firmware.
 * Validated on-device against the same RFC vectors as the host test.
 */

#include "hmac_sha1.h"

#include "mbedtls/md.h"

int totp_hmac_sha1(const uint8_t *key, size_t key_len,
                   const uint8_t *msg, size_t msg_len,
                   uint8_t out[20])
{
    const mbedtls_md_info_t *info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA1);
    if (info == NULL) return -1;

    return mbedtls_md_hmac(info, key, key_len, msg, msg_len, out) == 0 ? 0 : -1;
}
