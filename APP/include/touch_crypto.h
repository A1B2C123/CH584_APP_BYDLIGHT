/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 *
 * This module focuses on mbedTLS operations and keeps peripheral.c smaller.
 *
 * 宏保护说明：
 * - 外层: BYD_TOUCH_CRYPTO_ENABLE 控制整个加密模块是否编译
 * - 内层: BYD_TOUCH_MBEDTLS_ENABLE 控制mbedtls依赖（在CRYPTO_ENABLE=1时生效）
 * - 关闭 CRYPTO_ENABLE 后，所有加密相关类型和函数声明都不暴露
 */
#ifndef TOUCH_CRYPTO_H
#define TOUCH_CRYPTO_H

#include <stdint.h>
#include "CONFIG.h"

#if (BYD_TOUCH_CRYPTO_ENABLE)

#if (BYD_TOUCH_MBEDTLS_ENABLE)
#include "mbedtls/ecp.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#endif

/* Keepalive callback type for long crypto operations.
 * Called periodically during ECDH/ECDSA to refresh BLE link supervision timer.
 * Must be fast (<1ms) and non-blocking. */
typedef void (*touch_keepalive_fn)(void);

typedef struct
{
    uint8_t inited;
    uint8_t local_offer_ready;
    uint8_t ltsk_pub_cached;
#if (BYD_TOUCH_MBEDTLS_ENABLE)
    mbedtls_ecp_keypair dev_eph;
    mbedtls_ecp_keypair dev_ltsk;
    mbedtls_ecp_point ltsk_pub_q;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_entropy_context entropy;
#endif
} touch_crypto_session_t;

/* Initialize/seed crypto session (CTR_DRBG, entropy). Returns 1 on success. */
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s);

/* Register a keepalive callback for long crypto operations (optional).
 * Pass NULL to disable. Call before touch_crypto_generate_auth_material(). */
void touch_crypto_set_keepalive_callback(touch_keepalive_fn fn);

/* Generate:
 * - Nonce_DEV (16B)
 * - PUB_DEV_EPH (33B compressed)
 * - PUB_DEV (33B compressed)
 * - SIG_DEV (DER, <=80B)
 * - k_enc (32B) derived via ECDH+HKDF(SHA256) per protocol spec
 *
 * Inputs:
 * - device LTSK (32B big-endian)
 * - gateway Nonce_GW (16B)
 * - gateway ephemeral pubkey (33B compressed or 65B uncompressed, auto-detected)
 * - SN string + len
 * - PID (3B)
 *
 * Returns signature length (1..80) on success, 0 on failure.
 */
uint8_t touch_crypto_generate_auth_material(touch_crypto_session_t *s,
                                           const uint8_t dev_ltsk_d[32],
                                           const uint8_t nonce_gw[16],
                                           const uint8_t *pub_gw_eph, uint8_t pub_gw_eph_len,
                                           const char *sn, uint16_t sn_len,
                                           const uint8_t pid[3],
                                           uint8_t nonce_dev_out[16],
                                           uint8_t pub_dev_out[33],
                                           uint8_t pub_dev_eph_out[33],
                                           uint8_t *sig_dev_out, uint8_t sig_dev_out_max,
                                           uint8_t *sig_len_out,
                                           uint8_t k_enc_out[32]);

/* Pre-generate ephemeral keypair (PUB_DEV_EPH) on BLE connection.
 * Call this once after GAPROLE_CONNECTED so that when GW_INIT_CHL arrives,
 * only ECDH+ECDSA remain (saves ~50-100ms in GATT callback path).
 * Returns 1 on success, 0 on failure. */
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s);

#endif /* BYD_TOUCH_CRYPTO_ENABLE */

#endif /* TOUCH_CRYPTO_H */
