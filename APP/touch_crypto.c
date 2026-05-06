/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 */
#include "touch_crypto.h"

#include <string.h>

#if (BYD_TOUCH_MBEDTLS_ENABLE)
#include "mbedtls/ecdh.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/sha256.h"
#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"
#include "mbedtls/private_access.h"
#endif

static touch_keepalive_fn s_keepalive_cb = NULL;
static uint32_t s_keepalive_call_cnt = 0u;

void touch_crypto_set_keepalive_callback(touch_keepalive_fn fn)
{
    s_keepalive_cb = fn;
    PRINT("CRYPTO KEEPALIVE: callback %s\n", (fn != NULL) ? "set" : "cleared");
}

static void touch_crypto_keepalive(void)
{
    s_keepalive_call_cnt++;
    PRINT("CRYPTO KEEPALIVE: trigger #%lu cb=%s\n",
          (unsigned long)s_keepalive_call_cnt,
          (s_keepalive_cb != NULL) ? "yes" : "no");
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

__attribute__((section(".highcode")))
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s)
{
#if (BYD_TOUCH_MBEDTLS_ENABLE)
    int ret;
    if(!s)
        return 0u;
    if(s->inited)
        return 1u;

    mbedtls_ecp_keypair_init(&s->dev_eph);
    mbedtls_ecp_keypair_init(&s->dev_ltsk);
    mbedtls_ecp_point_init(&s->ltsk_pub_q);
    mbedtls_ctr_drbg_init(&s->ctr_drbg);
    mbedtls_entropy_init(&s->entropy);

    ret = mbedtls_ctr_drbg_seed(&s->ctr_drbg, mbedtls_entropy_func, &s->entropy,
                                (const unsigned char *)"byd_touch", 9);
    if(ret != 0)
        return 0u;
    s->inited = 1u;
    s->ltsk_pub_cached = 0u;
    return 1u;
#else
    (void)s;
    return 0u;
#endif
}

#if (BYD_TOUCH_MBEDTLS_ENABLE)
__attribute__((section(".highcode")))
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s)
{
    int ret;
    if(!touch_crypto_prepare_session(s))
        return 0u;

    ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_eph,
                              mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
        return 0u;

    s->local_offer_ready = 1u;
    return 1u;
}
#else
__attribute__((section(".highcode")))
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s)
{
    (void)s;
    return 1u;
}
#endif

#if (BYD_TOUCH_MBEDTLS_ENABLE)
__attribute__((section(".highcode")))
static uint8_t touch_crypto_load_device_ltsk(touch_crypto_session_t *s, const uint8_t dev_ltsk_d[32])
{
    int ret;
    PRINT("CRYPTO LOAD_LTSK: entry (cached=%u)\n", (unsigned)s->ltsk_pub_cached);
    if(!touch_crypto_prepare_session(s))
        return 0u;

    mbedtls_ecp_keypair_free(&s->dev_ltsk);
    mbedtls_ecp_keypair_init(&s->dev_ltsk);

    ret = mbedtls_ecp_read_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_ltsk, dev_ltsk_d, 32);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: load ltsk read_key failed ret=%d\n", ret);
        return 0u;
    }

    /*
     * Optimization: Use cached public key Q if available.
     * Device LTSK is fixed per device, so Q = d*G only needs to be computed once.
     * This saves ~5-6 seconds on subsequent handshakes.
     */
    if(s->ltsk_pub_cached)
    {
        PRINT("CRYPTO LOAD_LTSK: using cached Q (skip ecp_mul ~5-6s)\n");
        ret = mbedtls_ecp_copy(&s->dev_ltsk.MBEDTLS_PRIVATE(Q), &s->ltsk_pub_q);
        if(ret != 0)
        {
            PRINT("CRYPTO AUTH: load ltsk ecp_copy cached Q failed ret=%d\n", ret);
            s->ltsk_pub_cached = 0u;
        }
        else
        {
            touch_crypto_keepalive();
            PRINT("CRYPTO AUTH: load ltsk Q from cache ok\n");
            return 1u;
        }
    }

    /* Cache miss or copy failed: compute Q = d * G */
    PRINT("CRYPTO LOAD_LTSK: computing Q=d*G (cache miss)...\n");

    /*
     * Some builds may leave Q at infinity after read_key(raw d).
     * Recompute Q = d * G explicitly to ensure PUB_DEV export is valid.
     *
     * Optimization: Use grp directly from keypair to avoid extra copy.
     * The generator point G is already embedded in the group structure.
     */
    ret = mbedtls_ecp_mul(&s->dev_ltsk.MBEDTLS_PRIVATE(grp),
                          &s->dev_ltsk.MBEDTLS_PRIVATE(Q),
                          &s->dev_ltsk.MBEDTLS_PRIVATE(d),
                          &s->dev_ltsk.MBEDTLS_PRIVATE(grp).G,
                          mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: load ltsk ecp_mul(Q=dG) failed ret=%d\n", ret);
        return 0u;
    }
    PRINT("CRYPTO LOAD_LTSK: ecp_mul success, checking if Q is zero/infinity...\n");
    touch_crypto_keepalive();

    if(mbedtls_ecp_is_zero(&s->dev_ltsk.MBEDTLS_PRIVATE(Q)) == 1)
    {
        PRINT("CRYPTO AUTH: load ltsk invalid Q(infinity) - KEY MAY BE INVALID!\n");
        return 0u;
    }

    /* Cache the computed public key for future use */
    ret = mbedtls_ecp_copy(&s->ltsk_pub_q, &s->dev_ltsk.MBEDTLS_PRIVATE(Q));
    if(ret == 0)
    {
        s->ltsk_pub_cached = 1u;
        PRINT("CRYPTO LOAD_LTSK: Q cached for future use\n");
    }
    else
    {
        PRINT("CRYPTO LOAD_LTSK: warning - failed to cache Q (ret=%d), will recompute next time\n", ret);
    }

    PRINT("CRYPTO AUTH: load ltsk Q recomputed ok (valid public key)\n");
    return 1u;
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
#if (BYD_TOUCH_MBEDTLS_ENABLE)
    int ret;
    uint8_t pid_buf[3];
    uint8_t sha[32];
    uint8_t to_sign[256];
    uint16_t pos = 0u;
    size_t sig_len = 0u;
    const mbedtls_md_info_t *md_info;
    unsigned char salt[32];
    unsigned char prk[32];
    mbedtls_ecdh_context ecdh;
    mbedtls_ecp_keypair peer;
    unsigned char shared[32];
    size_t shared_len = 0u;
    mbedtls_ecdsa_context sign_ctx;
    mbedtls_ecp_group grp;
    mbedtls_ecp_point Q;
    size_t olen = 0u;

    if(sig_len_out)
        *sig_len_out = 0u;
    PRINT("CRYPTO AUTH: entry sn_len=%u sig_max=%u\n", (unsigned)sn_len, (unsigned)sig_dev_out_max);
    if(!s || !dev_ltsk_d || !nonce_gw || !pub_gw_eph || pub_gw_eph_len == 0u || !sn || !nonce_dev_out || !pub_dev_out || !pub_dev_eph_out || !sig_dev_out || !k_enc_out)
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

    /* Nonce_DEV */
    if(mbedtls_ctr_drbg_random(&s->ctr_drbg, nonce_dev_out, 16u) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL nonce_dev random\n");
        return 0u;
    }
    PRINT("CRYPTO AUTH: nonce_dev generated ok\n");
    touch_crypto_keepalive();

    /* Ephemeral key */
    ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_eph, mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL eph gen_key ret=%d\n", ret);
        return 0u;
    }
    PRINT("CRYPTO AUTH: ephemeral key generated ok\n");
    touch_crypto_keepalive();

    if(!touch_crypto_load_device_ltsk(s, dev_ltsk_d))
    {
        PRINT("CRYPTO AUTH: FAIL load_device_ltsk\n");
        return 0u;
    }
    PRINT("CRYPTO AUTH: device ltsk loaded ok\n");
    touch_crypto_keepalive();

    /* Export compressed PUB_DEV_EPH (33B) and PUB_DEV (33B).
     * Optimization: Initialize grp/Q once and reuse for both exports
     * to reduce memory allocation overhead. */
    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);

    /* Export PUB_DEV_EPH */
    if(mbedtls_ecp_export(&s->dev_eph, &grp, NULL, &Q) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL export eph\n");
        goto fail_export;
    }
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_eph_out, 33u);
    if(ret != 0 || olen != 33u)
    {
        PRINT("CRYPTO AUTH: FAIL write_pub_dev_eph ret=%d olen=%u\n", ret, (unsigned)olen);
        goto fail_export;
    }
    PRINT("CRYPTO AUTH: pub_dev_eph exported ok (%u bytes)\n", (unsigned)olen);

    /* Export PUB_DEV (reuse grp/Q, no re-init needed) */
    if(mbedtls_ecp_export(&s->dev_ltsk, &grp, NULL, &Q) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL export ltsk\n");
        goto fail_export;
    }
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_out, 33u);
    if(ret != 0 || olen != 33u)
    {
        PRINT("CRYPTO AUTH: FAIL write_pub_dev ret=%d olen=%u\n", ret, (unsigned)olen);
        goto fail_export;
    }
    PRINT("CRYPTO AUTH: pub_dev exported ok (%u bytes)\n", (unsigned)olen);

    /* Clean up export temporaries */
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);

    /* ECDH shared secret */
    mbedtls_ecdh_init(&ecdh);
    mbedtls_ecp_keypair_init(&peer);
    mbedtls_ecdsa_init(&sign_ctx);

    ret = mbedtls_ecdh_setup(&ecdh, MBEDTLS_ECP_DP_SECP256R1);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL ecdh_setup ret=%d\n", ret);
        goto fail_mbed;
    }
    ret = mbedtls_ecdh_get_params(&ecdh, &s->dev_eph, MBEDTLS_ECDH_OURS);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL ecdh_get_params ours ret=%d\n", ret);
        goto fail_mbed;
    }
    ret = mbedtls_ecp_group_load(&peer.MBEDTLS_PRIVATE(grp), MBEDTLS_ECP_DP_SECP256R1);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL ecp_group_load ret=%d\n", ret);
        goto fail_mbed;
    }
    /* Protocol spec: PUB_GW_EPH may be compressed (33B, 0x02/0x03 prefix) or uncompressed (65B, 0x04 prefix). */
    ret = mbedtls_ecp_point_read_binary(&peer.MBEDTLS_PRIVATE(grp), &peer.MBEDTLS_PRIVATE(Q), pub_gw_eph, pub_gw_eph_len);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL read_pub_gw_eph ret=%d\n", ret);
        goto fail_mbed;
    }
    ret = mbedtls_ecdh_get_params(&ecdh, &peer, MBEDTLS_ECDH_THEIRS);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL ecdh_get_params theirs ret=%d\n", ret);
        goto fail_mbed;
    }

    /* Dense keepalive before ECDH to survive the ~15s shared secret computation.
     * Send multiple times to fully refresh BLE supervision timer before the long operation.
     * Strategy: burst 3 packets with minimal delay to maximize timeout window utilization. */
    touch_crypto_keepalive();
    PRINT("CRYPTO AUTH: starting ECDH calc_secret (expect ~10-16s)...\n");
    touch_crypto_keepalive();  /* Second burst before entering long computation */
    touch_crypto_keepalive();  /* Third burst - final refresh */

    ret = mbedtls_ecdh_calc_secret(&ecdh, &shared_len, shared, sizeof(shared), mbedtls_ctr_drbg_random, &s->ctr_drbg);

    /* Immediate keepalive after ECDH. */
    touch_crypto_keepalive();

    if(ret != 0 || shared_len < 32u)
    {
        PRINT("CRYPTO AUTH: FAIL ecdh_calc_secret ret=%d shared_len=%u\n", ret, (unsigned)shared_len);
        goto fail_mbed;
    }
    PRINT("CRYPTO AUTH: ECDH shared secret ok (%u bytes)\n", (unsigned)shared_len);
    touch_crypto_keepalive();

    /* salt = SHA256(Nonce_GW || Nonce_DEV) */
    {
        mbedtls_sha256_context sha_ctx;
        mbedtls_sha256_init(&sha_ctx);
        (void)mbedtls_sha256_starts(&sha_ctx, 0);
        (void)mbedtls_sha256_update(&sha_ctx, nonce_gw, 16);
        (void)mbedtls_sha256_update(&sha_ctx, nonce_dev_out, 16);
        (void)mbedtls_sha256_finish(&sha_ctx, salt);
        mbedtls_sha256_free(&sha_ctx);
    }
    md_info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if(!md_info)
        goto fail_mbed;

    /* k_enc = HKDF-Expand(HKDF-Extract(salt, shared_secret), info, 32)
     * Protocol spec: info="veh-iot-handshake-v1", output 32B for AES-256-GCM.
     * Note: 16B was insufficient for AES-256 (needs 32B key). */
    if(mbedtls_hkdf_extract(md_info, salt, 32, shared, 32, prk) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL hkdf_extract\n");
        goto fail_mbed;
    }
    if(mbedtls_hkdf_expand(md_info, prk, 32, (const unsigned char *)"veh-iot-handshake-v1", 21, k_enc_out, 32) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL hkdf_expand\n");
        goto fail_mbed;
    }
    PRINT("CRYPTO AUTH: HKDF k_enc generated ok (32 bytes)\n");

    /* to_sign = Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PID */
    memcpy(&to_sign[pos], nonce_gw, 16); pos = (uint16_t)(pos + 16u);
    memcpy(&to_sign[pos], nonce_dev_out, 16); pos = (uint16_t)(pos + 16u);
    memcpy(&to_sign[pos], pub_gw_eph, pub_gw_eph_len); pos = (uint16_t)(pos + pub_gw_eph_len);
    memcpy(&to_sign[pos], pub_dev_eph_out, 33); pos = (uint16_t)(pos + 33u);
    memcpy(&to_sign[pos], sn, sn_len); pos = (uint16_t)(pos + sn_len);
    memcpy(&to_sign[pos], pid_buf, 3); pos = (uint16_t)(pos + 3u);

    {
        mbedtls_sha256_context sha_ctx2;
        mbedtls_sha256_init(&sha_ctx2);
        (void)mbedtls_sha256_starts(&sha_ctx2, 0);
        (void)mbedtls_sha256_update(&sha_ctx2, to_sign, pos);
        (void)mbedtls_sha256_finish(&sha_ctx2, sha);
        mbedtls_sha256_free(&sha_ctx2);
    }

    /* Sign hash with device LTSK (DER signature). */
    PRINT("CRYPTO AUTH: preparing ECDSA sign...\n");
    touch_crypto_keepalive();

    ret = mbedtls_ecp_group_copy(&sign_ctx.MBEDTLS_PRIVATE(grp), &s->dev_ltsk.MBEDTLS_PRIVATE(grp));
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL ecp_group_copy ret=%d\n", ret);
        goto fail_mbed;
    }
    ret = mbedtls_mpi_copy(&sign_ctx.MBEDTLS_PRIVATE(d), &s->dev_ltsk.MBEDTLS_PRIVATE(d));
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL mpi_copy d ret=%d\n", ret);
        goto fail_mbed;
    }

    /* Dense keepalive before ECDSA to survive the ~6s signature operation.
     * BLE supervision timeout is 5s; we must ensure a packet within that window. */
    touch_crypto_keepalive();
    PRINT("CRYPTO AUTH: calling mbedtls_ecdsa_write_signature...\n");

    ret = mbedtls_ecdsa_write_signature(&sign_ctx, MBEDTLS_MD_SHA256, sha, 32,
                                        sig_dev_out, sig_dev_out_max, &sig_len,
                                        mbedtls_ctr_drbg_random, &s->ctr_drbg);

    /* Immediate keepalive after ECDSA to refresh timer before Notify attempt. */
    touch_crypto_keepalive();

    PRINT("CRYPTO AUTH: ecdsa_write_signature ret=%d sig_len=%u\n", ret, (unsigned)sig_len);
    if(ret != 0 || sig_len > sig_dev_out_max || sig_len > 255u)
    {
        PRINT("CRYPTO AUTH: FAIL ecdsa sign ret=%d sig_len=%u max=%u\n",
              ret, (unsigned)sig_len, (unsigned)sig_dev_out_max);
        goto fail_mbed;
    }

    if(sig_len_out)
        *sig_len_out = (uint8_t)sig_len;

    mbedtls_ecdsa_free(&sign_ctx);
    mbedtls_ecp_keypair_free(&peer);
    mbedtls_ecdh_free(&ecdh);
    PRINT("CRYPTO AUTH: SUCCESS sig_len=%u\n", (unsigned)sig_len);
    return (uint8_t)sig_len;

fail_export:
    PRINT("CRYPTO AUTH: FAIL during export (cleaning up)\n");
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    return 0u;

fail_mbed:
    PRINT("CRYPTO AUTH: FAIL (cleaning up)\n");
    mbedtls_ecdsa_free(&sign_ctx);
    mbedtls_ecp_keypair_free(&peer);
    mbedtls_ecdh_free(&ecdh);
    return 0u;
#else
    (void)s; (void)dev_ltsk_d; (void)nonce_gw; (void)pub_gw_eph; (void)pub_gw_eph_len;
    (void)sn; (void)sn_len; (void)pid;
    (void)nonce_dev_out; (void)pub_dev_out; (void)pub_dev_eph_out; (void)sig_dev_out; (void)sig_dev_out_max;
    (void)sig_len_out; (void)k_enc_out;
    return 0u;
#endif
}

