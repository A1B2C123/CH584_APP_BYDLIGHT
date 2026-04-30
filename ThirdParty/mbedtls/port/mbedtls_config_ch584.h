/**
 * Minimal mbedTLS config for CH584 handshake use-case.
 *
 * Scope:
 * - ECDH(P-256), ECDSA(SHA-256), HKDF(HMAC-SHA256), SHA-256
 * - CTR_DRBG + entropy (hardware poll alt)
 *
 * This is intentionally minimal to keep code size down.
 */
#ifndef MBEDTLS_CONFIG_CH584_H
#define MBEDTLS_CONFIG_CH584_H

/* Platform layer: use libc/newlib-nano defaults (no platform.c required). */

/* Provide a hardware entropy poll implementation in APP/mbedtls_port.c */
#define MBEDTLS_ENTROPY_C
#define MBEDTLS_ENTROPY_HARDWARE_ALT

/* DRBG */
#define MBEDTLS_CTR_DRBG_C

/* Hash / HMAC / KDF */
#define MBEDTLS_SHA256_C
#define MBEDTLS_MD_C
#define MBEDTLS_HKDF_C

/* Block cipher required by CTR_DRBG */
#define MBEDTLS_AES_C

/* ECC + signing */
#define MBEDTLS_BIGNUM_C
#define MBEDTLS_ECP_C
#define MBEDTLS_ECDH_C
#define MBEDTLS_ECDSA_C
#define MBEDTLS_ECP_DP_SECP256R1_ENABLED

/*
 * Performance optimization: increase ECP window size for faster point multiplication.
 * Default is 4; increasing to 6 gives ~30-50% speedup on P-256 operations.
 * Memory cost: ~2-4KB additional RAM for precomputation tables (CH584 has 76KB).
 * This significantly reduces ECDH (~15s→~8-10s) and ECDSA (~6s→~3-4s) time.
 */
#define MBEDTLS_ECP_WINDOW_SIZE    6

/* ASN.1 for signature encoding/decoding (ECDSA needs both) */
#define MBEDTLS_ASN1_PARSE_C
#define MBEDTLS_ASN1_WRITE_C
/* No OID/error string modules needed for our handshake subset. */

/* Avoid platform entropy sources (we provide HW poll). */
#define MBEDTLS_NO_PLATFORM_ENTROPY

#endif /* MBEDTLS_CONFIG_CH584_H */

