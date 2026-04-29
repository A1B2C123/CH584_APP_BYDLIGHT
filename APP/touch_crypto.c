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
    if(!touch_crypto_prepare_session(s))
        return 0u;

    mbedtls_ecp_keypair_free(&s->dev_ltsk);
    mbedtls_ecp_keypair_init(&s->dev_ltsk);

    if(mbedtls_ecp_read_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_ltsk, dev_ltsk_d, 32) != 0)
        return 0u;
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
        return 0u;

    /* Nonce_DEV */
    if(mbedtls_ctr_drbg_random(&s->ctr_drbg, nonce_dev_out, 16u) != 0)
        return 0u;

    /* Ephemeral key */
    ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, &s->dev_eph, mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0)
        return 0u;
    if(!touch_crypto_load_device_ltsk(s, dev_ltsk_d))
        return 0u;

    /* Export compressed PUB_DEV_EPH (33B) */
    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);
    if(mbedtls_ecp_export(&s->dev_eph, &grp, NULL, &Q) != 0)
        return 0u;
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_eph_out, 33u);
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    if(ret != 0 || olen != 33u)
        return 0u;

    /* Export compressed PUB_DEV (33B) */
    mbedtls_ecp_group_init(&grp);
    mbedtls_ecp_point_init(&Q);
    if(mbedtls_ecp_export(&s->dev_ltsk, &grp, NULL, &Q) != 0)
        return 0u;
    ret = mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_COMPRESSED, &olen, pub_dev_out, 33u);
    mbedtls_ecp_point_free(&Q);
    mbedtls_ecp_group_free(&grp);
    if(ret != 0 || olen != 33u)
        return 0u;

    /* ECDH shared secret */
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
        goto fail_mbed;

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

    /* k_enc = HKDF-Expand(HKDF-Extract(salt, shared_secret), info, 32) */
    if(mbedtls_hkdf_extract(md_info, salt, 32, shared, 32, prk) != 0)
        goto fail_mbed;
    if(mbedtls_hkdf_expand(md_info, prk, 32, (const unsigned char *)"hello-font-handshake-v1", 21, k_enc_out, 32) != 0)
        goto fail_mbed;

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
        goto fail_mbed;
    ret = mbedtls_mpi_copy(&sign_ctx.MBEDTLS_PRIVATE(d), &s->dev_ltsk.MBEDTLS_PRIVATE(d));
    if(ret != 0)
        goto fail_mbed;
    ret = mbedtls_ecdsa_write_signature(&sign_ctx, MBEDTLS_MD_SHA256, sha, 32,
                                        sig_dev_out, sig_dev_out_max, &sig_len,
                                        mbedtls_ctr_drbg_random, &s->ctr_drbg);
    if(ret != 0 || sig_len > sig_dev_out_max || sig_len > 255u)
        goto fail_mbed;

    if(sig_len_out)
        *sig_len_out = (uint8_t)sig_len;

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

