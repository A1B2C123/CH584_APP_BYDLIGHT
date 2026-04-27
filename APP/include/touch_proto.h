/*
 * Touch protocol framing helpers (A9 CE 31 ... CRC16 ... 4E).
 */
#ifndef TOUCH_PROTO_H
#define TOUCH_PROTO_H

#include <stdint.h>

/* Protocol constants used by the touch security framing. */
#define TOUCH_FRM_HDR0                     0xA9u
#define TOUCH_FRM_HDR1                     0xCEu
#define TOUCH_FRM_HDR2                     0x31u
#define TOUCH_FRM_TAIL                     0x4Eu
#define TOUCH_BIZ_AUTH                     0x02u
#define TOUCH_VER_V10                      0x10u

/* Parse header + verify CRC. payload points to TLV area (CRC excluded). */
uint8_t touch_parse_frame_header(const uint8_t *frm, uint16_t len,
                                 uint8_t *flags, uint8_t *seq, uint16_t *opcode,
                                 const uint8_t **payload, uint16_t *payload_len);

/* Build frame with CRC+tail. Returns frame length or 0. */
uint16_t touch_build_frame(uint8_t *out, uint16_t out_max,
                           uint8_t flags, uint8_t seq, uint16_t opcode,
                           const uint8_t *payload, uint16_t payload_len);

#endif /* TOUCH_PROTO_H */

