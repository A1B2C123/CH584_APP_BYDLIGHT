#include "CONFIG.h"
#include "sn_store.h"

#if (BYD_SN_STORE_ENABLE)

#include "touch_utils.h"
#include "ISP585.h"
#include "OTA.h"
#include <string.h>

/* ---- RAM 缓存 ---- */
static char     g_sn_buf[26];
static uint8_t  g_sn_valid = 0u;

/* ---- 内部工具 ---- */

static uint8_t is_all_digits(const char *s, uint16_t len)
{
    uint16_t i;
    for(i = 0u; i < len; i++)
    {
        if(s[i] < '0' || s[i] > '9')
            return 0u;
    }
    return 1u;
}

static SnResult_t validate_sn_format(const char *sn, uint16_t len)
{
    uint8_t month;

    if(len != SN_LEN)                              return SN_ERR_LEN;
    if(!is_all_digits(sn, SN_LEN))                 return SN_ERR_FORMAT;

    /* 供应商码 "00139601" */
    if(sn[0]!='0'||sn[1]!='0'||sn[2]!='1'||sn[3]!='3'||
       sn[4]!='9'||sn[5]!='6'||sn[6]!='0'||sn[7]!='1')
        return SN_ERR_SUPPLIER;

    /* 物料号 */
#if (BYD_AMBIENT_RIGHT_SIDE)
    if(sn[8]!='2'||sn[9]!='0'||sn[10]!='3'||sn[11]!='7'||
       sn[12]!='6'||sn[13]!='3'||sn[14]!='7'||sn[15]!='3')
        return SN_ERR_MATERIAL;
#else
    if(sn[8]!='2'||sn[9]!='0'||sn[10]!='3'||sn[11]!='7'||
       sn[12]!='6'||sn[13]!='3'||sn[14]!='7'||sn[15]!='2')
        return SN_ERR_MATERIAL;
#endif

    /* 年月码：月份 01-12 */
    month = (uint8_t)((sn[18] - '0') * 10 + (sn[19] - '0'));
    if(month < 1u || month > 12u)
        return SN_ERR_YEARMONTH;

    /* 流水号：不允许 00000 */
    if(sn[20]=='0'&&sn[21]=='0'&&sn[22]=='0'&&sn[23]=='0'&&sn[24]=='0')
        return SN_ERR_SERIAL;

    return SN_OK;
}

/* ---- Flash 记录有效性判断 ---- */

/* 判断 Flash 记录是否有效（不含 lock_flag 判断） */
static uint8_t flash_sn_record_valid(const SnStore_t *rec)
{
    uint16_t calc;
    if(rec->magic != SN_STORE_MAGIC)          return 0u;
    if(rec->version != SN_STORE_VERSION)      return 0u;
    if(rec->sn_len != SN_LEN)                 return 0u;
    if(rec->sn[SN_LEN] != '\0')               return 0u;
    calc = touch_crc16_modbus((const uint8_t *)rec, SN_CRC_LEN);
    if(rec->crc16 != calc)                    return 0u;
    if(validate_sn_format(rec->sn, rec->sn_len) != SN_OK) return 0u;
    return 1u;
}

/* 判断是否已锁定（先验记录有效，再看 lock_flag） */
static uint8_t flash_sn_is_locked(const SnStore_t *rec)
{
    return flash_sn_record_valid(rec) && rec->lock_flag == 1u;
}

/* ---- 公开 API ---- */

void SnStore_Init(void)
{
    __attribute__((aligned(4))) SnStore_t rec;
    uint16_t calc;

    tmos_memset(&rec, 0, sizeof(rec));
    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));

    /* 6 项检查，不要求 lock_flag */
    if(rec.magic != SN_STORE_MAGIC)
        goto fallback;
    if(rec.version != SN_STORE_VERSION)
        goto fallback;
    if(rec.sn_len != SN_LEN)
        goto fallback;
    if(rec.sn[SN_LEN] != '\0')
        goto fallback;

    calc = touch_crc16_modbus((const uint8_t *)&rec, SN_CRC_LEN);
    if(rec.crc16 != calc)
    {
        PRINT("SN_INIT: CRC mismatch (flash=0x%04X calc=0x%04X)\n",
              (unsigned)rec.crc16, (unsigned)calc);
        goto fallback;
    }

    if(validate_sn_format(rec.sn, rec.sn_len) != SN_OK)
    {
        PRINT("SN_INIT: format invalid\n");
        goto fallback;
    }

    tmos_memcpy(g_sn_buf, rec.sn, sizeof(g_sn_buf));
    g_sn_valid = 1u;
    PRINT("SN_INIT: Flash SN valid: %.25s lock=%u\n", g_sn_buf, (unsigned)rec.lock_flag);
    return;

fallback:
    g_sn_valid = 0u;
    PRINT("SN_INIT: using compile-time default: %s\n", BYD_TOUCH_DEV_SN);
}

const char *SnStore_GetSn(void)
{
    return g_sn_valid ? g_sn_buf : BYD_TOUCH_DEV_SN;
}

uint16_t SnStore_GetSnLen(void)
{
    return (uint16_t)strlen(SnStore_GetSn());
}

uint8_t SnStore_IsLocked(void)
{
    __attribute__((aligned(4))) SnStore_t rec;
    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));
    return flash_sn_is_locked(&rec);
}

SnResult_t SnStore_Write(const char *sn, uint16_t len)
{
    __attribute__((aligned(4))) SnStore_t rec;
    __attribute__((aligned(4))) SnStore_t verify;
    uint16_t calc;
    SnResult_t err;

    /* 锁定检查：从 Flash 实读，用 flash_sn_is_locked() 不裸读 lock_flag */
    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));
    if(flash_sn_is_locked(&rec))
    {
#if (BYD_TEST_ENABLE)
        PRINT("SN_WRITE: locked, BYD_TEST_ENABLE=1 — allowing overwrite\n");
#else
        PRINT("SN_WRITE: REJECTED — already locked\n");
        return SN_ERR_LOCKED;
#endif
    }

    /* 6 层格式校验 */
    err = validate_sn_format(sn, len);
    if(err != SN_OK)
    {
        PRINT("SN_WRITE: validation failed err=%u len=%u\n", (unsigned)err, (unsigned)len);
        return err;
    }

    /* 构造结构体（lock_flag=0，写入不自动锁定） */
    tmos_memset(&rec, 0, sizeof(rec));
    rec.magic     = SN_STORE_MAGIC;
    rec.version   = SN_STORE_VERSION;
    rec.sn_len    = SN_LEN;
    rec.lock_flag = 0u;
    rec.reserved  = 0u;
    tmos_memcpy(rec.sn, sn, SN_LEN);
    rec.sn[SN_LEN] = '\0';
    rec.crc16     = touch_crc16_modbus((const uint8_t *)&rec, SN_CRC_LEN);
    rec.reserved2 = 0u;

    /* 写入 Flash */
    EEPROM_ERASE(SN_STORE_ADDR, EEPROM_PAGE_SIZE);
    EEPROM_WRITE(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));

    /* 回读校验 */
    tmos_memset(&verify, 0, sizeof(verify));
    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&verify, sizeof(verify));
    calc = touch_crc16_modbus((const uint8_t *)&verify, SN_CRC_LEN);

    if(verify.magic != SN_STORE_MAGIC || verify.lock_flag != 0u || verify.crc16 != calc)
    {
        PRINT("SN_WRITE: flash verify FAILED (magic=0x%08lX lock=%u crc=0x%04X calc=0x%04X)\n",
              (unsigned long)verify.magic, (unsigned)verify.lock_flag,
              (unsigned)verify.crc16, (unsigned)calc);
        return SN_ERR_FLASH;
    }

    /* 更新 RAM 缓存 */
    tmos_memcpy(g_sn_buf, rec.sn, sizeof(g_sn_buf));
    g_sn_valid = 1u;

    PRINT("SN_WRITE: OK, SN=%.25s\n", g_sn_buf);
    return SN_OK;
}

SnResult_t SnStore_Lock(void)
{
    __attribute__((aligned(4))) SnStore_t rec;
    __attribute__((aligned(4))) SnStore_t verify;
    uint16_t calc;

    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));

    /* 禁止空锁定 */
    if(!flash_sn_record_valid(&rec))
    {
        PRINT("SN_LOCK: REJECTED — no valid SN in Flash\n");
        return SN_ERR_NOT_PROGRAMMED;
    }

    /* 已锁定检查 */
    if(rec.lock_flag == 1u)
    {
#if (BYD_TEST_ENABLE)
        PRINT("SN_LOCK: already locked, BYD_TEST_ENABLE=1 — allowing re-lock\n");
#else
        PRINT("SN_LOCK: REJECTED — already locked\n");
        return SN_ERR_LOCKED;
#endif
    }

    /* 设置锁定 */
    rec.lock_flag = 1u;
    rec.crc16 = touch_crc16_modbus((const uint8_t *)&rec, SN_CRC_LEN);

    /* 写入 Flash */
    EEPROM_ERASE(SN_STORE_ADDR, EEPROM_PAGE_SIZE);
    EEPROM_WRITE(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));

    /* 回读校验 */
    tmos_memset(&verify, 0, sizeof(verify));
    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&verify, sizeof(verify));
    calc = touch_crc16_modbus((const uint8_t *)&verify, SN_CRC_LEN);

    if(verify.magic != SN_STORE_MAGIC || verify.lock_flag != 1u || verify.crc16 != calc)
    {
        PRINT("SN_LOCK: flash verify FAILED\n");
        return SN_ERR_FLASH;
    }

    PRINT("SN_LOCKED: SN=%.25s\n", rec.sn);
    return SN_OK;
}

SnResult_t SnStore_Query(uint8_t *resp)
{
    __attribute__((aligned(4))) SnStore_t rec;

    EEPROM_READ(SN_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));

    if(flash_sn_record_valid(&rec))
    {
        resp[0] = rec.lock_flag;
        resp[1] = rec.sn_len;
        tmos_memcpy(&resp[2], rec.sn, SN_LEN);
        return SN_OK;
    }

    /* Flash 无有效 SN */
    resp[0] = 0u;
    resp[1] = 0u;
    tmos_memset(&resp[2], 0, SN_LEN);
    return SN_ERR_EMPTY;
}

#endif /* BYD_SN_STORE_ENABLE */
