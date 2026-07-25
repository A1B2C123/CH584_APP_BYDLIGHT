/********************************** (C) COPYRIGHT *******************************
 * File Name          : ota.h
 * Author             : WCH
 * Version            : V1.10
 * Date               : 2018/12/14
 * Description        : oad??????????
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
#ifndef __OTA_H
#define __OTA_H

/* ------------------------------------------------------------------------------------------------
 *                                             OTA FLASH
 * ------------------------------------------------------------------------------------------------
 */

/* CH584 BYD layout:
 * IAP/Boot(16K) | imageA(APP,120K) | imageB(OTA,120K) | BLELIB/ROM(192K)
 */

/* FLASH???? */
#define FLASH_BLOCK_SIZE       EEPROM_BLOCK_SIZE
#define IMAGE_SIZE             (120 * 1024)

/* imageA???? */
#define IMAGE_A_FLAG           0x01
#define IMAGE_A_START_ADD      (16 * 1024)
#define IMAGE_A_SIZE           IMAGE_SIZE


/* imageB???? */
#define IMAGE_B_FLAG           0x02
#define IMAGE_B_START_ADD      (IMAGE_A_START_ADD + IMAGE_SIZE)
#define IMAGE_B_SIZE           IMAGE_SIZE

#define IMAGE_IAP_FLAG         0x03
#define IMAGE_IAP_START_ADD    (0 * 1024)
#define IMAGE_IAP_SIZE         (16 * 1024)

/* BLE库/ROM区（由图形化配置 LIB_FLASH_BASE_ADDRESSS 决定） */
#define IMAGE_ROM_START_ADD    LIB_FLASH_BASE_ADDRESSS
#define IMAGE_ROM_SIZE         (FLASH_ROM_MAX_SIZE - IMAGE_ROM_START_ADD)

/* IAP下载命令定义 */
/* ?????IAP?????????? */
#define CMD_IAP_PROM           0x80               // IAP???????
#define CMD_IAP_ERASE          0x81               // IAP????????
#define CMD_IAP_VERIFY         0x82               // IAP��??????
#define CMD_IAP_END            0x83               // IAP???????
#define CMD_IAP_INFO           0x84               // IAP????��???

/* ???????????? */
#define IAP_LEN                247

/* ?????DataFlash??????????????????��?? */
#define OTA_DATAFLASH_ADD      0x00076000 - FLASH_ROM_MAX_SIZE

/* Compile-time guards: keep OTA flag page isolated. */
#if (OTA_DATAFLASH_ADD == BLE_SNV_ADDR)
#error "OTA_DATAFLASH_ADD conflicts with BLE_SNV_ADDR page"
#endif
#ifdef BYD_STATE_STORE_ADDR
#if (OTA_DATAFLASH_ADD == BYD_STATE_STORE_ADDR)
#error "OTA_DATAFLASH_ADD conflicts with BYD_STATE_STORE_ADDR page"
#endif
#endif

/* SN 存储区地址（DataFlash 页地址，OTA 标志页之后 0x800 偏移） */
#if (BYD_SN_STORE_ENABLE)
#define SN_STORE_ADDR  (OTA_DATAFLASH_ADD + 0x0800)

/* 页重叠检查：DataFlash 擦除粒度 256B，同页会互相擦掉 */
#define DF_ADDR_TO_PAGE(addr)  ((addr) & ~(EEPROM_PAGE_SIZE - 1u))
#if (DF_ADDR_TO_PAGE(SN_STORE_ADDR) == DF_ADDR_TO_PAGE(OTA_DATAFLASH_ADD))
#error "SN_STORE_ADDR page overlaps with OTA_DATAFLASH_ADD"
#endif
#ifdef BYD_STATE_STORE_ADDR
#if (DF_ADDR_TO_PAGE(SN_STORE_ADDR) == DF_ADDR_TO_PAGE(BYD_STATE_STORE_ADDR))
#error "SN_STORE_ADDR page overlaps with BYD_STATE_STORE_ADDR"
#endif
#endif
#if (DF_ADDR_TO_PAGE(SN_STORE_ADDR) == DF_ADDR_TO_PAGE(BLE_SNV_ADDR))
#error "SN_STORE_ADDR page overlaps with BLE_SNV_ADDR"
#endif
#endif /* BYD_SN_STORE_ENABLE */

/* 分区标志位定义（bit0=A区, bit1=B区） */
#define PART_FLAG_A          0x01  // A 区标志
#define PART_FLAG_B          0x02  // B 区标志

/* 启动计数器阈值 */
#define BOOT_COUNT_MAX       3

/* CRC32 校验相关偏移 */
#define OTA_FW_SIZE_OFFSET   0x0008u  // 固件大小偏移
#define OTA_CRC32_OFFSET     0x000Cu  // CRC32 校验值偏移

/* 存放在DataFlash里的OTA信息（12字节，含 CRC16 完整性校验）
 * 语义：
 *   ActiveFlag   - 当前运行分区（PART_FLAG_A 或 PART_FLAG_B）
 *   Bootable     - 可启动分区位图（bit0=A, bit1=B）
 *   Successful   - 验证通过分区位图（bit0=A, bit1=B）
 *   BootCount    - 当前验证分区的启动失败计数 */
typedef struct
{
    unsigned char ActiveFlag;      // 当前运行区：PART_FLAG_A 或 PART_FLAG_B
    unsigned char Bootable;        // 可启动分区位图：bit0=A可启动, bit1=B可启动
    unsigned char Successful;      // 验证通过分区位图：bit0=A通过, bit1=B通过
    unsigned char BootCount;       // 启动失败计数器（crash 计数）
    unsigned char VersionMajor;    // 版本号主版本
    unsigned char VersionMinor;    // 版本号次版本
    unsigned char Reserved[2];     // 保留
    unsigned short Crc16;          // CRC16 校验（覆盖前 10 字节）
} OTADataFlashInfo_t;

/* OTA IAP??��?�E?? */
/* ??????4????? */
typedef union
{
    struct
    {
        unsigned char cmd;          /* ?????? 0x81 */
        unsigned char len;          /* ??????????? */
        unsigned char addr[2];      /* ??????? */
        unsigned char block_num[2]; /* ???????? */

    } erase; /* ???????? */
    struct
    {
        unsigned char cmd;       /* ?????? 0x83 */
        unsigned char len;       /* ??????????? */
        unsigned char status[2]; /* ????????????? */
    } end;                       /* ???????? */
    struct
    {
        unsigned char cmd;              /* ?????? 0x82 */
        unsigned char len;              /* ??????????? */
        unsigned char addr[2];          /* ��???? */
        unsigned char buf[IAP_LEN - 4]; /* ��?????? */
    } verify;                           /* ��?????? */
    struct
    {
        unsigned char cmd;              /* ?????? 0x80 */
        unsigned char len;              /* ??????????? */
        unsigned char addr[2];          /* ??? */
        unsigned char buf[IAP_LEN - 4]; /* ???????? */
    } program;                          /* ??????? */
    struct
    {
        unsigned char cmd;              /* ?????? 0x84 */
        unsigned char len;              /* ??????????? */
        unsigned char buf[IAP_LEN - 2]; /* ???????? */
    } info;                             /* ??????? */
    struct
    {
        unsigned char buf[IAP_LEN]; /* ?????????*/
    } other;
} OTA_IAP_CMD_t;

/* ????????Image */
extern unsigned char CurrImageFlag;

#endif
