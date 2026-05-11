/*
 * Touch security handshake protocol helpers (TLV payloads & opcodes).
 *
 * This module only builds/parses handshake payloads/frames.
 * Actual transport (EVENT_Char3Notify) remains in peripheral.c.
 *
 * 宏保护说明：
 * - 当 BYD_TOUCH_CRYPTO_ENABLE=0 时，整个加密协议模块不编译
 * - 节省Flash空间并避免不必要的依赖
 */
#ifndef TOUCH_SECURITY_PROTO_H
#define TOUCH_SECURITY_PROTO_H

#include <stdint.h>
#include "CONFIG.h"

#if (BYD_TOUCH_CRYPTO_ENABLE)

/* Flags (same meaning as spec examples). */
#define TOUCH_FLAG_ACK_REQ                 0x80u
#define TOUCH_FLAG_ENC                     0x40u
#define TOUCH_FLAG_ERR                     0x20u

/* Opcodes */
#define TOUCH_OP_QUERY_CAP                 0x2000u
#define TOUCH_OP_GW_INIT_CHL               0x2001u
#define TOUCH_OP_DEV_AUTH_RESP             0x2002u
#define TOUCH_OP_AUTH_RESULT               0x2006u
#define TOUCH_OP_DEV_OP_PUSH               0x2010u
#define TOUCH_OP_ERROR                     0x20FFu

/* TLV types - per protocol specification v1.0 (A/0, 2025/11/17)
 *
 * GW_INIT_CHL (0x2001) frame TLVs:
 *   0x01 - Nonce_GW (16B)
 *   0x0D - PUB_GW_EPH (33B compressed / 65B uncompressed)
 *   0x0F - Suites (1B, optional)
 *
 * DEV_AUTH_RESP (0x2002) frame TLVs:
 *   0x02 - Nonce_DEV (16B)
 *   0x03 - SN (variable, ASCII string)
 *   0x04 - PID (3B, product ID)
 *   0x06 - PUB_DEV_EPH (65B, device ephemeral public key, uncompressed: 0x04+X+Y)
 *   0x07 - SIG_DEV (≤80B, ECDSA signature, ASN.1 DER)
 *
 * Deprecated (no longer sent):
 *   0x05 - PUB_DEV (33B, device long-term public key, compressed) — DEPRECATED
 */
#define TOUCH_TLV_NONCE_GW                 0x01u
#define TOUCH_TLV_NONCE_DEV                0x02u
#define TOUCH_TLV_SN                       0x03u
#define TOUCH_TLV_PID                      0x04u
#define TOUCH_TLV_PUB_DEV                  0x05u
#define TOUCH_TLV_PUB_DEV_EPH              0x06u
#define TOUCH_TLV_SIG_DEV                  0x07u
#define TOUCH_TLV_AUTH_RESULT              0x10u
#define TOUCH_TLV_SUITES                   0x0Fu
#define TOUCH_TLV_PUB_GW_EPH               0x0Du
#define TOUCH_TLV_VEHICLE_ID               0x0Eu  /* 车辆识别信息 (GW_INIT_CHL可选字段) */
#define TOUCH_TLV_IV                       0x23u
#define TOUCH_TLV_TAG                      0x24u
#define TOUCH_TLV_CIPHER                   0x25u

/* Error codes (T=0x02 CRYPTO_ERROR, per protocol spec v1.0)
 *
 * 加密协议专用错误码 (T=0x02):
 *   0x01 - SIGNATURE_VERIFY_FAIL (签名验证失败)
 *   0x02 - SUITE_NOT_SUPPORTED  (加密套件暂不支持)
 *   0x03 - PUBKEY_FORMAT_ERROR   (公钥格式错误)   [协议规范值]
 *   0x04 - DEVICE_NOT_REGISTERED (设备未注册)     [协议规范值]
 *   0x05 - HANDSHAKE_INCOMPLETE (握手未完成)     [协议规范值]
 *   0xFF - UNKNOWN_ERROR       (未知错误)
 *
 * 通用错误码（T=0x01, 语音/TTS用）：
 *   0x00 - NULL
 *   0x01 - EXECUTE_SUCCESS
 *   0x02 - EXECUTE_FAIL
 *   0x03 - INSTRUCTION_REPEAT
 *   0x04 - LOW_BATTERY
 *   0x05 - UNSUPPORTED
 *   0x06 - CONDITION_NOT_MET
 *   0x07 - INVALID_PARAM
 *   0x08 - DEVICE_ABNORMAL
 */
#define TOUCH_CRYPTO_ERR_NULL                     0x00u
#define TOUCH_CRYPTO_ERR_SUCCESS                  0x01u
#define TOUCH_CRYPTO_ERR_EXECUTE_FAIL             0x02u
#define TOUCH_CRYPTO_ERR_INSTRUCTION_REPEAT       0x03u
#define TOUCH_CRYPTO_ERR_LOW_BATTERY              0x04u
#define TOUCH_CRYPTO_ERR_UNSUPPORTED              0x05u
#define TOUCH_CRYPTO_ERR_CONDITION_NOT_MET        0x06u
#define TOUCH_CRYPTO_ERR_INVALID_PARAM            0x07u
#define TOUCH_CRYPTO_ERR_DEVICE_ABNORMAL          0x08u

/* 加密协议专用错误码（T=0x02）：与旧版协议 ble+通用加密部分协议++ 保持一致 */
#define TOUCH_CRYPTO_ERR_SIGNATURE_VERIFY_FAIL    0x01u
#define TOUCH_CRYPTO_ERR_SUITE_NOT_SUPPORTED      0x02u
#define TOUCH_CRYPTO_ERR_PUBKEY_FORMAT_ERROR      0x03u  /* 协议规范: 0x03 */
#define TOUCH_CRYPTO_ERR_DEVICE_NOT_REGISTERED    0x04u  /* 协议规范: 0x04 */
#define TOUCH_CRYPTO_ERR_HANDSHAKE_INCOMPLETE     0x05u  /* 协议规范: 0x05 */
#define TOUCH_CRYPTO_ERR_UNKNOWN                  0xFFu

/* Build an ERROR(0x20FF) frame. Returns frame length or 0. */
uint16_t touch_sec_build_error_frame(uint8_t *out, uint16_t out_max, uint8_t seq, uint8_t err_code);

/* Build a DEV_CAP_RESP for GW_QUERY_CAP. Returns frame length or 0. */
uint16_t touch_sec_build_dev_cap_resp_frame(uint8_t *out, uint16_t out_max, uint8_t seq, uint8_t suite);

/* Build a DEV_AUTH_RESP frame. Returns frame length or 0. */
uint16_t touch_sec_build_dev_auth_resp_frame(uint8_t *out, uint16_t out_max,
                                             uint8_t seq,
                                             const uint8_t nonce_dev[16],
                                             const char *sn, uint16_t sn_len,
                                             const uint8_t pid[3],
                                             const uint8_t pub_dev[33],
                                             const uint8_t pub_dev_eph[65],
                                             const uint8_t *sig_dev, uint8_t sig_len);

/* Parse GW_INIT_CHL payload: extract Nonce_GW and PUB_GW_EPH and (optional) Suites.
 * pub_len_out (may be NULL): receives actual PUB_GW_EPH TLV length (33 or 65).
 * Returns:
 * - 1 on success
 * - 0 on format error
 * - 2 if suite mismatch (suite_out valid when suite_present=1)
 */
uint8_t touch_sec_parse_gw_init_payload(const uint8_t *payload, uint16_t payload_len,
                                        uint8_t expected_suite,
                                        uint8_t nonce_gw_out[16],
                                        uint8_t pub_gw_eph_out[65],
                                        uint8_t *pub_len_out,
                                        uint8_t *suite_present,
                                        uint8_t *suite_out);

/* Build AUTH_RESULT ACK response frame (for Flags=0x80 ACK request).
 * Payload: T=0x10, L=1, V=0x01 (confirm received)
 * Opcode: TOUCH_OP_AUTH_RESULT (0x2006)
 * Returns frame length or 0 on error.
 */
uint16_t touch_build_auth_ack_frame(uint8_t *out, uint16_t out_max, uint8_t seq);

#endif /* BYD_TOUCH_CRYPTO_ENABLE */

#endif /* TOUCH_SECURITY_PROTO_H */
