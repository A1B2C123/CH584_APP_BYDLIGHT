/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 *
 * This module focuses on mbedTLS operations and keeps peripheral.c smaller.
 */
#ifndef TOUCH_CRYPTO_H
#define TOUCH_CRYPTO_H

#include <stdint.h>

#include "CONFIG.h"

#if (BYD_TOUCH_MBEDTLS_ENABLE)
#include "mbedtls/ecp.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#endif

typedef struct
{
    uint8_t inited;
    uint8_t ltsk_ready;
#if (BYD_TOUCH_MBEDTLS_ENABLE)
    mbedtls_ecp_keypair dev_eph;
    mbedtls_ecp_keypair dev_ltsk;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_entropy_context entropy;
#endif
    uint8_t pub_dev_cached[33];
} touch_crypto_session_t;

/* Initialize/seed crypto session (CTR_DRBG, entropy). Returns 1 on success. */
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s);

/* Warm up crypto state before handshake:
 * - mbedTLS session init
 * - entropy / ctr_drbg ready
 * - device long-term private key loaded
 * - device long-term public key exported
 * Returns 1 on success, 0 on failure.
 */
uint8_t touch_crypto_warmup_identity(touch_crypto_session_t *s,
                                     const uint8_t dev_ltsk_d[32]);

/* Generate:
 * - Nonce_DEV (16B)
 * - PUB_DEV_EPH (33B compressed)
 * - PUB_DEV (33B compressed)
 * - SIG_DEV (DER, <=80B)
 * - k_enc (32B) derived via ECDH+HKDF(SHA256)
 *
 * Inputs:
 * - device LTSK (32B big-endian)
 * - gateway Nonce_GW (16B)
 * - gateway ephemeral pubkey (33B compressed)
 * - SN string + len
 * - PID (3B)
 *
 * Returns signature length (1..80) on success, 0 on failure.
 */
uint8_t touch_crypto_generate_auth_material(touch_crypto_session_t *s,
                                           const uint8_t dev_ltsk_d[32],
                                           const uint8_t nonce_gw[16],
                                           const uint8_t pub_gw_eph[33],
                                           const char *sn, uint16_t sn_len,
                                           const uint8_t pid[3],
                                           uint8_t nonce_dev_out[16],
                                           uint8_t pub_dev_out[33],
                                           uint8_t pub_dev_eph_out[33],
                                           uint8_t *sig_dev_out, uint8_t sig_dev_out_max,
                                           uint8_t *sig_len_out,
                                           uint8_t k_enc_out[32]);

#endif /* TOUCH_CRYPTO_H */

