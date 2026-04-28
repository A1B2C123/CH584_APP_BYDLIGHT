/*
 * Touch crypto helpers (ECDH/ECDSA/HKDF session material generation).
 */
#include "touch_crypto.h"

#include <string.h>
#include "CH58x_common.h"

#if (BYD_TOUCH_MBEDTLS_ENABLE)
#include "mbedtls/ecdh.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/sha256.h"
#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"
#include "mbedtls/private_access.h"
#endif

#if (BYD_TOUCH_CRYPTO_DEBUG_LOG_ENABLE)
#define TOUCH_CRYPTO_LOG(...) PRINT(__VA_ARGS__)
#else
#define TOUCH_CRYPTO_LOG(...) do{}while(0)
#endif

#define TOUCH_CRYPTO_FAIL(stage, code) \
    do { TOUCH_CRYPTO_LOG("TOUCH CRYPTO FAIL: %s ret=%d\n", stage, (int)(code)); } while(0)

static void touch_crypto_log_dt(const char *tag, uint32_t start_tick)
{
#if (BYD_TOUCH_CRYPTO_DEBUG_LOG_ENABLE)
    uint32_t dt_tick = TMOS_GetSystemClock() - start_tick;
    uint32_t dt_ms = (dt_tick * 625u) / 1000u;
    TOUCH_CRYPTO_LOG("TOUCH CRYPTO TIME: %s=%lu (~%lums)\n",
                     tag, (unsigned long)dt_tick, (unsigned long)dt_ms);
#else
    (void)tag;
    (void)start_tick;
#endif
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
    mbedtls_ctr_drbg_init(&s->ctr_drbg);
    mbedtls_entropy_init(&s->entropy);

    ret = mbedtls_ctr_drbg_seed(&s->ctr_drbg, mbedtls_entropy_func, &s->entropy,
                                (const unsigned char *)"byd_touch", 9);
    if(ret != 0)
        return 0u;
    s->inited = 1u;
    return 1u;
#else
    (void)s;
    return 0u;
#endif
}

#if (BYD_TOUCH_MBEDTLS_ENABLE)
static uint8_t touch_crypto_load_device_ltsk(touch_crypto_session_t *s, const uint8_t dev_ltsk_d[32])
{
    int ret;
    if(!touch_crypto_prepare_session(s))
    {
        TOUCH_CRYPTO_FAIL("prepare_session", -1);
        return 0u;
    }

    mbedtls_ecp_keypair_free(&s->dev_ltsk);
    mbedtls_ecp_keypair_init(&s->dev_ltsk);

    ret = mbedtls_ecp_group_load(&s->dev_ltsk.MBEDTLS_PRIVATE(grp), MBEDTLS_ECP_DP_SECP256R1);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("load_ltsk.group_load", ret);
        return 0u;
    }
    ret = mbedtls_mpi_read_binary(&s->dev_ltsk.MBEDTLS_PRIVATE(d), dev_ltsk_d, 32);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("load_ltsk.read_d", ret);
        return 0u;
    }
    ret = mbedtls_ecp_check_privkey(&s->dev_ltsk.MBEDTLS_PRIVATE(grp), &s->dev_ltsk.MBEDTLS_PRIVATE(d));
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("load_ltsk.check_priv", ret);
        return 0u;
    }
    ret = mbedtls_ecp_mul(&s->dev_ltsk.MBEDTLS_PRIVATE(grp),
                          &s->dev_ltsk.MBEDTLS_PRIVATE(Q),
                          &s->dev_ltsk.MBEDTLS_PRIVATE(d),
                          &s->dev_ltsk.MBEDTLS_PRIVATE(grp).G,
                          mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("load_ltsk.calc_q", ret);
        return 0u;
    }
    ret = mbedtls_ecp_check_pubkey(&s->dev_ltsk.MBEDTLS_PRIVATE(grp), &s->dev_ltsk.MBEDTLS_PRIVATE(Q));
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("load_ltsk.check_pub", ret);
        return 0u;
    }
    s->ltsk_ready = 1u;
    return 1u;
}
uint8_t touch_crypto_warmup_identity(touch_crypto_session_t *s,
                                     const uint8_t dev_ltsk_d[32])
{
    int ret;
    mbedtls_ecp_group grp;
    mbedtls_ecp_point Q;
    size_t olen = 0u;

    if(!s || !dev_ltsk_d)
        return 0u;
    if(!touch_crypto_prepare_session(s))
    {
        TOUCH_CRYPTO_FAIL("prepare_local.prepare_session", -1);
        return 0u;
    }

    if(!touch_crypto_load_device_ltsk(s, dev_ltsk_d))
        return 0u;

    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);
    ret = mbedtls_ecp_export(&s->dev_ltsk, &grp, NULL, &Q);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("warmup.export_pub_dev", ret);
        mbedtls_ecp_point_free(&Q);
        mbedtls_ecp_group_free(&grp);
        return 0u;
    }
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED,
                                         &olen, s->pub_dev_cached, sizeof(s->pub_dev_cached));
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    if(ret != 0 || olen != sizeof(s->pub_dev_cached))
    {
        TOUCH_CRYPTO_FAIL("warmup.write_pub_dev", ret != 0 ? ret : -33);
        return 0u;
    }
    TOUCH_CRYPTO_LOG("TOUCH CRYPTO WARM READY: ltsk=1 pub_dev=33 drbg=1\n");
    return 1u;
}
#endif

uint8_t touch_crypto_generate_auth_material(touch_crypto_session_t *s,
                                           const uint8_t dev_ltsk_d[32],
                                           const uint8_t nonce_gw[16],
                                           const uint8_t pub_gw_eph[33],
                                           const char *sn, uint16_t sn_len,
                                           const uint8_t pid_in[3],
                                           uint8_t nonce_dev_out[16],
                                           uint8_t pub_dev_out[33],
                                           uint8_t pub_dev_eph_out[33],
                                           uint8_t *sig_dev_out, uint8_t sig_dev_out_max,
                                           uint8_t *sig_len_out,
                                           uint8_t k_enc_out[32])
{
#if (BYD_TOUCH_MBEDTLS_ENABLE)
    int ret;
    uint32_t t_total_start = TMOS_GetSystemClock();
    uint32_t t_step_start = 0u;
    uint8_t pid[3];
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
    if(!s || !dev_ltsk_d || !nonce_gw || !pub_gw_eph || !sn || !nonce_dev_out || !pub_dev_out || !pub_dev_eph_out || !sig_dev_out || !k_enc_out)
        return 0u;
    if(sn_len == 0u || sn_len > 64u)
        return 0u;
    if(sig_dev_out_max < 8u)
        return 0u;

    if(pid_in)
        memcpy(pid, pid_in, 3u);
    else
        touch_fill_pid_default(pid);

    if(!touch_crypto_prepare_session(s))
    {
        TOUCH_CRYPTO_FAIL("prepare_session", -1);
        return 0u;
    }

    /* Nonce_DEV */
    ret = mbedtls_ctr_drbg_random(&s->ctr_drbg, nonce_dev_out, 16u);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("nonce_dev", ret);
        return 0u;
    }

    /* Ephemeral key */
    t_step_start = TMOS_GetSystemClock();
    mbedtls_ecp_keypair_free(&s->dev_eph);
    mbedtls_ecp_keypair_init(&s->dev_eph);
    ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_eph, mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("gen_dev_eph", ret);
        return 0u;
    }
    touch_crypto_log_dt("gen_dev_eph_tick", t_step_start);

    if(!s->ltsk_ready && !touch_crypto_load_device_ltsk(s, dev_ltsk_d))
        return 0u;

    memcpy(pub_dev_out, s->pub_dev_cached, sizeof(s->pub_dev_cached));

    /* Export compressed PUB_DEV_EPH (33B) */
    t_step_start = TMOS_GetSystemClock();
    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);
    ret = mbedtls_ecp_export(&s->dev_eph, &grp, NULL, &Q);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("export_pub_dev_eph", ret);
        return 0u;
    }
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_eph_out, 33u);
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    if(ret != 0 || olen != 33u)
    {
        TOUCH_CRYPTO_FAIL("write_pub_dev_eph", ret != 0 ? ret : -33);
        return 0u;
    }
    touch_crypto_log_dt("pub_dev_eph_tick", t_step_start);

    /* ECDH shared secret */
    t_step_start = TMOS_GetSystemClock();
    mbedtls_ecdh_init(&ecdh);
    mbedtls_ecp_keypair_init(&peer);
    mbedtls_ecdsa_init(&sign_ctx);

    ret = mbedtls_ecdh_setup(&ecdh, MBEDTLS_ECP_DP_SECP256R1);
    if(ret != 0)
        goto fail_mbed;
    ret = mbedtls_ecdh_get_params(&ecdh, &s->dev_eph, MBEDTLS_ECDH_OURS);
    if(ret != 0)
        goto fail_mbed;
    ret = mbedtls_ecp_group_load(&peer.MBEDTLS_PRIVATE(grp), MBEDTLS_ECP_DP_SECP256R1);
    if(ret != 0)
        goto fail_mbed;
    ret = mbedtls_ecp_point_read_binary(&peer.MBEDTLS_PRIVATE(grp), &peer.MBEDTLS_PRIVATE(Q), pub_gw_eph, 33);
    if(ret != 0)
        goto fail_mbed;
    ret = mbedtls_ecdh_get_params(&ecdh, &peer, MBEDTLS_ECDH_THEIRS);
    if(ret != 0)
        goto fail_mbed;
    ret = mbedtls_ecdh_calc_secret(&ecdh, &shared_len, shared, sizeof(shared), mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0 || shared_len < 32u)
    {
        if(ret != 0)
            TOUCH_CRYPTO_FAIL("ecdh_calc_secret", ret);
        else
            TOUCH_CRYPTO_FAIL("ecdh_calc_secret_len", (int)shared_len);
        goto fail_mbed;
    }
    touch_crypto_log_dt("ecdh_tick", t_step_start);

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
    {
        TOUCH_CRYPTO_FAIL("hkdf_md_info", -2);
        goto fail_mbed;
    }

    /* k_enc = HKDF-Expand(HKDF-Extract(salt, shared_secret), info, 32) */
    t_step_start = TMOS_GetSystemClock();
    ret = mbedtls_hkdf_extract(md_info, salt, 32, shared, 32, prk);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("hkdf_extract", ret);
        goto fail_mbed;
    }
    ret = mbedtls_hkdf_expand(md_info, prk, 32, (const unsigned char *)"veh-iot-handshake-v1", 20, k_enc_out, 32);
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("hkdf_expand", ret);
        goto fail_mbed;
    }
    touch_crypto_log_dt("hkdf_tick", t_step_start);

    /* to_sign = Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PID */
    memcpy(&to_sign[pos], nonce_gw, 16); pos = (uint16_t)(pos + 16u);
    memcpy(&to_sign[pos], nonce_dev_out, 16); pos = (uint16_t)(pos + 16u);
    memcpy(&to_sign[pos], pub_gw_eph, 33); pos = (uint16_t)(pos + 33u);
    memcpy(&to_sign[pos], pub_dev_eph_out, 33); pos = (uint16_t)(pos + 33u);
    memcpy(&to_sign[pos], sn, sn_len); pos = (uint16_t)(pos + sn_len);
    memcpy(&to_sign[pos], pid, 3); pos = (uint16_t)(pos + 3u);

    {
        mbedtls_sha256_context sha_ctx2;
        mbedtls_sha256_init(&sha_ctx2);
        (void)mbedtls_sha256_starts(&sha_ctx2, 0);
        (void)mbedtls_sha256_update(&sha_ctx2, to_sign, pos);
        (void)mbedtls_sha256_finish(&sha_ctx2, sha);
        mbedtls_sha256_free(&sha_ctx2);
    }

    /* Sign hash with device LTSK (DER signature). */
    ret = mbedtls_ecp_group_copy(&sign_ctx.MBEDTLS_PRIVATE(grp), &s->dev_ltsk.MBEDTLS_PRIVATE(grp));
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("sign.group_copy", ret);
        goto fail_mbed;
    }
    ret = mbedtls_mpi_copy(&sign_ctx.MBEDTLS_PRIVATE(d), &s->dev_ltsk.MBEDTLS_PRIVATE(d));
    if(ret != 0)
    {
        TOUCH_CRYPTO_FAIL("sign.copy_d", ret);
        goto fail_mbed;
    }
    t_step_start = TMOS_GetSystemClock();
    ret = mbedtls_ecdsa_write_signature(&sign_ctx, MBEDTLS_MD_SHA256, sha, 32,
                                        sig_dev_out, sig_dev_out_max, &sig_len,
                                        mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0 || sig_len > sig_dev_out_max || sig_len > 255u)
    {
        if(ret != 0)
            TOUCH_CRYPTO_FAIL("sign.write_signature", ret);
        else
            TOUCH_CRYPTO_FAIL("sign.sig_len", (int)sig_len);
        goto fail_mbed;
    }
    touch_crypto_log_dt("sign_tick", t_step_start);

    if(sig_len_out)
        *sig_len_out = (uint8_t)sig_len;

    TOUCH_CRYPTO_LOG("TOUCH CRYPTO TIME: total_tick=%lu (~%lums) sign_len=%u\n",
                     (unsigned long)(TMOS_GetSystemClock() - t_total_start),
                     (unsigned long)(((TMOS_GetSystemClock() - t_total_start) * 625u) / 1000u),
                     (unsigned)sig_len);

    mbedtls_ecdsa_free(&sign_ctx);
    mbedtls_ecp_keypair_free(&peer);
    mbedtls_ecdh_free(&ecdh);
    return (uint8_t)sig_len;

fail_mbed:
    mbedtls_ecdsa_free(&sign_ctx);
    mbedtls_ecp_keypair_free(&peer);
    mbedtls_ecdh_free(&ecdh);
    return 0u;
#else
    (void)s; (void)dev_ltsk_d; (void)nonce_gw; (void)pub_gw_eph; (void)sn; (void)sn_len; (void)pid_in;
    (void)nonce_dev_out; (void)pub_dev_out; (void)pub_dev_eph_out; (void)sig_dev_out; (void)sig_dev_out_max;
    (void)sig_len_out; (void)k_enc_out;
    return 0u;
#endif
}

