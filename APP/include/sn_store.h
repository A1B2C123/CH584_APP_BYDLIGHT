#ifndef SN_STORE_H
#define SN_STORE_H

#include "CONFIG.h"
#include <stdint.h>
#include <stddef.h>

/* SN 固定 25 位 ASCII 数字
 * 格式：供应商码8位 + 物料号8位 + 年月码4位 + 流水号5位
 * 示例：0013960120376372260700001 */

#define SN_LEN              25u
#define SN_STORE_MAGIC      0x534E5944u   /* "SNYD" */
#define SN_STORE_VERSION    0x01u

typedef struct {
    uint32_t magic;           /* offset 0,  4B */
    uint8_t  version;         /* offset 4,  1B */
    uint8_t  sn_len;          /* offset 5,  1B */
    uint8_t  lock_flag;       /* offset 6,  1B (0=可写, 1=已锁定) */
    uint8_t  reserved;        /* offset 7,  1B — 4字节对齐 */
    char     sn[26];          /* offset 8,  26B (25字符 + '\0') */
    uint16_t crc16;           /* offset 34, 2B — CRC16-Modbus */
    uint16_t reserved2;       /* offset 36, 2B — 总计38B, 编译器对齐到40B */
} SnStore_t;

/* CRC 覆盖范围：magic ~ sn 结束 = offsetof(SnStore_t, crc16) = 34 字节 */
#define SN_CRC_LEN  offsetof(SnStore_t, crc16)

/* 错误码 */
typedef enum {
    SN_OK = 0,
    SN_ERR_LOCKED,
    SN_ERR_LEN,
    SN_ERR_FORMAT,
    SN_ERR_SUPPLIER,
    SN_ERR_MATERIAL,
    SN_ERR_YEARMONTH,
    SN_ERR_SERIAL,
    SN_ERR_FLASH,
    SN_ERR_EMPTY,
    SN_ERR_NOT_PROGRAMMED
} SnResult_t;

#if (BYD_SN_STORE_ENABLE)

/* 启用：完整 API，实现在 sn_store.c */
void         SnStore_Init(void);
const char  *SnStore_GetSn(void);
uint16_t     SnStore_GetSnLen(void);
SnResult_t   SnStore_Write(const char *sn, uint16_t len);
SnResult_t   SnStore_Lock(void);
SnResult_t   SnStore_Query(uint8_t *resp);
uint8_t      SnStore_IsLocked(void);

#else

/* 禁用：inline no-op，直接返回编译宏 */
#include <string.h>

static inline void  SnStore_Init(void) {}
static inline const char *SnStore_GetSn(void) { return BYD_TOUCH_DEV_SN; }
static inline uint16_t SnStore_GetSnLen(void) { return (uint16_t)strlen(BYD_TOUCH_DEV_SN); }
static inline SnResult_t SnStore_Write(const char *sn, uint16_t len) { (void)sn; (void)len; return SN_ERR_LOCKED; }
static inline SnResult_t SnStore_Lock(void) { return SN_ERR_NOT_PROGRAMMED; }
static inline SnResult_t SnStore_Query(uint8_t *resp) { memset(resp, 0, 27); return SN_ERR_EMPTY; }
static inline uint8_t SnStore_IsLocked(void) { return 0u; }

#endif /* BYD_SN_STORE_ENABLE */

#endif /* SN_STORE_H */
