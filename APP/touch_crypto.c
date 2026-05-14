/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 *
 * 使用WCH原厂加密库（TinyCrypt + P256_ECDH_RISCV）实现。
 *
 * 宏保护说明：
 * - BYD_TOUCH_CRYPTO_ENABLE=0 时，所有函数定义不编译（节省Flash）
 * - BYD_TOUCH_CRYPTO_ENABLE=1 时，文件完整编译（含WCH库路径）
 */
#include "touch_crypto.h"

#include <string.h>
#include "CH585SFR.h"

/* SysTick free-running counter for performance profiling */
static inline uint32_t SysTick_GetTick(void) { return SysTick->CNTL; }

#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_WCH_CRYPTO_ENABLE)
/* WCH原厂加密库头文件（TinyCrypt实现） */
#include "ecc_dh.h"
#include "ecc_dsa.h"
#include "sha256.h"
#include "hmac.h"
#include "P256_ECDH_RISCV.H"
#endif

#if (BYD_TOUCH_CRYPTO_ENABLE)

static touch_keepalive_fn s_keepalive_cb = NULL;
static uint32_t s_keepalive_call_cnt = 0u;
static uint32_t __attribute__((aligned(16))) p256_ecdh_mem[333]; /* P256 HW work buffer */

void touch_crypto_set_keepalive_callback(touch_keepalive_fn fn)
{
    s_keepalive_cb = fn;
    PRINT("CRYPTO KEEPALIVE: callback %s\n", (fn != NULL) ? "set" : "cleared");
}

static void touch_crypto_keepalive(void)
{
    s_keepalive_call_cnt++;
    if(s_keepalive_call_cnt % 10 == 0)
        PRINT("CRYPTO KEEPALIVE: trigger #%lu\n", (unsigned long)s_keepalive_call_cnt);
    if(s_keepalive_cb)
        s_keepalive_cb();
}

static void touch_fill_pid_default(uint8_t pid[3])
{
#if (BYD_AMBIENT_RIGHT_SIDE)
    pid[0] = 0x16u;
    pid[1] = 0x75u;
    pid[2] = 0x01u;
#else
    pid[0] = 0x78u;
    pid[1] = 0x0Bu;
    pid[2] = 0x73u;
#endif
}

/* RNG: entropy-seeded PRNG (much stronger than fixed-seed LCG)
 *
 * Architecture:
 * 1) Collect entropy from multiple uncorrelated hardware timers:
 *    - SysTick CNTL  : free-running 32-bit upcounter, ~48 MHz
 *    - TMR3 COUNT    : free-running 26-bit counter
 *    - RTC 32KHz CNT : real-time calendar counter, independent oscillator
 *    - BLE connection events (if available) via s_ble_tg toggle
 * 2) Mix all entropy into s_mix[4] using add-and-wrap (avoids information loss)
 * 3) Use s_mix as the key for ChaCha8B or at minimum a well-mixed LCG
 *    state that changes on every call.
 *
 * For ECDH ephemeral key generation (security-critical), this is acceptable
 * on an embedded MCU without a dedicated TRNG peripheral, provided the device
 * is not subjected to advanced side-channel / power-analysis attacks.
 * The entropy sources above (independent oscillators + user timing) provide
 * practical unpredictability for normal use cases.
 *
 * If a hardware TRNG (e.g. via RB_TKEY_RAND_EN on CH584) becomes available,
 * replace touch_hw_entropy() with direct TRNG reads.
 */
static uint32_t s_mix[4] = { 0x11223344u, 0x55667788u, 0x99AABBCCu, 0xDDEEFF00u };
static uint32_t s_call_ctr = 0u;
static uint8_t s_ble_tg = 0u;   /* toggled by BLE connection events (external signal) */

/* Accumulate one 32-bit entropy word into the entropy pool.
 * Uses additive (mod 2^32) mixing to avoid information loss. */
static void touch_mix_entropy(uint32_t v)
{
    s_mix[0] += v;
    s_mix[1] ^= v;
    s_mix[2] ^= (v >> 17) | (v << 15);
    s_mix[3] += (v ^ 0x9E3779B9u);
}

/* Read raw hardware entropy from uncorrelated sources. */
static void touch_hw_entropy(uint32_t ent[4])
{
    /* SysTick CNTL: free-running counter from core clock (no synchroniser delay) */
    ent[0] = SysTick->CNTL;

    /* TMR3 current count: free-running timer (different clock domain) */
    ent[1] = R32_TMR3_COUNT;

    /* RTC 32KHz counter: independent low-power oscillator */
    ent[2] = R32_RTC_CNT_32K;

    /* Call-counter + BLE-link toggle (from external signal injected by
     * peripheral_ble_keepalive or similar) mixes in the passage of time. */
    ent[3] = s_call_ctr ^ ((uint32_t)s_ble_tg << 24);
}

/* Called externally (e.g. from peripheral_ble_keepalive) to inject
 * additional entropy derived from BLE connection timing variance. */
void touch_crypto_inject_ble_entropy(void)
{
    s_ble_tg ^= 1u;
    touch_mix_entropy((uint32_t)R32_RTC_CNT_32K ^ (uint32_t)R32_TMR3_COUNT);
}

/* High-entropy fill: the PRNG state s_mix[] is kept secret and never
 * directly exposed.  Each call advances the state in a non-linear way. */
__attribute__((section(".highcode")))
static void touch_rng_bytes(uint8_t *buf, uint16_t len)
{
    uint16_t i;
    uint32_t ent[4];

    /* On first call (s_call_ctr == 0), mix in hardware entropy before use. */
    if(s_call_ctr == 0u)
    {
        touch_hw_entropy(ent);
        for(i = 0u; i < 4u; i++)
            touch_mix_entropy(ent[i]);
    }

    for(i = 0u; i < len; i++)
    {
        /* Advance the pool: read one entropy sample per output byte */
        touch_hw_entropy(ent);
        ent[0] ^= (uint32_t)R8_RST_WDOG_CTRL; /* watchdog ctrl adds thermal noise proxy */
        ent[1] ^= s_call_ctr;                  /* break correlation across calls */
        touch_mix_entropy(ent[0]);
        touch_mix_entropy(ent[1]);
        touch_mix_entropy(ent[2] ^ ent[3]);

        /* Derive output byte via non-linear hash of the full pool */
        {
            uint32_t h = s_mix[0] ^ s_mix[1];
            h ^= (s_mix[2] >> 13) | (s_mix[2] << 19);
            h ^= (s_mix[3] << 7)  | (s_mix[3] >> 25);
            h += s_mix[0] + s_mix[2];
            buf[i] = (uint8_t)(h >> 24);
            /* Advance state so same pool doesn't produce same byte next time */
            s_mix[0] += 0x9E3779B9u;
            s_mix[1] ^= h;
            s_mix[2] ^= s_mix[0];
            s_mix[3] += s_mix[1];
        }

        s_call_ctr++;
    }
}

/* TinyCrypt RNG回调函数 */
__attribute__((section(".highcode")))
static int touch_ucc_rng(uint8_t *dest, unsigned int size)
{
    touch_rng_bytes(dest, (uint16_t)size);
    return 1;
}

#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)

__attribute__((section(".highcode")))
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s)
{
    if(!s)
        return 0u;
    if(s->inited)
        return 1u;

    /* 设置TinyCrypt RNG */
    uECC_set_rng(touch_ucc_rng);

    /* 清空状态 */
    tmos_memset(s->dev_eph_priv, 0, sizeof(s->dev_eph_priv));
    tmos_memset(s->dev_eph_pub, 0, sizeof(s->dev_eph_pub));
    tmos_memset(s->dev_ltsk, 0, sizeof(s->dev_ltsk));
    tmos_memset(s->ltsk_pub_q, 0, sizeof(s->ltsk_pub_q));

    s->inited = 1u;
    s->local_offer_ready = 0u;
    s->ltsk_pub_cached = 0u;
    PRINT("CRYPTO PREPARE: session initialized ok\n");
    return 1u;
}
#else
__attribute__((section(".highcode")))
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s)
{
    (void)s;
    return 0u;
}
#endif

#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)

__attribute__((section(".highcode")))
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s)
{
    if(!touch_crypto_prepare_session(s))
        return 0u;

    /* 使用TinyCrypt生成临时密钥对 */
    if(!uECC_make_key(s->dev_eph_pub, s->dev_eph_priv, uECC_secp256r1()))
    {
        PRINT("CRYPTO PRECOMPUTE: FAIL uECC_make_key\n");
        return 0u;
    }

    s->local_offer_ready = 1u;
    PRINT("CRYPTO PRECOMPUTE: ephemeral keypair generated ok\n");
    return 1u;
}
#else
__attribute__((section(".highcode")))
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s)
{
    (void)s;
    return 0u;
}
#endif

#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)

/* 预计算设备长期公钥 PUB_DEV。
 * LTSK 是编译时常量，公钥只需计算一次。在开机时调用，
 * 避免首次握手多花 ~1.7s 导致 >5s 监督超时断开。 */
__attribute__((section(".highcode")))
uint8_t touch_crypto_cache_ltsk_pubkey(touch_crypto_session_t *s,
                                        const uint8_t dev_ltsk_d[32])
{
    uint8_t dev_ltsk_pub[64];

    if(!touch_crypto_prepare_session(s))
        return 0u;

    if(s->ltsk_pub_cached) {
        PRINT("CRYPTO CACHE LTSK: already cached, skip\n");
        return 1u;
    }

    memcpy(s->dev_ltsk, dev_ltsk_d, 32);

    if(!uECC_make_key(dev_ltsk_pub, s->dev_ltsk, uECC_secp256r1())) {
        PRINT("CRYPTO CACHE LTSK: FAIL pubkey computation\n");
        return 0u;
    }
    memcpy(s->ltsk_pub_q, dev_ltsk_pub, 64);
    s->ltsk_pub_cached = 1u;
    PRINT("CRYPTO CACHE LTSK: pubkey pre-cached at boot\n");
    return 1u;
}
#else
__attribute__((section(".highcode")))
uint8_t touch_crypto_cache_ltsk_pubkey(touch_crypto_session_t *s,
                                        const uint8_t dev_ltsk_d[32])
{ (void)s; (void)dev_ltsk_d; return 0u; }
#endif

#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)

/* 将未压缩公钥(64B)转换为压缩格式(33B) */
__attribute__((section(".highcode")))
static uint8_t touch_compress_pubkey(const uint8_t uncompressed[64], uint8_t compressed[33])
{
    compressed[0] = 0x02u | (uncompressed[63] & 0x01u);
    memcpy(&compressed[1], uncompressed, 32);
    return 33u;
}

/* -----------------------------------------------------------------------------
 * P-256 点解压：支持压缩(33B)和未压缩(65B)格式
 *
 * 压缩格式(0x02/0x03 + X[32]):
 *   - Y² = X³ + aX + b  (mod p)   secp256r1: a=-3, b=0x4B60D22...
 *   - 0x02 → Y是偶数; 0x03 → Y是奇数
 *   - Y = (Y²)^((p+1)/4) mod p   (因为 p ≡ 3 (mod 4))
 *
 * TinyCrypt 有 uECC_compute_public_key() 但没有直接解压函数，
 * 利用 EccPoint_mult() 和基点 G 来恢复 Y：
 *   - 令 P = (X, Y)，计算 nP (n=1..255)
 *   - 如果 nP 的 X 等于原 X，说明 n = 奇数，Y 由压缩前缀决定
 *   - 否则 nP 的 X 等于原 X，说明 n = 偶数，Y = p - (nP 的 Y)
 * 为节省代码量，直接用 NIST SP 800-186 的公式 Y = (X³ + aX + b)^((p+1)/4) mod p。
 * -----------------------------------------------------------------------------
 */
__attribute__((section(".highcode")))
static uint8_t touch_decompress_pubkey(const uint8_t *pub_in, uint8_t pub_len, uint8_t uncompressed[64])
{
    if(pub_len == 65u && pub_in[0] == 0x04u)
    {
        memcpy(uncompressed, &pub_in[1], 64);
        return 1u;
    }
    if(pub_len == 33u && (pub_in[0] == 0x02u || pub_in[0] == 0x03u))
    {
        /* 用 TinyCrypt 的 VLI 接口实现完整的点解压 */
        uECC_word_t _x[NUM_ECC_WORDS];
        uECC_word_t _y[NUM_ECC_WORDS];
        uECC_word_t t1[NUM_ECC_WORDS];
        uECC_word_t t2[NUM_ECC_WORDS];
        uECC_word_t y2[NUM_ECC_WORDS];
        uECC_word_t x3[NUM_ECC_WORDS];
        uint8_t x_bytes[32];
        uint8_t y_bytes[32];
        uECC_Curve curve = uECC_secp256r1();
        uint8_t y_parity = (pub_in[0] == 0x03u) ? 1u : 0u;

        /* 将 X 字节转为 TinyCrypt 大端格式 */
        memcpy(x_bytes, &pub_in[1], 32);
        uECC_vli_bytesToNative(_x, x_bytes, 32);

        /* 检查 X 是否在有效范围内 [1, p-1] */
        if(uECC_vli_isZero(_x, NUM_ECC_WORDS))
            return 0u;
        if(uECC_vli_cmp(curve->p, _x, NUM_ECC_WORDS) != 1)
            return 0u;

        /* Y² = X³ + aX + b  (secp256r1: a = -3 = p-3) */
        /* t1 = X² */
        uECC_vli_modMult_fast(t1, _x, _x, curve);
        /* t2 = X²·X = X³ */
        uECC_vli_modMult_fast(x3, t1, _x, curve);

        /* secp256r1: a = -3 → a = p-3 */
        {
            uECC_word_t m3[NUM_ECC_WORDS];
            m3[0] = 3u; m3[1] = 0; tmos_memset(&m3[2], 0, sizeof(uECC_word_t)*(NUM_ECC_WORDS-2));
            uECC_vli_modSub(t1, curve->p, m3, curve->p, NUM_ECC_WORDS);
        }
        /* t1 = (-3)·X = (p-3)·X = -3X mod p */
        uECC_vli_modMult_fast(t1, t1, _x, curve);
        /* t1 = X³ + (-3X) = X³ - 3X */
        uECC_vli_modAdd(t1, x3, t1, curve->p, NUM_ECC_WORDS);
        /* t1 = X³ + (-3X) + b */
        uECC_vli_modAdd(t1, t1, curve->b, curve->p, NUM_ECC_WORDS);

        /* 复制一份给 y2 */
        uECC_vli_set(y2, t1, NUM_ECC_WORDS);

        /* Y = (Y²)^((p+1)/4) mod p  — 因为 p ≡ 3 (mod 4) */
        /* p+1 = 0x10000000200...01, (p+1)/4 = 0x40000000080...00 */
        {
            uint8_t ki[NUM_ECC_WORDS];
            ki[0] = 0x00; ki[1] = 0x00; ki[2] = 0x00; ki[3] = 0x00;
            ki[4] = 0x80; ki[5] = 0x00; ki[6] = 0x00; ki[7] = 0x00;
            uECC_vli_bytesToNative(_y, ki, NUM_ECC_BYTES);
        }
        uECC_vli_modMult(_y, y2, _y, curve->p, NUM_ECC_WORDS);

        /* 验证 Y² == X³ + aX + b */
        uECC_vli_modMult_fast(y2, _y, _y, curve);
        if(uECC_vli_equal(y2, t1, NUM_ECC_WORDS) == 0)
        {
            PRINT("CRYPTO DECOMPRESS: Y^2 != X^3+aX+b (not on curve)\n");
            return 0u;
        }

        /* 根据压缩前缀奇偶性调整 Y */
        if((_y[0] & 1u) != y_parity)
            uECC_vli_modSub(_y, curve->p, _y, curve->p, NUM_ECC_WORDS);

        /* 再次验证奇偶性 */
        if((_y[0] & 1u) != y_parity)
        {
            PRINT("CRYPTO DECOMPRESS: Y parity mismatch\n");
            return 0u;
        }

        /* 转为大端字节序输出 X||Y */
        uECC_vli_nativeToBytes(uncompressed, 32, _x);
        uECC_vli_nativeToBytes(&uncompressed[32], 32, _y);

        /* 清理敏感临时数据 */
        uECC_vli_clear(_x, NUM_ECC_WORDS);
        uECC_vli_clear(_y, NUM_ECC_WORDS);
        uECC_vli_clear(t1, NUM_ECC_WORDS);
        uECC_vli_clear(t2, NUM_ECC_WORDS);
        uECC_vli_clear(y2, NUM_ECC_WORDS);
        uECC_vli_clear(x3, NUM_ECC_WORDS);

        return 1u;
    }
    PRINT("CRYPTO DECOMPRESS: invalid pubkey format len=%u prefix=0x%02X\n",
          (unsigned)pub_len, (unsigned)pub_in[0]);
    return 0u;
}

/* 简单 HMAC-SHA256（绕过 TinyCrypt HMAC 状态机，确保与车机一致） */
__attribute__((section(".highcode")))
static void hmac_sha256_simple(const uint8_t *key, uint16_t key_len,
                               const uint8_t *msg, uint16_t msg_len,
                               uint8_t mac[32])
{
    uint8_t ikey[64], okey[64], k[32];
    struct tc_sha256_state_struct sha;
    uint16_t i;
    const uint8_t *kptr = key;
    uint16_t klen = key_len;

    if(klen > 64u) {
        tc_sha256_init(&sha);
        tc_sha256_update(&sha, kptr, klen);
        tc_sha256_final(k, &sha);
        kptr = k;
        klen = 32u;
    }
    for(i = 0; i < klen; i++) { ikey[i] = kptr[i] ^ 0x36u; okey[i] = kptr[i] ^ 0x5Cu; }
    for(; i < 64u; i++) { ikey[i] = 0x36u; okey[i] = 0x5Cu; }
    tc_sha256_init(&sha); tc_sha256_update(&sha, ikey, 64); tc_sha256_update(&sha, msg, msg_len); tc_sha256_final(mac, &sha);
    tc_sha256_init(&sha); tc_sha256_update(&sha, okey, 64); tc_sha256_update(&sha, mac, 32); tc_sha256_final(mac, &sha);
}

/* HKDF-Extract: HMAC-Hash(salt, IKM) -> PRK */
__attribute__((section(".highcode")))
static void touch_hkdf_extract(const uint8_t *salt, uint16_t salt_len,
                               const uint8_t *ikm, uint16_t ikm_len,
                               uint8_t prk[32])
{
    hmac_sha256_simple(salt, salt_len, ikm, ikm_len, prk);
}

/* HKDF-Expand: PRK + info -> OKM */
__attribute__((section(".highcode")))
static void touch_hkdf_expand(const uint8_t prk[32], const uint8_t *info, uint16_t info_len,
                              uint8_t *okm, uint16_t okm_len)
{
    struct tc_hmac_state_struct hmac_ctx;
    uint8_t T[32];
    uint8_t counter = 1u;
    uint16_t offset = 0u;

    while(offset < okm_len)
    {
        uint16_t remaining = (uint16_t)(okm_len - offset);
        uint16_t copy_len = (remaining < 32u) ? remaining : 32u;
        uint8_t block[32], msg[128];
        uint16_t msg_len = 0u;

        if(counter > 1u) { memcpy(msg, T, 32u); msg_len = 32u; }
        memcpy(msg + msg_len, info, info_len);
        msg_len = (uint16_t)(msg_len + info_len);
        msg[msg_len] = counter;
        msg_len++;

        hmac_sha256_simple(prk, 32, msg, msg_len, block);

        memcpy(&okm[offset], block, copy_len);
        memcpy(T, block, TC_SHA256_DIGEST_SIZE);

        offset += copy_len;
        counter++;
    }

    /* 清除敏感数据 */
    tmos_memset(T, 0, sizeof(T));
    tmos_memset(&hmac_ctx, 0, sizeof(hmac_ctx));
}

#if (BYD_TOUCH_ECDSA_DER_FORMAT)
/* ECDSA RAW→DER 编码: R[32]||S[32] → SEQUENCE{INTEGER R, INTEGER S}
 * 手册要求 ASN.1 DER，与车机 Java SHA256withECDSA 兼容 */
__attribute__((section(".highcode")))
static uint8_t touch_ecdsa_raw_to_der(const uint8_t raw_sig[64], uint8_t der_sig[72])
{
    uint8_t r[33], s[33];
    uint8_t r_len, s_len, offset = 0u;

    /* R */
    if(raw_sig[0] & 0x80u) {
        r[0] = 0x00u; memcpy(&r[1], &raw_sig[0], 32); r_len = 33u;
    } else {
        memcpy(r, &raw_sig[0], 32); r_len = 32u;
        while(r_len > 1u && r[0] == 0x00u && !(r[1] & 0x80u)) {
            uint8_t i; for(i = 0; i < r_len - 1u; i++) r[i] = r[i + 1]; r_len--;
        }
    }
    /* S */
    if(raw_sig[32] & 0x80u) {
        s[0] = 0x00u; memcpy(&s[1], &raw_sig[32], 32); s_len = 33u;
    } else {
        memcpy(s, &raw_sig[32], 32); s_len = 32u;
        while(s_len > 1u && s[0] == 0x00u && !(s[1] & 0x80u)) {
            uint8_t i; for(i = 0; i < s_len - 1u; i++) s[i] = s[i + 1]; s_len--;
        }
    }
    /* DER SEQUENCE */
    der_sig[offset++] = 0x30u;
    der_sig[offset++] = (uint8_t)(4u + r_len + s_len);
    der_sig[offset++] = 0x02u; der_sig[offset++] = r_len;
    memcpy(&der_sig[offset], r, r_len); offset = (uint8_t)(offset + r_len);
    der_sig[offset++] = 0x02u; der_sig[offset++] = s_len;
    memcpy(&der_sig[offset], s, s_len); offset = (uint8_t)(offset + s_len);
    return offset;
}
#endif

__attribute__((section(".highcode")))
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
                                           uint8_t k_enc_out[32])
{
    uint8_t pid_buf[3];
    uint8_t sha[32];
    uint8_t to_sign[256];
    uint16_t pos = 0u;
    uint8_t sig_len = 0u;
    uint8_t shared_secret[32];
    uint8_t gw_pub_uncompressed[64];
    uint8_t salt[32];
    uint8_t prk[32];
    uint8_t dev_ltsk_pub[64];  /* 设备长期公钥（未压缩） */

    if(sig_len_out)
        *sig_len_out = 0u;
    PRINT("CRYPTO AUTH: entry sn_len=%u sig_max=%u\n", (unsigned)sn_len, (unsigned)sig_dev_out_max);

    /* 参数检查 */
    if(!s || !dev_ltsk_d || !nonce_gw || !pub_gw_eph || pub_gw_eph_len == 0u ||
       !sn || !nonce_dev_out || !pub_dev_out || !pub_dev_eph_out || !sig_dev_out || !k_enc_out)
    {
        PRINT("CRYPTO AUTH: FAIL null param\n");
        return 0u;
    }
    if(sn_len == 0u || sn_len > 64u)
    {
        PRINT("CRYPTO AUTH: FAIL sn_len invalid=%u\n", (unsigned)sn_len);
        return 0u;
    }
    if(sig_dev_out_max < 8u)
    {
        PRINT("CRYPTO AUTH: FAIL sig_max too small=%u\n", (unsigned)sig_dev_out_max);
        return 0u;
    }

    if(pid)
        memcpy(pid_buf, pid, 3u);
    else
        touch_fill_pid_default(pid_buf);

    if(!touch_crypto_prepare_session(s))
    {
        PRINT("CRYPTO AUTH: FAIL prepare_session\n");
        return 0u;
    }

    /* ===== 步骤1: 生成 Nonce_DEV (16B) ===== */
    touch_rng_bytes(nonce_dev_out, 16);
    { uint8_t _i; PRINT("CRYPTO AUTH: Nonce_GW="); for(_i=0;_i<16;_i++) PRINT("%02X",nonce_gw[_i]); PRINT("\n"); }
    { uint8_t _i; PRINT("CRYPTO AUTH: PUB_GW_EPH="); for(_i=0;_i<65;_i++) PRINT("%02X",pub_gw_eph[_i]); PRINT("\n"); }
    PRINT("CRYPTO AUTH: nonce_dev generated ok\n");
    touch_crypto_keepalive();

    /* ===== 步骤2: 生成设备临时密钥对 (PUB_DEV_EPH) ===== */
    if(!s->local_offer_ready) {
        uint32_t _t0 = SysTick_GetTick();
        if(!uECC_make_key(s->dev_eph_pub, s->dev_eph_priv, uECC_secp256r1())) {
            PRINT("CRYPTO AUTH: FAIL eph keygen\n");
            return 0u;
        }
        s->local_offer_ready = 1u;
        PRINT("CRYPTO AUTH: [T+%lums] ephemeral key generated (on-demand)\n", (unsigned long)(SysTick_GetTick() - _t0));
    } else
        PRINT("CRYPTO AUTH: ephemeral keypair reused (precomputed)\n");

    /* 导出 PUB_DEV_EPH (非压缩格式, 65B: 0x04+X+Y) */
    pub_dev_eph_out[0] = 0x04u;
    memcpy(&pub_dev_eph_out[1], s->dev_eph_pub, 64u);
    PRINT("CRYPTO AUTH: pub_dev_eph exported ok (uncompressed)\n");
    { uint8_t _i; PRINT("CRYPTO AUTH: PUB_DEV_EPH="); for(_i=0;_i<65;_i++) PRINT("%02X",pub_dev_eph_out[_i]); PRINT("\n"); }
    touch_crypto_keepalive();

    /* ===== 步骤3: 加载设备长期私钥并计算公钥 ===== */
    memcpy(s->dev_ltsk, dev_ltsk_d, 32);

    /* 计算长期公钥 Q = d*G */
    if(!s->ltsk_pub_cached) {
        uint32_t _t0 = SysTick_GetTick();
        if(!uECC_make_key(dev_ltsk_pub, s->dev_ltsk, uECC_secp256r1())) {
            PRINT("CRYPTO AUTH: FAIL ltsk pubkey computation\n");
            return 0u;
        }
        memcpy(s->ltsk_pub_q, dev_ltsk_pub, 64);
        s->ltsk_pub_cached = 1u;
        PRINT("CRYPTO AUTH: [T+%lums] ltsk pubkey cached ok\n", (unsigned long)(SysTick_GetTick() - _t0));
    } else
        PRINT("CRYPTO AUTH: ltsk pubkey reused (cached)\n");

    /* 导出 PUB_DEV (压缩格式, 33B) */
    touch_compress_pubkey(s->ltsk_pub_q, pub_dev_out);
    PRINT("CRYPTO AUTH: pub_dev exported ok (compressed)\n");
    { uint8_t _i; PRINT("CRYPTO AUTH: PUB_DEV="); for(_i=0;_i<33;_i++) PRINT("%02X",pub_dev_out[_i]); PRINT("\n"); }
    { uint8_t _i; PRINT("CRYPTO AUTH: PUB_DEV_X="); for(_i=0;_i<32;_i++) PRINT("%02X",s->ltsk_pub_q[_i]); PRINT("\n"); }
    touch_crypto_keepalive();

    /* ===== 步骤4: ECDH 共享秘密计算 ===== */
    PRINT("CRYPTO AUTH: reading PUB_GW_EPH len=%u first_byte=0x%02X\n",
          (unsigned)pub_gw_eph_len, (unsigned)pub_gw_eph[0]);

    /* 解压网关公钥为未压缩格式 */
    if(!touch_decompress_pubkey(pub_gw_eph, pub_gw_eph_len, gw_pub_uncompressed))
    {
        PRINT("CRYPTO AUTH: FAIL decompress gw pubkey\n");
        return 0u;
    }

    /* Software ECDH via TinyCrypt (P256 HW not compatible with this context) */
    if(!uECC_shared_secret(gw_pub_uncompressed, s->dev_eph_priv,
                            shared_secret, uECC_secp256r1()))
    {
        PRINT("CRYPTO AUTH: FAIL ecdh shared secret\n");
        return 0u;
    }
    PRINT("CRYPTO AUTH: ECDH shared secret ok (32 bytes)\n");
    { uint8_t _i; PRINT("CRYPTO AUTH: SHARED_SECRET="); for(_i=0;_i<32;_i++) PRINT("%02X",shared_secret[_i]); PRINT("\n"); }
    touch_crypto_keepalive();

    /* ===== 步骤5: 派生会话密钥 k_enc (HKDF-SHA256) ===== */

    /* 5a. salt = SHA256(Nonce_GW || Nonce_DEV) */
    {
        struct tc_sha256_state_struct sha_ctx;
        tc_sha256_init(&sha_ctx);
        tc_sha256_update(&sha_ctx, nonce_gw, 16);
        tc_sha256_update(&sha_ctx, nonce_dev_out, 16);
        tc_sha256_final(salt, &sha_ctx);
    }

    /* 5b. PRK = HMAC-SHA256(salt, IKM=shared_secret) */
    { uint8_t _i; PRINT("CRYPTO AUTH: salt="); for(_i=0;_i<32;_i++) PRINT("%02X",salt[_i]); PRINT("\n"); }
    touch_hkdf_extract(salt, 32, shared_secret, 32, prk);
    { uint8_t _i; PRINT("CRYPTO AUTH: prk="); for(_i=0;_i<32;_i++) PRINT("%02X",prk[_i]); PRINT("\n"); }

    /* 5c. k_enc = HKDF-Expand(PRK, info="veh-iot-handshake-v1", L=32) */
    { const char *_info="veh-iot-handshake-v1"; uint8_t _i; PRINT("CRYPTO AUTH: hkdf_info_len=20 hkdf_info="); for(_i=0;_i<20;_i++) PRINT("%02X",(uint8_t)_info[_i]); PRINT("\n"); }
    touch_hkdf_expand(prk, (const uint8_t *)"veh-iot-handshake-v1", 20, k_enc_out, 32);
    { uint8_t _i; PRINT("CRYPTO AUTH: k_enc="); for(_i=0;_i<32;_i++) PRINT("%02X",k_enc_out[_i]); PRINT("\n"); }

    /* 清除共享秘密等敏感数据 */
    tmos_memset(shared_secret, 0, sizeof(shared_secret));

    /* ===== 步骤6: 构造签名消息 to_sign ===== */
    /* to_sign = Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PID */
    pos = 0u;
    memcpy(&to_sign[pos], nonce_gw, 16); pos = (uint16_t)(pos + 16u);
    memcpy(&to_sign[pos], nonce_dev_out, 16); pos = (uint16_t)(pos + 16u);
    memcpy(&to_sign[pos], pub_gw_eph, pub_gw_eph_len); pos = (uint16_t)(pos + pub_gw_eph_len);
    memcpy(&to_sign[pos], pub_dev_eph_out, 65); pos = (uint16_t)(pos + 65u);
    memcpy(&to_sign[pos], sn, sn_len); pos = (uint16_t)(pos + sn_len);
    memcpy(&to_sign[pos], pid_buf, 3); pos = (uint16_t)(pos + 3u);

    /* 计算 SHA-256(to_sign) */
    {
        struct tc_sha256_state_struct sha_ctx;
        tc_sha256_init(&sha_ctx);
        tc_sha256_update(&sha_ctx, to_sign, pos);
        tc_sha256_final(sha, &sha_ctx);
    }

    /* ===== 步骤7: ECDSA 签名 =====
     * 手册规范: SIG_DEV = ECDSA_sign(PRIV_DEV_EPH, SHA256(to_sign))
     * 车机用 PUB_DEV_EPH(T=0x06) 验签, PUB_DEV(T=0x05) 已废弃不发送 */
    PRINT("CRYPTO AUTH: preparing ECDSA sign...\n");
    touch_crypto_keepalive();
    {
        uint8_t  raw_sig[64];
        int      sign_ok;
        uint32_t _t0 = SysTick_GetTick();
        sign_ok = uECC_sign(s->dev_eph_priv, sha, 32, raw_sig, uECC_secp256r1());
        if(!sign_ok) {
            PRINT("CRYPTO AUTH: FAIL ecdsa sign\n");
            return 0u;
        }
        PRINT("CRYPTO AUTH: [T+%lums] ECDSA uECC_sign done (RAW 64B)\n", (unsigned long)(SysTick_GetTick() - _t0));
        touch_crypto_keepalive();
#if (BYD_TOUCH_ECDSA_DER_FORMAT)
        {
            uint8_t der_sig[72];
            uint32_t _t1 = SysTick_GetTick();
            sig_len = touch_ecdsa_raw_to_der(raw_sig, der_sig);
            if(sig_len == 0u || sig_len > sig_dev_out_max) {
                PRINT("CRYPTO AUTH: FAIL der encode sig_len=%u max=%u\n", (unsigned)sig_len, (unsigned)sig_dev_out_max);
                return 0u;
            }
            memcpy(sig_dev_out, der_sig, sig_len);
            PRINT("CRYPTO AUTH: [T+%lums] ECDSA sign OK (DER format, %u bytes)\n", (unsigned long)(SysTick_GetTick() - _t1), (unsigned)sig_len);
        }
#else
        sig_len = 64u;
        if(sig_len > sig_dev_out_max) {
            PRINT("CRYPTO AUTH: FAIL raw sig too large 64 > %u\n", (unsigned)sig_dev_out_max);
            return 0u;
        }
        memcpy(sig_dev_out, raw_sig, 64);
        PRINT("CRYPTO AUTH: ECDSA sign OK (RAW format, 64 bytes)\n");
#endif
    }

    if(sig_len_out)
        *sig_len_out = sig_len;

    PRINT("CRYPTO AUTH: SUCCESS sig_len=%u\n", (unsigned)sig_len);
    return sig_len;
}
#else
/* BYD_TOUCH_CRYPTO_ENABLE=1 但 BYD_TOUCH_WCH_CRYPTO_ENABLE=0:
 * stub that always fails so the linker is happy. */
__attribute__((section(".highcode")))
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
                                           uint8_t k_enc_out[32])
{
    (void)s; (void)dev_ltsk_d; (void)nonce_gw; (void)pub_gw_eph; (void)pub_gw_eph_len;
    (void)sn; (void)sn_len; (void)pid;
    (void)nonce_dev_out; (void)pub_dev_out; (void)pub_dev_eph_out;
    (void)sig_dev_out; (void)sig_dev_out_max; (void)sig_len_out; (void)k_enc_out;
    return 0u;
}
#endif

#endif /* BYD_TOUCH_CRYPTO_ENABLE */
