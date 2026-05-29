/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 *
 * This module uses WCH TinyCrypt + P256_ECDH_RISCV library for crypto operations.
 *
 * 宏保护说明：
 * - 外层: BYD_TOUCH_CRYPTO_ENABLE 控制整个加密模块是否编译
 * - 内层: BYD_TOUCH_WCH_CRYPTO_ENABLE 控制原厂加密库依赖（在CRYPTO_ENABLE=1时生效）
 * - 关闭 CRYPTO_ENABLE 后，所有加密相关类型和函数声明都不暴露
 */
#ifndef TOUCH_CRYPTO_H
#define TOUCH_CRYPTO_H

#include <stdint.h>
#include "CONFIG.h"

#if (BYD_TOUCH_CRYPTO_ENABLE)

#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
/* 原厂WCH加密库头文件（TinyCrypt实现） */
#include "ecc.h"
#include "ecc_dh.h"
#include "ecc_dsa.h"
#include "sha256.h"
#include "hmac.h"
#include "aes.h"
#endif

/* Keepalive callback type for long crypto operations.
 * Called periodically during ECDH/ECDSA to refresh BLE link supervision timer.
 * Must be fast (<1ms) and non-blocking. */
typedef void (*touch_keepalive_fn)(void);

typedef struct
{
    uint8_t inited;
    uint8_t local_offer_ready;
    uint8_t ltsk_pub_cached;               /* 【已废弃】长期公钥缓存标志，PUB_DEV 不再发送 */
#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
    /* WCH TinyCrypt + P256_ECDH 上下文 */
    uint8_t dev_eph_priv[32];          /* 设备临时私钥 (32B) — 实际签名用此密钥 */
    uint8_t dev_eph_pub[64];           /* 设备临时公钥 (未压缩, 64B) */
    uint8_t dev_ltsk[32];              /* 【已废弃】设备长期私钥，PUB_DEV 不再发送 */
    uint8_t ltsk_pub_q[64];            /* 【已废弃】长期公钥缓存，PUB_DEV 不再发送 */
    uint8_t rng_state[32];             /* RNG状态 */
#endif
} touch_crypto_session_t;

/* Initialize/seed crypto session. Returns 1 on success. */
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s);

/* Register a keepalive callback for long crypto operations (optional).
 * Pass NULL to disable. Call before touch_crypto_generate_auth_material(). */
void touch_crypto_set_keepalive_callback(touch_keepalive_fn fn);

/* Inject additional entropy from BLE connection timing variance.
 * Call from peripheral_ble_keepalive() or equivalent timing-sensitive context.
 * This mixes uncorrelated hardware timer values into the entropy pool. */
void touch_crypto_inject_ble_entropy(void);

/* Generate:
 * - Nonce_DEV (16B)
 * - PUB_DEV_EPH (65B uncompressed: 0x04+X+Y)
 * - PUB_DEV (33B compressed, deprecated, not sent)
 * - SIG_DEV (DER, <=80B)
 * - k_enc (32B) derived via ECDH+HKDF(SHA256) per protocol spec
 *
 * Inputs:
 * - device LTSK (32B big-endian, 【已废弃】仅用于冗余公钥推导，签名使用临时私钥)
 * - gateway Nonce_GW (16B)
 * - gateway ephemeral pubkey (65B uncompressed: 0x04+X+Y)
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
                                           uint8_t pub_dev_eph_out[65],
                                           uint8_t *sig_dev_out, uint8_t sig_dev_out_max,
                                           uint8_t *sig_len_out,
                                           uint8_t k_enc_out[32]);

/* Pre-generate ephemeral keypair (PUB_DEV_EPH) on BLE connection.
 * Call this once after GAPROLE_CONNECTED so that when GW_INIT_CHL arrives,
 * only ECDH+ECDSA remain (saves ~50-100ms in GATT callback path).
 * Returns 1 on success, 0 on failure. */
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s);

/* 【已废弃】Pre-compute device long-term public key PUB_DEV from LTSK.
 * 协议 v1.0 已确认 PUB_DEV 不再发送，此函数保留仅为向后兼容。
 * 调用无副作用但也不产生有效输出。 */
uint8_t touch_crypto_cache_ltsk_pubkey(touch_crypto_session_t *s,
                                        const uint8_t dev_ltsk_d[32]);

#endif /* BYD_TOUCH_CRYPTO_ENABLE */

#endif /* TOUCH_CRYPTO_H */
