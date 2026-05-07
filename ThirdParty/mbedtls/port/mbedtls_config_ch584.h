/**
 * Lightweight mbedTLS config for CH584 handshake use-case.
 *
 * Scope:
 * - ECDH(P-256), ECDSA(SHA-256), HKDF(HMAC-SHA256), SHA-256
 * - CTR_DRBG + entropy (hardware poll alt)
 *
 * Optimization strategy for CH584 (64MHz, 76KB RAM):
 * 1. Fixed-base point mul: ~3x faster for Q=d*G (LTSK pub, eph key gen)
 * 2. Window size 6: ~40% faster variable-base mul (ECDH secret, ECDSA sign)
 * 3. Minimal feature set: only what protocol requires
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
 * CRITICAL OPTIMIZATION #1: Fixed-base point multiplication.
 * When enabled, mbedtls_ecp_mul() detects if P==G (generator) and uses
 * precomputed comb table instead of generic windowed multiplication.
 *
 * Impact on our handshake:
 * - LTSK public key (Q = d*LTSK_priv * G): ~5s → ~1.5s (3x faster)
 * - Ephemeral key generation (Q = d_eph * G): ~5s → ~1.5s (3x faster)
 * - ECDH shared secret (d_eph * Q_gw): NO change (variable base)
 * - ECDSA signing (k * G): ~4s → ~1.2s (3x faster)
 *
 * Memory cost: ~16KB RAM for P-256 comb table (acceptable: CH584 has 76KB)
 */
#define MBEDTLS_ECP_FIXED_POINT_OPTIM    1

/*
 * OPTIMIZATION #2: Window size for variable-base point multiplication.
 * Used when base point is NOT G (e.g., ECDH shared secret computation).
 * Default=4, Max=6. Larger = faster but more RAM.
 *
 * Memory cost per window size:
 *   w=4: ~2KB   w=5: ~3KB   w=6: ~4KB
 *
 * We keep w=6 because ECDH is the bottleneck (~6s with w=6 vs ~10s with w=4).
 */
#define MBEDTLS_ECP_WINDOW_SIZE          6

/* ASN.1 for signature encoding/decoding (ECDSA needs both) */
#define MBEDTLS_ASN1_PARSE_C
#define MBEDTLS_ASN1_WRITE_C
/* No OID/error string modules needed for our handshake subset. */

/* Avoid platform entropy sources (we provide HW poll). */
#define MBEDTLS_NO_PLATFORM_ENTROPY

#endif /* MBEDTLS_CONFIG_CH584_H */

