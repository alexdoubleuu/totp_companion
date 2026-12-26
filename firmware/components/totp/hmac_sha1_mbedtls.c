/*
 * Device HMAC-SHA1 backend for the TOTP core (ESP-IDF / Mbed TLS 4.x, TF-PSA-Crypto).
 *
 * Mirrors the host backend's totp_hmac_sha1() hook. Mbed TLS 4.0 removed the
 * legacy MD/HMAC API (mbedtls_md_hmac, mbedtls_md_setup(..., hmac != 0));
 * HMAC must now go through PSA Crypto's psa_mac_ API, so this wraps that.
 * Validated on-device against the same RFC vectors as the host test.
 */

#include "hmac_sha1.h"

#include "psa/crypto.h"

int totp_hmac_sha1(const uint8_t *key, size_t key_len,
                   const uint8_t *msg, size_t msg_len,
                   uint8_t out[20])
{
    if (psa_crypto_init() != PSA_SUCCESS) return -1;

    const psa_algorithm_t alg = PSA_ALG_HMAC(PSA_ALG_SHA_1);

    psa_key_attributes_t attr = psa_key_attributes_init();
    psa_set_key_type(&attr, PSA_KEY_TYPE_HMAC);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_MESSAGE);
    psa_set_key_algorithm(&attr, alg);

    mbedtls_svc_key_id_t key_id = MBEDTLS_SVC_KEY_ID_INIT;
    if (psa_import_key(&attr, key, key_len, &key_id) != PSA_SUCCESS) return -1;

    size_t mac_len = 0;
    psa_status_t st = psa_mac_compute(key_id, alg, msg, msg_len,
                                      out, 20, &mac_len);

    psa_destroy_key(key_id);

    return (st == PSA_SUCCESS && mac_len == 20) ? 0 : -1;
}
