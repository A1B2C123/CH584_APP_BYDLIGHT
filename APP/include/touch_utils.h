/*
 * Touch crypto/protocol utility helpers.
 * Keep these helpers side-effect free so they can be reused across modules.
 */
#ifndef TOUCH_UTILS_H
#define TOUCH_UTILS_H

#include <stdint.h>

uint16_t touch_crc16_modbus(const uint8_t *data, uint16_t len);
uint16_t touch_read_be16(const uint8_t *p);
void touch_write_be16(uint8_t *p, uint16_t v);

/* TLV format: [T:1][L:2BE][V:L]. Returns pointer to V or NULL. */
const uint8_t *touch_find_tlv(const uint8_t *payload, uint16_t payload_len, uint8_t t, uint16_t *vlen);

#endif /* TOUCH_UTILS_H */

