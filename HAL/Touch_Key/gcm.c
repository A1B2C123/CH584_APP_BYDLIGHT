/*
 * AES-256-GCM authenticated encryption (NIST SP 800-38D).
 *
 * 基于 aes256.c 的 AES-256 block encrypt 实现 GCM 模式，
 * 用于触摸事件加密（IV 12B + TAG 16B + CIPHER）。
 */
#include "aes256.h"

/*
 * GF(2^128) carry-less multiplication, NIST SP 800-38D Section 6.3.
 * x, y are 16-byte big-endian inputs. Result stored in z (16 bytes).
 */
static void gcm_gf128_mul(const uint8_t x[16], const uint8_t y[16], uint8_t z[16])
{
    uint8_t v[16];
    uint8_t z_local[16];
    int i, j;

    memset(z_local, 0, 16);
    memcpy(v, y, 16);

    for (i = 0; i < 16; i++) {
        for (j = 7; j >= 0; j--) {
            if ((x[i] >> j) & 1) {
                z_local[0] ^= v[0]; z_local[1] ^= v[1];
                z_local[2] ^= v[2]; z_local[3] ^= v[3];
                z_local[4] ^= v[4]; z_local[5] ^= v[5];
                z_local[6] ^= v[6]; z_local[7] ^= v[7];
                z_local[8] ^= v[8]; z_local[9] ^= v[9];
                z_local[10] ^= v[10]; z_local[11] ^= v[11];
                z_local[12] ^= v[12]; z_local[13] ^= v[13];
                z_local[14] ^= v[14]; z_local[15] ^= v[15];
            }
            /* v >>= 1 with polynomial reduction */
            {
                uint8_t carry = v[15] & 1;
                uint8_t prev_b0, cur_b0;
                prev_b0 = v[0] & 1; v[0] >>= 1;
                cur_b0 = v[1] & 1; v[1] = ((v[1] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[2] & 1; v[2] = ((v[2] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[3] & 1; v[3] = ((v[3] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[4] & 1; v[4] = ((v[4] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[5] & 1; v[5] = ((v[5] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[6] & 1; v[6] = ((v[6] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[7] & 1; v[7] = ((v[7] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[8] & 1; v[8] = ((v[8] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[9] & 1; v[9] = ((v[9] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[10] & 1; v[10] = ((v[10] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[11] & 1; v[11] = ((v[11] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[12] & 1; v[12] = ((v[12] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[13] & 1; v[13] = ((v[13] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                cur_b0 = v[14] & 1; v[14] = ((v[14] >> 1) | (prev_b0 << 7)); prev_b0 = cur_b0;
                v[15] = (v[15] >> 1) | (prev_b0 << 7);
                if (carry) v[0] ^= 0xE1;
            }
        }
    }
    memcpy(z, z_local, 16);
}

/*
 * GHASH(H, X) where X = X_1 || X_2 || ... || X_m, each 16 bytes.
 * H is the hash subkey = AES(K, 0^128).
 */
static void gcm_ghash(const uint8_t h[16], const uint8_t *x, uint32_t x_len, uint8_t out[16])
{
    uint8_t y[16];
    uint32_t i;

    memset(y, 0, 16);
    for (i = 0; i + 16 <= x_len; i += 16) {
        y[0] ^= x[i];      y[1] ^= x[i+1];  y[2] ^= x[i+2];  y[3] ^= x[i+3];
        y[4] ^= x[i+4];    y[5] ^= x[i+5];  y[6] ^= x[i+6];  y[7] ^= x[i+7];
        y[8] ^= x[i+8];    y[9] ^= x[i+9];  y[10] ^= x[i+10]; y[11] ^= x[i+11];
        y[12] ^= x[i+12];  y[13] ^= x[i+13]; y[14] ^= x[i+14]; y[15] ^= x[i+15];
        gcm_gf128_mul(y, h, y);
    }
    /* handle partial block (not needed for this project but included for completeness) */
    if (i < x_len) {
        uint8_t last[16];
        uint32_t rem = x_len - i;
        memset(last, 0, 16);
        memcpy(last, x + i, rem);
        y[0] ^= last[0]; y[1] ^= last[1]; y[2] ^= last[2]; y[3] ^= last[3];
        y[4] ^= last[4]; y[5] ^= last[5]; y[6] ^= last[6]; y[7] ^= last[7];
        y[8] ^= last[8]; y[9] ^= last[9]; y[10] ^= last[10]; y[11] ^= last[11];
        y[12] ^= last[12]; y[13] ^= last[13]; y[14] ^= last[14]; y[15] ^= last[15];
        gcm_gf128_mul(y, h, y);
    }
    memcpy(out, y, 16);
}

/* Increment the 32-bit counter in the last 4 bytes of a 16-byte block. */
static void gcm_inc32(uint8_t ctr[16])
{
    uint32_t c = ((uint32_t)ctr[12] << 24) | ((uint32_t)ctr[13] << 16) |
                 ((uint32_t)ctr[14] << 8)  |  (uint32_t)ctr[15];
    c++;
    ctr[12] = (uint8_t)(c >> 24);
    ctr[13] = (uint8_t)(c >> 16);
    ctr[14] = (uint8_t)(c >> 8);
    ctr[15] = (uint8_t)(c);
}

/*
 * GCTR: AES-256 counter mode.
 * cb    — 16-byte initial counter block
 * in    — input data
 * len   — input length in bytes
 * out   — output buffer (same size as len)
 */
static void gcm_gctr(AES256_CTX *ctx, const uint8_t cb[16],
                      const uint8_t *in, uint32_t len, uint8_t *out)
{
    uint8_t ctr[16], ecb[16];
    uint32_t i, j;

    memcpy(ctr, cb, 16);
    for (i = 0; i + 16 <= len; i += 16) {
        aes256_encrypt_block(ctx, ctr, ecb);
        for (j = 0; j < 16; j++) out[i + j] = in[i + j] ^ ecb[j];
        gcm_inc32(ctr);
    }
    /* partial block */
    if (i < len) {
        uint32_t rem = len - i;
        aes256_encrypt_block(ctx, ctr, ecb);
        for (j = 0; j < rem; j++) out[i + j] = in[i + j] ^ ecb[j];
    }
}

void aes256_gcm_encrypt(AES256_CTX *ctx,
                         const uint8_t iv[12],
                         const uint8_t *aad, uint32_t aad_len,
                         const uint8_t *in, uint32_t in_len,
                         uint8_t *out, uint8_t tag[16])
{
    uint8_t h[16];      /* hash subkey */
    uint8_t j0[16];     /* initial counter block */
    uint8_t s[16];      /* GHASH output */
    uint8_t len_buf[16]; /* AAD || CIPHER len block */

    /* H = AES(K, 0^128) */
    {
        uint8_t zero[16] = {0};
        aes256_encrypt_block(ctx, zero, h);
    }

    /* J0 = IV || 0^31 || 1 (for 96-bit IV) */
    memcpy(j0, iv, 12);
    j0[12] = 0; j0[13] = 0; j0[14] = 0; j0[15] = 1;

    /* Encrypt: C = GCTR(K, J0+1, P) */
    {
        uint8_t j0_inc[16];
        memcpy(j0_inc, j0, 16);
        gcm_inc32(j0_inc);
        gcm_gctr(ctx, j0_inc, in, in_len, out);
    }

    /* GHASH over AAD || C || len(AAD) || len(C) */
    {
        uint8_t block[16];

        /* GHASH(AAD blocks) */
        memset(s, 0, 16);
        {
            uint32_t i;
            for (i = 0; i + 16 <= aad_len; i += 16) {
                s[0] ^= aad[i];     s[1] ^= aad[i+1];  s[2] ^= aad[i+2];  s[3] ^= aad[i+3];
                s[4] ^= aad[i+4];   s[5] ^= aad[i+5];  s[6] ^= aad[i+6];  s[7] ^= aad[i+7];
                s[8] ^= aad[i+8];   s[9] ^= aad[i+9];  s[10] ^= aad[i+10]; s[11] ^= aad[i+11];
                s[12] ^= aad[i+12]; s[13] ^= aad[i+13]; s[14] ^= aad[i+14]; s[15] ^= aad[i+15];
                gcm_gf128_mul(s, h, s);
            }
            if (i < aad_len) {
                memset(block, 0, 16);
                memcpy(block, aad + i, aad_len - i);
                s[0] ^= block[0]; s[1] ^= block[1]; s[2] ^= block[2]; s[3] ^= block[3];
                s[4] ^= block[4]; s[5] ^= block[5]; s[6] ^= block[6]; s[7] ^= block[7];
                s[8] ^= block[8]; s[9] ^= block[9]; s[10] ^= block[10]; s[11] ^= block[11];
                s[12] ^= block[12]; s[13] ^= block[13]; s[14] ^= block[14]; s[15] ^= block[15];
                gcm_gf128_mul(s, h, s);
            }
        }

        /* GHASH(ciphertext blocks) */
        {
            uint32_t i;
            for (i = 0; i + 16 <= in_len; i += 16) {
                s[0] ^= out[i];     s[1] ^= out[i+1];  s[2] ^= out[i+2];  s[3] ^= out[i+3];
                s[4] ^= out[i+4];   s[5] ^= out[i+5];  s[6] ^= out[i+6];  s[7] ^= out[i+7];
                s[8] ^= out[i+8];   s[9] ^= out[i+9];  s[10] ^= out[i+10]; s[11] ^= out[i+11];
                s[12] ^= out[i+12]; s[13] ^= out[i+13]; s[14] ^= out[i+14]; s[15] ^= out[i+15];
                gcm_gf128_mul(s, h, s);
            }
            if (i < in_len) {
                uint32_t rem = in_len - i;
                memset(block, 0, 16);
                memcpy(block, out + i, rem);
                s[0] ^= block[0]; s[1] ^= block[1]; s[2] ^= block[2]; s[3] ^= block[3];
                s[4] ^= block[4]; s[5] ^= block[5]; s[6] ^= block[6]; s[7] ^= block[7];
                s[8] ^= block[8]; s[9] ^= block[9]; s[10] ^= block[10]; s[11] ^= block[11];
                s[12] ^= block[12]; s[13] ^= block[13]; s[14] ^= block[14]; s[15] ^= block[15];
                gcm_gf128_mul(s, h, s);
            }
        }

        /* GHASH(length block: len(AAD)*8 || len(C)*8, each 64-bit big-endian) */
        {
            uint64_t aad_bits = (uint64_t)aad_len * 8;
            uint64_t ct_bits  = (uint64_t)in_len * 8;
            len_buf[0] = (uint8_t)(aad_bits >> 56); len_buf[1] = (uint8_t)(aad_bits >> 48);
            len_buf[2] = (uint8_t)(aad_bits >> 40); len_buf[3] = (uint8_t)(aad_bits >> 32);
            len_buf[4] = (uint8_t)(aad_bits >> 24); len_buf[5] = (uint8_t)(aad_bits >> 16);
            len_buf[6] = (uint8_t)(aad_bits >> 8);  len_buf[7] = (uint8_t)(aad_bits);
            len_buf[8]  = (uint8_t)(ct_bits >> 56);  len_buf[9]  = (uint8_t)(ct_bits >> 48);
            len_buf[10] = (uint8_t)(ct_bits >> 40);  len_buf[11] = (uint8_t)(ct_bits >> 32);
            len_buf[12] = (uint8_t)(ct_bits >> 24);  len_buf[13] = (uint8_t)(ct_bits >> 16);
            len_buf[14] = (uint8_t)(ct_bits >> 8);   len_buf[15] = (uint8_t)(ct_bits);
            s[0] ^= len_buf[0]; s[1] ^= len_buf[1]; s[2] ^= len_buf[2]; s[3] ^= len_buf[3];
            s[4] ^= len_buf[4]; s[5] ^= len_buf[5]; s[6] ^= len_buf[6]; s[7] ^= len_buf[7];
            s[8] ^= len_buf[8]; s[9] ^= len_buf[9]; s[10] ^= len_buf[10]; s[11] ^= len_buf[11];
            s[12] ^= len_buf[12]; s[13] ^= len_buf[13]; s[14] ^= len_buf[14]; s[15] ^= len_buf[15];
            gcm_gf128_mul(s, h, s);
        }
    }

    /* Tag = GCTR(K, J0, S) */
    gcm_gctr(ctx, j0, s, 16, tag);
}

int aes256_gcm_decrypt(AES256_CTX *ctx,
                        const uint8_t iv[12],
                        const uint8_t *aad, uint32_t aad_len,
                        const uint8_t *in, uint32_t in_len,
                        uint8_t *out,
                        const uint8_t tag[16])
{
    uint8_t h[16];
    uint8_t j0[16];
    uint8_t s[16];
    uint8_t computed_tag[16];
    uint8_t len_buf[16];

    /* H = AES(K, 0^128) */
    {
        uint8_t zero[16] = {0};
        aes256_encrypt_block(ctx, zero, h);
    }

    /* J0 = IV || 0^31 || 1 */
    memcpy(j0, iv, 12);
    j0[12] = 0; j0[13] = 0; j0[14] = 0; j0[15] = 1;

    /* GHASH over AAD || ciphertext || len block */
    memset(s, 0, 16);
    {
        uint8_t block[16];
        uint32_t i;

        /* AAD */
        for (i = 0; i + 16 <= aad_len; i += 16) {
            s[0] ^= aad[i];     s[1] ^= aad[i+1];  s[2] ^= aad[i+2];  s[3] ^= aad[i+3];
            s[4] ^= aad[i+4];   s[5] ^= aad[i+5];  s[6] ^= aad[i+6];  s[7] ^= aad[i+7];
            s[8] ^= aad[i+8];   s[9] ^= aad[i+9];  s[10] ^= aad[i+10]; s[11] ^= aad[i+11];
            s[12] ^= aad[i+12]; s[13] ^= aad[i+13]; s[14] ^= aad[i+14]; s[15] ^= aad[i+15];
            gcm_gf128_mul(s, h, s);
        }
        if (i < aad_len) {
            memset(block, 0, 16);
            memcpy(block, aad + i, aad_len - i);
            s[0] ^= block[0]; s[1] ^= block[1]; s[2] ^= block[2]; s[3] ^= block[3];
            s[4] ^= block[4]; s[5] ^= block[5]; s[6] ^= block[6]; s[7] ^= block[7];
            s[8] ^= block[8]; s[9] ^= block[9]; s[10] ^= block[10]; s[11] ^= block[11];
            s[12] ^= block[12]; s[13] ^= block[13]; s[14] ^= block[14]; s[15] ^= block[15];
            gcm_gf128_mul(s, h, s);
        }

        /* ciphertext */
        for (i = 0; i + 16 <= in_len; i += 16) {
            s[0] ^= in[i];     s[1] ^= in[i+1];  s[2] ^= in[i+2];  s[3] ^= in[i+3];
            s[4] ^= in[i+4];   s[5] ^= in[i+5];  s[6] ^= in[i+6];  s[7] ^= in[i+7];
            s[8] ^= in[i+8];   s[9] ^= in[i+9];  s[10] ^= in[i+10]; s[11] ^= in[i+11];
            s[12] ^= in[i+12]; s[13] ^= in[i+13]; s[14] ^= in[i+14]; s[15] ^= in[i+15];
            gcm_gf128_mul(s, h, s);
        }
        if (i < in_len) {
            uint32_t rem = in_len - i;
            memset(block, 0, 16);
            memcpy(block, in + i, rem);
            s[0] ^= block[0]; s[1] ^= block[1]; s[2] ^= block[2]; s[3] ^= block[3];
            s[4] ^= block[4]; s[5] ^= block[5]; s[6] ^= block[6]; s[7] ^= block[7];
            s[8] ^= block[8]; s[9] ^= block[9]; s[10] ^= block[10]; s[11] ^= block[11];
            s[12] ^= block[12]; s[13] ^= block[13]; s[14] ^= block[14]; s[15] ^= block[15];
            gcm_gf128_mul(s, h, s);
        }

        /* length block */
        {
            uint64_t aad_bits = (uint64_t)aad_len * 8;
            uint64_t ct_bits  = (uint64_t)in_len * 8;
            len_buf[0] = (uint8_t)(aad_bits >> 56); len_buf[1] = (uint8_t)(aad_bits >> 48);
            len_buf[2] = (uint8_t)(aad_bits >> 40); len_buf[3] = (uint8_t)(aad_bits >> 32);
            len_buf[4] = (uint8_t)(aad_bits >> 24); len_buf[5] = (uint8_t)(aad_bits >> 16);
            len_buf[6] = (uint8_t)(aad_bits >> 8);  len_buf[7] = (uint8_t)(aad_bits);
            len_buf[8]  = (uint8_t)(ct_bits >> 56);  len_buf[9]  = (uint8_t)(ct_bits >> 48);
            len_buf[10] = (uint8_t)(ct_bits >> 40);  len_buf[11] = (uint8_t)(ct_bits >> 32);
            len_buf[12] = (uint8_t)(ct_bits >> 24);  len_buf[13] = (uint8_t)(ct_bits >> 16);
            len_buf[14] = (uint8_t)(ct_bits >> 8);   len_buf[15] = (uint8_t)(ct_bits);
            s[0] ^= len_buf[0]; s[1] ^= len_buf[1]; s[2] ^= len_buf[2]; s[3] ^= len_buf[3];
            s[4] ^= len_buf[4]; s[5] ^= len_buf[5]; s[6] ^= len_buf[6]; s[7] ^= len_buf[7];
            s[8] ^= len_buf[8]; s[9] ^= len_buf[9]; s[10] ^= len_buf[10]; s[11] ^= len_buf[11];
            s[12] ^= len_buf[12]; s[13] ^= len_buf[13]; s[14] ^= len_buf[14]; s[15] ^= len_buf[15];
            gcm_gf128_mul(s, h, s);
        }
    }

    /* Compute expected tag = GCTR(K, J0, S) */
    gcm_gctr(ctx, j0, s, 16, computed_tag);

    /* Constant-time tag comparison */
    {
        uint8_t diff = 0;
        int i;
        for (i = 0; i < 16; i++) diff |= tag[i] ^ computed_tag[i];
        if (diff != 0) return -1;
    }

    /* Decrypt: P = GCTR(K, J0+1, C) */
    {
        uint8_t j0_inc[16];
        memcpy(j0_inc, j0, 16);
        gcm_inc32(j0_inc);
        gcm_gctr(ctx, j0_inc, in, in_len, out);
    }

    return 0;
}
