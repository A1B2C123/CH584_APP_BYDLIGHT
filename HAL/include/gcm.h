#ifndef GCM_H
#define GCM_H

#include <stdint.h>

/* AES256_CTX is defined in aes256.h.
   This header is included by aes256.h at the end,
   so AES256_CTX is always available when this file is processed. */

#define GCM_IV_SIZE   12
#define GCM_TAG_SIZE  16
#define GCM_BLOCK_SIZE 16

/*
 * AES-256-GCM encrypt.
 * ctx      — initialized AES256_CTX (key already set)
 * iv       — 12-byte nonce (must be unique per message under same key)
 * aad      — additional authenticated data (may be NULL if aad_len == 0)
 * in       — plaintext
 * in_len   — plaintext length in bytes (may be 0)
 * out      — ciphertext buffer (same size as in_len)
 * tag      — 16-byte output tag
 */
void aes256_gcm_encrypt(AES256_CTX *ctx,
                         const uint8_t iv[12],
                         const uint8_t *aad, uint32_t aad_len,
                         const uint8_t *in, uint32_t in_len,
                         uint8_t *out, uint8_t tag[16]);

/*
 * AES-256-GCM decrypt + verify.
 * Returns 0 on success (tag matches), -1 on failure.
 */
int aes256_gcm_decrypt(AES256_CTX *ctx,
                        const uint8_t iv[12],
                        const uint8_t *aad, uint32_t aad_len,
                        const uint8_t *in, uint32_t in_len,
                        uint8_t *out,
                        const uint8_t tag[16]);

#endif
