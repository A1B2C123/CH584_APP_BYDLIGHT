/*
 * AES-256/AES-128 block cipher + GCM + PKCS7 interface.
 *
 * 项目自实现，独立于 Enc/TinyCrypt 的 AES（那套给 BLE SM 配对用）。
 */
#ifndef AES256_H
#define AES256_H

#include <stdint.h>
#include <string.h>

#define AES256_KEY_SIZE     32
#define AES256_BLOCK_SIZE   16
#define AES256_ROUNDS       14

typedef struct {
    uint32_t rk[4 * (AES256_ROUNDS + 1)];
} AES256_CTX;

void aes256_init(AES256_CTX *ctx, const uint8_t *key);
void aes256_encrypt_block(AES256_CTX *ctx, const uint8_t in[16], uint8_t out[16]);
void aes256_cbc_encrypt(AES256_CTX *ctx, const uint8_t *iv, const uint8_t *in, uint8_t *out, uint32_t len);
void aes256_cbc_decrypt(AES256_CTX *ctx, const uint8_t *iv, const uint8_t *in, uint8_t *out, uint32_t len);
uint32_t pkcs7_pad(uint8_t *data, uint32_t data_len, uint32_t block_size);
uint32_t pkcs7_unpad(const uint8_t *data, uint32_t data_len);

/* AES-128 */
#define AES128_KEY_SIZE     16
#define AES128_BLOCK_SIZE   16
#define AES128_ROUNDS       10

typedef struct {
    uint32_t rk[4 * (AES128_ROUNDS + 1)];
} AES128_CTX;

void aes128_init(AES128_CTX *ctx, const uint8_t *key);
void aes128_encrypt_block(AES128_CTX *ctx, const uint8_t in[16], uint8_t out[16]);
uint32_t aes128_ecb_encrypt(AES128_CTX *ctx, const uint8_t *in, uint32_t in_len, uint8_t *out);
uint32_t aes128_ecb_decrypt(AES128_CTX *ctx, const uint8_t *in, uint32_t in_len, uint8_t *out);

#include "gcm.h"

#endif