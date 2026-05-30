/*
 * Touch crypto/protocol utility helpers.
 */
#include "touch_utils.h"
#include "CH585SFR.h"
#include <stddef.h>
#include <stdio.h>

uint16_t touch_crc16_modbus(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    uint16_t i;
    uint8_t j;

    if(!data)
        return 0u;

    for(i = 0; i < len; i++)
    {
        crc ^= data[i];
        for(j = 0; j < 8u; j++)
        {
            if(crc & 1u)
                crc = (uint16_t)((crc >> 1) ^ 0xA001u);
            else
                crc >>= 1;
        }
    }
#if (BYD_TOUCH_PLAINTEXT_RAW)
    /* DEBUG: dump CRC input bytes for protocol debugging */
    PRINT("CRC16 input: len=%u data=", (unsigned)len);
    for(i = 0; i < len; i++) PRINT(" %02X", data[i]);
    PRINT(" => crc=0x%04X\n", (unsigned)crc);
#endif
    return crc;
}

uint16_t touch_read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

void touch_write_be16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xFFu);
}

const uint8_t *touch_find_tlv(const uint8_t *payload, uint16_t payload_len, uint8_t t, uint16_t *vlen)
{
    uint16_t pos = 0u;
    while((uint16_t)(pos + 3u) <= payload_len)
    {
        uint8_t tt = payload[pos];
        uint16_t ll = touch_read_be16(&payload[pos + 1u]);
        pos = (uint16_t)(pos + 3u);
        if((uint16_t)(pos + ll) > payload_len)
            return NULL;
        if(tt == t)
        {
            if(vlen)
                *vlen = ll;
            return &payload[pos];
        }
        pos = (uint16_t)(pos + ll);
    }
    return NULL;
}

