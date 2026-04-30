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
static uint8_t touch_crypto_load_device_ltsk(touch_crypto_session_t *s, const uint8_t dev_ltsk_d[32])
{
    int ret;
    PRINT("CRYPTO LOAD_LTSK: entry (will recompute Q=d*G after read_key)\n");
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
    PRINT("CRYPTO LOAD_LTSK: read_key ok, now calling ecp_mul to recompute Q...\n");

    /*
     * Some builds may leave Q at infinity after read_key(raw d).
     * Recompute Q = d * G explicitly to ensure PUB_DEV export is valid.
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

    if(mbedtls_ecp_is_zero(&s->dev_ltsk.MBEDTLS_PRIVATE(Q)) == 1)
    {
        PRINT("CRYPTO AUTH: load ltsk invalid Q(infinity) - KEY MAY BE INVALID!\n");
        return 0u;
    }

    PRINT("CRYPTO AUTH: load ltsk Q recomputed ok (valid public key)\n");
    return 1u;
}
#endif

__attribute__((section(".highcode")))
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
    PRINT("CRYPTO AUTH: entry sn_len=%u sig_max=%u\n", (unsigned)sn_len, (unsigned)sig_dev_out_max);
    if(!s || !dev_ltsk_d || !nonce_gw || !pub_gw_eph || !sn || !nonce_dev_out || !pub_dev_out || !pub_dev_eph_out || !sig_dev_out || !k_enc_out)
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

    if(pid_in)
        memcpy(pid, pid_in, 3u);
    else
        touch_fill_pid_default(pid);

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

    /* Ephemeral key */
    ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_eph, mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
    {
        PRINT("CRYPTO AUTH: FAIL eph gen_key ret=%d\n", ret);
        return 0u;
    }
    PRINT("CRYPTO AUTH: ephemeral key generated ok\n");
    
    if(!touch_crypto_load_device_ltsk(s, dev_ltsk_d))
    {
        PRINT("CRYPTO AUTH: FAIL load_device_ltsk\n");
        return 0u;
    }
    PRINT("CRYPTO AUTH: device ltsk loaded ok\n");

    /* Export compressed PUB_DEV_EPH (33B) */
    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);
    if(mbedtls_ecp_export(&s->dev_eph, &grp, NULL, &Q) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL export eph\n");
        return 0u;
    }
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_eph_out, 33u);
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    if(ret != 0 || olen != 33u)
    {
        PRINT("CRYPTO AUTH: FAIL write_pub_dev_eph ret=%d olen=%u\n", ret, (unsigned)olen);
        return 0u;
    }
    PRINT("CRYPTO AUTH: pub_dev_eph exported ok (%u bytes)\n", (unsigned)olen);

    /* Export compressed PUB_DEV (33B) */
    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);
    if(mbedtls_ecp_export(&s->dev_ltsk, &grp, NULL, &Q) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL export ltsk\n");
        return 0u;
    }
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_out, 33u);
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    if(ret != 0 || olen != 33u)
    {
        PRINT("CRYPTO AUTH: FAIL write_pub_dev ret=%d olen=%u\n", ret, (unsigned)olen);
        return 0u;
    }
    PRINT("CRYPTO AUTH: pub_dev exported ok (%u bytes)\n", (unsigned)olen);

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
    ret = mbedtls_ecp_point_read_binary(&peer.MBEDTLS_PRIVATE(grp), &peer.MBEDTLS_PRIVATE(Q), pub_gw_eph, 33);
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
    ret = mbedtls_ecdh_calc_secret(&ecdh, &shared_len, shared, sizeof(shared), mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0 || shared_len < 32u)
    {
        PRINT("CRYPTO AUTH: FAIL ecdh_calc_secret ret=%d shared_len=%u\n", ret, (unsigned)shared_len);
        goto fail_mbed;
    }
    PRINT("CRYPTO AUTH: ECDH shared secret ok (%u bytes)\n", (unsigned)shared_len);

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

    /* k_enc = HKDF-Expand(HKDF-Extract(salt, shared_secret), info, 16) [协议规定16B AES-GCM密钥] */
    if(mbedtls_hkdf_extract(md_info, salt, 32, shared, 32, prk) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL hkdf_extract\n");
        goto fail_mbed;
    }
    if(mbedtls_hkdf_expand(md_info, prk, 32, (const unsigned char *)"hello-font-handshake-v1", 21, k_enc_out, 16) != 0)
    {
        PRINT("CRYPTO AUTH: FAIL hkdf_expand\n");
        goto fail_mbed;
    }
    PRINT("CRYPTO AUTH: HKDF k_enc generated ok (16 bytes)\n");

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
    PRINT("CRYPTO AUTH: preparing ECDSA sign...\n");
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
    PRINT("CRYPTO AUTH: calling mbedtls_ecdsa_write_signature...\n");
    ret = mbedtls_ecdsa_write_signature(&sign_ctx, MBEDTLS_MD_SHA256, sha, 32,
                                        sig_dev_out, sig_dev_out_max, &sig_len,
                                        mbedtls_ctr_drbg_random, &s->ctr_drbg);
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

fail_mbed:
    PRINT("CRYPTO AUTH: FAIL (cleaning up)\n");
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

