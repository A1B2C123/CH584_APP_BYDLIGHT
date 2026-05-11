/*
 * Touch security handshake protocol helpers (TLV payloads & frames).
 *
 * 宏保护说明：
 * - BYD_TOUCH_CRYPTO_ENABLE=0 时，所有函数定义不编译（节省Flash）
 * - BYD_TOUCH_CRYPTO_ENABLE=1 时，文件完整编译
 * - 无论开关如何，文件始终参与编译，避免链接器找不到符号
 */
#include "touch_security_proto.h"
#include "touch_proto.h"
#include "touch_utils.h"

#include <string.h>

#if (BYD_TOUCH_CRYPTO_ENABLE)

uint16_t touch_sec_build_error_frame(uint8_t *out, uint16_t out_max, uint8_t seq, uint8_t err_code)
{
    /* Payload is a minimal TLV-like tuple used by existing implementation:
     * [0x02][0x00][0x01][err_code]
     */
    uint8_t p[4];
    p[0] = 0x02u;
    p[1] = 0x00u;
    p[2] = 0x01u;
    p[3] = err_code;
    return touch_build_frame(out, out_max, TOUCH_FLAG_ERR, seq, TOUCH_OP_ERROR, p, (uint16_t)sizeof(p));
}

uint16_t touch_sec_build_dev_cap_resp_frame(uint8_t *out, uint16_t out_max, uint8_t seq, uint8_t suite)
{
    uint8_t p[4];
    p[0] = TOUCH_TLV_SUITES;
    p[1] = 0x00u;
    p[2] = 0x01u;
    p[3] = suite;
    return touch_build_frame(out, out_max, 0x00u, seq, TOUCH_OP_QUERY_CAP, p, (uint16_t)sizeof(p));
}

uint16_t touch_sec_build_dev_auth_resp_frame(uint8_t *out, uint16_t out_max,
                                             uint8_t seq,
                                             const uint8_t nonce_dev[16],
                                             const char *sn, uint16_t sn_len,
                                             const uint8_t pid[3],
                                             const uint8_t pub_dev[33],
                                             const uint8_t pub_dev_eph[65],
                                             const uint8_t *sig_dev, uint8_t sig_len)
{
    uint8_t p[240];
    uint16_t pos = 0u;

    (void)pub_dev; /* PUB_DEV(T=0x05) deprecated, kept for API compatibility */

    if(!out || !nonce_dev || !sn || !pid || !pub_dev_eph || !sig_dev)
        return 0u;
    if(sn_len == 0u || sn_len > 64u)
        return 0u;
    if(sig_len == 0u || sig_len > 80u)
        return 0u;

    /* TLV encode — PUB_DEV(T=0x05) deprecated, no longer sent per protocol v1.0 */
    p[pos++] = TOUCH_TLV_NONCE_DEV; touch_write_be16(&p[pos], 16u); pos = (uint16_t)(pos + 2u); memcpy(&p[pos], nonce_dev, 16u); pos = (uint16_t)(pos + 16u);
    p[pos++] = TOUCH_TLV_SN;        touch_write_be16(&p[pos], sn_len); pos = (uint16_t)(pos + 2u); memcpy(&p[pos], sn, sn_len); pos = (uint16_t)(pos + sn_len);
    p[pos++] = TOUCH_TLV_PID;       touch_write_be16(&p[pos], 3u);     pos = (uint16_t)(pos + 2u); memcpy(&p[pos], pid, 3u); pos = (uint16_t)(pos + 3u);
    p[pos++] = TOUCH_TLV_PUB_DEV_EPH; touch_write_be16(&p[pos], 65u);  pos = (uint16_t)(pos + 2u); memcpy(&p[pos], pub_dev_eph, 65u); pos = (uint16_t)(pos + 65u);
    p[pos++] = TOUCH_TLV_SIG_DEV;   touch_write_be16(&p[pos], sig_len);pos = (uint16_t)(pos + 2u); memcpy(&p[pos], sig_dev, sig_len); pos = (uint16_t)(pos + sig_len);

    return touch_build_frame(out, out_max, 0x00u, seq, TOUCH_OP_DEV_AUTH_RESP, p, pos);
}

uint8_t touch_sec_parse_gw_init_payload(const uint8_t *payload, uint16_t payload_len,
                                        uint8_t expected_suite,
                                        uint8_t nonce_gw_out[16],
                                        uint8_t pub_gw_eph_out[65],
                                        uint8_t *pub_len_out,
                                        uint8_t *suite_present,
                                        uint8_t *suite_out)
{
    uint16_t nonce_len = 0u;
    uint16_t pub_len = 0u;
    uint16_t suite_len = 0u;
    const uint8_t *p_nonce = touch_find_tlv(payload, payload_len, TOUCH_TLV_NONCE_GW, &nonce_len);
    const uint8_t *p_pub = touch_find_tlv(payload, payload_len, TOUCH_TLV_PUB_GW_EPH, &pub_len);
    const uint8_t *p_suite = touch_find_tlv(payload, payload_len, TOUCH_TLV_SUITES, &suite_len);

    if(suite_present) *suite_present = 0u;
    if(suite_out) *suite_out = 0u;

    if(!p_nonce || nonce_len != 16u)
        return 0u;
    /* Protocol spec: PUB_GW_EPH may be compressed (33B, 0x02/0x03+X) or uncompressed (65B, 0x04+X+Y). */
    if(!p_pub || (pub_len != 33u && pub_len != 65u))
        return 0u;

    if(p_suite && suite_len == 1u)
    {
        if(suite_present) *suite_present = 1u;
        if(suite_out) *suite_out = p_suite[0];
        if(p_suite[0] != expected_suite)
            return 2u;
    }

    /* 检查并记录可选字段 T=0x0E (车辆识别信息，如denzo/M0yCQJN...)
     * 协议规范值: T=0x0E (ble+通用加密部分协议++ v1.0)
     */
    {
        uint16_t vehicle_id_len = 0u;
        const uint8_t *p_vehicle = touch_find_tlv(payload, payload_len, 0x0Eu, &vehicle_id_len);
        if(p_vehicle && vehicle_id_len > 0u)
        {
            PRINT("GW_INIT: optional vehicle_id present, len=%u\n", (unsigned)vehicle_id_len);
        }
    }

    memcpy(nonce_gw_out, p_nonce, 16u);
    memcpy(pub_gw_eph_out, p_pub, (size_t)pub_len);
    if(pub_len_out) *pub_len_out = (uint8_t)pub_len;
    PRINT("GW_INIT PARSE: pub_len=%u pub[0]=0x%02X pub[1]=0x%02X pub[2]=0x%02X pub[3]=0x%02X\n",
          (unsigned)pub_len, (unsigned)pub_gw_eph_out[0], (unsigned)pub_gw_eph_out[1],
          (unsigned)pub_gw_eph_out[2], (unsigned)pub_gw_eph_out[3]);
    return 1u;
}

uint16_t touch_build_auth_ack_frame(uint8_t *out, uint16_t out_max, uint8_t seq)
{
    /* AUTH_RESULT ACK响应帧
     * Payload: 空或最小TLV（T=0x10, L=1, V=0x01表示确认收到）
     * Opcode: TOUCH_OP_AUTH_RESULT (0x2006)
     * Flags: 0x00 (无特殊标志)
     */
    uint8_t p[4];

    if(!out || out_max < 14u)
        return 0u;

    /* 构建ACK payload: T=0x10(AUTH_RESULT), L=1, V=0x01(确认) */
    p[0] = TOUCH_TLV_AUTH_RESULT;
    p[1] = 0x00u;
    p[2] = 0x01u;
    p[3] = 0x01u;

    return touch_build_frame(out, out_max, 0x00u, seq, TOUCH_OP_AUTH_RESULT, p, (uint16_t)sizeof(p));
}

#else  /* BYD_TOUCH_CRYPTO_ENABLE == 0 */

/* 当加密总开关关闭时，提供空桩函数满足链接。
 * peripheral.c 在 BYD_TOUCH_CRYPTO_ENABLE=0 时不会引用这些符号。 */

uint16_t touch_sec_build_error_frame(uint8_t *out, uint16_t out_max, uint8_t seq, uint8_t err_code)
{
    (void)out; (void)out_max; (void)seq; (void)err_code;
    return 0u;
}

uint16_t touch_sec_build_dev_cap_resp_frame(uint8_t *out, uint16_t out_max, uint8_t seq, uint8_t suite)
{
    (void)out; (void)out_max; (void)seq; (void)suite;
    return 0u;
}

uint16_t touch_sec_build_dev_auth_resp_frame(uint8_t *out, uint16_t out_max,
                                             uint8_t seq,
                                             const uint8_t nonce_dev[16],
                                             const char *sn, uint16_t sn_len,
                                             const uint8_t pid[3],
                                             const uint8_t pub_dev[33],
                                             const uint8_t pub_dev_eph[65],
                                             const uint8_t *sig_dev, uint8_t sig_len)
{
    (void)out; (void)out_max; (void)seq; (void)nonce_dev; (void)sn; (void)sn_len;
    (void)pid; (void)pub_dev; (void)pub_dev_eph; (void)sig_dev; (void)sig_len;
    return 0u;
}

uint8_t touch_sec_parse_gw_init_payload(const uint8_t *payload, uint16_t payload_len,
                                        uint8_t expected_suite,
                                        uint8_t nonce_gw_out[16],
                                        uint8_t pub_gw_eph_out[65],
                                        uint8_t *pub_len_out,
                                        uint8_t *suite_present,
                                        uint8_t *suite_out)
{
    (void)payload; (void)payload_len; (void)expected_suite;
    (void)nonce_gw_out; (void)pub_gw_eph_out;
    if(pub_len_out) *pub_len_out = 0u;
    if(suite_present) *suite_present = 0u;
    if(suite_out) *suite_out = 0u;
    return 0u;
}

uint16_t touch_build_auth_ack_frame(uint8_t *out, uint16_t out_max, uint8_t seq)
{
    (void)out; (void)out_max; (void)seq;
    return 0u;
}
#endif /* BYD_TOUCH_CRYPTO_ENABLE */
