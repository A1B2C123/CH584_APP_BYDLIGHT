/*
 * Touch protocol framing helpers (A9 CE 31 ... CRC16 ... 4E).
 */
#include "touch_proto.h"
#include "touch_utils.h"
#include "CH58x_common.h"
#include <string.h>

uint8_t touch_parse_frame_header(const uint8_t *frm, uint16_t len,
                                 uint8_t *flags, uint8_t *seq, uint16_t *opcode,
                                 const uint8_t **payload, uint16_t *payload_len)
{
    uint16_t pay_len;
    uint16_t total;
    uint16_t calc_crc;
    uint16_t rx_crc;

    if(!frm || len < 14u)
    {
        PRINT("TOUCH PARSE fail: null/short len=%u\n", (unsigned)len);
        return 0u;
    }
    if(frm[0] != TOUCH_FRM_HDR0 || frm[1] != TOUCH_FRM_HDR1 || frm[2] != TOUCH_FRM_HDR2)
    {
        PRINT("TOUCH PARSE fail: bad header len=%u hdr=%02X %02X %02X\n",
              (unsigned)len, (unsigned)frm[0], (unsigned)frm[1], (unsigned)frm[2]);
        return 0u;
    }
    if(frm[len - 1u] != TOUCH_FRM_TAIL)
    {
        PRINT("TOUCH PARSE fail: bad tail len=%u tail=%02X expect=%02X\n",
              (unsigned)len, (unsigned)frm[len - 1u], (unsigned)TOUCH_FRM_TAIL);
        return 0u;
    }

    pay_len = touch_read_be16(&frm[9]);
    total = (uint16_t)(11u + pay_len + 1u);
    if(total != len || pay_len < 2u)
    {
        PRINT("TOUCH PARSE fail: len mismatch len=%u pay_len=%u total=%u\n",
              (unsigned)len, (unsigned)pay_len, (unsigned)total);
        return 0u;
    }

    calc_crc = touch_crc16_modbus(&frm[11], (uint16_t)(pay_len - 2u));
    rx_crc = touch_read_be16(&frm[11u + pay_len - 2u]);
    if(calc_crc != rx_crc)
    {
        PRINT("TOUCH PARSE fail: crc mismatch calc=0x%04X rx=0x%04X len=%u pay_len=%u\n",
              (unsigned)calc_crc, (unsigned)rx_crc, (unsigned)len, (unsigned)pay_len);
        return 0u;
    }

    *flags = frm[5];
    *seq = frm[6];
    *opcode = touch_read_be16(&frm[7]);
    *payload = &frm[11];
    *payload_len = (uint16_t)(pay_len - 2u);
    PRINT("TOUCH PARSE ok: flags=0x%02X seq=%u opcode=0x%04X payload_len=%u len=%u\n",
          (unsigned)*flags, (unsigned)*seq, (unsigned)*opcode, (unsigned)*payload_len, (unsigned)len);
    return 1u;
}

uint16_t touch_build_frame(uint8_t *out, uint16_t out_max,
                           uint8_t flags, uint8_t seq, uint16_t opcode,
                           const uint8_t *payload, uint16_t payload_len)
{
    uint16_t pay_crc_len = (uint16_t)(payload_len + 2u);
    uint16_t frame_len = (uint16_t)(11u + pay_crc_len + 1u);
    uint16_t crc;
    if(!out || frame_len > out_max)
        return 0u;

    out[0] = TOUCH_FRM_HDR0;
    out[1] = TOUCH_FRM_HDR1;
    out[2] = TOUCH_FRM_HDR2;
    out[3] = TOUCH_VER_V10;
    out[4] = TOUCH_BIZ_AUTH;
    out[5] = flags;
    out[6] = seq;
    touch_write_be16(&out[7], opcode);
    touch_write_be16(&out[9], pay_crc_len);
    if(payload_len > 0u && payload)
        memcpy(&out[11], payload, payload_len);
    crc = touch_crc16_modbus(&out[11], payload_len);
    touch_write_be16(&out[11 + payload_len], crc);
    out[frame_len - 1u] = TOUCH_FRM_TAIL;
    return frame_len;
}

