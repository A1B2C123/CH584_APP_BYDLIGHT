/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 *
 * 宏保护说明：
 * - BYD_TOUCH_CRYPTO_ENABLE=0 时，所有函数定义不编译（节省Flash）
 * - BYD_TOUCH_CRYPTO_ENABLE=1 时，文件完整编译（含mbedtls路径）
 * - 无论开关如何，文件始终参与编译，避免链接器找不到符号
 */
#include "touch_crypto.h"

#include <string.h>

/* mbedtls 只在加密启用时需要，始终在文件顶部引入一次 */
#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_MBEDTLS_ENABLE)
#include "mbedtls/ecdh.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/sha256.h"
#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"
#include "mbedtls/private_access.h"
#endif

#if (BYD_TOUCH_CRYPTO_ENABLE)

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

#if (BYD_TOUCH_MBEDTLS_ENABLE)
__attribute__((section(".highcode")))
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s)
{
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
}
#else
uint8_t touch_crypto_prepare_session(touch_crypto_session_t *s)
{
    (void)s;
    return 0u;
}
#endif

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
uint8_t touch_crypto_precompute_ephemeral(touch_crypto_session_t *s)
{
    (void)s;
    return 0u;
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
        PRINT("CRYPTO LOAD_LTSK: FAIL read_key ret=%d (ECP feature unavailable or bad key)\n", ret);
        return 0u;
    }
    PRINT("CRYPTO LOAD_LTSK: read_key ok\n");

    /*
     * mbedtls_ecp_read_key may or may not compute Q = d*G internally depending on
     * the curve implementation.  Validate that Q is a valid (non-infinity) point.
     * If Q is at infinity, recompute Q = d*G using a freshly initialized group.
     */
    if(mbedtls_ecp_is_zero(&s->dev_ltsk.MBEDTLS_PRIVATE(Q)) == 1)
    {
        /* Q was left at infinity by read_key: need to compute Q = d*G explicitly. */
        mbedtls_ecp_group grp_fresh;
        mbedtls_ecp_point Q_fresh;
        mbedtls_ecp_group_init(&grp_fresh);
        mbedtls_ecp_point_init(&Q_fresh);
        ret = mbedtls_ecp_group_load(&grp_fresh, MBEDTLS_ECP_DP_SECP256R1);
        if(ret == 0)
        {
            /* Use the ephemeral key's CTR_DRBG which is already seeded and shares entropy. */
            ret = mbedtls_ecp_mul(&grp_fresh, &Q_fresh,
                                   &s->dev_ltsk.MBEDTLS_PRIVATE(d),
                                   &grp_fresh.G,
                                   mbedtls_ctr_drbg_random, &s->ctr_drbg);
        }
        if(ret == 0)
        {
            ret = mbedtls_ecp_copy(&s->dev_ltsk.MBEDTLS_PRIVATE(Q), &Q_fresh);
            PRINT("CRYPTO LOAD_LTSK: Q=dG via fresh grp_fresh ret=%d\n", ret);
        }
        else
        {
            PRINT("CRYPTO LOAD_LTSK: Q=dG via grp_fresh FAILED ret=%d\n", ret);
        }
        mbedtls_ecp_point_free(&Q_fresh);
        mbedtls_ecp_group_free(&grp_fresh);
        if(ret != 0)
        {
            PRINT("CRYPTO LOAD_LTSK: FAIL Q recompute ret=%d\n", ret);
            return 0u;
        }
    }
    else
    {
        PRINT("CRYPTO LOAD_LTSK: Q already valid (read_key computed it), skipping explicit mul\n");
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

    PRINT("CRYPTO LOAD_LTSK: done, ltsk_pub_cached=%u\n", (unsigned)s->ltsk_pub_cached);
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
    PRINT("CRYPTO AUTH: reading PUB_GW_EPH len=%u first_byte=0x%02X\n",
          (unsigned)pub_gw_eph_len, (unsigned)pub_gw_eph[0]);
    ret = mbedtls_ecp_point_read_binary(&peer.MBEDTLS_PRIVATE(grp), &peer.MBEDTLS_PRIVATE(Q), pub_gw_eph, pub_gw_eph_len);
    PRINT("CRYPTO AUTH: read_binary ret=%d\n", ret);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL read_pub_gw_eph ret=%d\n", ret);
        goto fail_mbed;
    }
    /* Dump peer.Q coordinates to verify read_binary actually stored correct values */
    {
        mbedtls_ecp_point *pq = &peer.MBEDTLS_PRIVATE(Q);
        int z_is_zero = mbedtls_mpi_cmp_int(&pq->MBEDTLS_PRIVATE(Z), 0) == 0;
        size_t xbits = mbedtls_mpi_bitlen(&pq->MBEDTLS_PRIVATE(X));
        size_t ybits = mbedtls_mpi_bitlen(&pq->MBEDTLS_PRIVATE(Y));
        size_t zbits = mbedtls_mpi_bitlen(&pq->MBEDTLS_PRIVATE(Z));
        PRINT("CRYPTO AUTH: peer.Q after read_binary:\n");
        PRINT("  Z==0(point at infinity): %s\n", z_is_zero ? "YES! BUG!" : "no");
        PRINT("  X bits=%u Y bits=%u Z bits=%u\n",
              (unsigned)xbits, (unsigned)ybits, (unsigned)zbits);
    }
    /* Verify peer.Q is valid in its own group */
    {
        int chk2 = mbedtls_ecp_check_pubkey(&peer.MBEDTLS_PRIVATE(grp), &peer.MBEDTLS_PRIVATE(Q));
        PRINT("CRYPTO AUTH: peer.Q check (in peer.grp) ret=%d %s\n", chk2, chk2==0?"OK":"FAIL");
    }
    ret = mbedtls_ecdh_get_params(&ecdh, &peer, MBEDTLS_ECDH_THEIRS);
    PRINT("CRYPTO AUTH: ecdh_get_params theirs ret=%d\n", ret);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL ecdh_get_params theirs ret=%d\n", ret);
        goto fail_mbed;
    }

    /* Diagnostic: verify all ECDH inputs BEFORE calc_secret to identify which param is bad */
    {
        int chk;
        mbedtls_ecp_group *grp_ptr = &ecdh.MBEDTLS_PRIVATE(ctx).MBEDTLS_PRIVATE(mbed_ecdh).MBEDTLS_PRIVATE(grp);
        mbedtls_ecp_point *qp_ptr = &ecdh.MBEDTLS_PRIVATE(ctx).MBEDTLS_PRIVATE(mbed_ecdh).MBEDTLS_PRIVATE(Qp);
        PRINT("CRYPTO AUTH: ECDH pre-check:\n");
        chk = mbedtls_ecp_check_privkey(grp_ptr, &ecdh.MBEDTLS_PRIVATE(ctx).MBEDTLS_PRIVATE(mbed_ecdh).MBEDTLS_PRIVATE(d));
        PRINT("  ours.d (privkey) check: ret=%d %s\n", chk, chk==0?"OK":"FAIL");
        chk = mbedtls_ecp_check_pubkey(grp_ptr, &ecdh.MBEDTLS_PRIVATE(ctx).MBEDTLS_PRIVATE(mbed_ecdh).MBEDTLS_PRIVATE(Q));
        PRINT("  ours.Q (pubkey) check: ret=%d %s\n", chk, chk==0?"OK":"FAIL");
        chk = mbedtls_ecp_check_pubkey(grp_ptr, qp_ptr);
        PRINT("  theirs.Qp (pubkey) check: ret=%d %s\n", chk, chk==0?"OK":"FAIL");
        PRINT("  grp.id=%d pbits=%u nbits=%u\n",
              (int)grp_ptr->id,
              (unsigned)grp_ptr->pbits,
              (unsigned)grp_ptr->nbits);
        /* Dump Qp.X first 8 bytes to verify it's really P-256 G point */
        {
            mbedtls_mpi *Xp = &qp_ptr->MBEDTLS_PRIVATE(X);
            size_t nlimbs = (size_t)Xp->MBEDTLS_PRIVATE(n);
            if(nlimbs > 0u)
            {
                uint32_t top = (uint32_t)(Xp->MBEDTLS_PRIVATE(p)[nlimbs - 1u]);
                uint32_t lo = (nlimbs >= 2u) ? (uint32_t)(Xp->MBEDTLS_PRIVATE(p)[nlimbs - 2u]) : 0u;
                PRINT("  Qp.X top8: %02X %02X %02X %02X %02X %02X %02X %02X\n",
                      (unsigned)((top >> 24) & 0xFF), (unsigned)((top >> 16) & 0xFF),
                      (unsigned)((top >> 8) & 0xFF), (unsigned)(top & 0xFF),
                      (unsigned)((lo >> 24) & 0xFF), (unsigned)((lo >> 16) & 0xFF),
                      (unsigned)((lo >> 8) & 0xFF), (unsigned)(lo & 0xFF));
            }
            else
            {
                PRINT("  Qp.X: EMPTY (zero limbs!)\n");
            }
        }
    }

    touch_crypto_keepalive();
    PRINT("CRYPTO AUTH: starting ECDH calc_secret...\n");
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
    /* BYD_TOUCH_CRYPTO_ENABLE=1 but BYD_TOUCH_MBEDTLS_ENABLE=0:
     * stub that always fails so the linker is happy. */
    (void)s; (void)dev_ltsk_d; (void)nonce_gw; (void)pub_gw_eph; (void)pub_gw_eph_len;
    (void)sn; (void)sn_len; (void)pid;
    (void)nonce_dev_out; (void)pub_dev_out; (void)pub_dev_eph_out;
    (void)sig_dev_out; (void)sig_dev_out_max; (void)sig_len_out; (void)k_enc_out;
    return 0u;
#endif
}

#endif /* BYD_TOUCH_CRYPTO_ENABLE */
